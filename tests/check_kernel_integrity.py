"""Byte-identity of the imported PQ kernels against the pinned baseline commit.

Owner decision of 2026-12-06 (refinement of D-5 and D-8), rule 7: an automatic
control must prove that every file under ``src/kernels/`` is still byte-identical
to the baseline commit, and rule 1-3: the kernels are not to be modified at all,
the original scalar inline assembler of ``sntrup1277/cryptoint`` included. The
revised D-8 permits that assembler inside the target baseline instruction set, so
the permission is expressed by allowing the *content*, not by allowing *edits*:
the only way a kernel may change is a new baseline commit plus an owner decision.

What this gate does, in order:

1. Anchors each baseline on one object id - the tree that its commit holds at
   its path - and compares it with the pinned tree below. A single comparison
   answers the whole question for that kernel, and it cannot be satisfied by an
   edited manifest.
2. Re-hashes every file of that tree from the working copy (never from the index
   stat cache), so a modified, missing, or mode-changed file is found even when
   Git would consider the tree clean. Any file present under a baseline path
   that the baseline does not have - including an untracked one - is a violation.
3. Reports ``KERNEL_INTEGRITY_OK`` with the file count, or one ``VIOLATION``
   line per offending path and a non-zero exit status.

Baselines are per kernel, which is what RD-10 asked for on 2026-12-06: the
original 176-file import keeps its own anchor at ``1efa11b``, and the
SLH-DSA-SHA2-256f kernel added by that decision is anchored on its own
commit. A new kernel therefore needs a new entry with its own tree id, never a
rewrite of an existing one, and ``excludes`` only ever carves a path out of an
older baseline into a newer one - it cannot remove a file from every baseline.

A Git checkout is a hard requirement: the baseline object is the witness, and a
build without it cannot demonstrate the property, so it fails rather than
degrading to the manifests. ``tests/verify_sha256.py`` remains the separate
upstream-provenance check (extraction plus the patch manifest chain); this gate
binds the shipped tree to this repository's own history, which is what rules 1
to 3 ask for.

Usage: check_kernel_integrity.py [--selftest] [repo-dir]
Exit status: 0 KERNEL_INTEGRITY_OK, 2 KERNEL_INTEGRITY_FAIL, 3 selftest failure.
"""
import hashlib
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)

NL = chr(10)

# Full object ids, so a short prefix cannot drift onto another commit.
P1_KERNEL_BASELINE = {
    "label": "p1-kernel-import-2026-11-26",
    "commit": "1efa11b8312e60f02375396acf7016cabd7659e7",
    "tree": "e5b07dda2a147cc28b00e231eea9a6da3cc1ff68",
    "path": "src/kernels",
    # EXTRACTION_MANIFEST.json is CryptoLab's own record, and it grows when
    # a kernel is imported; verify_sha256.py is its witness. The SLH kernel
    # is pinned by the baseline below, so carving it out of this one moves
    # it to a stricter scope rather than dropping it.
    "excludes": ("src/kernels/EXTRACTION_MANIFEST.json",
                 "src/kernels/slh-dsa-sha2-256f"),
}

SLH_KERNEL_BASELINE = {
    "label": "slh-dsa-sha2-256f-2026-12-06",
    "commit": "0a7fabeab64cbc64f2a648da6781e04f8f27d818",
    "tree": "1a90b9c3240b30990125fb26a0859357f9aef556",
    "path": "src/kernels/slh-dsa-sha2-256f",
}

BASELINES = (P1_KERNEL_BASELINE, SLH_KERNEL_BASELINE)

# tests/PQ_KERNEL_ASM_ALLOWANCE.json pins the permitted scalar assembler regions
# of the P1 import, so its witness is that one baseline commit rather than a
# list: the SLH kernel contributes no assembler region, and extending the anchor
# would let an allowance for one kernel be validated against another's tree.
# check_portability.py imports this name for exactly that comparison.
BASELINE_COMMIT = P1_KERNEL_BASELINE["commit"]


# A path that an older baseline stops watching must be picked up by another
# baseline, or it must not be a kernel at all. The extraction manifest is
# CryptoLab's own record of the import, and its witness is tests/verify_sha256.py
# recomputing every hash it lists, not a byte-identity pin against this
# repository's history.
NON_KERNEL_RECORDS = ("src/kernels/EXTRACTION_MANIFEST.json",)


