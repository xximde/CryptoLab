import json
import re
import subprocess
import tarfile
from pathlib import Path

ROOT = Path('H:/code/Projects/CryptoLab')
OUT = ROOT / 'audits/independent-2026-12-06/reproductions'
COMPILERS = {'gcc': ['F:/System/mingw64/bin/gcc.exe'], 'clang': ['F:/System/LLVM/bin/clang.exe', '--target=x86_64-w64-mingw32']}
DB = json.loads((OUT / 'main-build-gcc/compile_commands.json').read_text())
PROV = json.loads((OUT / 'main-provenance-results.json').read_text())

def run(args):
    p = subprocess.run(args, capture_output=True, text=True, timeout=60)
    if p.returncode:
        raise RuntimeError(str(args) + '\n' + p.stderr)
    return p.stdout

results = []
for name, suffix in [('aegis','aegis/src/common.c'), ('libsodium','crypto_verify/verify.c'), ('util','common/cf_util.c')]:
    entry = next(x for x in DB if x['file'].replace('\\','/').endswith(suffix))
    argv = re.findall(r'"[^"]*"|\S+', entry['command'])
    flags = [x.strip('"') for x in argv[1:argv.index('-o')]]
    source = Path(entry['file'])
    versions = {'patched' if name != 'util' else 'own': source}
    if name != 'util':
        manifest = json.loads((ROOT / 'src/foundation/upstream' / name / 'FOUNDATION_MANIFEST.json').read_text())
        member = next(x for x in manifest['files'] if x['path'].replace('\\','/') == source.relative_to(ROOT / 'src/foundation/upstream' / name).as_posix())
        bundle = next(p for p in list(Path('F:/proj/pq/upstream-refs/foundation/dl').glob('*.tar.gz')) + list((ROOT / '.scratch/g4/research').glob('*.tar.gz')) if __import__('hashlib').sha256(p.read_bytes()).hexdigest() == manifest['archive_sha256'])
        with tarfile.open(bundle) as tf:
            m = next(m for m in tf.getmembers() if m.name.split('/',1)[-1] == member['upstream_path'])
            pristine = OUT / ('main-ct-' + name + '-pristine.c')
            pristine.write_bytes(tf.extractfile(m).read())
            versions['pristine'] = pristine
        flags += ['-I' + str(source.parent)]
    for compiler, cc in COMPILERS.items():
        for version, path in versions.items():
            dest = OUT / ('main-ct-' + name + '-' + compiler + '-' + version + '.s')
            args = cc + flags + ['-S','-masm=intel',str(path),'-o',str(dest)]
            run(args)
            text = dest.read_text()
            results.append({'name':name, 'compiler':compiler, 'version':version, 'command':args, 'assembly':str(dest), 'lines':len(text.splitlines()), 'conditional_branch_lines':[x.strip() for x in text.splitlines() if re.match(r'\s+j(?!mp)[a-z]+\s',x)]})
(OUT / 'main-ct-codegen-results.json').write_text(json.dumps(results, indent=2)+'\n')
print('compiled',len(results),'assembly listings; no automated constant-time verdict')
