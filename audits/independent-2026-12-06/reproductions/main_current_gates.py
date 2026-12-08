import json
import os
from pathlib import Path
import subprocess
import sys
import time

sys.dont_write_bytecode = True
ROOT = Path('H:/code/Projects/CryptoLab')
OUT = Path(__file__).resolve().parent
BUILD = OUT / 'main-build-gcc'
ENV = dict(os.environ, PYTHONDONTWRITEBYTECODE='1')
ENV['PATH'] = 'F:/System/mingw64/bin;F:/System/LLVM/bin;' + ENV.get('PATH', '')
records = []
def run(name, args):
    start = time.monotonic()
    proc = subprocess.run([str(a) for a in args], cwd=ROOT, env=ENV, capture_output=True, text=True, timeout=180)
    (OUT / ('main-current-' + name + '.log')).write_text(proc.stdout + proc.stderr, encoding='utf-8')
    records.append({'name': name, 'command': [str(a) for a in args], 'rc': proc.returncode, 'seconds': round(time.monotonic()-start, 3)})
    print(name, proc.returncode, flush=True)
for name, args in (
    ('check_noalloc', [BUILD / 'CMakeFiles']),
    ('check_globals', [BUILD / 'CMakeFiles']),
    ('check_exports', [BUILD / 'shared/cryptolab.dll']),
    ('check_static_link', [BUILD / 'CMakeFiles']),
    ('check_portability', [BUILD, '--objdump', 'F:/System/mingw64/bin/objdump.exe']),
    ('verify_sha256', [ROOT]),
    ('verify_foundation', [ROOT]),
    ('check_kernel_integrity', [ROOT]),
):
    run(name, [sys.executable, '-B', ROOT / 'tests' / (name + '.py'), *args])
run('install', ['F:/System/mingw64/bin/cmake.exe', '--install', BUILD, '--prefix', OUT / 'main-install'])
files = sorted(str(p.relative_to(OUT / 'main-install')).replace('\\', '/') for p in (OUT / 'main-install').rglob('*') if p.is_file())
(OUT / 'main-current-gates-results.json').write_text(json.dumps({'runs': records, 'installed_files': files}, indent=2), encoding='utf-8')
print('Installed files:', files)
