import contextlib
import copy
import importlib.util
import io
import json
from pathlib import Path
import shutil
import subprocess
import sys

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
sys.dont_write_bytecode = True


def load(name):
    spec = importlib.util.spec_from_file_location(name, REPO / 'tests' / (name + '.py'))
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def capture(fn):
    output = io.StringIO()
    with contextlib.redirect_stdout(output):
        value = fn()
    return value, output.getvalue()


ki = load('check_kernel_integrity')
normal, count = ki.check_all(str(REPO))
assert not normal and count == 188, (normal, count)
fixture = HERE / 'main-gate-fixture'
fixture.mkdir(exist_ok=True)
shutil.copytree(REPO / 'src' / 'kernels', fixture / 'src' / 'kernels', dirs_exist_ok=True)
target = fixture / 'src' / 'kernels' / 'mlkem1024' / 'mlkem_native' / 'mlkem_native.c'
target.write_bytes(target.read_bytes() + b'\n/* audit fixture changed byte */\n')
real_git = ki.git
ki.git = lambda args, cwd=None: real_git(args, cwd=str(REPO))
ordinary, ordinary_count = ki.check_all(str(fixture))
widened = copy.deepcopy(ki.BASELINES)
widened[0]['excludes'] = ('src/kernels',)
bypass, bypass_count = ki.check_all(str(fixture), widened)
assert ordinary and not bypass and bypass_count == 13
vf = load('verify_foundation')
empty = HERE / 'main-empty-provenance'
empty.mkdir(exist_ok=True)
prov_result, prov_text = capture(lambda: vf.provenance_check(str(REPO), str(empty)))
(HERE / 'main-empty-provenance.log').write_text(prov_text, encoding='utf-8')
vs = load('verify_sha256')
saved = sys.argv
try:
    sys.argv = [str(REPO / 'tests' / 'verify_sha256.py'), str(REPO), str(empty)]
    p1_rc, p1_text = capture(vs.main)
finally:
    sys.argv = saved
(HERE / 'main-empty-p1.log').write_text(p1_text, encoding='utf-8')
result = {
    'original_kernel_check': {'count': count, 'problems': normal},
    'fixture_git_transport': 'Git object reads remain anchored to original repository; only working bytes come from isolated fixture. No source or gate files modified.',
    'modified_kernel_ordinary_baselines': {'count': ordinary_count, 'problems': ordinary},
    'modified_kernel_widened_exclusion': {'count': bypass_count, 'problems': bypass, 'excludes': widened[0]['excludes']},
    'empty_foundation_bundle_directory': {'problems': prov_result[0], 'skip_lines': prov_text.count('SKIP provenance ')},
    'empty_explicit_p1_source_directory': {'returncode': p1_rc, 'summary': p1_text.splitlines()[-1]}
}
(HERE / 'main-gate-controls.json').write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')
print(json.dumps(result, indent=2))
