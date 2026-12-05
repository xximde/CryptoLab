"""Verify SHA-256 of every transferred kernel file.

The extraction manifest plus an ordered chain of patch manifests are
checked:

1. EXTRACTION_MANIFEST.json (original P2 transfer, untouched): every file it
   lists must still hash to sha256_production -- except files carrying an
   approved kernel patch, which are skipped here (their pre-patch hashes
   remain pinned by the patch manifests below).

2. Patch manifests, in application order (currently RNG_ERROR_PATCH.json =
   P2.1 RNG error propagation, then SECRET_SCRUB_PATCH.json = P5.1 secret
   scrubbing, then EXTENDED_SCRUB_PATCH.json = P5.2 nested translation-unit
   scrubbing): for every patched file the recorded original_sha256 must
   match the expected hash at that point of the chain (provenance), and the
   file on disk must hash to the patched_sha256 of the LAST manifest that
   touches it.

If an optional P1 extraction source directory is provided (second argument
or the CRYPTOLAB_P1_KERNELS environment variable), every still-original file
is also cross-checked against the live source there; without it the P1
cross-check is skipped and reported as such. No absolute paths are baked
into this script.

3. Test-only oracle imports (owner decision D-3, RD-1): each manifest below
   ``tests/oracle/`` pins the files of an upstream used only as a differential
   reference. An edited oracle is no longer independent, so the same byte-
   identity rule applies to it, together with the requirement that the licence
   text travels with the import.

Usage: verify_sha256.py [repo-root] [p1-kernels-dir]
"""
import glob
import hashlib
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_REPO = os.path.dirname(HERE)
MANIFEST = "src/kernels/EXTRACTION_MANIFEST.json"
ORACLE_MANIFESTS = ["tests/oracle/monocypher/ORACLE_MANIFEST.json"]
PATCH_MANIFESTS = [
    "src/kernels/sntrup1277/RNG_ERROR_PATCH.json",
    "src/kernels/sntrup1277/SECRET_SCRUB_PATCH.json",
    "src/kernels/sntrup1277/EXTENDED_SCRUB_PATCH.json",
]
MARKER = "src/kernels/"


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def manifest_rel_path(production_path):
    i = production_path.find(MARKER)
    if i < 0:
        return None
    return production_path[i + len(MARKER):].replace("\\", "/")


def verify_oracles(repo):
    """Byte identity of every test-only oracle import (D-3, RD-1).

    The oracle is an independent reference only while it is the upstream code:
    a local edit that makes both sides agree proves nothing. So the import is
    pinned the same way the kernel extraction is -- sha256 and byte count per
    file, the licence text included -- and a missing manifest is a failure
    rather than a skipped rule. Every directory below tests/oracle/ is picked
    up, so a second oracle cannot arrive without being checked.

    Returns (problems, files_checked)."""
    bad = 0
    checked = 0
    found = sorted(glob.glob(os.path.join(repo, "tests", "oracle", "*",
                                          "ORACLE_MANIFEST.json")))
    required = os.path.join(repo, *ORACLE_MANIFESTS[0].split("/"))
    if required not in found:
        print("MISSING ORACLE MANIFEST", ORACLE_MANIFESTS[0])
        return 1, 0
    for mpath in found:
        rel_manifest = os.path.relpath(mpath, repo).replace(os.sep, "/")
        try:
            with open(mpath, encoding="utf-8") as f:
                manifest = json.load(f)
        except (OSError, ValueError) as exc:
            print("UNREADABLE ORACLE MANIFEST", rel_manifest, exc)
            bad += 1
            continue
        if manifest.get("scope") != "test-only":
            print("ORACLE SCOPE is not test-only:", rel_manifest)
            bad += 1
        files = manifest.get("import", {}).get("files", [])
        if not files:
            print("ORACLE MANIFEST LISTS NO FILES", rel_manifest)
            bad += 1
        licence = [e for e in files if os.path.splitext(
            os.path.basename(e.get("path", "")))[0].lower()
            in ("licence", "license", "copying", "copying.txt")]
        if not licence:
            print("ORACLE MANIFEST RECORDS NO LICENCE FILE", rel_manifest)
            bad += 1
        for entry in files:
            name = entry.get("path", "")
            path = os.path.join(os.path.dirname(mpath),
                                name.replace("/", os.sep))
            if not os.path.isfile(path):
                print("ORACLE FILE MISSING", name, "under", rel_manifest)
                bad += 1
                continue
            checked += 1
            digest = sha256(path)
            if digest != entry.get("sha256"):
                print("ORACLE HASH MISMATCH", name, "under", rel_manifest)
                bad += 1
                continue
            size = entry.get("bytes")
            if size is not None and os.path.getsize(path) != size:
                print("ORACLE SIZE MISMATCH", name, "under", rel_manifest)
                bad += 1
    return bad, checked


