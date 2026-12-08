import hashlib
import json
from pathlib import Path
import re
import subprocess
import tarfile

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
PQ = Path('F:/proj/pq')
roots = [PQ / 'upstream-refs/foundation/dl', REPO / '.scratch/g4/research', REPO / '.scratch/g3/crc']


def digest(data):
    return hashlib.sha256(data).hexdigest()


def apply_hunks(data, lines):
    source = data.splitlines(keepends=True)
    result = []
    cursor = 0
    index = 0
    hunks = 0
    while index < len(lines):
        line = lines[index]
        if not line.startswith(b'@@ '):
            index += 1
            continue
        match = re.match(rb'@@ -(\d+)(?:,(\d+))? \+(\d+)(?:,(\d+))? @@', line)
        if not match:
            raise ValueError('malformed hunk')
        start = int(match[1]) - 1
        old_count = int(match[2] or b'1')
        new_count = int(match[4] or b'1')
        if old_count == 0:
            start += 1
        if start < cursor:
            raise ValueError('overlapping hunks')
        result.extend(source[cursor:start])
        cursor = start
        old_n = new_n = 0
        index += 1
        while index < len(lines) and not lines[index].startswith((b'@@ ', b'--- ')):
            token = lines[index]
            if token.startswith(b'\\ No newline'):
                raise ValueError('no-newline marker not supported; do not normalize bytes')
            if not token.startswith((b' ', b'-', b'+')):
                break
            if token[:1] in (b' ', b'-'):
                if cursor >= len(source) or source[cursor] != token[1:]:
                    raise ValueError(f'hunk context mismatch at old line {cursor + 1}')
                cursor += 1
                old_n += 1
            if token[:1] in (b' ', b'+'):
                result.append(token[1:])
                new_n += 1
            index += 1
        if (old_n, new_n) != (old_count, new_count):
            raise ValueError(f'hunk count mismatch {(old_n,new_n)} != {(old_count,new_count)}')
        hunks += 1
    result.extend(source[cursor:])
    if not hunks:
        raise ValueError('no hunks applied')
    return b''.join(result), hunks


archives = {}
for root in roots:
    for p in root.glob('*.tar.gz'):
        archives.setdefault(digest(p.read_bytes()), []).append(p)
reports, problems = [], []
for mp in sorted((REPO / 'src/foundation/upstream').glob('*/FOUNDATION_MANIFEST.json')):
    m = json.loads(mp.read_text())
    comp = mp.parent
    candidates = archives.get(m['archive_sha256'], [])
    report = {'component': m['component'], 'revision': m['revision'], 'archive_sha256': m['archive_sha256'], 'bundle': str(candidates[0]) if candidates else None, 'files': len(m['files']), 'patched_files': sum(e['status'] == 'patched' for e in m['files']), 'patches': len(m['patches']), 'upstream_matched': 0, 'final_matched': 0, 'patch_hunks': 0}
    declared = {e['path'] for e in m['files']} | {e['patch_file'] for e in m['patches']} | {'FOUNDATION_MANIFEST.json'}
    actual = {p.relative_to(comp).as_posix() for p in comp.rglob('*') if p.is_file()}
    if actual != declared:
        problems.append([m['component'], 'file set mismatch', sorted(actual-declared), sorted(declared-actual)])
    for e in m['files']:
        if digest((comp / e['path']).read_bytes()) == e['sha256_final']:
            report['final_matched'] += 1
        else:
            problems.append([m['component'], 'final hash mismatch', e['path']])
    for p in m['patches']:
        if digest((comp / p['patch_file']).read_bytes()) != p['sha256_patch']:
            problems.append([m['component'], 'patch record hash mismatch', p['id']])
    if not candidates:
        problems.append([m['component'], 'MISSING locally available bundle matching pinned digest'])
        reports.append(report)
        continue
    with tarfile.open(candidates[0], 'r:gz') as tf:
        members = {}
        for member in tf.getmembers():
            if member.isfile():
                rel = '/'.join(member.name.split('/')[1:])
                if rel in members:
                    raise ValueError(f'duplicate bundle path {rel}')
                members[rel] = member
        originals = {}
        for e in m['files']:
            if e['upstream_path'] not in members:
                problems.append([m['component'], 'member absent', e['upstream_path']])
                continue
            data = tf.extractfile(members[e['upstream_path']]).read()
            originals[e['path']] = data
            if digest(data) != e['sha256_upstream']:
                problems.append([m['component'], 'upstream hash mismatch', e['path']])
            else:
                report['upstream_matched'] += 1
        for p in m['patches']:
            lines = (comp / p['patch_file']).read_bytes().splitlines(keepends=True)
            sections = []
            for index, line in enumerate(lines):
                if line.startswith(b'--- ') and index+1 < len(lines) and lines[index+1].startswith(b'+++ '):
                    sections.append(index)
            for n, start in enumerate(sections):
                stop = sections[n+1] if n+1 < len(sections) else len(lines)
                old = lines[start][4:].split(b'\t')[0].strip().decode()
                new = lines[start+1][4:].split(b'\t')[0].strip().decode()
                matches = [e for e in m['files'] if e['path'] in p['files'] and any(s == t or s.endswith('/'+t) for s in (old,new) for t in (e['path'],e['upstream_path']))]
                if len(matches) != 1:
                    problems.append([m['component'], 'ambiguous patch target', p['id'], old,new])
                    continue
                target = matches[0]['path']
                try:
                    originals[target], num = apply_hunks(originals[target], lines[start+2:stop])
                    report['patch_hunks'] += num
                except (ValueError, KeyError) as ex:
                    problems.append([m['component'], 'patch application failed', p['id'], target, str(ex)])
        for e in m['files']:
            if originals.get(e['path']) != (comp / e['path']).read_bytes():
                problems.append([m['component'], 'reconstructed final differs', e['path']])
    reports.append(report)

baselines = [('1efa11b8312e60f02375396acf7016cabd7659e7','src/kernels',('src/kernels/EXTRACTION_MANIFEST.json','src/kernels/slh-dsa-sha2-256f')),('0a7fabeab64cbc64f2a648da6781e04f8f27d818','src/kernels/slh-dsa-sha2-256f',())]
kernels = []
for commit, root, excludes in baselines:
    raw = subprocess.check_output(['git','-C',str(REPO),'ls-tree','-rz',commit,'--',root])
    count = 0
    for record in raw.split(b'\0'):
        if not record:
            continue
        meta, rel = record.split(b'\t',1)
        mode, kind, oid = meta.split()
        rel = rel.decode()
        if any(rel == x or rel.startswith(x+'/') for x in excludes):
            continue
        assert kind == b'blob' and mode == b'100644', (mode,kind,rel)
        historical = subprocess.check_output(['git','-C',str(REPO),'cat-file','blob',oid.decode()])
        disk = (REPO/rel).read_bytes()
        if historical != disk:
            problems.append(['kernel','baseline bytes differ',rel])
        count += 1
    kernels.append({'commit':commit,'files_compared':count})
result = {'method':'Independent raw bundle/member hashes and strict unified-diff replay in memory; no imported verification helper used. Offline bundle pins establish local consistency, not independent authenticity of the pin.', 'foundation':reports, 'pq_baselines':kernels, 'problems':problems}
(HERE/'main-provenance-results.json').write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8')
print(json.dumps(result,indent=2))
raise SystemExit(bool(problems))
