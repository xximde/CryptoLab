import hashlib, json, pathlib, shlex, subprocess, time
ROOT=pathlib.Path('H:/code/Projects/CryptoLab')
OUT=ROOT/'audits/independent-2026-12-06/reproductions'
DB=ROOT/'build-slh/compile_commands.json'
rows=json.loads(DB.read_text())
selected={
'slh_dsa':'src/kernels/slh-dsa-sha2-256f/slhdsa-c/slh_dsa.c',
'slh_sha2':'src/kernels/slh-dsa-sha2-256f/slhdsa-c/slh_sha2.c',
'sha2_256':'src/kernels/slh-dsa-sha2-256f/slhdsa-c/sha2_256.c',
'sha2_512':'src/kernels/slh-dsa-sha2-256f/slhdsa-c/sha2_512.c',
'slh_adapter':'src/adapters/slhdsa256f.c',
'util':'src/foundation/common/cf_util.c',
'random':'src/random.c',
'aegis':'src/foundation/upstream/aegis/src/common.c',
'sodium':'src/foundation/upstream/libsodium/src/libsodium/crypto_verify/verify.c',
'aes':'src/foundation/upstream/bearssl/src/symcipher/aes_ct64.c',
'ghash':'src/foundation/upstream/bearssl/src/hash/ghash_ctmul.c',
'hacl':'src/foundation/upstream/hacl/Hacl_AEAD_Chacha20Poly1305.c'}
log=[]
def run(args):
    t=time.monotonic()
    r=subprocess.run(args,cwd=OUT,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=60)
    log.append({'argv':args,'rc':r.returncode,'seconds':time.monotonic()-t,'output':r.stdout})
    if r.returncode: raise RuntimeError(r.stdout)
    return r.stdout
try:
    for cc in ['F:/System/mingw64/bin/gcc.exe','F:/System/LLVM/bin/clang.exe']:
        family=pathlib.Path(cc).stem
        run([cc,'--version'])
        for name,rel in selected.items():
            if family=='clang' and name in ['sha2_256','sha2_512','slh_adapter','slh_dsa','slh_sha2','random']: continue
            row=next(x for x in rows if x['file'].replace('\\','/').endswith('/'+rel))
            argv=shlex.split(row['command'].replace('\\','/'))
            argv[0]=cc
            target=str(OUT/f'ct-{family}-{name}.obj')
            argv[argv.index('-o')+1]=target
            run(argv)
            asm=run(['F:/System/mingw64/bin/objdump.exe','-dr',target])
            (OUT/f'ct-{family}-{name}.asm').write_text(asm)
            log.append({'source':rel,'sha256':hashlib.sha256((ROOT/rel).read_bytes()).hexdigest(),'object_sha256':hashlib.sha256(pathlib.Path(target).read_bytes()).hexdigest()})
    objects=[str(OUT/f'ct-gcc-{n}.obj') for n in ['slh_dsa','slh_sha2','sha2_256','sha2_512','slh_adapter']]
    exe=str(OUT/'ct-domain.exe')
    run(['F:/System/mingw64/bin/gcc.exe','-O2','-I'+str(ROOT/'src/kernels/slh-dsa-sha2-256f/slhdsa-c'),str(OUT/'ct-domain.c'),*objects,'-o',exe])
    print(run([exe]))
finally:
    (OUT/'ct-probe.json').write_text(json.dumps({'compile_database':str(DB),'database_sha256':hashlib.sha256(DB.read_bytes()).hexdigest(),'events':log},indent=2))