def main():
    repo = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else DEFAULT_REPO
    p1_src = (sys.argv[2] if len(sys.argv) > 2
              else os.environ.get("CRYPTOLAB_P1_KERNELS"))
    manifest = os.path.join(repo, MANIFEST)
    src_tree = os.path.join(repo, "src", "kernels")

    # An absent kernel manifest is a broken tree, not a pass. Without this
    # guard the script died through an unhandled json.load traceback, which is
    # a nonzero exit but reports nothing about what is missing.
    if not os.path.isfile(manifest):
        print("MISSING", MANIFEST)
        return 1
    m = json.load(open(manifest, encoding="utf-8"))

    orig = {manifest_rel_path(e["production_path"]): e for e in m["files"]}
    if None in orig:
        print("UNEXPECTED PATH in extraction manifest")
        return 1

    # Patch chain: expected[rel] tracks the hash each file must have had
    # when the next patch touched it; the last manifest to touch a file
    # fixes what must be on disk now.
    expected = {rel: e["sha256_production"] for rel, e in orig.items()}
    patched = {}
    bad = 0
    for pm_rel in PATCH_MANIFESTS:
        patch = json.load(open(os.path.join(repo, pm_rel), encoding="utf-8"))
        for f in patch["files"]:
            rel = "sntrup1277/" + f["path"].replace("\\", "/")
            if rel not in orig:
                print("PATCHED FILE NOT IN EXTRACTION MANIFEST", rel)
                bad += 1
                continue
            if f["original_sha256"] != expected[rel]:
                print("PATCH PROVENANCE MISMATCH (original_sha256)", rel,
                      "in", pm_rel)
                bad += 1
            expected[rel] = f["patched_sha256"]
            patched[rel] = f

    for rel in patched:
        repo_path = os.path.join(src_tree, rel)
        if not os.path.isfile(repo_path):
            print("MISSING", repo_path)
            bad += 1
            continue
        if sha256(repo_path) != expected[rel]:
            print("PATCHED HASH MISMATCH", repo_path)
            bad += 1

    checked = 0
    for rel, e in orig.items():
        if rel in patched:
            continue
        repo_path = os.path.join(src_tree, rel)
        if not os.path.isfile(repo_path):
            print("MISSING", repo_path)
            bad += 1
            continue
        checked += 1
        if sha256(repo_path) != e["sha256_production"]:
            print("HASH MISMATCH", repo_path)
            bad += 1
        if e["sha256_final"] != e["sha256_production"]:
            print("FINAL != PRODUCTION", e["final_path"])
            bad += 1

    cross = 0
    if p1_src and os.path.isdir(p1_src):
        for rel, e in orig.items():
            if rel in patched:
                continue
            p = os.path.join(p1_src, rel.replace("/", os.sep))
            if os.path.isfile(p):
                cross += 1
                if sha256(p) != e["sha256_production"]:
                    print("P1 SOURCE DRIFT", p)
                    bad += 1
    else:
        print("P1 cross-check skipped (no P1 kernels dir provided via "
              "argument or CRYPTOLAB_P1_KERNELS)")

    oracle_bad, oracle_checked = verify_oracles(repo)
    bad += oracle_bad

    print(f"checked {checked} original repo files + {len(patched)} patched files, "
          f"{cross} P1 source files cross-checked, "
          f"{oracle_checked} test-only oracle files verified, "
          f"mismatches: {bad}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
