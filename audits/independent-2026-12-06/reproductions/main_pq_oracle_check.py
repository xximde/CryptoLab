import hashlib
import json
import subprocess
import tarfile
from pathlib import Path

ROOT = Path('H:/code/Projects/CryptoLab')
PQ = Path('F:/proj/pq')
OUT = ROOT / 'audits/independent-2026-12-06/reproductions'
def sha(b):
    return hashlib.sha256(b).hexdigest()

manifest = json.loads((ROOT / 'src/kernels/EXTRACTION_MANIFEST.json').read_text())
errors = []
rows = []
expected = {f['production_path']: f['sha256_production'] for f in manifest['files']}
patched = set()
for pm in ['RNG_ERROR_PATCH.json','SECRET_SCRUB_PATCH.json','EXTENDED_SCRUB_PATCH.json']:
    patch = json.loads((ROOT/'src/kernels/sntrup1277'/pm).read_text())
    for f in patch['files']:
        rel = 'src/kernels/sntrup1277/' + f['path']
        if expected[rel] != f['original_sha256']:
            errors.append(['patch chain mismatch',pm,rel])
        expected[rel] = f['patched_sha256']
        patched.add(rel)
for f in manifest['files']:
    a = (ROOT / f['production_path']).read_bytes()
    b = (PQ / f['final_path']).read_bytes()
    ok = sha(a) == expected[f['production_path']] and sha(b) == f['sha256_final']
    reworked = PQ / f['final_path'].replace('FINAL/', 'FINAL_REWORKED/', 1)
    reworked_equal = a == reworked.read_bytes() if reworked.is_file() else None
    rows.append({'production': f['production_path'], 'pq':f['final_path'], 'current_equals_original':a==b, 'chain_hashes_valid':ok, 'approved_patch':f['production_path'] in patched, 'matches_reworked':reworked_equal})
    if not ok or (f['production_path'] in patched and reworked_equal is not True):
        errors.append(['PQ mismatch after patch-chain attribution',f['production_path']])
listed = {x['production_path'] for x in manifest['files']}
extras = sorted(p.relative_to(ROOT).as_posix() for p in (ROOT/'src/kernels').rglob('*') if p.is_file() and p.relative_to(ROOT).as_posix() not in listed)
archives = {}
for folder in [PQ/'upstream-refs/foundation/dl', ROOT/'.scratch/g4/research', ROOT/'.scratch/g3/crc']:
    for p in folder.glob('*.tar.gz'):
        archives[sha(p.read_bytes())] = p
xz_bundle = archives['ba57fb50af42fa4f17aac0abd713aaa43f24d3bd0a175dc839352fe8a5a00730']
sodium_bundle = archives['035b97fbbe06cc477a5c192f16f056f4a06bb1d17ba0f150cf7ba8eefbffae87']
clone = Path('H:/code/Projects/_research/upstreams/monocypher')
clonesha = 'ab2b16dd619ad5f6979a4fbe69cfa324a6fcc35f'
oracles = []
all_symbols = set()
for mp in sorted((ROOT/'tests/oracle').glob('*/ORACLE_MANIFEST.json')):
    m = json.loads(mp.read_text())
    all_symbols.update(m['usage_constraints']['symbols'])
    record = {'component':m['component'], 'files':[], 'source':None}
    tf = None
    members = {}
    if mp.parent.name != 'monocypher':
        bundle = xz_bundle if mp.parent.name == 'xz-crc64' else sodium_bundle
        tf = tarfile.open(bundle)
        members = {x.name.split('/',1)[-1]:x for x in tf.getmembers() if x.isfile()}
        record['source'] = str(bundle)
    else:
        record['source'] = str(clone) + '@' + clonesha
    for f in m['import']['files']:
        data = (mp.parent/f['path']).read_bytes()
        local_ok = sha(data) == f['sha256'] and len(data) == f['bytes']
        up = f.get('upstream_path', f['path'])
        if mp.parent.name == 'monocypher':
            up = 'LICENCE.md' if f['path']=='LICENCE.md' else ('src/optional/' if 'ed25519' in f['path'] else 'src/') + f['path']
            p = subprocess.run(['git','-C',str(clone),'show',clonesha+':'+up],capture_output=True)
            external = p.stdout if p.returncode == 0 else None
            same = external == data if external is not None else None
        elif up is None:
            same = None
        else:
            same = tf.extractfile(members[up]).read() == data
        eol_only = mp.parent.name == 'monocypher' and external is not None and data.replace(b'\r\n',b'\n') == external
        checkout_equal = data == (clone/up).read_bytes() if mp.parent.name == 'monocypher' and (clone/up).is_file() else None
        record['files'].append({'path':f['path'], 'local_hash_and_size':local_ok, 'external_byte_match':same, 'local_shim':up is None, 'CRLF_only_difference_from_git_blob':bool(eol_only and same is False), 'equals_pinned_clone_worktree':checkout_equal})
        if not local_ok or (same is False and not eol_only):
            errors.append(['oracle mismatch',m['component'],f['path']])
    if tf:
        tf.close()
    oracles.append(record)
nm = subprocess.check_output(['F:/System/mingw64/bin/nm.exe','-g','--defined-only',str(OUT/'main-build-gcc/static/libcryptolab.a')],text=True)
(OUT/'main-oracle-production-symbols.txt').write_text(nm)
defined = {line.split()[-1] for line in nm.splitlines() if len(line.split())>=3}
intersection = sorted(defined & all_symbols)
if intersection:
    errors.append(['oracle production symbols',intersection])
result = {'pq_count':len(rows),'declared_count':manifest['total_files'],'pq_rows':rows,'kernel_files_outside_extraction':extras,'oracles':oracles,'oracle_symbol_set':len(all_symbols),'oracle_symbols_found_in_production_archive':intersection,'errors':errors}
(OUT/'main-pq-oracle-results.json').write_text(json.dumps(result,indent=2)+'\n')
print(json.dumps({k:v for k,v in result.items() if k not in ('pq_rows','oracles')},indent=2))
print('oracle local files',sum(len(x['files']) for x in oracles),'external matches',sum(y['external_byte_match'] is True for x in oracles for y in x['files']))
raise SystemExit(bool(errors))
