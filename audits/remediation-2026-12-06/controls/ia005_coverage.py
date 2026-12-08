"""Replay of the IA-005 control after the fix.

Same construction as the audit's reproductions/main_gate_controls.py: one ML-KEM
kernel file is tampered with in an isolated working copy whose Git objects are
still read from the real repository. With the audit's HEAD configuration the
widened ancestor exclusion returned no problems at all; it must now report the
files that dropped out of coverage.
"""
import contextlib
import copy
import importlib.util
import io
import json
import shutil
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
sys.dont_write_bytecode = True


def load(name):
    spec = importlib.util.spec_from_file_location(name, REPO / "tests" / (name + ".py"))
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def main():
    ki = load("check_kernel_integrity")
    normal, count = ki.check_all(str(REPO))
    work = Path(tempfile.mkdtemp(prefix="cryptolab-ia005-"))
    try:
        fixture = work / "repo"
        shutil.copytree(REPO / "src" / "kernels", fixture / "src" / "kernels")
        target = fixture / "src" / "kernels" / "mlkem1024" / "mlkem_native" / "mlkem_native.c"
        target.write_bytes(target.read_bytes() + b"\n/* remediation fixture changed byte */\n")
        real_git = ki.git
        ki.git = lambda args, cwd=None: real_git(args, cwd=str(REPO))
        ordinary, ordinary_count = ki.check_all(str(fixture))
        widened = copy.deepcopy(ki.BASELINES)
        widened[0]["excludes"] = ("src/kernels",)
        bypass, bypass_count = ki.check_all(str(fixture), widened)
    finally:
        shutil.rmtree(work, ignore_errors=True)
    out = {
        "original": {"count": count, "problems": normal},
        "fixture_ordinary_baselines": {"count": ordinary_count, "problems": ordinary},
        "fixture_ancestor_exclusion": {
            "count": bypass_count,
            "problem_count": len(bypass),
            "problems": bypass,
            "excludes": list(widened[0]["excludes"]),
        },
        "git_transport": "objects read from the real repository; working bytes from an "
                        "isolated copy under %TEMP%; no kernel or manifest touched",
    }
    (HERE / "ia005-coverage-results.json").write_text(
        json.dumps(out, indent=2) + "\n", encoding="utf-8")
    ok = (not normal
          and bool(ordinary)
          and bool(bypass)
          and any(kind == "violation" and "watched by" in detail
                  for kind, detail in bypass))
    print(json.dumps({"clean_repo": not normal,
                      "tamper_caught_normally": bool(ordinary),
                      "ancestor_exclusion_caught": bool(bypass),
                      "uncovered_files_reported": [d for _k, d in bypass
                                                   if "watched by" in d][:1],
                      "verdict": "PASS" if ok else "FAIL"}, indent=2))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
