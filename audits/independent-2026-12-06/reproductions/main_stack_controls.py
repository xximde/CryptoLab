import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(ROOT / 'tests'))
import stack_analysis

CC = 'F:/System/mingw64/bin/gcc.exe'
OBJDUMP = 'F:/System/mingw64/bin/objdump.exe'
fixture = HERE / 'main-stack-fixture'
fixture.mkdir(exist_ok=True)
root_src = fixture / 'roots.c'
root_src.write_text('extern int crypto_audit_leaf(int);\n' + ''.join('int %s(void) { return crypto_audit_leaf(1); }\n' % r for r in stack_analysis.ROOTS))
leaf_src = HERE / 'main-stack-leaf.c'
leaf_src.write_text('int crypto_audit_leaf(int n) { volatile unsigned char buf[8192]; buf[0]=(unsigned char)n; buf[8191]=7; return buf[0]+buf[8191]; }\n')
commands = []
for src, obj in [(root_src, fixture/'roots.o'), (leaf_src, HERE/'main-stack-leaf.o')]:
    args = [CC, '-O0', '-fstack-usage', '-fno-inline', '-c', str(src), '-o', str(obj)]
    p = subprocess.run(args, capture_output=True, text=True)
    commands.append({'args': args, 'rc': p.returncode, 'output': p.stdout + p.stderr})
    if p.returncode:
        raise RuntimeError(commands[-1])
shutil.copyfile(HERE/'main-stack-leaf.o', fixture/'leaf.o')
(fixture/'dynamic-format.su').write_text('audit.c:1:1:crypto_audit_dynamic\t9000\tdynamic,bounded\n')
frames = stack_analysis.parse_su_files(str(fixture))
graph = stack_analysis.parse_call_graph(OBJDUMP, stack_analysis.find_files(str(fixture), ('.o', '.obj')))
root = stack_analysis.ROOTS[0]
total, missing = stack_analysis.max_stack(root, graph, frames)
env = os.environ.copy()
env['PYTHONDONTWRITEBYTECODE'] = '1'
p = subprocess.run([sys.executable, '-B', str(ROOT/'tests/stack_analysis.py'), str(fixture), OBJDUMP], capture_output=True, text=True, env=env)
known_leaf = (HERE/'main-stack-leaf.su').read_text()
cycle = stack_analysis.max_stack('a', {'a': {'a'}}, {'a': (64, 'fixture')})
result = {'commands': commands, 'known_leaf_frame_record_not_in_tested_tree': known_leaf, 'root': root, 'root_callees': sorted(graph[root]), 'reported_total': total, 'missing_frames': sorted(missing), 'dynamic_bounded_record_parsed': 'crypto_audit_dynamic' in frames, 'self_recursion_path_result': [cycle[0], sorted(cycle[1])], 'cli_rc': p.returncode, 'cli_output': p.stdout + p.stderr, 'scope': 'Synthetic root names from project ROOTS; no real library functions or production files changed; generated objects not executed.'}
(HERE/'main-stack-controls.json').write_text(json.dumps(result, indent=2)+'\n')
print(json.dumps(result, indent=2))
