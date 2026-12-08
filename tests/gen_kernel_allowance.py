"""Re-derive tests/PQ_KERNEL_ASM_ALLOWANCE.json from a real build tree.

Run:  python tests/gen_kernel_allowance.py <build-dir> [--write]

The allowance file is the record of which inline-assembler regions of the
imported PQ kernels the owner permitted on 2026-12-06 (the refinement of D-5 and
D-8). It is not an input to be edited: each entry is the digest of region text
that this script reads out of the preprocessed view of an actual compile, using
the same functions tests/check_portability.py applies at gate time. Nothing here
is hand-written, because an entry whose digest does not come from a real run
would be a claim the gate cannot reproduce.

Permission to widen the permitted set is an owner decision. Editing a kernel is
not a way to get it: check_kernel_integrity.py compares src/kernels/** against
baseline 1efa11b and FAILS on any deviation, and if a kernel byte did change,
this script would refuse to cover it, because the file hash an entry is bound to
would no longer match the tree.

Without --write the file is left alone and the difference against it is printed,
so a run against an unmodified checkout is a check, not a change.
"""
import collections
import hashlib
import json
import os
import shutil
import sys
import tempfile

HERE = os.path.abspath(os.path.dirname(__file__))
REPO = os.path.abspath(os.path.join(HERE, ".."))
sys.path.insert(0, HERE)

import check_portability as cp  # noqa: E402

POLICY = (
    "Owner decision of 2026-12-06, refinement of D-5 and D-8: the original "
    "scalar inline assembler of the imported PQ kernels is permitted within the "
    "baseline instruction set of the target architecture. The kernels themselves "
    "are not to be modified, the portable fallback is not to be forced with "
    "__FILC__, and hardware computational backends and runtime CPU dispatch "
    "remain forbidden. Permission is granted per region, bound to the digest of "
    "the file the region lives in and to the digest of the region text; there is "
    "no directory-wide exemption."
)


def collect(build_dir):
    """Return {(rel path): {digest: region record}} replayed from build_dir.

    The second return value is (units, failed, malformed): the replay has to be
    complete, because a derivation that silently dropped units would otherwise
    be printed as a pin mismatch and --write would shrink the permitted set from
    an incomplete observation.
    """
    entries = cp.read_commands(build_dir)
    if entries is None:
        return None, (0, 0, 0)
    if not isinstance(entries, list):
        return None, (0, 0, 1)
    malformed = sum(1 for e in entries
                    if not isinstance(e, dict) or not e.get("file"))
    entries = [e for e in entries if isinstance(e, dict) and e.get("file")]
    work = tempfile.mkdtemp(prefix="allow-")
    sites = {}
    units = 0
    failed = 0
    try:
        for i, entry in enumerate(entries):
            src = entry["file"]
            cmd = cp.preprocess_flags(cp.compile_argv(entry))
            out = os.path.join(work, "u%d.i" % i)
            res = cp.run(cmd + [src, "-o", out],
                         cwd=entry.get("directory") or REPO)
            if res.returncode != 0 or not os.path.isfile(out):
                failed += 1
                continue
            with open(out, encoding="utf-8", errors="replace") as f:
                rows, _seen = cp.active_lines(f.read(), src, [REPO, build_dir])
            units += 1
            for rel, ln, tmpl in cp.kernel_asm_sites(rows):
                sites.setdefault(rel, set()).add((ln, tmpl))
            os.remove(out)
    finally:
        shutil.rmtree(work, ignore_errors=True)

    files = {}
    for rel in sorted(sites):
        regions = collections.defaultdict(
            lambda: {"count": 0, "lines": [], "template": ""})
        for ln, tmpl in sorted(sites[rel]):
            rec = regions[cp.digest(tmpl)]
            rec["count"] += 1
            rec["lines"].append(ln)
            rec["template"] = tmpl
        out_regions = []
        for digest, rec in sorted(regions.items()):
            mn, why = cp.region_shape(rec["template"])
            out_regions.append({
                "digest": digest,
                "count": rec["count"],
                "source_lines": rec["lines"][:4] +
                                (["..."] if len(rec["lines"]) > 4 else []),
                "template": rec["template"][:200],
                "mnemonics": sorted(set(mn)),
                "scalar": why is None,
                "shape_note": why,
            })
        with open(os.path.join(REPO, rel.replace("/", os.sep)), "rb") as f:
            data = f.read()
        files[rel] = {
            "sha256": hashlib.sha256(data).hexdigest(),
            "bytes": len(data),
            "regions": out_regions,
        }
    return files, (units, failed, malformed)


