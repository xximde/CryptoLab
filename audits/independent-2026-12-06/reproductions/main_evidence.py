import collections
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import time

ROOT = Path('H:/code/Projects/CryptoLab')
OUT = ROOT / 'audits/independent-2026-12-06/reproductions'
BUILD = OUT / 'main-build-gcc'
os.environ['PYTHONDONTWRITEBYTECODE'] = '1'

def run(args, filename, cwd=ROOT):
    start = time.time()
    with (OUT / filename).open('w', encoding='utf-8') as f:
        f.write('COMMAND ' + subprocess.list2cmdline([str(x) for x in args]) + '\n')
        f.flush()
        p = subprocess.run([str(x) for x in args], cwd=cwd, stdout=f, stderr=subprocess.STDOUT)
        f.write(f'\nEXIT {p.returncode} ELAPSED {time.time()-start:.3f}s\n')
    print(filename, 'exit', p.returncode, flush=True)
    return p.returncode

def snapshot():
    names = subprocess.check_output(['git', '-C', str(ROOT), 'ls-files', '-z']).decode().split('\0')
    hashes = {n: hashlib.sha256((ROOT/n).read_bytes()).hexdigest() for n in names if n and (ROOT/n).is_file()}
    (OUT/'main-tracked-before.json').write_text(json.dumps(hashes, indent=2), encoding='utf-8')
    for repo, name in [(ROOT,'cryptolab'),(Path('F:/proj/pq'),'pq')]:
        run(['git','-C',repo,'status','--short'],f'main-{name}-status-before.txt')
        run(['git','-C',repo,'diff','HEAD','--stat'],f'main-{name}-diff-before.txt')
    print('tracked snapshot',len(hashes),flush=True)

def generate_probe():
    header = (ROOT/'include/crypto.h').read_text()
    structs = dict((name,body) for body,name in re.findall(r'typedef struct \{(.*?)\}\s*(crypto_\w+);',header,re.S))
    types = ['KEM','SIGN','HASH','XOF','MAC','KDF','PBKDF','CIPHER','AEAD','FAST_HASH','CHECKSUM','RNG']
    c = ['#include <stdio.h>', '#include <stddef.h>', '#include <stdint.h>', '#include "crypto.h"', 'int main(void) { size_t count=0; const crypto_algorithm *r=crypto_get_algorithms(&count);', 'printf("ABI sizeof=%zu align=%zu union_offset=%zu count=%zu\\n",sizeof(crypto_algorithm),_Alignof(crypto_algorithm),offsetof(crypto_algorithm,kem),count);', 'for(size_t i=0;i<count;i++){ const crypto_algorithm *a=r+i; printf("%s\\t%d\\tpk=%zu\\tsk=%zu",a->name,(int)a->type,a->public_key_size,a->secret_key_size); switch(a->type){']
    for typ in types:
        member=typ.lower()
        body=structs['crypto_'+member+'_ops']
        body=re.sub(r'/\*.*?\*/','',body,flags=re.S)
        c.append('case CRYPTO_ALG_'+typ+':')
        for scalar, field in re.findall(r'\b(size_t|uint32_t|crypto_nonce_policy)\s+(\w+)\s*;',body):
            c.append(f'printf("\\t{field}=%llu",(unsigned long long)a->{member}.{field});')
        for field in re.findall(r'\(\*(\w+)\)',body):
            c.append(f'printf("\\t{field}=%d",a->{member}.{field}!=NULL);')
        c.append('break;')
    c.extend(['default:return 2;} puts(""); if(crypto_get_alg(a->name)!=a)return 3;}', 'return (crypto_get_alg(NULL)!=NULL || crypto_get_alg("hqc")!=NULL || crypto_get_alg("slh-dsa-shake-256f")!=NULL); }'])
    (OUT/'main_registry_probe.c').write_text('\n'.join(c)+'\n',encoding='utf-8')
    source=(ROOT/'src/crypto.c').read_text()
    entries=[{'name':m.group(1),'type':m.group(2),'line':source[:m.start()].count('\n')+1} for m in re.finditer(r'\.name\s*=\s*"([^"]+)"\s*,\s*\.type\s*=\s*(CRYPTO_ALG_\w+)',source)]
    (OUT/'main-source-registry.json').write_text(json.dumps({'counts':dict(collections.Counter(e['type'] for e in entries)),'entries':entries},indent=2),encoding='utf-8')
    print('source registry',len(entries),flush=True)

if __name__=='__main__':
    snapshot()
    generate_probe()
    if run(['cmake','-S',ROOT,'-B',BUILD,'-G','Ninja','-DCMAKE_C_COMPILER=F:/System/mingw64/bin/gcc.exe','-DCMAKE_BUILD_TYPE=Release','-DCRYPTO_FOUNDATION=ON','-DCRYPTO_BUILD_TESTS=OFF','-DCRYPTO_TEST_RNG=OFF'],'main-configure.log'):sys.exit(1)
    if run(['cmake','--build',BUILD,'--target','crypto','crypto_shared','-j','4'],'main-build.log'):sys.exit(1)
    for cc, name in [('F:/System/mingw64/bin/gcc.exe','gcc'),('F:/System/LLVM/bin/clang.exe','clang')]:
        for mode, lib in [('static',BUILD/'static/libcryptolab.a'),('shared',BUILD/'libcryptolab.dll.a')]:
            exe=OUT/f'main-probe-{name}-{mode}.exe'
            args=[cc,'-std=c17','-Wall','-Wextra','-pedantic-errors','-I'+str(ROOT/'include'),OUT/'main_registry_probe.c',lib,'-lbcrypt','-o',exe]
            if name=='clang':args.insert(1,'--target=x86_64-w64-windows-gnu')
            if run(args,f'main-probe-{name}-{mode}-compile.log'):continue
            env=os.environ.copy()
            env['PATH']=str(BUILD/'shared')+os.pathsep+env['PATH']
            p=subprocess.run([str(exe)],env=env,capture_output=True,text=True)
            (OUT/f'main-registry-{name}-{mode}.tsv').write_text(p.stdout,encoding='utf-8')
            print(name,mode,'probe exit',p.returncode,p.stderr,flush=True)
    run(['objdump','-p',BUILD/'shared/cryptolab.dll'],'main-pe-exports.txt')
    run(['nm','-g','--defined-only',BUILD/'static/libcryptolab.a'],'main-static-symbols.txt')
