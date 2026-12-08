#!/usr/bin/env python3
"""Hash every git-tracked file outside the audit directories.

Usage: python take_snapshot.py <out.json>
"""
import hashlib
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
SKIP_PREFIXES = ("audits/independent-2026-12-06/", "audits/remediation-2026-12-06/")


def main() -> int:
    out = Path(sys.argv[1])
    names = subprocess.run(
        ["git", "-C", str(ROOT), "ls-files"], capture_output=True, text=True, check=True
    ).stdout.split("\n")
    entries = {}
    for name in names:
        if not name or name.startswith(SKIP_PREFIXES):
            continue
        path = ROOT / name
        if not path.is_file():
            entries[name] = {"missing": True}
            continue
        blob = path.read_bytes()
        entries[name] = {"sha256": hashlib.sha256(blob).hexdigest(), "size": len(blob)}
    doc = {"root": str(ROOT), "files": entries, "count": len(entries)}
    out.write_text(json.dumps(doc, indent=1, sort_keys=True), encoding="utf-8")
    print(f"snapshot {out.name}: {len(entries)} files")
    return 0


if __name__ == "__main__":
    sys.exit(main())
