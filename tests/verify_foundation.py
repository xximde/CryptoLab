"""Verify every Foundation upstream manifest and the code it pins.

For each src/foundation/upstream/<component>/FOUNDATION_MANIFEST.json:

1. Schema (owner decision RD-14). One shape for every component: the field set
   is closed, so an import cannot smuggle in an exemption by adding a key.
   Required: schema_version, component, upstream, url, version, revision,
   archive_sha256, license, namespace_mechanism, portability, allocation,
   provenance, patches, files. A Git source is pinned by the full commit SHA in
   `revision`; an archive release by `version` + canonical `url`/
   `provenance.archive_url` + `archive_sha256`. An archive digest may never be
   written into `revision`, and `version` may only stay null when `provenance.
   version_note` says why.
2. Integrity. Every imported file must hash to `sha256_final` on disk;
   `status: identical` additionally requires `sha256_upstream == sha256_final`;
   `status: patched` requires differing digests, at least one patch id, and a
   matching entry in `patches[]` whose `patch_file` exists and hashes to
   `sha256_patch`. Patch linkage is stored in both directions and both
   directions must agree.
3. Completeness. Every regular file below the component directory (except the
   manifest itself) must be declared, either as an imported file or as a patch
   record, so an import can never add code or a patch the manifest does not
   account for.
4. Portability text scan (D-8 context, not the D-8 verdict). Imported C files
   are scanned for inline assembler, intrinsic headers, target attributes,
   CPU-feature macros, runtime dispatch and dynamic loading, and the hits are
   reported as FOUNDATION_NOTE rather than as problems. They are not failures,
   because this scan reads bytes: it cannot tell an inert platform branch from a
   live one, and the revised D-8 (owner, 2026-12-05) keeps upstream extensions,
   empty-operand optimizer barriers and platform headers while requiring only
   that the *active* configuration be portable. tests/check_portability.py is
   the authority: it preprocesses each imported file with the flags recorded in
   compile_commands.json, so a backend the build disables passes and a backend
   the build compiles fails, with negative controls for both directions in
   tests/test_infra_negative.py. An assembly source anywhere in an imported tree
   stays a hard failure, because that is a file the manifest must explain rather
   than a configuration question. The note scan is kept so the inventory of
   platform-bearing text stays visible; what changed is that it decides nothing.
5. Provenance (--provenance <dir>, optional). With the upstream bundles present
   in <dir>, each `archive_sha256` is recomputed from the bundle and every
   `sha256_upstream` is compared against the declared `upstream_path` member of
   that bundle. This is what makes the origin claim checkable offline instead of
   on trust; components whose bundle is absent are reported as SKIP, never as
   verified.

The script is path-based and absolute-path free. With --selftest it builds
temporary trees that violate each rule and proves the checks fail, which is the
negative control required for a new gate.

Usage:
  verify_foundation.py [repo-root] [--selftest]
  verify_foundation.py [repo-root] --provenance <dir-with-upstream-bundles>
"""
import hashlib
import json
import os
import re
import shutil
import sys
import tarfile
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_REPO = os.path.dirname(HERE)
UPSTREAM_ROOT = os.path.join("src", "foundation", "upstream")
MANIFEST_NAME = "FOUNDATION_MANIFEST.json"

SCHEMA_VERSION = 3
# Closed field set (RD-14): anything outside this list is a hard failure, because
# an open schema would turn the manifest into the exemption channel D-0/D-8 forbid.
TOP_FIELDS = [
    "schema_version", "component", "upstream", "url", "version", "revision",
    "archive_sha256", "license", "namespace_mechanism", "portability",
    "allocation", "provenance", "patches", "files",
]
V2_FIELDS = ("manifest_version", "source_archive", "notes", "license_note",
             "namespace_note", "portability_note", "revision_note")
REQUIRED_ALLOC = [
    "alloc_policy", "oom_channel", "ownership", "lifecycle", "freeing",
    "partial_init_handling", "secret_scrubbing", "resource_limits",
]
FILE_FIELDS = ["path", "upstream_path", "sha256_upstream", "sha256_final", "status"]
FILE_OPTIONAL = {"note", "patch_ids"}
PATCH_FIELDS = ["id", "patch_file", "sha256_patch", "files", "reason", "kind"]
PROV_FIELDS = ["source", "method", "verified_on", "evidence"]
PROV_SOURCES = ("git", "archive")

