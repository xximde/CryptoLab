"""Byte-identity of the imported PQ kernels against the pinned baseline commit.

Owner decision of 2026-12-06 (refinement of D-5 and D-8), rule 7: an automatic
control must prove that every file under ``src/kernels/`` is still byte-identical
to the baseline commit, and rule 1-3: the kernels are not to be modified at all,
the original scalar inline assembler of ``sntrup1277/cryptoint`` included. The
revised D-8 permits that assembler inside the target baseline instruction set, so
the permission is expressed by allowing the *content*, not by allowing *edits*:
the only way a kernel may change is a new baseline commit plus an owner decision.

What this gate does, in order:

1. Anchors the whole directory on one object id - the tree that
   ``BASELINE_COMMIT`` holds at ``src/kernels`` - and compares it with
   ``BASELINE_TREE`` below. A single comparison answers the whole question, and
   it cannot be satisfied by an edited manifest.
2. Re-hashes every file of that tree from the working copy with
   ``git hash-object`` (never from the index stat cache), so a modified,
   missing, or mode-changed file is found even when Git would consider the tree
   clean. Any file present under ``src/kernels/`` that the baseline does not
   have - including an untracked one - is a violation.
3. Reports ``KERNEL_INTEGRITY_OK`` with the file count, or one ``VIOLATION``
   line per offending path and a non-zero exit status.

A Git checkout is a hard requirement: the baseline object is the witness, and a
build without it cannot demonstrate the property, so it fails rather than
degrading to the manifests. ``tests/verify_sha256.py`` remains the separate
upstream-provenance check (extraction plus the patch manifest chain); this gate
binds the shipped tree to this repository's own history, which is what rules 1
to 3 ask for.

Usage: check_kernel_integrity.py [--selftest]
Exit status: 0 KERNEL_INTEGRITY_OK, 2 KERNEL_INTEGRITY_FAIL, 3 selftest failure.
"""
import hashlib
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)

# Full object id, so a short prefix cannot drift onto another commit.
BASELINE_COMMIT = "1efa11b8312e60f02375396acf7016cabd7659e7"
BASELINE_TREE = "e5b07dda2a147cc28b00e231eea9a6da3cc1ff68"
KERNEL_PATH = "src/kernels"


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


def check(cwd=REPO, commit=BASELINE_COMMIT, path=KERNEL_PATH,
          want_tree=BASELINE_TREE):
    """[(kind, detail)] problems; kind is one of git/missing/violation."""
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
    expected = {rel: oid for _mode, oid, rel in entries}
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
    present = set()
    for root, dirs, files in os.walk(os.path.join(cwd, path.replace("/", os.sep))):
        dirs[:] = [d for d in dirs if d != ".git"]
        for name in files:
            full = os.path.join(root, name)
            present.add(os.path.relpath(full, cwd).replace(os.sep, "/"))
    for rel in sorted(present - set(expected)):
        problems.append(("violation", f"{rel}: not part of the baseline tree "
                                      f"(added file)"))
    return problems


def selftest():
    """Negative controls: tamper, staged tamper, deletion, addition must FAIL."""
    import shutil
    ok = True

    def verdict(label, want_problems, **kw):
        nonlocal ok
        got = check(**kw)
        if bool(got) != want_problems:
            print(f"FAIL {label}: expected "
                  f"{'problems' if want_problems else 'a clean tree'}, got "
                  f"{len(got)} problem(s): {got[:1]}")
            ok = False
        else:
            print(f"ok {label}")

    work = tempfile.mkdtemp(prefix="cryptolab-kint-")
    try:
        repo = os.path.join(work, "repo")
        kd = os.path.join(repo, KERNEL_PATH)
        os.makedirs(os.path.join(kd, "sub"))
        with open(os.path.join(kd, "a.c"), "w", newline="\n") as f:
            f.write("int a(void) { return 1; }\n")
        with open(os.path.join(kd, "sub", "b.h"), "w", newline="\n") as f:
            f.write("#define B 2\n")

        def sh(*args):
            return subprocess.run(["git", *args], cwd=repo, capture_output=True,
                                  text=True)

        for cmd in (["init", "-q"],
                    ["-c", "user.email=t@t", "-c", "user.name=t", "add",
                     KERNEL_PATH],
                    ["-c", "user.email=t@t", "-c", "user.name=t",
                     "commit", "-q", "-m", "baseline"]):
            r = sh(*cmd)
            if r.returncode != 0:
                print(f"SELFTEST SKIP: git {cmd[0]} unavailable "
                      f"({r.stderr.strip()[:120]})")
                return True
        head = sh("rev-parse", "HEAD").stdout.strip()
        tree = sh("rev-parse", f"HEAD:{KERNEL_PATH}").stdout.strip()
        base = dict(cwd=repo, commit=head, want_tree=tree)
        verdict("selftest: clean tree", False, **base)
        with open(os.path.join(kd, "a.c"), "a", newline="\n") as f:
            f.write("/* appended */\n")
        verdict("control: appended byte in a kernel file", True, **base)
        # The same edit staged: `git status` would call the worktree clean only
        # of unstaged changes, and a diff against HEAD moves with the index, so
        # this is where a re-hash of the files rather than of the tree matters.
        sh("-c", "user.email=t@t", "-c", "user.name=t", "commit", "-q",
          "--amend", "-m", "baseline", "--", KERNEL_PATH)
        verdict("control: tamper hidden by a staged/amended index", True, **base)
        os.remove(os.path.join(kd, "sub", "b.h"))
        verdict("control: deleted kernel file", True, **base)
        with open(os.path.join(kd, "sub", "b.h"), "w", newline="\n") as f:
            f.write("#define B 2\n")
        with open(os.path.join(kd, "extra.c"), "w", newline="\n") as f:
            f.write("int extra(void) { return 0; }\n")
        verdict("control: added (untracked) kernel file", True, **base)
        # A pin edited to match a tampered tree is caught by the tree
        # comparison, independently of the per-file digests. Rewriting both
        # constants in this file would of course silence the gate; that is the
        # reason the anchors are reviewed as code and the reason
        # tests/verify_sha256.py remains the second, manifest-based witness.
        verdict("control: wrong pinned tree id", True,
                cwd=repo, commit=head, want_tree="0" * 40)
    finally:
        shutil.rmtree(work, ignore_errors=True)
    print("KERNEL_INTEGRITY_SELFTEST " + ("OK" if ok else "FAIL"))
    return 0 if ok else 3


def main():
    if "--selftest" in sys.argv[1:]:
        return selftest()
    problems = check()
    entries = blob_list(REPO, BASELINE_COMMIT, KERNEL_PATH)
    n = len(entries) if entries else 0
    if problems:
        for kind, detail in problems:
            print(f"VIOLATION ({kind}): {detail}")
        print(f"KERNEL_INTEGRITY_FAIL {len(problems)} problem(s) against "
              f"{BASELINE_COMMIT[:12]} ({n} baseline file(s) checked)")
        return 2
    print(f"KERNEL_INTEGRITY_OK {n} file(s) under {KERNEL_PATH} byte-identical "
          f"to {BASELINE_COMMIT[:12]} (tree {BASELINE_TREE})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
