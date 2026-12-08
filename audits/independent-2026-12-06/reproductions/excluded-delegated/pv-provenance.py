"""Read-only independent provenance measurements; outputs only beside this script."""
import os, json, hashlib, subprocess, tarfile, re
from pathlib import Path
os.environ['PYTHONDONTWRITEBYTECODE'] = '1'
ROOT = Path('H:/code/Projects/CryptoLab')
PQ = Path('F:/proj/pq')
OUT = Path(__file__).resolve().parent
CACHE = Path('H:/code/Projects/_research/upstreams')
DL = PQ / 'upstream-refs/foundation/dl'
def sha(b): return hashlib.sha256(b).hexdigest()
def blob(b): return hashlib.sha1(b'blob %d\0' % len(b)+b).hexdigest()
def git(repo, *args):
    return subprocess.run(['git','-C',str(repo),*args],capture_output=True)
def jsonread(p): return json.loads(p.read_text(encoding='utf-8'))
# No extraction and no invocation of repository gates in the independent pass.
result = {'head':git(ROOT,'rev-parse','HEAD').stdout.decode().strip(), 'components':[], 'oracles':[], 'kernels':[]}
clones = {'ascon':'ascon-c','hacl':'hacl-star-main','bearssl':'bs06'}
archive_data = {}
def loadtar(p):
    if p not in archive_data:
        with tarfile.open(p,'r:gz') as t:
            archive_data[p] = {'/'.join(x.name.split('/')[1:]):t.extractfile(x).read() for x in t if x.isfile()}
    return archive_data[p]
# Apply unified hunks independently in memory, checking every context/deleted byte.
# Header names are mapped to the declared imported paths; no hunk/body is rewritten.
def apply_patch(data, patch, targets):
    lines=patch.splitlines(keepends=True); i=0; changed=[]
    while i<len(lines):
        if not lines[i].startswith(b'--- '): i+=1; continue
        oldname=lines[i][4:].split(b'\t')[0].strip().decode(); i+=1
        assert lines[i].startswith(b'+++ ')
        newname=lines[i][4:].split(b'\t')[0].strip().decode(); i+=1
        candidates=[x for x in targets if newname==x or newname.endswith('/'+x)]
        assert len(candidates)==1,(oldname,newname,candidates)
        name=candidates[0]; src=data[name].splitlines(keepends=True); dst=[]; pos=0
        while i<len(lines) and lines[i].startswith(b'@@ '):
            m=re.match(rb'@@ -(\d+)(?:,(\d+))? \+(\d+)(?:,(\d+))? @@',lines[i]); assert m
            start=int(m[1])-1; oldcount=int(m[2] or b'1'); newcount=int(m[4] or b'1'); i+=1
            dst.extend(src[pos:start]); pos=start; a=b=0
            while a<oldcount or b<newcount:
                line=lines[i]; i+=1; prefix=line[:1]; value=line[1:]
                if i<len(lines) and lines[i].startswith(b'\\ No newline'):
                    value=value.rstrip(b'\n'); i+=1
                assert prefix in (b' ',b'+',b'-'),line
                if prefix!=b'+':
                    assert src[pos]==value,(name,pos+1,src[pos],value)
                    pos+=1; a+=1
                if prefix!=b'-': dst.append(value); b+=1
            assert (a,b)==(oldcount,newcount)
        dst.extend(src[pos:]); data[name]=b''.join(dst); changed.append(name)
    assert set(changed)==set(targets),(changed,targets)
    return changed
