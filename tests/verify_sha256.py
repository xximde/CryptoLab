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

Usage: verify_sha256.py [repo-root] [p1-kernels-dir]
"""
import hashlib
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_REPO = os.path.dirname(HERE)
MANIFEST = "src/kernels/EXTRACTION_MANIFEST.json"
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


def main():
    repo = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else DEFAULT_REPO
    p1_src = (sys.argv[2] if len(sys.argv) > 2
              else os.environ.get("CRYPTOLAB_P1_KERNELS"))
    manifest = os.path.join(repo, MANIFEST)
    src_tree = os.path.join(repo, "src", "kernels")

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

    print(f"checked {checked} original repo files + {len(patched)} patched files, "
          f"{cross} P1 source files cross-checked, mismatches: {bad}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