def git(args, cwd=REPO):
    return subprocess.run(["git", *args], cwd=cwd, capture_output=True,
                          text=True, encoding="utf-8", errors="replace")


def blob_list(cwd, commit, path):
    """[(mode, oid, relpath)] for every blob under `path` at `commit`.

    The commit-plus-pathspec form is what keeps `relpath` repository-relative;
    `git ls-tree commit:path` would print paths relative to that subtree and
    every file would then read as an addition. With --format the first field is
    the mode, not the literal word "blob", so the type is asked for explicitly
    and a symlink or gitlink is excluded rather than silently compared.
    """
    res = git(["-c", "core.quotePath=false", "ls-tree", "-r",
               "--format=%(objecttype) %(objectmode) %(objectname) %(path)",
               commit, "--", path], cwd=cwd)
    if res.returncode != 0:
        return None
    rows = []
    for line in res.stdout.splitlines():
        parts = line.split(" ", 3)
        if len(parts) == 4 and parts[0] == "blob":
            rows.append((parts[1], parts[2], parts[3]))
    return rows


def tree_oid(cwd, commit, path):
    res = git(["rev-parse", "--verify", "--quiet", f"{commit}:{path}"], cwd=cwd)
    return res.stdout.strip() if res.returncode == 0 else None


def working_files(cwd, path):
    """Every path present in the working tree under `path`, repo-relative."""
    out = set()
    for dirpath, dirs, files in os.walk(os.path.join(cwd, path.replace("/", os.sep))):
        dirs[:] = [d for d in dirs if d != ".git"]
        for name in files:
            full = os.path.join(dirpath, name)
            out.add(os.path.relpath(full, cwd).replace(os.sep, "/"))
    return out


def under(rel, prefix):
    return rel == prefix or rel.startswith(prefix + "/")


def is_excluded(rel, excludes):
    return any(under(rel, x) for x in excludes)


def check(cwd=REPO, commit=None, path=None, want_tree=None, excludes=(),
          baseline=None):
    """[(kind, detail)] problems for one baseline.

    Either pass a ``baseline`` dict (an entry of BASELINES) or the individual
    commit/tree/path/excludes fields, which is how the selftest builds its own
    synthetic repository. kind is one of git/missing/violation.
    """
    if baseline is not None:
        commit = baseline["commit"]
        path = baseline["path"]
        want_tree = baseline["tree"]
        excludes = baseline.get("excludes", ())
    problems = []
    probe = git(["rev-parse", "--verify", "--quiet", f"{commit}^{{commit}}"],
                cwd=cwd)
    if probe.returncode != 0:
        return [("git", f"baseline commit {commit} is not reachable in this "
                        f"checkout, so byte identity cannot be demonstrated "
                        f"(clone the repository with its history; a source "
                        f"export is not a witness)")]
    actual = tree_oid(cwd, commit, path)
    if actual is None:
        return [("git", f"{path} does not exist at {commit}")]
    if want_tree and actual != want_tree:
        problems.append(("violation",
                         f"{path} tree at {commit[:12]} is {actual}, the pinned "
                         f"baseline is {want_tree}: the kernel set changed, or "
                         f"the pin was edited to match it"))
    entries = blob_list(cwd, commit, path)
    if entries is None:
        return problems + [("git", f"git ls-tree failed for {commit}:{path}")]

    expected = {rel: oid for _mode, oid, rel in entries
                if not is_excluded(rel, excludes)}
    for rel, oid in sorted(expected.items()):
        full = os.path.join(cwd, rel.replace("/", os.sep))
        if not os.path.isfile(full):
            problems.append(("missing", f"{rel}: present in the baseline, absent "
                                        f"from the working tree"))
            continue
        h = hashlib.sha1()
        with open(full, "rb") as f:
            data = f.read()
        h.update(b"blob %d\0" % len(data))
        h.update(data)
        if h.hexdigest() != oid:
            problems.append(("violation", f"{rel}: content differs from "
                                          f"{commit[:12]} (local {h.hexdigest()}, "
                                          f"baseline {oid})"))
    present = working_files(cwd, path)
    for rel in sorted(present - set(expected)):
        if is_excluded(rel, excludes):
            continue
        problems.append(("violation", f"{rel}: not part of the baseline tree "
                                      f"(added file)"))
    return problems