HEX40 = re.compile(r"^[0-9a-f]{40}$")
HEX64 = re.compile(r"^[0-9a-f]{64}$")
DATE = re.compile(r"^\d{4}-\d{2}-\d{2}$")
PATCH_ID = re.compile(r"^(CL-[A-Z0-9]+-\d{2}|[A-Za-z0-9_][A-Za-z0-9_.-]*\.diff)$")

ASM_EXT = (".s", ".S", ".asm", ".sx", ".Sx")

# IA-018. An SPDX exception suffix is a claim about a grant, not about a
# licence: "Apache-2.0 WITH LLVM-exception" says the exception text was
# presented. It is checked against the imported bytes, so a manifest cannot
# promise a permission the tree does not carry.
EXCEPTION_CLAIM = re.compile(r"\bWITH\s+([A-Za-z0-9][A-Za-z0-9.+-]*)", re.I)
C_EXT = (".c", ".h")

# D-8 context: families of hardware or dynamic-loading text that may appear in
# imported upstream code. Reported as notes, not problems -- tests/
# check_portability.py decides the question on the preprocessed, active
# configuration. See docstring item 4.
TEXT_FLAGS = [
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


def clean(value):
    return bool(str(value or "").strip())


def rel_ok(rel):
    rel = str(rel).replace("\\", "/")
    return not rel.startswith("/") and ".." not in rel.split("/") and rel != ""


def schema_problems(m, label):
    """Structural checks on one parsed manifest; returns a list of problems."""
    p = []
    unknown = [k for k in m if k not in TOP_FIELDS]
    if unknown:
        p.append(f"{label}: unknown top-level field(s) {sorted(unknown)}")
    stale = [k for k in m if k in V2_FIELDS]
    if stale:
        p.append(f"{label}: pre-RD-14 field(s) {sorted(stale)}; normalize the manifest")
    for key in TOP_FIELDS:
        if key not in m:
            p.append(f"{label}: missing field '{key}'")
    if m.get("schema_version") != SCHEMA_VERSION:
        p.append(f"{label}: schema_version must be {SCHEMA_VERSION}")
    if not clean(m.get("upstream")):
        p.append(f"{label}: upstream must name the source project")
    url = str(m.get("url") or "")
    if not url.startswith("https://"):
        p.append(f"{label}: url must be a canonical https URL")
    for key in ("license", "namespace_mechanism", "portability"):
        if not clean(m.get(key)):
            p.append(f"{label}: {key} missing or empty")
    if m.get("version") is not None and not isinstance(m.get("version"), str):
        p.append(f"{label}: version must be a string or null")

    alloc = m.get("allocation")
    if not isinstance(alloc, dict):
        p.append(f"{label}: allocation must be an object")
    else:
        for key in REQUIRED_ALLOC:
            if not clean(alloc.get(key)):
                p.append(f"{label}: allocation.{key} missing or empty")

    prov = m.get("provenance")
    if not isinstance(prov, dict):
        p.append(f"{label}: provenance must be an object")
        prov = {}
    for key in PROV_FIELDS:
        if not clean(prov.get(key)):
            p.append(f"{label}: provenance.{key} missing or empty")
    source = prov.get("source")
    if source not in PROV_SOURCES:
        p.append(f"{label}: provenance.source must be one of {PROV_SOURCES}")
    if clean(prov.get("verified_on")) and not DATE.match(prov["verified_on"]):
        p.append(f"{label}: provenance.verified_on must be YYYY-MM-DD")
    rev = m.get("revision")
    arch = m.get("archive_sha256")
    if not (isinstance(arch, str) and HEX64.match(arch)):
        p.append(f"{label}: archive_sha256 must be 64 lowercase hex digits")
    if rev is not None and not (isinstance(rev, str) and HEX40.match(rev)):
        p.append(f"{label}: revision must be a full 40-hex commit SHA or null")
    if rev and arch and rev.lower() == arch.lower():
        p.append(f"{label}: archive digest used as revision")
    if source == "git" and not (isinstance(rev, str) and HEX40.match(rev or "")):
        p.append(f"{label}: git source requires a full commit SHA in revision")
    if source == "archive":
        if not clean(m.get("version")):
            p.append(f"{label}: archive source requires version")
        if rev is not None:
            p.append(f"{label}: archive source must leave revision null")
        if not clean(prov.get("archive_url")):
            p.append(f"{label}: archive source requires provenance.archive_url")
    if m.get("version") is None and not clean(prov.get("version_note")):
        p.append(f"{label}: version is null without provenance.version_note")

    files = m.get("files")
    patches = m.get("patches")
    if not isinstance(files, list) or not files:
        p.append(f"{label}: files must be a non-empty list")
        files = []
    if not isinstance(patches, list):
        p.append(f"{label}: patches must be a list (empty if nothing was patched)")
        patches = []

    seen = set()
    for e in files:
        if not isinstance(e, dict):
            p.append(f"{label}: file entry must be an object")
            continue
        extra = [k for k in e if k not in FILE_FIELDS and k not in FILE_OPTIONAL]
        if extra:
            p.append(f"{label}: unknown file field(s) {sorted(extra)} in {e.get('path')}")
        for key in FILE_FIELDS:
            if key not in e:
                p.append(f"{label}: file entry missing '{key}'")
                break
        else:
            rel = str(e["path"]).replace("\\", "/")
            if not rel_ok(rel):
                p.append(f"{label}: non-relative path '{rel}'")
                continue
            if rel in seen:
                p.append(f"{label}: duplicate file entry '{rel}'")
                continue
            seen.add(rel)
            if "/PATCHES/" in f"/{rel}" or rel.startswith("PATCHES/"):
                p.append(f"{label}: patch record listed as an imported file {rel}")
            for hkey in ("sha256_upstream", "sha256_final"):
                if not (isinstance(e[hkey], str) and HEX64.match(e[hkey])):
                    p.append(f"{label}: {hkey} not 64-hex for {rel}")
            if not rel_ok(e["upstream_path"]):
                p.append(f"{label}: missing or invalid upstream_path for {rel}")
            ids = e.get("patch_ids") or []
            if e["status"] == "identical":
                if e["sha256_upstream"] != e["sha256_final"]:
                    p.append(f"{label}: identical entry has two hashes {rel}")
                if ids:
                    p.append(f"{label}: identical entry carries patch_ids {rel}")
            elif e["status"] == "patched":
                if e["sha256_upstream"] == e["sha256_final"]:
                    p.append(f"{label}: patched hashes identical {rel}")
                if not ids:
                    p.append(f"{label}: patched entry without patch_ids {rel}")
            else:
                p.append(f"{label}: unknown status '{e['status']}' {rel}")

    pids = set()
    targets = {}
    for e in patches:
        if not isinstance(e, dict):
            p.append(f"{label}: patch entry must be an object")
            continue
        extra = [k for k in e if k not in PATCH_FIELDS]
        if extra:
            p.append(f"{label}: unknown patch field(s) {sorted(extra)} in {e.get('id')}")
        for key in PATCH_FIELDS:
            if key not in e:
                p.append(f"{label}: patch entry missing '{key}'")
                break
        else:
            pid = str(e["id"])
            if pid in pids:
                p.append(f"{label}: duplicate patch id {pid}")
                continue
            pids.add(pid)
            if not PATCH_ID.match(pid):
                p.append(f"{label}: patch id '{pid}' outside the schema pattern")
            pf = str(e["patch_file"]).replace("\\", "/")
            if not rel_ok(pf) or not pf.startswith("PATCHES/"):
                p.append(f"{label}: patch_file must live under PATCHES/ ({pf})")
            if not clean(e["reason"]):
                p.append(f"{label}: patch {pid} has no reason")
            if not (isinstance(e["sha256_patch"], str) and HEX64.match(e["sha256_patch"])):
                p.append(f"{label}: patch {pid} needs a 64-hex sha256_patch")
            tg = e["files"]
            if not isinstance(tg, list) or not tg:
                p.append(f"{label}: patch {pid} declares no target file")
                continue
            targets[pid] = {str(t).replace("\\", "/") for t in tg}
            for t in targets[pid]:
                if t not in seen:
                    p.append(f"{label}: patch {pid} targets undeclared file {t}")

    for e in files:
        if not isinstance(e, dict) or e.get("status") != "patched":
            continue
        rel = str(e.get("path")).replace("\\", "/")
        for pid in e.get("patch_ids") or []:
            if pid not in pids:
                p.append(f"{label}: file {rel} references undeclared patch {pid}")
            elif rel not in targets.get(pid, set()):
                p.append(f"{label}: patch {pid} does not list {rel} in files")
    for pid in pids:
        if not any(pid in (e.get("patch_ids") or []) for e in files if isinstance(e, dict)):
            p.append(f"{label}: patch {pid} is referenced by no file")
    return p


def license_grant_problems(comp_dir, manifest, label):
    """IA-018: every "WITH <exception>" in the license field must be evidenced.

    The words of the exception identifier have to appear in one license text of
    the import (the bundled LICENSE/COPYING/NOTICE files or the header block of a
    recorded file). A missing grant is a metadata defect, so it is a problem, not
    a note: downstream reads this field to decide which notices to ship.
    """
    claims = sorted({m.group(1) for m in
                     EXCEPTION_CLAIM.finditer(str(manifest.get("license") or ""))})
    if not claims:
        return []
    texts = []
    for dirpath, _dirs, filenames in os.walk(comp_dir):
        for fn in filenames:
            if fn == MANIFEST_NAME:
                continue
            p = os.path.join(dirpath, fn)
            try:
                with open(p, "r", encoding="utf-8", errors="replace") as f:
                    body = f.read()
            except OSError:
                continue
            if fn.upper().startswith(("LICENSE", "COPYING", "NOTICE")):
                texts.append(body)
            else:
                texts.append(body[:3000])
    joined = "\n".join(texts).lower()
    out = []
    for claim in claims:
        words = [w for w in re.split(r"[^a-z0-9]+", claim.lower()) if len(w) > 2]
        missing = [w for w in words if w not in joined]
        if missing:
            out.append(
                f"{label}: LICENSE CLAIM UNSUPPORTED: the license field asserts "
                f"'WITH {claim}' but the imported bytes never state "
                f"{', '.join(missing)}; the grant is described, not evidenced")
    return out



def check_manifest(comp_dir, problems, notes=None):
    """Verify one component; return (files_checked, patched, notes)."""
    mpath = os.path.join(comp_dir, MANIFEST_NAME)
    with open(mpath, encoding="utf-8") as f:
        m = json.load(f)
    label = os.path.basename(comp_dir)

    problems.extend(schema_problems(m, label))
    if m.get("component") not in (None, label):
        problems.append(f"{label}: component name does not match directory")

    listed = set()
    patched = 0
    for e in m.get("files", []):
        if "path" not in e or "sha256_final" not in e or "status" not in e:
            continue
        rel = str(e["path"]).replace("\\", "/")
        if not rel_ok(rel):
            continue
        listed.add(rel)
        p = os.path.join(comp_dir, *rel.split("/"))
        if not os.path.isfile(p):
            problems.append(f"{label}: MISSING {rel}")
            continue
        disk = sha256(p)
        status = e["status"]
        if status == "identical":
            if disk != e["sha256_final"]:
                problems.append(f"{label}: HASH MISMATCH {rel}")
        elif status == "patched":
            patched += 1
            if disk != e["sha256_final"]:
                problems.append(f"{label}: PATCHED HASH MISMATCH {rel}")
        if rel.endswith(ASM_EXT):
            problems.append(f"{label}: assembly source imported {rel}")

    # IA-018: the licence description is checked against the bytes it
    # describes, once the file records themselves have been verified.
    problems.extend(license_grant_problems(comp_dir, m, label))

    declared = set(listed)
    for e in m.get("patches", []):
        if isinstance(e, dict) and "patch_file" in e:
            pf = str(e["patch_file"]).replace("\\", "/")
            declared.add(pf)
            p = os.path.join(comp_dir, *pf.split("/"))
            if not os.path.isfile(p):
                problems.append(f"{label}: MISSING patch record {pf}")
                continue
            disk = sha256(p)
            if e.get("sha256_patch") != disk:
                problems.append(f"{label}: PATCH HASH MISMATCH {pf}")

    if notes is None:
        notes = []
    # Completeness, the hard file-shape rules, and the D-8 text inventory (the
    # last one reported as notes: check_portability.py owns the verdict).
    for root, dirs, names in os.walk(comp_dir):
        dirs[:] = sorted(d for d in dirs if d != "__pycache__")
        for name in sorted(names):
            if name == MANIFEST_NAME:
                continue
            full = os.path.join(root, name)
            rel = os.path.relpath(full, comp_dir).replace(os.sep, "/")
            if rel not in declared:
                problems.append(f"{label}: UNTRACKED imported file {rel}")
            if rel.endswith(ASM_EXT):
                problems.append(f"{label}: assembly source present {rel}")
            elif rel.endswith(C_EXT):
                with open(full, "rb") as f:
                    body = f.read()
                for pat, why in TEXT_FLAGS:
                    if pat.search(body):
                        notes.append(f"{label}: platform text present ({why}) {rel}")
    return len(listed), patched


def verify(repo):
    """Returns (components, files, patched, problems, notes)."""
    root = os.path.join(repo, *UPSTREAM_ROOT.split("/"))
    if not os.path.isdir(root):
        return 0, 0, 0, [f"missing directory {UPSTREAM_ROOT}"], []
    problems = []
    notes = []
    comps = files = patched = 0
    for name in sorted(os.listdir(root)):
        d = os.path.join(root, name)
        if not os.path.isdir(d):
            continue
        if not os.path.isfile(os.path.join(d, MANIFEST_NAME)):
            problems.append(f"{name}: imported directory has no {MANIFEST_NAME}")
            continue
        comps += 1
        f, p = check_manifest(d, problems, notes)
        files += f
        patched += p
    return comps, files, patched, problems, notes


def load_manifest(comp_dir):
    with open(os.path.join(comp_dir, MANIFEST_NAME), encoding="utf-8") as f:
        return json.load(f)


def provenance_check(repo, dl_dir):
    """Re-derive sha256_upstream from the pinned archive for every import."""
    root = os.path.join(repo, *UPSTREAM_ROOT.split("/"))
    problems = []
    if not os.path.isdir(root):
        return ["no Foundation tree to verify"], 0, 0, 0
    for comp in sorted(os.listdir(root)):
        cd = os.path.join(root, comp)
        if not os.path.isfile(os.path.join(cd, MANIFEST_NAME)):
            continue
        m = load_manifest(cd)
        bundle = (m.get("provenance") or {}).get("bundle")
        path = os.path.join(dl_dir, bundle) if bundle else None
        if not path or not os.path.isfile(path):
            print(f"SKIP provenance {comp}: bundle {bundle or '<none>'} not in {dl_dir}")
            continue
        want = m.get("archive_sha256")
        got = sha256(path)
        if want != got:
            problems.append(f"{comp}: bundle digest {got} != archive_sha256 {want}")
            continue
        try:
            tf = tarfile.open(path, "r:gz")
        except tarfile.TarError as exc:
            problems.append(f"{comp}: unreadable bundle {bundle}: {exc}")
            continue
        members = {}
        for ti in tf.getmembers():
            if ti.isfile():
                members["/".join(ti.name.split("/")[1:])] = ti
        ok = bad = 0
        for e in m.get("files", []):
            rel = str(e.get("upstream_path") or "").replace("\\", "/")
            ti = members.get(rel)
            if ti is None:
                problems.append(f"{comp}: upstream_path not in bundle {rel}")
                bad += 1
                continue
            if hashlib.sha256(tf.extractfile(ti).read()).hexdigest() != e["sha256_upstream"]:
                problems.append(f"{comp}: upstream hash differs from bundle member {rel}")
                bad += 1
                continue
            ok += 1
        print(f"PROVENANCE {comp}: bundle verified, {ok} upstream file(s) match"
              + (f", {bad} problem(s)" if bad else ""))
    return problems, 0, 0, 0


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


GOOD_SRC = "int cf_demo(void) { return 0; }\n"


def good_manifest():
    h = sha(GOOD_SRC)
    return {
        "schema_version": 3, "component": "demo",
        "upstream": "example/demo", "url": "https://github.com/example/demo",
        "version": None, "revision": "0123456789abcdef0123456789abcdef01234567",
        "archive_sha256": sha("archive"), "license": "MIT",
        "namespace_mechanism": "compile-definition", "portability": "portable-c",
        "allocation": {k: "documented" for k in REQUIRED_ALLOC},
        "provenance": {"source": "git", "method": "GitHub archive of the commit",
                       "verified_on": "2026-12-05", "evidence": "compared digests",
                       "bundle": "demo.tar.gz", "version_note": "no release tags"},
        "patches": [],
        "files": [{"path": "demo.c", "upstream_path": "src/demo.c",
                   "sha256_upstream": h, "sha256_final": h, "status": "identical"}],
    }


def selftest():
    """Each defect must be caught; a clean tree must pass."""
    tmp = tempfile.mkdtemp(prefix="cryptolab-fnd-selftest-")
    try:
        root = os.path.join(tmp, *UPSTREAM_ROOT.split("/"))

        def build(mutate):
            shutil.rmtree(root, ignore_errors=True)
            m = good_manifest()
            files = {"demo.c": GOOD_SRC}
            mutate(m, files)
            write_comp(root, "demo", m, files)
            return verify(tmp)

        cases = []
        clean = build(lambda m, f: None)
        cases.append(("clean tree passes", not clean[3]))
        cases.append(("clean tree produces no d-8 notes", not clean[4]))

        def drift(m, f):
            f["demo.c"] = GOOD_SRC + "// edited\n"
        cases.append(("hash mismatch caught", bool(build(drift)[3])))

        def extra(m, f):
            f["silent.c"] = "int sneaky(void){return 1;}\n"
        cases.append(("untracked file caught", bool(build(extra)[3])))

        # IA-018, both directions: an exception claim without the exception text
        # must fail, and the same claim with the text present must pass. Without
        # the second half the rule could be satisfied by deleting the claim.
        def exc_claim(m, f):
            m["license"] = "Apache-2.0 WITH LLVM-exception"
        r = build(exc_claim)
        cases.append(("unsupported license exception caught",
                      bool(r[3]) and any("LICENSE CLAIM UNSUPPORTED" in x
                                         for x in r[3])))

        def exc_claim_ok(m, f):
            m["license"] = "Apache-2.0 WITH LLVM-exception"
            f["LICENSE_LLVM"] = ("---- LLVM Exceptions to the Apache 2.0 "
                                 "License ----\n")
            h = sha(f["LICENSE_LLVM"])
            m["files"].append({"path": "LICENSE_LLVM",
                               "upstream_path": "LICENSE_LLVM",
                               "sha256_upstream": h, "sha256_final": h,
                               "status": "identical"})
        r = build(exc_claim_ok)
        cases.append(("evidenced license exception accepted",
                      not any("LICENSE CLAIM UNSUPPORTED" in x for x in r[3])))

        def asm_file(m, f):
            h = sha("nop\n")
            f["demo.S"] = "nop\n"
            m["files"].append({"path": "demo.S", "upstream_path": "src/demo.S",
                               "sha256_upstream": h, "sha256_final": h,
                               "status": "identical"})
        cases.append(("assembly file caught", bool(build(asm_file)[3])))

        # Bidirectional control for docstring item 4: platform text in an
        # imported C file is inventoried as a note and must not fail this gate
        # (revised D-8 -- an inert branch is not a verdict), while the hard
        # rules around it still fire. That the *live* branch does fail is proved
        # in tests/test_infra_negative.py against check_portability.py, which is
        # where the D-8 verdict lives.
        def intrinsics(m, f):
            src = '#include <immintrin.h>\nint cf_demo(void){return 0;}\n'
            h = sha(src)
            f["demo.c"] = src
            m["files"][0].update({"sha256_upstream": h, "sha256_final": h})
        r = build(intrinsics)
        cases.append(("intrinsic header noted, not fatal",
                      not r[3] and any("immintrin" in n or "hardware intrinsic" in n
                                       for n in r[4])))

        def dispatch(m, f):
            src = ('#ifdef __AVX2__\nint cf_demo(void){return 0;}\n'
                   '#else\nint cf_demo(void){return 1;}\n#endif\n')
            h = sha(src)
            f["demo.c"] = src
            m["files"][0].update({"sha256_upstream": h, "sha256_final": h})
        r = build(dispatch)
        cases.append(("hardware-feature macro noted, not fatal",
                      not r[3] and any("hardware-specific macro" in n
                                       for n in r[4])))

        def noalloc(m, f):
            del m["allocation"]["oom_channel"]
        cases.append(("allocation contract caught", bool(build(noalloc)[3])))

        def nopatch(m, f):
            src = "int cf_demo(void){return 7;}\n"
            h = sha(src)
            f["demo.c"] = src
            m["files"][0].update({"sha256_final": h, "status": "patched",
                                  "patch_ids": ["CL-DEMO-01"]})
        cases.append(("patch provenance caught", bool(build(nopatch)[3])))

        def v2shape(m, f):
            m["manifest_version"] = 2
        cases.append(("v2 field rejected", bool(build(v2shape)[3])))

        def smuggled(m, f):
            m["portability_exempt"] = True
        cases.append(("unknown top-level field rejected", bool(build(smuggled)[3])))

        def shortrev(m, f):
            m["revision"] = "abc1234"
        cases.append(("abbreviated commit caught", bool(build(shortrev)[3])))

        def archasrev(m, f):
            m["revision"] = m["archive_sha256"]
        cases.append(("archive digest as revision caught", bool(build(archasrev)[3])))

        def noarchive(m, f):
            m["archive_sha256"] = "unknown"
        cases.append(("unverifiable archive digest caught", bool(build(noarchive)[3])))

        def noversion(m, f):
            m["version"] = None
            del m["provenance"]["version_note"]
        cases.append(("missing version without note caught", bool(build(noversion)[3])))

        def noup(m, f):
            m["files"][0]["upstream_path"] = ""
        cases.append(("missing upstream_path caught", bool(build(noup)[3])))

        def patch_missing(m, f):
            h = sha("diff\n")
            f["demo.c"] = "int cf_demo(void){return 7;}\n"
            f["PATCHES/CL-DEMO-01.patch"] = "diff\n"
            m["files"][0].update({"sha256_final": sha(f["demo.c"]),
                                  "status": "patched", "patch_ids": ["CL-DEMO-01"]})
            m["patches"] = [{"id": "CL-DEMO-01", "patch_file": "PATCHES/CL-DEMO-01.patch",
                             "sha256_patch": h, "files": ["demo.c"], "reason": "x",
                             "kind": "CryptoLab-authored patch record"}]
            m["patches"][0]["sha256_patch"] = sha("other")
        cases.append(("patch digest mismatch caught", bool(build(patch_missing)[3])))

        def unlinked_patch(m, f):
            src = "int cf_demo(void){return 7;}\n"
            f["demo.c"] = src
            f["PATCHES/CL-DEMO-01.patch"] = "diff\n"
            ph = sha("diff\n")
            m["files"][0].update({"sha256_final": sha(src), "status": "patched"})
            m["patches"] = [{"id": "CL-DEMO-01", "patch_file": "PATCHES/CL-DEMO-01.patch",
                             "sha256_patch": ph, "files": ["demo.c"],
                             "reason": "documented", "kind": "CryptoLab-authored patch record"}]
        cases.append(("patched file without patch_ids caught", bool(build(unlinked_patch)[3])))

        def orphan_patch(m, f):
            f["PATCHES/CL-DEMO-02.patch"] = "diff\n"
            m["patches"] = [{"id": "CL-DEMO-02", "patch_file": "PATCHES/CL-DEMO-02.patch",
                             "sha256_patch": sha("diff\n"), "files": ["demo.c"],
                             "reason": "documented", "kind": "CryptoLab-authored patch record"}]
        cases.append(("patch targeting an identical file caught", bool(build(orphan_patch)[3])))

        shutil.rmtree(root, ignore_errors=True)
        os.makedirs(root, exist_ok=True)
        write_comp(root, "demo", good_manifest(), {"demo.c": GOOD_SRC})
        os.remove(os.path.join(root, "demo", MANIFEST_NAME))
        cases.append(("manifest-less import caught", bool(verify(tmp)[3])))

        bad = 0
        for name, ok in cases:
            print(f"{'PASS' if ok else 'FAIL'} control: {name}")
            bad += 0 if ok else 1
        return 1 if (bad or selftest_provenance()) else 0
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def selftest_provenance():
    """Negative controls for the --provenance mode, using a real bundle."""
    tmp = tempfile.mkdtemp(prefix="cryptolab-fnd-prov-")
    try:
        root = os.path.join(tmp, *UPSTREAM_ROOT.split("/"))
        dl = os.path.join(tmp, "dl")
        os.makedirs(dl, exist_ok=True)

        def bundle(payload, name="demo.tar.gz"):
            src = os.path.join(tmp, "stage", "demo-rev")
            shutil.rmtree(os.path.join(tmp, "stage"), ignore_errors=True)
            for rel, text in payload.items():
                q = os.path.join(src, *rel.split("/"))
                os.makedirs(os.path.dirname(q), exist_ok=True)
                with open(q, "w", encoding="utf-8", newline="\n") as f:
                    f.write(text)
            path = os.path.join(dl, name)
            with tarfile.open(path, "w:gz") as tf:
                tf.add(src, arcname="demo-rev")
            return hashlib.sha256(open(path, "rb").read()).hexdigest()

        def make(payload):
            digest = bundle(payload)
            m = good_manifest()
            m["archive_sha256"] = digest
            m["files"] = [{"path": "demo.c", "upstream_path": "src/demo.c",
                           "sha256_upstream": sha(payload["src/demo.c"]),
                           "sha256_final": sha(payload["src/demo.c"]),
                           "status": "identical"}]
            write_comp(root, "demo", m, {})
            # the imported file must exist on disk for the integrity pass
            with open(os.path.join(root, "demo", "demo.c"), "wb") as f:
                f.write(payload["src/demo.c"].encode())
            return m

        good = {"src/demo.c": GOOD_SRC}
        cases = []
        make(good)
        cases.append(("provenance: clean bundle verified",
                      not provenance_check(tmp, dl)[0]))

        m = make(good)
        m["archive_sha256"] = sha("wrong bundle")
        write_comp(root, "demo", m, {})
        cases.append(("provenance: tampered archive digest caught",
                      bool(provenance_check(tmp, dl)[0])))

        m = make(good)
        m["files"][0]["upstream_path"] = "src/notthere.c"
        write_comp(root, "demo", m, {})
        cases.append(("provenance: phantom upstream_path caught",
                      bool(provenance_check(tmp, dl)[0])))

        m = make(good)
        m["files"][0]["sha256_upstream"] = sha("different upstream bytes")
        write_comp(root, "demo", m, {})
        cases.append(("provenance: upstream hash differs from bundle",
                      bool(provenance_check(tmp, dl)[0])))

        m = make(good)
        m["provenance"]["bundle"] = "absent.tar.gz"
        write_comp(root, "demo", m, {})
        problems = provenance_check(tmp, dl)[0]
        cases.append(("provenance: absent bundle reported, not asserted",
                      not problems))

        bad = 0
        for name, ok in cases:
            print(f"{'PASS' if ok else 'FAIL'} control: {name}")
            bad += 0 if ok else 1
        return bad
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def main():
    args = sys.argv[1:]
    if "--selftest" in args:
        return selftest()
    repo = os.path.abspath(args[0]) if args and not args[0].startswith("--") else DEFAULT_REPO
    if "--provenance" in args:
        i = args.index("--provenance")
        if i + 1 >= len(args):
            print("FOUNDATION_PROBLEM --provenance needs a directory")
            return 2
        problems, _, _, _ = provenance_check(repo, os.path.abspath(args[i + 1]))
        for x in problems:
            print("FOUNDATION_PROBLEM", x)
        print(f"provenance problems: {len(problems)}")
        return 1 if problems else 0
    comps, files, patched, problems, notes = verify(repo)
    # This gate reads the source tree, not the build configuration: every
    # imported component is checked even when the current registry composition
    # does not link it, so an empty Foundation tree is a gate failure rather than
    # a silent pass (owner decision: no target may escape the checks by not
    # existing yet).
    if comps == 0:
        problems.append("Foundation enabled but no upstream component imported")
    for p in problems:
        print("FOUNDATION_PROBLEM", p)
    for n in notes:
        print("FOUNDATION_NOTE", n)
    print(f"checked {comps} foundation components, {files} pinned files "
          f"({patched} locally patched), problems: {len(problems)}, "
          f"d-8 text notes: {len(notes)}")
    print("D8_AUTHORITY tests/check_portability.py "
          "(active configuration; notes above are not a verdict)")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
