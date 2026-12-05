"""Verify every Foundation upstream manifest and the code it pins.

For each src/foundation/upstream/<component>/FOUNDATION_MANIFEST.json:

1. Schema (owner decisions D-0, D-7, D-8). Required fields must be present and
   every allocating component must document the allocation contract:
   alloc_policy, oom_channel, ownership, lifecycle, freeing,
   partial_init_handling, secret_scrubbing, resource_limits.
2. Byte identity. status "identical" files must hash to the same digest
   recorded for upstream and for the repository copy. status "patched" files
   must hash to sha256_final on disk and carry a patch id plus a reason;
   sha256_upstream records the pre-patch provenance.
3. Completeness. Every regular file below the component directory (except the
   manifest itself) must be listed in the manifest, so an import can never add
   code that the manifest does not account for.
4. Portability (D-8). No assembly sources, inline assembler, compiler
   intrinsics, target attributes or CPU-feature dispatch may be imported;
   dynamic loading is rejected for the same reason the runtime gates reject it.

The script is path-based and absolute-path free. With --selftest it builds
temporary trees that violate each rule and proves the checks fail, which is the
negative control required for a new gate.

Usage: verify_foundation.py [repo-root] [--selftest]
"""
import hashlib
import json
import os
import re
import shutil
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_REPO = os.path.dirname(HERE)
UPSTREAM_ROOT = os.path.join("src", "foundation", "upstream")
MANIFEST_NAME = "FOUNDATION_MANIFEST.json"

REQUIRED_TOP = [
    "manifest_version", "component", "upstream", "revision", "license",
    "namespace_mechanism", "portability", "allocation", "files",
]
REQUIRED_ALLOC = [
    "alloc_policy", "oom_channel", "ownership", "lifecycle", "freeing",
    "partial_init_handling", "secret_scrubbing", "resource_limits",
]
FILE_FIELDS = ["path", "sha256_upstream", "sha256_final", "status"]

ASM_EXT = (".s", ".S", ".asm", ".sx", ".Sx")
C_EXT = (".c", ".h")