def document(files, units, build_dir):
    # totals.regions is the site count with multiplicity, which is what
    # check_portability.py's self-consistency control sums the per-region
    # "count" fields against; the distinct-digest count is a different number and
    # only useful for reading the log.
    sites = sum(r["count"] for v in files.values() for r in v["regions"])
    return {
        "policy": POLICY,
        "generated_by": "python tests/gen_kernel_allowance.py %s --write"
                        % os.path.basename(build_dir),
        "baseline_commit": cp.KERNEL_BASELINE,
        "units_replayed": units,
        "totals": {"files": len(files), "regions": sites},
        "files": files,
    }


def main():
    args = [a for a in sys.argv[1:] if a != "--write"]
    write = "--write" in sys.argv[1:]
    if len(args) != 1:
        print("usage: python tests/gen_kernel_allowance.py <build-dir> [--write]")
        return 2
    build_dir = os.path.abspath(args[0])
    out_path = os.path.join(HERE, "PQ_KERNEL_ASM_ALLOWANCE.json")

    files, (units, failed, malformed) = collect(build_dir)
    if files is None:
        print("no compile database in %s (configure with "
              "CMAKE_EXPORT_COMPILE_COMMANDS=ON)" % build_dir)
        return 2

    # IA-012 (addendum). The dry run is evidence only if it really replayed the
    # configuration: zero units, dropped compilations or unusable records mean
    # the derivation saw less than the pin describes, which must not be printed
    # as a match and must never be written.
    if units == 0 or failed or malformed:
        print("ALLOWANCE_INCOMPLETE  %d unit(s) replayed, %d preprocess "
              "failure(s), %d unusable record(s) under %s; a partial replay "
              "yields no match verdict and no --write"
              % (units, failed, malformed, build_dir))
        return 2

    doc = document(files, units, build_dir)
    non_scalar = [(rel, r["template"], r["shape_note"])
                  for rel, v in files.items() for r in v["regions"]
                  if not r["scalar"]]

    with open(out_path, encoding="utf-8") as f:
        current = json.load(f)
    same = (current.get("files", {}) == files
            and current.get("totals") == doc["totals"]
            and current.get("baseline_commit") == doc["baseline_commit"])
    total = doc["totals"]["regions"]
    distinct = sum(len(v["regions"]) for v in files.values())
    print("units replayed %d, kernel files with active assembler %d, "
          "region sites %d in %d distinct region text(s)"
          % (units, len(files), total, distinct))
    if same:
        print("DERIVED_MATCHES_PIN  %s reproduces tests/"
              "PQ_KERNEL_ASM_ALLOWANCE.json exactly" % os.path.basename(build_dir))
    else:
        print("DERIVED_DIFFERS_FROM_PIN  the tree no longer reproduces the "
              "permitted set; widening it needs an owner decision")
        for rel in sorted(set(files) ^ set(current.get("files", {}))):
            print("  file appears/disappears: %s" % rel)
        for rel in files:
            old = current.get("files", {}).get(rel, {}).get("regions", [])
            new = files[rel]["regions"]
            if [r["digest"] for r in old] != [r["digest"] for r in new]:
                print("  %s: pinned %d region digest(s), derived %d"
                      % (rel, len(old), len(new)))
            if current.get("files", {}).get(rel, {}).get("sha256") != \
                    files[rel]["sha256"]:
                print("  %s: file hash differs from the pin" % rel)
    if non_scalar:
        print("NOT SCALAR (%d region digest(s)):" % len(non_scalar))
        for rel, tmpl, why in non_scalar[:20]:
            print("  %s :: %s :: %s" % (rel, tmpl[:70], why))
        return 3

    if not write:
        print("dry run: %s untouched (pass --write to regenerate)" % out_path)
        return 0
    with open(out_path, "w", encoding="utf-8", newline="\n") as f:
        json.dump(doc, f, indent=1, ensure_ascii=False)
        f.write("\n")
    print("written %s (%d bytes)" % (out_path, os.path.getsize(out_path)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
