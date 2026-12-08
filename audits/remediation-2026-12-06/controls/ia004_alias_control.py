"""Negative control for the IA-001/IA-004 alias sweep.

Every alias rejection added or completed by the remediation is neutralised in
turn -- the predicate is forced false, nothing else changes -- the affected
foundation suite is rebuilt and run, and the number of failing checks is
counted. A suite whose count stays at zero would mean the new regression tests
do not actually detect the defect they were written for.

Files are patched from an in-memory copy of their exact bytes and restored in
a finally block, then rebuilt so the working tree ends where it started.

Usage: python ia004_alias_control.py [build-dir]
"""
import hashlib
import json
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
sys.dont_write_bytecode = True

CONTROLS = [
    {
        "id": "bearssl-aes-out-key",
        "file": "src/foundation/wrappers/bearssl/cf_bearssl.c",
        "marker": "cf_spans_overlap(out, 16u, key, (kl))",
        "suites": ["test_foundation_aes"],
    },
    {
        "id": "crc-ctx",
        "file": "src/foundation/wrappers/crc/cf_crc.c",
        "marker": "(const uint8_t *)ctx,",
        "suites": ["test_foundation_crc"],
    },
    {
        "id": "xxhash-ctx",
        "file": "src/foundation/wrappers/xxhash/cf_xxhash.c",
        "marker": "(const uint8_t *)ctx,",
        "suites": ["test_foundation_xxhash"],
    },
    {
        "id": "blake2-ctx",
        "file": "src/foundation/wrappers/blake2/cf_blake2.c",
        "marker": "ctx",
        "suites": ["test_foundation_blake"],
    },
    {
        "id": "blake3-ctx",
        "file": "src/foundation/wrappers/blake3/cf_blake3.c",
        "marker": "(const uint8_t *)ctx, CF_BLAKE3_CTX_SIZE",
        "suites": ["test_foundation_blake"],
    },
    {
        "id": "hacl-stream-out-key",
        "file": "src/foundation/wrappers/hacl/cf_hacl_stream.c",
        "marker": "out, in_len, key, CF_CC20_KEY_LEN",
        "suites": ["test_foundation_hacl_stream"],
    },
    {
        "id": "hacl-stream-out-nonce",
        "file": "src/foundation/wrappers/hacl/cf_hacl_stream.c",
        "marker": "out, in_len, nonce, CF_CC20_NONCE_LEN",
        "suites": ["test_foundation_hacl_stream"],
    },
    {
        "id": "hacl-stream-init-key",
        "file": "src/foundation/wrappers/hacl/cf_hacl_stream.c",
        "marker": "c, sizeof *c, key",
        "suites": ["test_foundation_hacl_stream"],
    },
    {
        "id": "hacl-stream-xor-out-ctx",
        "file": "src/foundation/wrappers/hacl/cf_hacl_stream.c",
        "marker": "out, in_len, c, sizeof *c",
        "suites": ["test_foundation_hacl_stream"],
    },
    {
        "id": "hacl-stream-xor-in-ctx",
        "file": "src/foundation/wrappers/hacl/cf_hacl_stream.c",
        "marker": "in, in_len, c, sizeof *c",
        "suites": ["test_foundation_hacl_stream"],
    },
]


def neutralize(text, marker):
    """Force every cf_spans_overlap predicate on a marker line to false."""
    hits = []
    offset = 0
    while True:
        start = text.find("cf_spans_overlap(", offset)
        if start < 0:
            break
        line_start = text.rfind("\n", 0, start) + 1
        line_end = text.find("\n", start)
        line = text[line_start:(line_end if line_end >= 0 else len(text))]
        if marker in line:
            depth = 0
            i = text.index("(", start)
            while i < len(text):
                if text[i] == "(":
                    depth += 1
                elif text[i] == ")":
                    depth -= 1
                    if depth == 0:
                        break
                i += 1
            hits.append(i + 1)
        offset = start + 1
    if not hits:
        return None, 0
    out = text
    for pos in sorted(hits, reverse=True):
        out = out[:pos] + " && 0" + out[pos:]
    return out, len(hits)


def run(cmd, cwd):
    return subprocess.run(cmd, cwd=str(cwd), shell=isinstance(cmd, str),
                          capture_output=True, text=True)


def build_and_run(build_dir, suites):
    proc = run(["ninja"] + suites, build_dir)
    if proc.returncode != 0:
        raise RuntimeError("build failed:\n" + proc.stdout + proc.stderr)
    total = 0
    detail = {}
    for suite in suites:
        exe = build_dir / (suite + ".exe")
        res = run([str(exe)], build_dir)
        fails = sum(1 for ln in res.stdout.splitlines() if ln.startswith("FAIL"))
        detail[suite] = {"fails": fails,
                         "line": next((ln for ln in res.stdout.splitlines()
                                       if "checks=" in ln), "").strip(),
                         "rc": res.returncode}
        total += fails
    return total, detail


def main():
    build_dir = Path(sys.argv[1]) if len(sys.argv) > 1 else REPO / "build-matrix-win/gcc-release"
    results = []
    baseline = {}
    for ctrl in CONTROLS:
        path = REPO / ctrl["file"]
        original = path.read_bytes()
        digest = hashlib.sha256(original).hexdigest()
        entry = {"id": ctrl["id"], "file": ctrl["file"], "sha256": digest,
                 "marker": ctrl["marker"], "patched_predicates": 0,
                 "control_fails": None, "restored": False, "error": None}
        try:
            text = original.decode()
            patched, count = neutralize(text, ctrl["marker"])
            if patched is None:
                raise RuntimeError("marker matched no cf_spans_overlap call")
            entry["patched_predicates"] = count
            fails, detail = build_and_run(build_dir, ctrl["suites"])
            entry["baseline"] = detail
            entry["control_fails"] = fails
            path.write_text(patched, newline="")
            fails_off, detail_off = build_and_run(build_dir, ctrl["suites"])
            entry["without_check_fails"] = fails_off
            entry["detail_without_check"] = detail_off
        except Exception as exc:  # noqa: BLE001 - report, always restore below
            entry["error"] = f"{type(exc).__name__}: {exc}"
        finally:
            path.write_bytes(original)
            entry["restored"] = hashlib.sha256(path.read_bytes()).hexdigest() == digest
            build_and_run(build_dir, ctrl["suites"])
        results.append(entry)
        status = "PASS" if (entry["without_check_fails"] or 0) > 0 and entry["restored"] else "FAIL"
        print(f"{status:4} {entry['id']:32} predicates={entry['patched_predicates']:2} "
              f"clean_fails={entry['control_fails']} disabled_fails={entry['without_check_fails']} "
              f"restored={entry['restored']} {entry['error'] or ''}")
    verdict = all(r["without_check_fails"] and r["restored"] and not r["error"]
                  for r in results)
    report = {"control": "IA-001/IA-004 alias sweep", "build_dir": str(build_dir),
              "verdict": "PASS" if verdict else "FAIL", "results": results}
    (HERE / "ia004-alias-control-results.json").write_text(
        json.dumps(report, indent=2, sort_keys=True) + "\n", newline="\n")
    print("IA004_ALIAS_CONTROL " + report["verdict"])
    return 0 if verdict else 1


if __name__ == "__main__":
    sys.exit(main())
