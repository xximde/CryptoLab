import datetime
import hashlib
import json
from pathlib import Path
import subprocess

root = Path('H:/code/Projects/CryptoLab')
out = root / 'audits/independent-2026-12-06/reproductions'
snapshot_path = out / 'main-tracked-before.json'
snapshot_bytes = snapshot_path.read_bytes()
snapshot = json.loads(snapshot_bytes)
errors = []

def git(repo, *args):
    proc = subprocess.run(['git', '-C', str(repo), *args], capture_output=True)
    if proc.returncode:
        raise RuntimeError(f'git {args}: {proc.returncode}: {proc.stderr.decode("utf-8", errors="replace")}')
    return proc.stdout.decode('utf-8').replace('\r\n', '\n')

def original_body(path):
    lines = path.read_text(encoding='utf-8').splitlines()
    if not lines or not lines[0].startswith('COMMAND ') or not any(line.startswith('EXIT 0 ') for line in lines):
        raise RuntimeError('Invalid original evidence log: ' + str(path))
    body = lines[1:next(i for i, line in enumerate(lines) if line.startswith('EXIT '))]
    while body and not body[-1]:
        body.pop()
    return '\n'.join(body) + ('\n' if body else '')

current_names = sorted(name for name in git(root, 'ls-files', '-z').split('\0') if name)
missing_paths = sorted(set(snapshot) - set(current_names))
added_paths = sorted(set(current_names) - set(snapshot))
changes = []
for name, before in snapshot.items():
    path = root / name
    current = hashlib.sha256(path.read_bytes()).hexdigest() if path.is_file() else None
    if current != before:
        changes.append({'path': name, 'before': before, 'after': current})
if len(snapshot) != 591 or missing_paths or added_paths or changes:
    errors.append('CryptoLab tracked snapshot mismatch')
repos = []
for repo, name, expected_head in [(root, 'cryptolab', '070b30766f8ec1bc3ef6009be04313beda21425e'), (Path('F:/proj/pq'), 'pq', 'b872204020dc080cb355bc5acfea95397d5dfad3')]:
    head = git(repo, 'rev-parse', 'HEAD').strip()
    status = git(repo, 'status', '--short')
    diffstat = git(repo, 'diff', 'HEAD', '--stat')
    unstaged = git(repo, 'diff', '--no-ext-diff', '--binary')
    staged = git(repo, 'diff', '--cached', '--no-ext-diff', '--binary')
    status_before = original_body(out / f'main-{name}-status-before.txt')
    diffstat_before = original_body(out / f'main-{name}-diff-before.txt')
    item = {'repo': str(repo), 'head': head, 'expected_head': expected_head, 'head_matches': head == expected_head, 'status_matches_original': status == status_before, 'diffstat_matches_original': diffstat == diffstat_before, 'unstaged_diff_empty': not unstaged, 'staged_diff_empty': not staged, 'status_before': status_before, 'status_after': status, 'diffstat_before': diffstat_before, 'diffstat_after': diffstat}
    for field in ('head_matches', 'status_matches_original', 'diffstat_matches_original', 'unstaged_diff_empty', 'staged_diff_empty'):
        if not item[field]:
            errors.append(name + ': ' + field + ' failed')
    repos.append(item)
    (out / f'main-{name}-status-final.txt').write_text(status, encoding='utf-8')
    (out / f'main-{name}-diff-final.txt').write_text('UNSTAGED\n' + unstaged + '\nSTAGED\n' + staged, encoding='utf-8')
if snapshot_path.read_bytes() != snapshot_bytes:
    errors.append('Original snapshot changed during final check')
result = {'checked_at_utc': datetime.datetime.now(datetime.timezone.utc).isoformat(), 'snapshot_sha256': hashlib.sha256(snapshot_bytes).hexdigest(), 'snapshot_preserved': snapshot_path.read_bytes() == snapshot_bytes, 'tracked_snapshot_count': len(snapshot), 'tracked_current_count': len(current_names), 'tracked_files_compared': len(snapshot), 'changed_files': changes, 'added_tracked_paths': added_paths, 'removed_tracked_paths': missing_paths, 'repositories': repos, 'errors': errors, 'pass': not errors, 'limitations': ['591 raw-byte hashes cover the original CryptoLab tracked files only.', 'PQ comparison covers HEAD, short Git status, tracked diff stat, and empty index/worktree diffs; no original full hash snapshot of all PQ untracked/ignored bytes exists.', 'CryptoLab original saved status already includes the independent audit directory; its files are the permitted new materials.', 'Only final-result text in the independent 00/14 reports may be updated after this check; production paths are not written.']}
(out / 'main-final-integrity-results.json').write_text(json.dumps(result, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
print(json.dumps(result, ensure_ascii=False, indent=2))
raise SystemExit(bool(errors))
