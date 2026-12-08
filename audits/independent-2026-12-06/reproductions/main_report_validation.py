import json
from pathlib import Path
import re
import subprocess

root = Path('H:/code/Projects/CryptoLab/audits/independent-2026-12-06')
out = root / 'reproductions'
reports = sorted(root.glob('[0-9][0-9]-*.md'))
errors = []
if [p.name[:2] for p in reports] != [f'{n:02}' for n in range(15)]:
    errors.append('Report sequence is not exactly 00 through 14')
registry = json.loads((out / 'main-source-registry.json').read_text(encoding='utf-8'))
expected = [entry['name'] for entry in registry['entries']]
coverage = (root / '09-ALGORITHM-COVERAGE-62.md').read_text(encoding='utf-8')
rows = [line.split('|')[1:-1] for line in coverage.splitlines() if line.startswith('| ') and line.split('|')[1].strip() in expected]
actual = [row[0].strip() for row in rows]
if actual != expected or len(actual) != 62:
    errors.append('Coverage IDs/order/count differ from preserved runtime-source inventory')
if any(len(row) != 13 for row in rows):
    errors.append('Coverage row lacks one of the 12 evidence dimensions')
refs = json.loads((out / 'main-vector-checks-results.json').read_text(encoding='utf-8'))
oracle_ids = [row[0].strip() for row in rows if row[2].strip() in ('Eр', 'Eл')]
if sorted(oracle_ids) != sorted(refs['reference_registry_ids']):
    errors.append('Executed oracle marks disagree with preserved reference results')
findings = (root / '12-FINDINGS-REGISTER.md').read_text(encoding='utf-8')
sections = re.split(r'^## IA-', findings, flags=re.M)[1:]
priorities = dict.fromkeys(('P0', 'P1', 'P2', 'P3'), 0)
ids = []
for section in sections:
    ids.append(section[:3])
    match = re.search(r'Серьёзность: \*\*(P[0-3])\*\*', section)
    if not match:
        errors.append('Missing finding priority ' + section[:3])
    else:
        priorities[match[1]] += 1
if ids != [f'{n:03}' for n in range(1, 19)]:
    errors.append('Finding sequence is not exactly IA-001 through IA-018')
if priorities != {'P0': 0, 'P1': 4, 'P2': 13, 'P3': 1}:
    errors.append('Finding severity totals mismatch')
for path in reports:
    text = path.read_text(encoding='utf-8')
    for target in re.findall(r'\]\(([^)]+)\)', text):
        if '://' not in target and not target.startswith('#') and not (path.parent / target.split('#')[0]).exists():
            errors.append(f'Broken local Markdown link: {path.name}: {target}')
    if re.search(r'[\u3400-\u4dbf\u4e00-\u9fff\ufffd]', text):
        errors.append('Unexpected CJK/replacement character in ' + path.name)
plan = (root / '11-DEBIAN-READINESS-PLAN.md').read_text(encoding='utf-8')
commands = re.findall(r'```sh\n(.*?)\n```', plan, re.S)
syntax = []
for index, command in enumerate(commands, 1):
    if len(command.splitlines()) != 1:
        errors.append(f'Debian command {index} is not one line')
    proc = subprocess.run(['C:/Users/xximde/.qoder/bin/git/bin/bash.exe', '-n'], input=command + '\n', text=True, capture_output=True)
    syntax.append({'command_number': index, 'syntax_rc': proc.returncode, 'stderr': proc.stderr})
    if proc.returncode:
        errors.append(f'Debian command {index} shell syntax failed')
result = {'reports': [p.name for p in reports], 'coverage_rows': len(rows), 'coverage_columns': 13, 'reference_id_count': len(oracle_ids), 'findings': ids, 'priorities': priorities, 'debian_commands_syntax_only': syntax, 'errors': errors, 'limitations': ['bash -n checks syntax only; no Debian command, server connection, build, or campaign executed.', 'Document structure checks do not prove every claim or source citation.']}
(out / 'main-report-validation-results.json').write_text(json.dumps(result, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
print(json.dumps(result, ensure_ascii=False, indent=2))
raise SystemExit(bool(errors))
