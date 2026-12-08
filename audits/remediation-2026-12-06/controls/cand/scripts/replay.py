"""Replay of the auditor's own reproductions (§10 item 15).

Everything under audits/independent-2026-12-06/reproductions is audit evidence:
it is staged to .scratch/c12/repro (same relative layout, HERE.parents[2] still
resolves to the repo root) and every script runs from the staged copy, so the
committed fixtures, results files and build trees are never modified.

Replays run against the remediated working tree:
  * five auditor python drivers (gate/object/stack/rng-shipping/current-gates);
  * five auditor C probes compiled against the current gcc-release archive;
  * IA-011 pipeline-rc mechanism demo (the Debian one-liner itself is
    Debian-only and is recorded as not replayable on this host);
  * IA-018 license-claim re-derivation from the live files.
"""
import json
import os
import re
import shutil
import subprocess
import sys

sys.stdout.reconfigure(encoding="utf-8")
ROOT = "H:/code/Projects/CryptoLab"
REPRO = ROOT + "/audits/independent-2026-12-06/reproductions"
STAGE = ROOT + "/.scratch/c12/repro"
OUT = ROOT + "/audits/remediation-2026-12-06/controls/replay"
PY = sys.executable
ENV = dict(os.environ, PYTHONDONTWRITEBYTECODE="1")
ENV["PATH"] = "F:/System/mingw64/bin;F:/System/LLVM/bin;" + ENV.get("PATH", "")
LIB = ROOT + "/build-matrix-win/gcc-release/static/libcryptolab.a"
# extra link flags the auditor used; main_oom_probe relies on --wrap=malloc
# for the injected-OOM step (committed main-oom-results.txt shows
# malloc_attempts=1, which only a wrapped link produces)
PROBES = [
    ("main_contract_cases", "main-contract-results.txt", ""),
    ("main_failure_alias", "main-failure-alias-results.txt", ""),
    ("main_oom_probe", "main-oom-results.txt", "-Wl,--wrap=malloc"),
    ("main_slh_mode_probe", "main-slh-mode-results.txt", ""),
    ("main_turbo_domain_probe", "main-turbo-domain-results.txt", ""),
]
PY_SCRIPTS = ["main_gate_controls.py", "main_object_controls.py",
              "main_stack_controls.py", "main_rng_shipping.py",
              "main_current_gates.py"]


def sh(cmd, cwd=ROOT, timeout=1800):
    r = subprocess.run(cmd, cwd=cwd, env=ENV, shell=True, capture_output=True,
                       text=True, errors="replace", timeout=timeout)
    return r.returncode, (r.stdout or "") + (r.stderr or "")


def write(name, text):
    with open(OUT + "/" + name, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)


def stage():
    shutil.rmtree(STAGE, ignore_errors=True)
    shutil.copytree(REPRO, STAGE, ignore=shutil.ignore_patterns(
        "*.exe", "main-build-gcc", "main-build-rng-tests-off"))
    # The two build trees are excluded: their caches describe the original
    # paths. main_current_gates.py expects a live main-build-gcc built from the
    # CURRENT sources, so the staged copy is reconfigured from the committed
    # cache's recorded options; main_rng_shipping.py reconfigures its own tree.
    cache = open(REPRO + "/main-build-gcc/CMakeCache.txt", encoding="utf-8",
                 errors="replace").read()
    opts = []
    for key in ("CRYPTO_FOUNDATION", "CRYPTO_BUILD_TESTS", "CRYPTO_TEST_RNG",
                "CRYPTO_TEST_ORACLE_MONOCYPHER",
                "CRYPTO_TEST_ORACLE_LIBSODIUM_AEGIS",
                "CRYPTO_TEST_ORACLE_XZ_CRC64"):
        m = re.search(r"^%s:BOOL=(\w+)" % key, cache, re.M)
        if m:
            opts.append("-D%s=%s" % (key, m.group(1)))
    build = STAGE + "/main-build-gcc"
    os.makedirs(build)
    for step, cmd in (
        ("configure", 'cmake -S "%s" -B "%s" -G Ninja '
                      '-DCMAKE_C_COMPILER=F:/System/mingw64/bin/gcc.exe '
                      '-DCMAKE_BUILD_TYPE=Release %s'
                      % (ROOT, build, " ".join(opts))),
        ("build", 'cmake --build "%s" -j 4' % build),
    ):
        rc, log = sh(cmd)
        write("stage-build-%s.log" % step, log)
        if rc:
            raise SystemExit("staged main-build-gcc %s failed" % step)
    for d in ("shared", "static"):
        assert os.path.isdir(build + "/" + d), d


def replay_python():
    summary = []
    for s in PY_SCRIPTS:
        rc, log = sh('"%s" -B "%s"' % (PY, STAGE + "/" + s), cwd=STAGE,
                     timeout=3600)
        write("py-%s.log" % s[:-3], "exit=%d\n%s" % (rc, log))
        tail = [l for l in log.splitlines() if l.strip()][-3:]
        summary.append("%s : exit=%d | %s" % (s, rc, " ; ".join(tail)))
    return summary