for mp in sorted((ROOT/'src/foundation/upstream').glob('*/FOUNDATION_MANIFEST.json')):
    m=jsonread(mp); cd=mp.parent; c=m['component']; ap=DL/m['provenance']['bundle']
    if c=='libsodium': ap=ROOT/'.scratch/g4/research/libsodium.tar.gz'
    a=loadtar(ap); clone=CACHE/clones.get(c,c)
    commit_ok=bool(m['revision']) and git(clone,'cat-file','-e',m['revision']+'^{commit}').returncode==0
    r={'component':c,'manifest':str(mp),'manifest_sha256':sha(mp.read_bytes()),'version':m['version'],'revision':m['revision'],'license':m['license'],'archive':str(ap),'archive_sha256':sha(ap.read_bytes()),'archive_ok':sha(ap.read_bytes())==m['archive_sha256'],'archive_bytes':ap.stat().st_size,'git_clone':str(clone),'commit_available':commit_ok,'files':[],'patches':m['patches'],'patch_replay':[]}
    if c=='bearssl': r['sha512_ok']=hashlib.sha512(ap.read_bytes()).hexdigest()==m['provenance']['sha512']
    pristine={}
    for e in m['files']:
        raw=(cd/e['path']).read_bytes(); up=a[e['upstream_path']]; pristine[e['path']]=up
        row={'path':e['path'],'upstream_path':e['upstream_path'],'sha256_disk':sha(raw),'sha256_archive':sha(up),'disk_ok':sha(raw)==e['sha256_final'],'archive_member_ok':sha(up)==e['sha256_upstream'],'status':e['status']}
        if commit_ok:
            g=git(clone,'cat-file','blob',m['revision']+':'+e['upstream_path'])
            row.update(git_blob_available=g.returncode==0,git_blob_equal=g.returncode==0 and g.stdout==up,git_blob_sha256=sha(g.stdout))
        r['files'].append(row)
    declared={e['path'] for e in m['files']}|{p['patch_file'] for p in m['patches']}|{mp.name}
    actual={p.relative_to(cd).as_posix() for p in cd.rglob('*') if p.is_file()}
    r['undeclared']=sorted(actual-declared); r['missing']=sorted(declared-actual)
    for p in m['patches']:
        raw=(cd/p['patch_file']).read_bytes(); item={'id':p['id'],'digest_ok':sha(raw)==p['sha256_patch']}
        try: item['changed']=apply_patch(pristine,raw,p['files']); item['applied']=True
        except Exception as exc: item['applied']=False; item['error']=repr(exc)
        r['patch_replay'].append(item)
    r['reconstructed_mismatches']=[e['path'] for e in m['files'] if pristine[e['path']]!=(cd/e['path']).read_bytes()]
    result['components'].append(r)
    print(c,len(r['files']),'archive',r['archive_ok'],'blob',commit_ok,'replay',r['reconstructed_mismatches'],'errors',[p for p in r['patch_replay'] if not p.get('applied')])
for mp in sorted((ROOT/'tests/oracle').glob('*/ORACLE_MANIFEST.json')):
    m=jsonread(mp); name=mp.parent.name
    ap=DL/({'monocypher':'monocypher.tar.gz','xz-crc64':'xz.tar.gz'}.get(name,'unused'))
    if name=='libsodium-aegis': ap=ROOT/'.scratch/g4/research/libsodium.tar.gz'
    a=loadtar(ap); clone=CACHE/({'xz-crc64':'xz','libsodium-aegis':'libsodium'}.get(name,name))
    r={'name':name,'manifest':str(mp),'revision':m['revision'],'license':m['license'],'archive':str(ap),'files':[]}
    commit_ok=git(clone,'cat-file','-e',m['revision']+'^{commit}').returncode==0
    r['commit_available']=commit_ok
    for e in m['import']['files']:
        up=e.get('upstream_path')
        if name=='monocypher': up=('LICENCE.md' if e['path']=='LICENCE.md' else ('src/optional/' if 'ed25519' in e['path'] else 'src/')+e['path'])
        raw=(mp.parent/e['path']).read_bytes()
        row={'path':e['path'],'disk_ok':sha(raw)==e['sha256'],'size_ok':len(raw)==e['bytes'],'upstream_path':up,'archive_equal':None if up is None else raw==a[up]}
        if up and commit_ok:
            g=git(clone,'cat-file','blob',m['revision']+':'+up); row['git_blob_equal']=g.returncode==0 and raw==g.stdout
        r['files'].append(row)
    actual={p.relative_to(mp.parent).as_posix() for p in mp.parent.rglob('*') if p.is_file()}
    r['undeclared']=sorted(actual-{e['path'] for e in m['import']['files']}-{mp.name})
    result['oracles'].append(r); print('oracle',name,len(r['files']),'blob',commit_ok,'extra',r['undeclared'])
