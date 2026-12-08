import json
import os
from pathlib import Path
import subprocess
import sys
import time

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
BUILD = HERE / 'main-build-clang-sanitize'
CLANG = 'F:/System/LLVM/bin/clang.exe'
CMAKE = 'F:/System/mingw64/bin/cmake.exe'
env = os.environ.copy()
env['PYTHONDONTWRITEBYTECODE'] = '1'
env['ASAN_OPTIONS'] = 'detect_leaks=0:allocator_may_return_null=1:halt_on_error=1'
resource = Path(subprocess.check_output([CLANG, '-print-resource-dir'], text=True).strip())
runtimes = list(resource.rglob('clang_rt.asan_dynamic-x86_64.dll'))
if not runtimes:
    raise RuntimeError('Installed ASan runtime not found; no install attempted')
env['PATH'] = str(runtimes[0].parent) + os.pathsep + env['PATH']
results = []


def run(args, name, timeout):
    start = time.monotonic()
    with (HERE / (name + '.log')).open('w', encoding='utf-8') as log:
        log.write('COMMAND ' + subprocess.list2cmdline([str(a) for a in args]) + '\n')
        log.flush()
        p = subprocess.run([str(a) for a in args], cwd=ROOT, env=env, stdout=log, stderr=subprocess.STDOUT, timeout=timeout)
        log.write('\nEXIT ' + str(p.returncode) + '\n')
    results.append({'name': name, 'rc': p.returncode, 'elapsed_seconds': round(time.monotonic()-start, 3)})
    (HERE/'main-sanitized-results.json').write_text(json.dumps({'config': 'Clang ASan + trap UBSan, library freshly compiled, leak detection unsupported on Windows; production RNG', 'runtime': str(runtimes[0]), 'results': results}, indent=2)+'\n')
    print(name, p.returncode, flush=True)
    return p.returncode


flags = '--target=x86_64-w64-mingw32 -fuse-ld=lld -O1 -g'
if run([CMAKE, '-S', ROOT, '-B', BUILD, '-G', 'Ninja', '-DCMAKE_C_COMPILER='+CLANG, '-DCMAKE_C_FLAGS='+flags, '-DCMAKE_BUILD_TYPE=Debug', '-DCRYPTO_FOUNDATION=ON', '-DCRYPTO_BUILD_TESTS=OFF', '-DCRYPTO_TEST_RNG=OFF', '-DCRYPTO_SANITIZE_ADDRESS=ON', '-DCRYPTO_SANITIZE_UNDEFINED=ON'], 'main-san-configure', 120):
    sys.exit(1)
if run([CMAKE, '--build', BUILD, '--target', 'crypto', '-j', '4'], 'main-san-build', 300):
    sys.exit(1)
for stem in ('main_boundary_probe', 'main_kdf_block_probe', 'main_failure_alias'):
    exe = HERE / (stem + '-san.exe')
    if run([CLANG, '--target=x86_64-w64-mingw32', '-fuse-ld=lld', '-std=c17', '-O1', '-g', '-fsanitize=address,undefined', '-fsanitize-trap=undefined', '-fno-omit-frame-pointer', '-I'+str(ROOT/'include'), HERE/(stem+'.c'), BUILD/'static/libcryptolab.a', '-lbcrypt', '-o', exe], stem+'-san-compile', 120):
        continue
    run([exe], stem+'-san-run', 180)
sys.exit(any(r['rc'] != 0 for r in results))