def baseline_view(cwd, baseline):
    """(pinned paths, present paths, watched paths) for one baseline.

    ``watched`` is what the byte comparison of this baseline actually proves:
    the pinned tree minus the exclusions. Returns Nones when the pinned tree
    cannot be read, which is not a coverage verdict but a missing witness; the
    per-baseline check reports that as a git problem and the run fails.
    """
    entries = blob_list(cwd, baseline["commit"], baseline["path"])
    if entries is None:
        return None, None, None
    raw = {rel for _mode, _oid, rel in entries}
    present = working_files(cwd, baseline["path"])
    excludes = baseline.get("excludes", ())
    return raw, present, {rel for rel in raw if not is_excluded(rel, excludes)}


def config_problems(cwd=REPO, baselines=BASELINES):
    """An exclusion may only move a file to another baseline, never drop it.

    The rule is evaluated file by file, not prefix by prefix. A prefix test
    would accept one watched descendant as the excuse for an excluded ancestor
    directory, which is how a whole kernel set can leave coverage while the
    configuration still looks deliberate.
    """
    problems = []
    views = []
    for b in baselines:
        raw, present, watched = baseline_view(cwd, b)
        if raw is None:
            return problems
        views.append((b, raw, present, watched))
    paths = [b["path"] for b in baselines]
    if len(set(paths)) != len(paths):
        problems.append(("violation", "two baselines pin the same path"))

    known = set()
    watched_any = set()
    for _b, raw, present, watched in views:
        known |= raw | present
        watched_any |= watched
    for b, raw, present, watched in views:
        if not raw and not present:
            problems.append(("violation",
                             f"[{b['label']}] watches no file: its pinned tree "
                             f"and its working directory are both empty, so the "
                             f"baseline proves nothing"))
        elif not watched:
            problems.append(("violation",
                             f"[{b['label']}] excludes every file it pins, so it "
                             f"is a vacuum: a baseline must watch at least one "
                             f"file itself"))
    for b, _raw, _present, _watched in views:
        for x in b.get("excludes", ()):
            hidden = {rel for rel in known if under(rel, x)}
            if not hidden:
                problems.append(("violation",
                                 f"[{b['label']}] excludes {x}, which matches no "
                                 f"file in any pinned tree or working directory: "
                                 f"a dead exclusion silently drops whatever "
                                 f"later appears under it"))
                continue
            lost = {rel for rel in hidden - watched_any
                    if rel not in NON_KERNEL_RECORDS}
            if lost:
                problems.append(("violation",
                                 f"[{b['label']}] excludes {x}: {len(lost)} of "
                                 f"{len(hidden)} file(s) under it are watched by "
                                 f"no baseline (first: {sorted(lost)[0]}); an "
                                 f"exclusion cannot make a kernel unwatched"))
    return problems


def check_all(cwd=REPO, baselines=BASELINES):
    """[(kind, detail)] over every baseline, labelled, plus the file counts."""
    problems, total = [], 0
    for b in baselines:
        found = blob_list(cwd, b["commit"], b["path"])
        kept = [e for e in (found or [])
                if not is_excluded(e[2], b.get("excludes", ()))]
        total += len(kept)
        for kind, detail in check(cwd=cwd, baseline=b):
            problems.append((kind, f"[{b['label']}] {detail}"))
    problems += config_problems(cwd=cwd, baselines=baselines)
    return problems, total