# Bind every byte directly to Git blobs, not to the manifest or existing gate.
for rev,prefix in [('1efa11b8312e60f02375396acf7016cabd7659e7','src/kernels'),('0a7fabeab64cbc64f2a648da6781e04f8f27d818','src/kernels/slh-dsa-sha2-256f')]:
    listing=git(ROOT,'ls-tree','-rz',rev,'--',prefix); assert listing.returncode==0
    rows=[]
    for item in listing.stdout.split(b'\0'):
        if not item: continue
        meta,path=item.split(b'\t'); mode,typ,oid=meta.decode().split(); rel=path.decode()
        if rel=='src/kernels/EXTRACTION_MANIFEST.json': continue
        assert typ=='blob'; raw=(ROOT/rel).read_bytes(); g=git(ROOT,'cat-file','blob',oid); assert g.returncode==0
        rows.append({'path':rel,'mode':mode,'oid':oid,'rehash_oid':blob(raw),'sha256':sha(raw),'equal':raw==g.stdout})
    result['kernels'].append({'baseline':rev,'tree':git(ROOT,'rev-parse',rev+':'+prefix).stdout.decode().strip(),'files':rows})
    print('baseline',rev,len(rows),'mismatch',sum(not x['equal'] for x in rows))
listed={e['path'] for r in result['kernels'] for e in r['files']}
actual={p.relative_to(ROOT).as_posix() for p in (ROOT/'src/kernels').rglob('*') if p.is_file() and p.name!='EXTRACTION_MANIFEST.json'}
result['kernel_set']={'extra':sorted(actual-listed),'missing':sorted(listed-actual),'actual':len(actual)}
m=jsonread(ROOT/'src/kernels/EXTRACTION_MANIFEST.json'); rows=[]; expected={e['production_path']:e['sha256_production'] for e in m['files']}; chain=[]
for name in ('RNG_ERROR_PATCH.json','SECRET_SCRUB_PATCH.json','EXTENDED_SCRUB_PATCH.json'):
    pm=jsonread(ROOT/'src/kernels/sntrup1277'/name)
    for e in pm['files']:
        p='src/kernels/sntrup1277/'+e['path']; chain.append({'manifest':name,'path':p,'chain_ok':expected[p]==e['original_sha256']}); expected[p]=e['patched_sha256']
for e in m['files']:
    p=PQ/e['final_path']; raw=p.read_bytes() if p.is_file() else None
    rows.append({'path':e['production_path'],'pq_path':str(p),'pq_original_ok':raw is not None and sha(raw)==e['sha256_final'],'disk_final_ok':sha((ROOT/e['production_path']).read_bytes())==expected[e['production_path']], 'slh_byte_equal':raw==(ROOT/e['production_path']).read_bytes() if e['algorithm']=='slh-dsa-sha2-256f' else None})
result['extraction']=rows; result['patch_chain']=chain
result['final_list_sha256']=sha((PQ/'FINAL/SHA256SUMS').read_bytes())
# Additional libsodium cached API tree witness (not an authenticated commit object).
tree_path=ROOT/'.scratch/g4/rd6/sodium_tree.json'; tree=jsonread(tree_path)
entries={x['path']:x['sha'] for x in tree['tree'] if x['type']=='blob'}
a=loadtar(ROOT/'.scratch/g4/research/libsodium.tar.gz')
paths={e['upstream_path'] for r in result['components'] if r['component']=='libsodium' for e in r['files']}|{e['upstream_path'] for r in result['oracles'] if r['name']=='libsodium-aegis' for e in r['files']}
result['sodium_api_tree']={'path':str(tree_path),'sha256':sha(tree_path.read_bytes()),'tree_sha':tree['sha'],'url':tree.get('url'),'truncated':tree.get('truncated'),'checked':len(paths),'mismatches':[p for p in sorted(paths) if blob(a[p])!=entries.get(p)]}
(OUT/'pv-provenance-results.json').write_text(json.dumps(result,indent=2,ensure_ascii=False),encoding='utf-8')
print('extraction',len(rows),'pq mismatches',[x['path'] for x in rows if not x['pq_original_ok']],'disk mismatches',[x['path'] for x in rows if not x['disk_final_ok']])
print('sodium tree',result['sodium_api_tree'])