def replay_probes():
    summary = []
    for name, committed, extra in PROBES:
        exe = "%s/probe_%s" % (STAGE, name)
        rc, log = sh('gcc -std=c17 -pedantic-errors -Wall -Wextra -O2 '
                     '-I"%s/include" -I"%s/src/kernels/slh-dsa-sha2-256f/'
                     'slhdsa-c" "%s/%s.c" "%s" %s -lbcrypt -o "%s.exe"'
                     % (ROOT, ROOT, STAGE, name, LIB, extra, exe))
        if rc:
            write("probe-%s.txt" % name, "compile failed (%d)\n%s" % (rc, log))
            summary.append("%s : COMPILE FAILED" % name)
            continue
        rc, out = sh('"%s.exe"' % exe, cwd=ROOT)
        write("probe-%s.txt" % name,
              "exit=%d\n%s" % (rc, out.strip()))
        old = open(REPRO + "/" + committed, encoding="utf-8",
                   errors="replace").read().splitlines()
        new = [l for l in out.splitlines() if l.strip()]
        diffs = [(a, b) for a, b in zip(old, new) if a != b]
        verdict = ("IDENTICAL" if old == new and rc == 0 else
                   "CHANGED (%d/%d lines)" % (len(diffs), len(old)))
        summary.append("%s : %s, exit=%d, committed=%s"
                       % (name, verdict, rc, committed))
    return summary


def replay_ia011():
    # POSIX pipeline semantics: the auditor's claim is that `sh verify_matrix.sh
    # | tee log` reports tee's status. verify_matrix.sh:611 does `exit $overall`
    # (checked by grep below); the full one-liner is Debian-only.
    rc, out = sh("sh -c 'exit 3' | tee /dev/null; echo $?")
    demo = ("OLD form (cmd | tee): status seen by automation = %s\n"
            % out.strip())
    rc2, out2 = sh("sh -c 'exit 3' > /dev/null 2>&1; echo $?")
    demo += ("NEW form (cmd >log 2>&1; rc): status seen by automation = %s\n"
             % out2.strip())
    script = open(ROOT + "/scripts/verify_matrix.sh", encoding="utf-8").read()
    demo += ("scripts/verify_matrix.sh:%d = %s\n"
             % (script.rstrip().splitlines().index("exit $overall") + 1,
                "exit $overall"))
    write("ia011-pipeline-demo.txt", demo)
    return "IA-011 mechanism demo: written (Debian one-liner itself not replayable on Windows)"


def replay_ia018():
    lines = ["IA-018 license-claim re-derivation from live files", ""]
    man = json.load(open(ROOT + "/src/foundation/upstream/hacl/"
                              "FOUNDATION_MANIFEST.json", encoding="utf-8"))
    lic = man.get("license")
    lines.append("FOUNDATION_MANIFEST.json license: %r" % lic)
    nots = open(ROOT + "/THIRD_PARTY_NOTICES.md", encoding="utf-8").read()
    for l in nots.splitlines():
        if "HACL" in l.upper() and ("MIT" in l or "Apache" in l):
            lines.append("THIRD_PARTY_NOTICES.md: %s" % l.strip()[:150])
    head = open(ROOT + "/src/foundation/upstream/hacl/Hacl_HKDF.c",
                encoding="utf-8").read().splitlines()[:3]
    lines.append("Hacl_HKDF.c:1-3: %s" % " / ".join(s.strip() for s in head))
    licf = open(ROOT + "/src/foundation/upstream/hacl/LICENSE",
                encoding="utf-8").read().splitlines()[:3]
    lines.append("LICENSE:1-3: %s" % " / ".join(licf))
    bad = ("LLVM-exception" in json.dumps(man)) or \
          ("LLVM-exception" in nots)
    lines.append("")
    lines.append("stale 'LLVM-exception' claim still present in live metadata: %s"
                 % ("YES - PROBLEM" if bad else "no"))
    write("ia018-license-claims.txt", "\n".join(lines) + "\n")
    return "IA-018: " + ("STALE CLAIM PRESENT" if bad else "live metadata consistent")


def main():
    os.makedirs(OUT, exist_ok=True)
    stage()
    rows = ["Replay of audits/independent-2026-12-06 reproductions against the "
            "remediated working tree", "all runs executed from staged copies "
            "(.scratch/c12/repro); committed evidence untouched", ""]
    rows += replay_python()
    rows += [""]
    rows += replay_probes()
    rows += ["", replay_ia011()]
    rows.append(replay_ia018())
    write("REPLAY-SUMMARY.txt", "\n".join(rows) + "\n")
    print("\n".join(rows))


if __name__ == "__main__":
    main()