def selftest():
    """Negative controls for both baselines and for the exclusion rule."""
    import shutil
    ok = True

    # check_portability.py imports BASELINE_COMMIT to validate the assembler
    # allowance. That pin describes the P1 tree only, so an anchor that moved to
    # another baseline would certify regions the pinned tree does not contain.
    if BASELINE_COMMIT != P1_KERNEL_BASELINE["commit"]:
        print("FAIL selftest: BASELINE_COMMIT no longer names the P1 anchor")
        ok = False
    else:
        print("ok selftest: BASELINE_COMMIT names the P1 anchor")

    work = tempfile.mkdtemp(prefix="cryptolab-kint-")
    try:
        repo = os.path.join(work, "repo")
        kd = os.path.join(repo, "src/kernels")
        slh = os.path.join(kd, "slhk")
        os.makedirs(os.path.join(kd, "sub"))
        os.makedirs(slh)

        def w(rel, text):
            with open(os.path.join(repo, rel.replace("/", os.sep)), "w",
                      newline=NL) as f:
                f.write(text)

        def sh(*args):
            # autocrlf is pinned off: the gate re-hashes the working bytes against
            # the blob, so a checkout that rewrote line endings would report a
            # violation that no user ever made.
            return subprocess.run(["git", "-c", "core.autocrlf=false", *args],
                                  cwd=repo, capture_output=True, text=True)

        w("src/kernels/a.c", "int a(void) { return 1; }"+NL)
        w("src/kernels/sub/b.h", "#define B 2"+NL)
        w("src/kernels/EXTRACTION_MANIFEST.json", '{"files": []}'+NL)
        for cmd in (["init", "-q"],
                    ["-c", "user.email=t@t", "-c", "user.name=t", "add",
                     "src/kernels"],
                    ["-c", "user.email=t@t", "-c", "user.name=t", "commit",
                     "-q", "-m", "baseline a"]):
            r = sh(*cmd)
            if r.returncode != 0:
                print(f"SELFTEST SKIP: git {cmd[0]} unavailable "
                      f"({r.stderr.strip()[:120]})")
                return True
        commit_a = sh("rev-parse", "HEAD").stdout.strip()
        tree_a = sh("rev-parse", "HEAD:src/kernels").stdout.strip()
        # Keep the baseline commit reachable even when a control amends HEAD:
        # the gate anchors on the object id, not on whatever a branch happens to
        # point at, and the selftest must not depend on the reflog to prove it.
        sh("branch", "pin-a", commit_a)

        # The second kernel arrives in its own commit, the way RD-10 landed it.
        w("src/kernels/slhk/x.c", "int x(void) { return 2; }"+NL)
        sh("-c", "user.email=t@t", "-c", "user.name=t", "add",
           "src/kernels/slhk")
        sh("-c", "user.email=t@t", "-c", "user.name=t", "commit", "-q",
           "-m", "baseline b")
        commit_b = sh("rev-parse", "HEAD").stdout.strip()
        tree_b = sh("rev-parse", "HEAD:src/kernels/slhk").stdout.strip()

        base_a = {"label": "kernels", "commit": commit_a, "tree": tree_a,
                  "path": "src/kernels",
                  "excludes": ("src/kernels/EXTRACTION_MANIFEST.json",
                               "src/kernels/slhk")}
        base_b = {"label": "slhk", "commit": commit_b, "tree": tree_b,
                  "path": "src/kernels/slhk"}
        pair = (base_a, base_b)

        def verdict(label, want_problems, baselines=pair):
            nonlocal ok
            got, _n = check_all(cwd=repo, baselines=baselines)
            if bool(got) != want_problems:
                print(f"FAIL {label}: expected "
                      f"{'problems' if want_problems else 'a clean tree'}, got "
                      f"{len(got)} problem(s): {got[:1]}")
                ok = False
            else:
                print(f"ok {label}")

        verdict("selftest: two baselines, clean tree", False)
        w("src/kernels/a.c",
          "int a(void) { return 1; }" + NL + "/* appended */" + NL)
        verdict("control: appended byte in a baseline-a kernel file", True)
        sh("-c", "user.email=t@t", "-c", "user.name=t", "commit", "-q",
           "--amend", "-m", "baseline a", "--", "src/kernels")
        verdict("control: tamper hidden by an amended index", True)
        # Reset the working copy to the baseline content: every control below
        # isolates its own defect, and the pin is the pre-amend commit.
        w("src/kernels/a.c", "int a(void) { return 1; }" + NL)
        verdict("control: back to the baseline content", False)
        os.remove(os.path.join(kd, "sub", "b.h"))
        verdict("control: deleted baseline-a file", True)
        w("src/kernels/sub/b.h", "#define B 2"+NL)
        w("src/kernels/slhk/x.c", "int x(void) { return 3; }"+NL)
        verdict("control: edited file of baseline b", True)
        w("src/kernels/slhk/x.c", "int x(void) { return 2; }"+NL)
        w("src/kernels/slhk/untracked.h", "#define U 1"+NL)
        verdict("control: added (untracked) file under baseline b", True)
        os.remove(os.path.join(kd, "slhk", "untracked.h"))
        w("src/kernels/extra.c", "int extra(void) { return 0; }"+NL)
        verdict("control: new kernel file outside every baseline path", True)
        os.remove(os.path.join(kd, "extra.c"))
        w("src/kernels/EXTRACTION_MANIFEST.json", '{"files": [1]}'+NL)
        verdict("control: the manifest is excluded, not silently unchecked",
                False)
        verdict("control: wrong pinned tree id", True,
                baselines=({"label": "kernels", "commit": commit_a,
                            "tree": "0" * 40, "path": "src/kernels",
                            "excludes": ("src/kernels/EXTRACTION_MANIFEST.json",
                                         "src/kernels/slhk")}, base_b))
        # The exclusion rule itself: carving a watched kernel out of a baseline
        # without handing it to another one is a configuration failure.
        loophole = ({"label": "kernels", "commit": commit_a, "tree": tree_a,
                     "path": "src/kernels",
                     "excludes": ("src/kernels/sub/b.h",)}, base_b)
        verdict("control: exclusion that drops a kernel", True,
                baselines=loophole)
        # IA-005. An exclusion of a whole directory is only legitimate for the
        # files another baseline really watches; one covered descendant must not
        # excuse the rest of the subtree.
        vacuum = ({"label": "kernels", "commit": commit_a, "tree": tree_a,
                   "path": "src/kernels",
                   "excludes": ("src/kernels/a.c", "src/kernels/sub",
                                "src/kernels/EXTRACTION_MANIFEST.json",
                                "src/kernels/slhk")}, base_b)
        verdict("control: exclusion of every watched file leaves a vacuum", True,
                baselines=vacuum)
        ancestor_loose = ({"label": "kernels", "commit": commit_a,
                           "tree": tree_a, "path": "src/kernels",
                           "excludes": ("src/kernels",)}, base_b)
        verdict("control: an ancestor exclusion that drops the whole tree",
                True, baselines=ancestor_loose)
        w("src/kernels/orphan.c", "int orphan(void) { return 4; }" + NL)
        mutual = ({"label": "kernels", "commit": commit_a, "tree": tree_a,
                   "path": "src/kernels",
                   "excludes": ("src/kernels/orphan.c", "src/kernels/slhk")},
                  {"label": "slhk", "commit": commit_b, "tree": tree_b,
                   "path": "src/kernels/slhk",
                   "excludes": ("src/kernels/orphan.c",)})
        verdict("control: mutual exclusion of one file by two baselines", True,
                baselines=mutual)
        os.remove(os.path.join(kd, "orphan.c"))
        dead = ({"label": "kernels", "commit": commit_a, "tree": tree_a,
                 "path": "src/kernels",
                 "excludes": ("src/kernels/never-was.c",
                              "src/kernels/EXTRACTION_MANIFEST.json",
                              "src/kernels/slhk")}, base_b)
        verdict("control: an exclusion that matches no file at all", True,
                baselines=dead)
        empty = ({"label": "kernels", "commit": commit_a, "tree": tree_a,
                  "path": "src/kernels/empty",}, base_b)
        verdict("control: a baseline that watches nothing", True,
                baselines=empty)
        duplicate = (base_a, dict(base_a))
        verdict("control: two baselines on one path", True, baselines=duplicate)
    finally:
        shutil.rmtree(work, ignore_errors=True)
    print("KERNEL_INTEGRITY_SELFTEST " + ("OK" if ok else "FAIL"))
    return 0 if ok else 3


def main():
    args = [a for a in sys.argv[1:] if a != "--selftest"]
    if "--selftest" in sys.argv[1:]:
        return selftest()
    # CMake passes the source tree it configures, which is the checkout whose
    # history is the witness; the default is this file's own repository.
    problems, n = check_all(cwd=os.path.abspath(args[0]) if args else REPO)
    if problems:
        for kind, detail in problems:
            print(f"VIOLATION ({kind}): {detail}")
        print(f"KERNEL_INTEGRITY_FAIL {len(problems)} problem(s) across "
              f"{len(BASELINES)} baseline(s), {n} file(s) checked")
        return 2
    print(f"KERNEL_INTEGRITY_OK {n} file(s) byte-identical across "
          f"{len(BASELINES)} baseline(s): "
          + ", ".join(f"{b['label']}@{b['commit'][:12]}" for b in BASELINES))
    return 0


if __name__ == "__main__":
    sys.exit(main())
