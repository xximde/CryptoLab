#!/usr/bin/env python3
"""Re-verify the provenance of the imported PQ kernels against upstream trees.

This is the reproducible half of audits/KERNEL-PROVENANCE-CLOSURE-2026-12-08.md.
Every file shipped under src/kernels/<kernel> is compared with the extracted
upstream tree(s) it claims to come from, and classified:

  exact      same SHA-256 as some upstream file;
  eol-only   same bytes after CRLF->LF (the ML-KEM case; see the report);
  derived    no upstream match, but the path is CryptoLab's own record, its own
             glue, a tool-generated upstream header, or one of the nine files
             named by the sntrup1277 patch manifests;
  FINDING    anything else — printed, and the exit status is non-zero.

Fetch and extract the reference trees first (nothing here enters the repo):

    curl -sSL -o mlkem.tar.gz https://github.com/pq-code-package/mlkem-native/archive/refs/tags/v2.0.0.tar.gz
    curl -sSL -o mldsa.tar.gz https://github.com/pq-code-package/mldsa-native/archive/refs/tags/v2.0.0.tar.gz
    curl -sSL -o nip.tar.gz    https://libntruprime.cr.yp.to/libntruprime-20260717.tar.gz
    curl -sSL -o ref.tar.gz    https://ntruprime.cr.yp.to/nist/ntruprime-20201007.tar.gz
    sha256sum mldsa.tar.gz nip.tar.gz ref.tar.gz   # compare with the report pins
    for t in mlkem mldsa nip ref; do tar -xzf $t.tar.gz; done
    git init slh && cd slh && git remote add origin https://github.com/pq-code-package/slhdsa-c
    git fetch --depth 1 origin dbfe42e6b0268ba31d568166550ee5bffa3be67d

Then, from the directory holding the extracted trees:

    python <repo>/audits/kernel-provenance-2026-12-08/verify_provenance.py \
        --mlkem mlkem-native-2.0.0 --mldsa mldsa-native-2.0.0 \
        --nip libntruprime-20260717 \
        --ref ntruprime-20201007/Reference_Implementation/kem/sntrup1277 \
        --slh slh

The SLH reference is a git directory, read through `git archive` with
core.autocrlf=false, not a working checkout: both a checkout and a plain archive
apply the host's end-of-line config (core.autocrlf=true is the Git-for-Windows
system default) and would report 13/13 eol-only for a kernel whose shipped bytes
are exact. `dbfe42e` is on no branch or tag, so
`git fetch --depth 1 origin <sha>` is the route to it.

A kernel whose reference tree is missing is reported SKIPPED and the run fails:
an unverified pin must not read as a pass.
"""
import argparse
import hashlib
import io
import os
import subprocess
import sys
import tarfile
import tempfile

# Paths inside a kernel directory that legitimately have no upstream twin:
# CryptoLab's own records and glue, upstream-generated headers, and the files
# named by the patch manifests. A prefix ending in "/" matches a subtree.
DERIVED = {
    "mldsa87": ("SECURITY_CLASSIFICATION.md",),
    "sntrup1277": (
        "src-libntruprime/c0/",              # produced by upstream's autogen
        "src-libntruprime/glue/",            # CryptoLab adapter code
        "adapter-nip.c",
        "LICENSE",                         # CryptoLab's own attribution text
        "EXTENDED_SCRUB_PATCH.json",
        "RNG_ERROR_PATCH.json",
        "SECRET_SCRUB_PATCH.json",
        "src-libntruprime/crypto_core/inv3sntrup1277/bits64/recip.c",
        "src-libntruprime/crypto_core/invsntrup1277/portable/recip.c",
        "src-libntruprime/crypto_core/mult3sntrup1277/compact/mult.c",
        "src-libntruprime/crypto_core/multsntrup1277/compact/mult.c",
        "src-libntruprime/crypto_core/scale3sntrup1277/ref/core.c",
        "src-libntruprime/crypto_encode/1277x2627round/ref/encode.c",
        "src-libntruprime/crypto_hash/sha512/ref/hash.c",
        "src-libntruprime/crypto_hashblocks/sha512/compact/blocks.c",
        "src-libntruprime/crypto_kem/sntrup1277/factored/kem.c",
    ),
}


def sha(data):
    return hashlib.sha256(data).hexdigest()


def lf(data):
    return data.replace(b"\r\n", b"\n")