# D-8: portable reference C only. Each pattern is a family of hardware or
# dynamic-loading escape hatches that must never enter the shipped library.
BANNED = [
    (re.compile(rb"(^|[^\w$])__?asm__?\b", re.M), "inline assembler"),
    (re.compile(rb"#\s*include\s*[<\"](immintrin|x86intrin|[a-z0-9_]*mmintrin"
                 rb"|nmmintrin|tmmintrin|smmintrin|avx[a-z0-9_]*intrin"
                 rb"|intrin|arm_neon|arm_acle|altivec|vec|ia64intr)[.h>]", re.I),
     "hardware intrinsic header"),
    (re.compile(rb"__attribute__\s*\(\s*\(\s*target\b", re.I),
     "function target attribute"),
    (re.compile(rb"#\s*pragma\s+gcc\s+target\b", re.I), "pragma target"),
    (re.compile(rb"\b__builtin_cpu_(supports|init)\b", re.I),
     "runtime CPU dispatch"),
    (re.compile(rb"\b(dlopen|LoadLibrary[AW]?)\s*\(", re.I), "dynamic loading"),
    (re.compile(rb"\b(_MSC_VER|__ARM_NEON|__AVX2__|__AVX512[A-Z0-9_]*__|"
                rb"__SSE[0-9.]*__|__GFNI__|__VSX__|__wasm_simd128__)\b"),
     "hardware-specific macro"),
]


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def check_manifest(comp_dir, problems):
    """Verify one component; return (files_checked, patched, notes)."""
    mpath = os.path.join(comp_dir, MANIFEST_NAME)
    with open(mpath, encoding="utf-8") as f:
        m = json.load(f)
    label = os.path.basename(comp_dir)

    for key in REQUIRED_TOP:
        if key not in m:
            problems.append(f"{label}: missing field '{key}'")
    alloc = m.get("allocation", {})
    if isinstance(alloc, dict):
        for key in REQUIRED_ALLOC:
            if not str(alloc.get(key, "")).strip():
                problems.append(f"{label}: allocation.{key} missing or empty")
    else:
        problems.append(f"{label}: allocation must be an object")
    if m.get("component") not in (None, label):
        problems.append(f"{label}: component name does not match directory")
    if m.get("manifest_version") != 2:
        problems.append(f"{label}: manifest_version must be 2")

    listed = set()
    patched = 0
    for e in m.get("files", []):
        for key in FILE_FIELDS:
            if key not in e:
                problems.append(f"{label}: file entry missing '{key}'")
                break
        else:
            rel = str(e["path"]).replace("\\", "/")
            if rel.startswith("/") or ".." in rel.split("/"):
                problems.append(f"{label}: non-relative path '{rel}'")
                continue
            if rel in listed:
                problems.append(f"{label}: duplicate file entry '{rel}'")
                continue
            listed.add(rel)
            p = os.path.join(comp_dir, *rel.split("/"))
            if not os.path.isfile(p):
                problems.append(f"{label}: MISSING {rel}")
                continue
            status = e["status"]
            disk = sha256(p)
            if status == "identical":
                if e["sha256_upstream"] != e["sha256_final"]:
                    problems.append(f"{label}: identical entry has two hashes {rel}")
                elif disk != e["sha256_final"]:
                    problems.append(f"{label}: HASH MISMATCH {rel}")
            elif status == "patched":
                patched += 1
                if not e.get("patch") or not e.get("reason"):
                    problems.append(f"{label}: patched entry needs patch+reason {rel}")
                if e["sha256_upstream"] == e["sha256_final"]:
                    problems.append(f"{label}: patched hashes identical {rel}")
                if disk != e["sha256_final"]:
                    problems.append(f"{label}: PATCHED HASH MISMATCH {rel}")
            else:
                problems.append(f"{label}: unknown status '{status}' {rel}")
            if rel.endswith(ASM_EXT):
                problems.append(f"{label}: assembly source imported {rel}")

    # Completeness plus the D-8 content scan over everything actually present.
    for root, dirs, names in os.walk(comp_dir):
        dirs[:] = sorted(d for d in dirs if d != "__pycache__")
        for name in sorted(names):
            if name == MANIFEST_NAME:
                continue
            full = os.path.join(root, name)
            rel = os.path.relpath(full, comp_dir).replace(os.sep, "/")
            if rel not in listed:
                problems.append(f"{label}: UNTRACKED imported file {rel}")
            if rel.endswith(ASM_EXT):
                problems.append(f"{label}: assembly source present {rel}")
            elif rel.endswith(C_EXT):
                with open(full, "rb") as f:
                    body = f.read()
                for pat, why in BANNED:
                    if pat.search(body):
                        problems.append(f"{label}: NON-PORTABLE ({why}) {rel}")
    return len(listed), patched


def verify(repo):
    root = os.path.join(repo, *UPSTREAM_ROOT.split("/"))
    if not os.path.isdir(root):
        return 0, 0, 0, [f"missing directory {UPSTREAM_ROOT}"]
    problems = []
    comps = files = patched = 0
    for name in sorted(os.listdir(root)):
        d = os.path.join(root, name)
        if not os.path.isdir(d):
            continue
        if not os.path.isfile(os.path.join(d, MANIFEST_NAME)):
            problems.append(f"{name}: imported directory has no {MANIFEST_NAME}")
            continue
        comps += 1
        f, p = check_manifest(d, problems)
        files += f
        patched += p
    return comps, files, patched, problems


