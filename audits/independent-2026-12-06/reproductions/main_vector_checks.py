import hashlib
import importlib.util
import json
import os
from pathlib import Path
import subprocess
import sys

sys.dont_write_bytecode = True
REPO = Path('H:/code/Projects/CryptoLab')
OUT = Path(__file__).resolve().parent
DATA = REPO / 'tests/foundation/data'
env = dict(os.environ, PYTHONDONTWRITEBYTECODE='1')
results = []
for component, script in [('aegis', 'gen_aegis_vectors.py'), ('libsodium', 'gen_xchacha_vectors.py'), ('crc', 'gen_crc_tables.py')]:
    for mode in ('check', 'selftest'):
        command = [sys.executable, '-B', str(DATA / component / script), mode]
        p = subprocess.run(command, capture_output=True, text=True, env=env)
        results.append({'component': component, 'mode': mode, 'command': command, 'rc': p.returncode, 'stdout': p.stdout, 'stderr': p.stderr})
path = DATA / 'rapidhash/gen_rapidhash_vectors.py'
spec = importlib.util.spec_from_file_location('audit_rapid_generator', path)
m = importlib.util.module_from_spec(spec)
spec.loader.exec_module(m)
rendered = m.render().encode('ascii')
on_disk = Path(m.OUT).read_bytes()
results.append({'component': 'rapidhash', 'mode': 'render in memory, no main/write call', 'rows': len(m.ROWS), 'exact_match': rendered == on_disk, 'rendered_sha256': hashlib.sha256(rendered).hexdigest(), 'disk_sha256': hashlib.sha256(on_disk).hexdigest()})
a = json.loads((OUT / 'main-reference-results.json').read_text())
b = json.loads((OUT / 'main-extended-reference-results.json').read_text())
ids = set(a['algorithms']) | {('argon2id' if k == 'argon2id-phc' else k) for k in b['counts']}
result = {'vector_checks': results, 'reference_total': a['checked'] + b['checked'], 'reference_distinct_registry_ids': len(ids), 'reference_registry_ids': sorted(ids), 'limitations': ['Generator reproducibility is not publisher authentication or independent cryptographic correctness.', 'Historical upstream cross-compiler runs described in generator comments were not rerun.']}
(OUT / 'main-vector-checks-results.json').write_text(json.dumps(result, indent=2), encoding='utf-8')
print(json.dumps(result, indent=2))
sys.exit(any(r.get('rc', 0) != 0 or r.get('exact_match', True) is False for r in results))