def index(roots):
    """(digest -> paths, normalised digest -> paths) over several trees."""
    by_dig, by_norm = {}, {}
    for root in roots:
        for dirpath, dirnames, filenames in os.walk(root):
            dirnames[:] = [d for d in dirnames if d != ".git"]
            for name in filenames:
                path = os.path.join(dirpath, name)
                try:
                    data = open(path, "rb").read()
                except OSError:
                    continue
                rel = os.path.relpath(path, root).replace("\\", "/")
                by_dig.setdefault(sha(data), []).append(rel)
                by_norm.setdefault(sha(lf(data)), []).append(rel)
    return by_dig, by_norm


def is_derived(kernel, rel):
    for entry in DERIVED.get(kernel, ()):
        if rel == entry or (entry.endswith("/") and rel.startswith(entry)):
            return True
    return False


def compare(kernel, ours, roots, missing):
    if not os.path.isdir(ours):
        print("%-11s SKIPPED: kernel dir %s is not here" % (kernel, ours))
        return 1
    if missing:
        print("%-11s SKIPPED: no upstream tree (%s)" % (kernel, ", ".join(missing)))
        return 1
    by_dig, by_norm = index(roots)
    counts = {"exact": 0, "eol": 0, "derived": 0, "finding": 0}
    for dirpath, _, filenames in os.walk(ours):
        for name in sorted(filenames):
            path = os.path.join(dirpath, name)
            rel = os.path.relpath(path, ours).replace("\\", "/")
            data = open(path, "rb").read()
            if sha(data) in by_dig:
                counts["exact"] += 1
            elif sha(lf(data)) in by_norm:
                counts["eol"] += 1
                print("  %-11s eol-only  %s" % (kernel, rel))
            elif is_derived(kernel, rel):
                counts["derived"] += 1
                print("  %-11s derived   %s" % (kernel, rel))
            else:
                counts["finding"] += 1
                print("  %-11s FINDING   %s (%d bytes, no upstream match)"
                      % (kernel, rel, len(data)))
    print("%-11s exact=%d eol-only=%d derived=%d findings=%d"
          % (kernel, counts["exact"], counts["eol"], counts["derived"],
             counts["finding"]))
    return 1 if counts["finding"] else 0


def git_archive_tree(ref_dir, commit, dest):
    """Materialise upstream blobs with `git archive`. `core.autocrlf=false` is
    part of the command, not a courtesy: archive applies end-of-line conversion
    like a checkout does, and on a host whose system config sets
    core.autocrlf=true (the Git-for-Windows default) it would hand back CRLF
    bytes for files upstream stores with LF."""
    p = subprocess.run(["git", "-C", ref_dir, "-c", "core.autocrlf=false",
                        "archive", "--format=tar", commit], capture_output=True)
    if p.returncode:
        print("  git archive failed in %s: %s"
              % (ref_dir, p.stderr.decode("utf-8", "replace").strip()[:200]))
        return False
    with tarfile.open(fileobj=io.BytesIO(p.stdout)) as tf:
        tf.extractall(dest, filter="data")
    return True


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--repo", default=os.path.abspath(
        os.path.join(os.path.dirname(__file__), "..", "..")))
    ap.add_argument("--mlkem", required=True)
    ap.add_argument("--mldsa", required=True)
    ap.add_argument("--nip", required=True)
    ap.add_argument("--ref", required=True)
    ap.add_argument("--slh", required=True,
                    help="git directory holding the slhdsa-c commit")
    ap.add_argument("--slh-commit", default="dbfe42e6b0268ba31d568166550ee5bffa3be67d")
    args = ap.parse_args()

    kernels = os.path.join(args.repo, "src", "kernels")
    rc = 0
    plan = [
        ("mlkem1024", os.path.join(kernels, "mlkem1024"), [args.mlkem]),
        ("mldsa87", os.path.join(kernels, "mldsa87"), [args.mldsa]),
        ("sntrup1277", os.path.join(kernels, "sntrup1277"), [args.nip, args.ref]),
    ]
    for kernel, ours, roots in plan:
        missing = [r for r in roots if not os.path.isdir(r)]
        rc |= compare(kernel, ours, roots, missing)

    # SLH-DSA: the reference is a pinned commit with no tag, so it arrives as a
    # git directory rather than an archive.
    ours = os.path.join(kernels, "slh-dsa-sha2-256f", "slhdsa-c")
    with tempfile.TemporaryDirectory(prefix="cryptolab-slh-ref-") as tmp:
        ok = os.path.isdir(args.slh) and git_archive_tree(args.slh, args.slh_commit, tmp)
        rc |= compare("slh-dsa-sha2-256f", ours, [tmp], [] if ok else [args.slh])
    if rc:
        print("RESULT: FAILED")
    else:
        print("RESULT: every shipped kernel file is exact, eol-only or a recorded"
              " derived/patched path")
    return rc


if __name__ == "__main__":
    sys.exit(main())
