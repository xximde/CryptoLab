import json
import os
from pathlib import Path
import subprocess

ROOT = Path('H:/code/Projects/CryptoLab')
OUT = Path(r'H:/code/Projects/CryptoLab/audits/remediation-2026-12-06/controls/ia017/repro')
BUILD = OUT / 'main-build-rng-tests-off'
CC = 'F:/System/mingw64/bin/gcc.exe'
CMAKE = 'F:/System/mingw64/bin/cmake.exe'
env = dict(os.environ)
env['PATH'] = 'F:/System/mingw64/bin;' + env['PATH']
records = []
commands = [
    ('configure', [CMAKE, '-S', ROOT, '-B', BUILD, '-G', 'Ninja', '-DCMAKE_C_COMPILER=' + CC, '-DCMAKE_BUILD_TYPE=Release', '-DCRYPTO_FOUNDATION=ON', '-DCRYPTO_BUILD_TESTS=OFF', '-DCRYPTO_TEST_RNG=ON']),
    ('build', [CMAKE, '--build', BUILD, '--target', 'crypto', '-j', '4']),
    ('compile', [CC, '-std=c17', '-pedantic-errors', '-Wall', '-Wextra', '-O2', '-DCRYPTO_TEST_RNG', '-I' + str(ROOT / 'include'), '-I' + str(ROOT / 'src'), OUT / 'main_rng_shipping_probe.c', BUILD / 'static/libcryptolab.a', '-lbcrypt', '-o', OUT / 'main_rng_shipping_probe.exe']),
    ('run', [OUT / 'main_rng_shipping_probe.exe'])
]
for name, command in commands:
    command = list(map(str, command))
    p = subprocess.run(command, env=env, capture_output=True, text=True, timeout=180)
    (OUT / ('main-rng-tests-off-' + name + '.log')).write_text(p.stdout + p.stderr)
    records.append({'step': name, 'command': command, 'returncode': p.returncode})
    print(name, p.returncode, flush=True)
    if p.returncode:
        break
(OUT / 'main-rng-tests-off-results.json').write_text(json.dumps(records, indent=2))
raise SystemExit(any(r['returncode'] for r in records))
