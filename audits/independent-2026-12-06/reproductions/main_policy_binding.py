import collections
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys

sys.dont_write_bytecode = True
OUT = Path(__file__).resolve().parent
ROOT = Path('F:/proj/pq/CT_AUDIT_REWORKED')
CHILD = "import importlib.util,sys; s=importlib.util.spec_from_file_location('audit_snapshot',sys.argv[1]); m=importlib.util.module_from_spec(s); s.loader.exec_module(m); print(m.rules_digest())"
records = []
for date in ('20261205', '20261206'):
    run = ROOT / 'results' / ('reattribute-' + date) / 'run-20261204-194050'
    payload = json.loads((run / 'results.json').read_text(encoding='utf-8'))
    snap = run / 'security_policy/security.py'
    policy = payload.get('security_policy', {})
    rec = {'run': str(run), 'policy': policy, 'snapshot_sha256': hashlib.sha256(snap.read_bytes()).hexdigest(), 'recomputations': []}
    for seed in ('0', '1', '2', '42', 'random'):
        env = dict(os.environ, PYTHONHASHSEED=seed, PYTHONDONTWRITEBYTECODE='1')
        p = subprocess.run([sys.executable, '-B', '-c', CHILD, str(snap)], env=env, capture_output=True, text=True)
        rec['recomputations'].append({'seed': seed, 'rc': p.returncode, 'stdout': p.stdout.strip(), 'stderr': p.stderr.strip()})
    rec['bound'] = all(p['rc'] == 0 and p['stdout'] == policy.get('rules_digest') for p in rec['recomputations'])
    rec['top_level_keys'] = list(payload)
    leaves = []
    def walk(value, path):
        if isinstance(value, dict):
            if 'reviewer_status' in value:
                leaves.append({'path': path, 'reviewer_status': value['reviewer_status'], 'threat_model': value.get('threat_model')})
            for key, child in value.items():
                walk(child, path + '/' + key)
        elif isinstance(value, list):
            for idx, child in enumerate(value):
                walk(child, path + '/' + str(idx))
    walk(payload, '')
    rec['review_occurrences'] = leaves
    rec['review_status_counts'] = dict(collections.Counter(x['reviewer_status'] for x in leaves))
    models = run / 'security_policy/threat_models.json'
    rec['threat_registry_sha256'] = hashlib.sha256(models.read_bytes()).hexdigest() if models.is_file() else None
    rec['threat_models'] = json.loads(models.read_text(encoding='utf-8')) if models.is_file() else None
    gate_path = run / 'campaign_gate.json'
    gate = json.loads(gate_path.read_text(encoding='utf-8')) if gate_path.is_file() else {}
    rec['gate'] = {k: gate.get(k) for k in ('exit_code', 'technical_completion', 'security_verdict', 'pending_owner_decisions', 'mandatory_checks_complete')}
    records.append(rec)
(OUT / 'main-policy-binding-results.json').write_text(json.dumps(records, indent=2, ensure_ascii=False), encoding='utf-8')
for rec in records:
    print(Path(rec['run']).parent.name, 'bound=', rec['bound'], 'digest=', rec['policy'].get('rules_digest'), 'review_status_counts=', rec['review_status_counts'], 'pending=', len(rec['gate']['pending_owner_decisions'] or []))
assert records[1]['bound']
assert len(records[1]['gate']['pending_owner_decisions']) == 41