def write_comp(root, name, manifest, files):
    d = os.path.join(root, name)
    os.makedirs(d, exist_ok=True)
    for rel, text in files.items():
        p = os.path.join(d, *rel.split("/"))
        os.makedirs(os.path.dirname(p), exist_ok=True)
        with open(p, "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
    with open(os.path.join(d, MANIFEST_NAME), "w", encoding="utf-8") as f:
        json.dump(manifest, f, indent=2)


def sha(text):
    return hashlib.sha256(text.encode()).hexdigest()


def selftest():
    """Each defect must be caught; a clean tree must pass."""
    good_src = "int cf_demo(void) { return 0; }\n"
    tmp = tempfile.mkdtemp(prefix="cryptolab-fnd-selftest-")
    try:
        root = os.path.join(tmp, *UPSTREAM_ROOT.split("/"))

        def build(mutate):
            shutil.rmtree(root, ignore_errors=True)
            h = sha(good_src)
            m = {
                "manifest_version": 2, "component": "demo",
                "upstream": "https://example.invalid/demo", "revision": "abc",
                "license": "MIT", "namespace_mechanism": "compile-definition",
                "portability": "portable-c",
                "allocation": {k: "documented" for k in REQUIRED_ALLOC},
                "files": [{"path": "demo.c", "sha256_upstream": h,
                           "sha256_final": h, "status": "identical"}],
            }
            files = {"demo.c": good_src}
            mutate(m, files)
            write_comp(root, "demo", m, files)
            return verify(tmp)

        cases = []
        m0 = build(lambda m, f: None)
        cases.append(("clean tree passes", not m0[3]))

        def drift(m, f):
            f["demo.c"] = good_src + "// edited\n"
        cases.append(("hash mismatch caught", bool(build(drift)[3])))

        def extra(m, f):
            f["silent.c"] = "int sneaky(void){return 1;}\n"
        cases.append(("untracked file caught", bool(build(extra)[3])))

        def asm_file(m, f):
            f["demo.S"] = "nop\n"
            m["files"].append({"path": "demo.S",
                               "sha256_upstream": sha("nop\n"),
                               "sha256_final": sha("nop\n"),
                               "status": "identical"})
        cases.append(("assembly file caught", bool(build(asm_file)[3])))

        def intrinsics(m, f):
            src = '#include <immintrin.h>\nint cf_demo(void){return 0;}\n'
            f["demo.c"] = src
            m["files"][0]["sha256_upstream"] = sha(src)
            m["files"][0]["sha256_final"] = sha(src)
        cases.append(("intrinsics caught", bool(build(intrinsics)[3])))

        def dispatch(m, f):
            src = ('#ifdef __AVX2__\nint cf_demo(void){return 0;}\n'
                   '#else\nint cf_demo(void){return 1;}\n#endif\n')
            f["demo.c"] = src
            m["files"][0]["sha256_upstream"] = sha(src)
            m["files"][0]["sha256_final"] = sha(src)
        cases.append(("cpu dispatch caught", bool(build(dispatch)[3])))

        def noalloc(m, f):
            del m["allocation"]["oom_channel"]
        cases.append(("allocation contract caught", bool(build(noalloc)[3])))

        def nopatch(m, f):
            src = "int cf_demo(void){return 7;}\n"
            f["demo.c"] = src
            m["files"][0].update({"sha256_final": sha(src),
                                  "status": "patched"})
        cases.append(("patch provenance caught", bool(build(nopatch)[3])))

        shutil.rmtree(root, ignore_errors=True)
        os.makedirs(root, exist_ok=True)
        write_comp(root, "demo", {
            "manifest_version": 2, "component": "demo",
            "upstream": "u", "revision": "abc", "license": "MIT",
            "namespace_mechanism": "upstream", "portability": "portable-c",
            "allocation": {k: "documented" for k in REQUIRED_ALLOC},
            "files": []}, {})
        os.remove(os.path.join(root, "demo", MANIFEST_NAME))
        cases.append(("manifest-less import caught", bool(verify(tmp)[3])))

        bad = 0
        for name, ok in cases:
            print(f"{'PASS' if ok else 'FAIL'} control: {name}")
            bad += 0 if ok else 1
        return 1 if bad else 0
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def main():
    args = sys.argv[1:]
    if "--selftest" in args:
        return selftest()
    repo = os.path.abspath(args[0]) if args else DEFAULT_REPO
    comps, files, patched, problems = verify(repo)
    # Registered only when CRYPTO_FOUNDATION=ON, so an empty Foundation tree is
    # a gate failure rather than a silent pass (owner decision: no target may
    # escape the checks by not existing yet).
    if comps == 0:
        problems.append("Foundation enabled but no upstream component imported")
    for p in problems:
        print("FOUNDATION_PROBLEM", p)
    print(f"checked {comps} foundation components, {files} pinned files "
          f"({patched} locally patched), problems: {len(problems)}")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
