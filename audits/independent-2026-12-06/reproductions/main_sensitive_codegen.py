import json
from pathlib import Path
import re
import subprocess

ROOT = Path('H:/code/Projects/CryptoLab')
OUT = Path(__file__).resolve().parent
DB = json.loads((OUT / 'main-build-gcc/compile_commands.json').read_text())
CC = {'gcc': ['F:/System/mingw64/bin/gcc.exe'], 'clang': ['F:/System/LLVM/bin/clang.exe', '--target=x86_64-w64-mingw32']}
units = {'aes': 'symcipher/aes_ct64.c', 'ghash': 'hash/ghash_ctmul.c', 'aegis': 'aegis/src/aegis256.c', 'ascon': 'ascon/aead.c', 'hchacha': 'hchacha20/core_hchacha20.c', 'argon': 'argon2/src/ref.c'}
records = []
for label, suffix in units.items():
    entry = next(x for x in DB if x['file'].replace('\\', '/').endswith(suffix))
    args = re.findall(r'"[^"]*"|\S+', entry['command'])
    flags = [x.strip('"') for x in args[1:args.index('-o')]]
    for compiler, cc in CC.items():
        dest = OUT / ('main-sensitive-' + label + '-' + compiler + '.s')
        command = cc + flags + ['-S', '-masm=intel', entry['file'], '-o', str(dest)]
        proc = subprocess.run(command, capture_output=True, text=True, timeout=60)
        assert proc.returncode == 0, proc.stderr
        text = dest.read_text()
        branches = [{'line': i, 'text': line.strip()} for i, line in enumerate(text.splitlines(), 1) if re.match(r'\s+j(?!mp)[a-z]+\s', line)]
        division = [{'line': i, 'text': line.strip()} for i, line in enumerate(text.splitlines(), 1) if re.match(r'\s+(?:div|idiv)\s', line)]
        records.append({'unit': label, 'compiler': compiler, 'command': command, 'assembly': str(dest), 'branches': branches, 'divisions': division})
        if compiler == 'gcc':
            p = subprocess.run(cc + flags + ['-E', '-dM', entry['file']], capture_output=True, text=True, timeout=60)
            assert p.returncode == 0, p.stderr
            (OUT / ('main-sensitive-' + label + '-macros.txt')).write_text(p.stdout)
(OUT / 'main-sensitive-codegen-results.json').write_text(json.dumps(records, indent=2))
for record in records:
    print(record['unit'], record['compiler'], 'conditional branches', len(record['branches']), 'div instructions', len(record['divisions']))
