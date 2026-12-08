import importlib.util
import json
from pathlib import Path
import subprocess
import sys

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
CLANG = 'F:/System/LLVM/bin/clang.exe'
LLD = 'F:/System/LLVM/bin/ld.lld.exe'
READELF = 'F:/System/mingw64/bin/readelf.exe'
sys.path.insert(0, str(REPO / 'tests'))
import check_globals as cg
import check_noalloc as cn
import check_exports as ce
import gate_artifacts as ga


def command(args):
    r = subprocess.run(args, capture_output=True, text=True)
    if r.returncode:
        raise RuntimeError(str(args) + '\n' + r.stdout + r.stderr)
    return r.stdout


def compile_source(name, text, target):
    source = HERE / (name + '.c')
    output = HERE / (name + '.o')
    source.write_text(text, encoding='utf-8')
    command([CLANG, '--target='+target, '-fPIC', '-O1', '-fno-builtin', '-c', str(source), '-o', str(output)])
    return output


long_section = compile_source('main-coff-long-section', 'volatile unsigned audit_mutable __attribute__((section(".data.auditmutable"))) = 7;\nunsigned read_mutable(void) { return audit_mutable++; }\n', 'x86_64-w64-mingw32')
short_section = compile_source('main-coff-short-section', 'volatile unsigned audit_mutable = 7;\nunsigned read_mutable(void) { return audit_mutable++; }\n', 'x86_64-w64-mingw32')
be = compile_source('main-elf-big-endian', 'extern void *malloc(__SIZE_TYPE__);\nvolatile unsigned audit_mutable = 7;\nvoid *allocate(void) { audit_mutable++; return malloc(16); }\n', 'aarch64_be-unknown-linux-gnu')
le = compile_source('main-elf-little-endian', 'extern void *malloc(__SIZE_TYPE__);\nvolatile unsigned audit_mutable = 7;\nvoid *allocate(void) { audit_mutable++; return malloc(16); }\n', 'x86_64-unknown-linux-gnu')
results = {'coff_short_section':cg.coff_writable_symbols(short_section.read_bytes()), 'coff_long_section':cg.coff_writable_symbols(long_section.read_bytes()), 'elf_le_globals':cg.elf_writable_symbols(le.read_bytes()), 'elf_be_globals':cg.elf_writable_symbols(be.read_bytes()), 'elf_le_alloc':cn.elf_undefined_symbols(le.read_bytes()), 'elf_be_alloc':cn.elf_undefined_symbols(be.read_bytes())}
dep = compile_source('main-elf-import-provider', 'void *malloc(__SIZE_TYPE__ n) { (void)n; return (void *)0; }\n', 'x86_64-unknown-linux-gnu')
command([LLD, '-shared', str(dep), '-soname', 'main-elf-provider.so', '-o', str(HERE/'main-elf-provider.so')])
command([LLD, '-shared', str(HERE/'main-elf-surface.o'), str(HERE/'main-elf-provider.so'), '-o', str(HERE/'main-elf-surface-linked.so')])
table = command([READELF, '-W', '--dyn-syms', str(HERE/'main-elf-surface-linked.so')])
(HERE/'main-elf-dynsym.txt').write_text(table, encoding='utf-8')
reported = sorted({parts[7].split('@')[0] for line in table.splitlines() if len(parts:=line.split())>=8 and parts[3] in ('FUNC','OBJECT')})
results['elf_surface'] = {'dedicated_export_parser':ce.elf_export_names((HERE/'main-elf-surface-linked.so').read_bytes()), 'matrix_readelf_filter':reported, 'matrix_extra':sorted(set(reported)-ce.EXPECTED), 'note':'Same Type-only predicate as verify_matrix.sh:158; binary never executed.'}
fixture = HERE/'main-preflight-empty'
fixture.mkdir(exist_ok=True)
(fixture/'CMakeCache.txt').write_text('CMAKE_HOME_DIRECTORY:INTERNAL='+REPO.as_posix()+'\nCMAKE_GENERATOR:INTERNAL=Ninja\nCMAKE_MAKE_PROGRAM:FILEPATH='+str(HERE/'missing-ninja.exe')+'\n',encoding='utf-8')
(fixture/'compile_commands.json').write_text('[]\n',encoding='utf-8')
results['preflight_empty_database_missing_tool'] = ga.preflight(str(fixture))
results['gate_processes'] = []
for script, artifact in [('check_globals.py',long_section),('check_globals.py',be),('check_noalloc.py',be),('check_globals.py',short_section),('check_noalloc.py',le),('check_exports.py',HERE/'main-elf-surface-linked.so'),('gate_artifacts.py',fixture),('check_portability.py',fixture)]:
    r = subprocess.run([sys.executable,'-B',str(REPO/'tests'/script),str(artifact)],capture_output=True,text=True)
    results['gate_processes'].append({'gate':script,'artifact':artifact.name,'rc':r.returncode,'output':r.stdout,'stderr':r.stderr})
text = json.dumps(results,indent=2,default=lambda x:sorted(x))+'\n'
(HERE/'main-object-controls.json').write_text(text,encoding='utf-8')
print(text)
