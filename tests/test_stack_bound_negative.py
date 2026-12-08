"""Negative and positive controls for the conditional stack-bound mechanism
(OQ-8 variant C+).

Every premise a CONTRACT_BOUNDED root rests on must break loudly when it is
violated - the required outcome of a broken premise is never a number, it is
INCOMPLETE (or UNBOUNDED where an evidenced unbounded claim matches). The
controls run the same two functions the gate runs (stack_bound.verify_proofs
and stack_analysis.classify_root) against staged, isolated inputs; the real
repository sources and kernels are never modified, not even temporarily.

Scenarios (mission numbering):
  1  conditional bound record missing          -> INCOMPLETE
  2  kernel source hash changed                -> INCOMPLETE
  3  wrapper source hash changed              -> INCOMPLETE
  4  limiting header hash changed             -> INCOMPLETE
  5  info_len limit value changed             -> INCOMPLETE
  6  new calling function added               -> INCOMPLETE
  7  call path added that bypasses validation -> INCOMPLETE
  8  unknown indirect call / address taken     -> INCOMPLETE
  9  compiler configuration changed           -> INCOMPLETE
 10  bound of another architecture applied    -> INCOMPLETE
 11  required .su record missing              -> INCOMPLETE
 12  recursion with unproven bound            -> INCOMPLETE; with an
     evidenced unbounded claim -> UNBOUNDED (never PASS)
 13  corrupted proof file                     -> ProofError (gate refuses)
 14  wrong numeric bound                      -> INCOMPLETE
 15  unknown external frame                   -> bound kept, scope demoted
     to internal-chain; with pinned constant externals -> full-examined-path
 16  correct dynamic,bounded record           -> COMPILER_BOUNDED, the number
     used once (real compiled fixture + synthetic)
 17  plain dynamic without proof              -> INCOMPLETE (real fixture)
 plus: real-repo premise tripwire (the shipped proof file must match the
 sources in this checkout), static-only chain, and no-double-count checks.

Exit 0 = all controls behaved as expected. A missing C compiler NOTE-skips
only the two real-compiled-fixture controls; everything else runs.
"""
import copy
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)
import stack_analysis  # noqa: E402
import stack_bound  # noqa: E402

REPO = os.path.dirname(HERE)
FIXTURE_C = os.path.join(HERE, "fixtures", "stack_usage",
                         "stack_usage_kinds.c")

KERNEL = "src/foundation/upstream/hacl/Hacl_HKDF.c"
WRAPPER = "src/foundation/wrappers/hacl/cf_hacl_kdf.c"
HEADER = "src/foundation/wrappers/hacl/cf_hacl.h"

STUB_KERNEL = """/* staged stand-in kernel; never compiled */
void stub_dyn_expand(void *o, void *p, unsigned prklen, void *i,
                     unsigned infolen, unsigned len) {
  uint8_t text[32 + infolen + 1U];
  (void)text;
}
"""
GUARD_LINE = ("if (info_len > CF_HACL_KDF_INFO_LIMIT) "
              "return CRYPTO_ERR_INVALID_ARG;")
STUB_WRAPPER = """/* staged stand-in wrapper with the validation guard */
int cf_hacl_kdf_derive(size_t info_len) {
    %s
    stub_dyn_expand(0, 0, 32, 0, (unsigned)info_len, 32);
    return 0;
}
""" % GUARD_LINE
STUB_HEADER = """#define CF_HACL_MAX_LEN ((size_t)UINT32_MAX)
#define CF_HACL_KDF_INFO_LIMIT ((size_t)4096)
"""

SYMBOL = "stub_dyn_expand"
MACHINE_BASE = {
    "os": "windows",
    "arch": "x86_64",
    "compiler_id": "GNU",
    "compiler_version": "16.2.0",
    "object_format": "pei-x86-64",
    "flags_by_source": {},
    "notes": [],
}
FLAGS = "F:/System/mingw64/bin/gcc.exe -O2 -fstack-usage -c"

_failures = []
_checks = 0


def check(name, cond, detail=""):
    global _checks
    _checks += 1
    if cond:
        print("CONTROL PASS %s" % name)
    else:
        print("CONTROL FAIL %s%s" % (name, (": " + detail) if detail else ""))
        _failures.append(name)


def _sha(b):
    return hashlib.sha256(b).hexdigest()


def build_case(tmp, rehash=True, wrapper_text=None, header_text=None,
               kernel_text=None):
    """Stage an isolated mini-repo + proof doc + artifacts.

    Returns (doc, frames, graph, machine, diags, paths). With rehash the doc's
    source pins are (re)computed from the staged bytes, so a mutation is
    visible to the premises that are supposed to catch it (hash checks, guard
    counts, macro values) rather than tripping everything at once."""
    paths = {}
    for rel, default in ((KERNEL, STUB_KERNEL), (WRAPPER, STUB_WRAPPER),
                         (HEADER, STUB_HEADER)):
        p = os.path.join(tmp, *rel.split("/"))
        os.makedirs(os.path.dirname(p), exist_ok=True)
        text = {KERNEL: kernel_text, WRAPPER: wrapper_text,
                HEADER: header_text}.get(rel) or default
        with open(p, "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
        paths[rel] = p
    doc = {
        "format_version": 1,
        "profiles": {
            "win-x64-gcc-release-su": {
                "os": "windows", "arch": "x86_64",
                "object_formats": ["pei-x86-64", "pe-x86-64"],
                "compiler_id": "GNU", "compiler_version_prefix": "16.2",
                "required_flags": ["-O2", "-fstack-usage"]}
        },
        "external_frames": {},
        "proofs": [{
            "id": "stub-dyn-vla@1",
            "symbol": SYMBOL,
            "expected_kind": "dynamic",
            "formula": "align_up(info_len + 33, 16)",
            "variables": {"info_len": {"macro": "CF_HACL_KDF_INFO_LIMIT",
                                        "max": 4096}},
            "max_dynamic_bytes": 4144,
            "alignment": 16,
            "guards": [
                {"file": WRAPPER, "pattern": re.escape(GUARD_LINE),
                 "count": 1},
                {"file": HEADER,
                 "pattern": r"#define CF_HACL_KDF_INFO_LIMIT "
                            r"\(\(size_t\)4096\)", "count": 1}
            ],
            "macro_values": {"CF_HACL_KDF_INFO_LIMIT":
                             {"file": HEADER, "value": 4096}},
            "allowed_callers": ["wrapper_a", "wrapper_b"],
            "sources": [
                {"path": KERNEL, "sha256": _sha(open(paths[KERNEL], "rb").read())
                 if rehash else "0" * 64},
                {"path": WRAPPER,
                 "sha256": _sha(open(paths[WRAPPER], "rb").read())
                 if rehash else "0" * 64},
                {"path": HEADER,
                 "sha256": _sha(open(paths[HEADER], "rb").read())
                 if rehash else "0" * 64}
            ],
            "profile": "win-x64-gcc-release-su",
            "evidence": [{"kind": "synthetic", "ref": "controls",
                          "note": "self-contained control fixture"}]
        }],
        "unbounded_claims": [],
    }
    frames = {
        SYMBOL: (144, "stub.c.su", "dynamic"),
        "wrapper_a": (64, "w.c.su", "static"),
        "wrapper_b": (48, "w.c.su", "static"),
        "callee_s": (336, "s.c.su", "static"),
    }
    graph = {
        "wrapper_a": {SYMBOL, "callee_s"},
        "wrapper_b": {SYMBOL},
        SYMBOL: {"callee_s"},
        "callee_s": set(),
    }
    machine = copy.deepcopy(MACHINE_BASE)
    for rel, p in paths.items():
        machine["flags_by_source"][os.path.normcase(os.path.abspath(p))] = \
            FLAGS + " " + p
    diags = {"indirect": set(), "addrtaken": set()}
    return doc, frames, graph, machine, diags, paths


def run_case(doc, frames, graph, machine, diags, repo,
             root="wrapper_a", cycles=None):
    res_map, problems, notes = stack_bound.verify_proofs(
        doc, frames, graph, machine, repo, diags)
    r = stack_analysis.classify_root(root, graph, frames, res_map, doc,
                                     cycles or set())
    return r, problems, notes


def _find_gcc(cc_hint):
    """The kind taxonomy is GCC's own, so the fixture must be compiled by a
    compiler that reports itself as GNU: try PATH gcc/cc first, then the
    configuration's compiler; a Clang toolchain NOTE-skips the two live
    controls instead of silently redefining them."""
    candidates = []
    for c in (shutil.which("gcc"), shutil.which("cc"), cc_hint,
              os.environ.get("CC")):
        if c and c not in candidates:
            candidates.append(c)
    for c in candidates:
        try:
            p = subprocess.run([c, "--version"], capture_output=True,
                               text=True, timeout=30)
        except (OSError, subprocess.SubprocessError):
            continue
        out = (p.stdout or "") + (p.stderr or "")
        first = out.splitlines()[0] if out.splitlines() else ""
        if "Free Software Foundation" in out or "GCC" in first or \
                re.search(r"\bgcc(\.exe)?\b", first):
            return c
    return None


def main():
    cc_hint = None
    argv = sys.argv[1:]
    for i, a in enumerate(argv):
        if a == "--compiler" and i + 1 < len(argv):
            cc_hint = argv[i + 1]
    if not os.path.isfile(FIXTURE_C):
        print("SETUP FAIL fixture source missing: %s" % FIXTURE_C)
        return 1

    tmp = tempfile.mkdtemp(prefix="stack-bound-ctls-")
    try:
        return _main(tmp, cc_hint)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def _main(tmp, cc_hint=None):
    # ------------------------------------------------------------------
    # baseline: all premises satisfied -> CONTRACT_BOUNDED
    case_dir = os.path.join(tmp, "base")
    os.makedirs(case_dir)
    doc, frames, graph, machine, diags, paths = build_case(case_dir)
    r, problems, notes = run_case(doc, frames, graph, machine, diags, case_dir)
    check("baseline-premises-hold", not problems, str(problems))
    check("baseline-contract-bounded", r["status"] == "CONTRACT_BOUNDED",
          r["status"])
    check("baseline-no-double-count",
          r["internal_total"] == 64 + 144 + 4144 + 336,
          "sum=%d expected %d" % (r["internal_total"], 64 + 144 + 4144 + 336))

    # static-only chain
    doc_s = copy.deepcopy(doc)
    doc_s["proofs"] = []
    frames_s = dict(frames)
    frames_s[SYMBOL] = (144, "stub.c.su", "static")
    r, problems, _ = run_case(doc_s, frames_s, graph, machine, diags, case_dir)
    check("static-chain-static-bounded",
          r["status"] == "STATIC_BOUNDED"
          and r["internal_total"] == 64 + 144 + 336,
          "%s %d" % (r["status"], r["internal_total"]))

    # ------------------------------------------------------------------
    # 1: bound record missing entirely
    d1 = copy.deepcopy(doc)
    d1["proofs"] = []
    r, _p, _ = run_case(d1, frames, graph, machine, diags, case_dir)
    check("c01-missing-proof-incomplete", r["status"] == "INCOMPLETE",
          r["status"])

    # 2/3/4: source hashes changed (pinned digests stale, staged bytes moved)
    for i, (rel, tag) in enumerate(((KERNEL, "kernel"), (WRAPPER, "wrapper"),
                                    (HEADER, "header")), start=2):
        dd = os.path.join(tmp, "hash%d" % i)
        os.makedirs(dd)
        mutated = {KERNEL: STUB_KERNEL + "\n/* edited */\n",
                   WRAPPER: STUB_WRAPPER + "\n/* edited */\n",
                   HEADER: STUB_HEADER + "\n/* edited */\n"}[rel]
        texts = {KERNEL: None, WRAPPER: None, HEADER: None}
        texts[rel] = mutated
        # pin the ORIGINAL bytes but stage mutated ones: exactly the
        # "someone edited the tree after the proof was pinned" shape
        d, f, g, m, dg, pp = build_case(dd)
        with open(pp[rel], "w", encoding="utf-8", newline="\n") as fh:
            fh.write(mutated)
        r, problems, _ = run_case(d, f, g, m, dg, dd)
        check("c%02d-%s-hash-changed" % (i, tag),
              r["status"] == "INCOMPLETE"
              and any("changed (sha256" in x for x in problems),
              "%s / %s" % (r["status"], problems))

    # 5: info_len limit value changed (hashes re-pinned to the new bytes, so
    # only the macro-value and formula-ceiling premises can catch it)
    d5d = os.path.join(tmp, "limit")
    os.makedirs(d5d)
    hdr = STUB_HEADER.replace("4096", "8192")
    d5, f5, g5, m5, dg5, _ = build_case(
        d5d, wrapper_text=STUB_WRAPPER.replace(
            GUARD_LINE, GUARD_LINE),  # guard mentions the macro, not the value
        header_text=hdr)
    r, problems, _ = run_case(d5, f5, g5, m5, dg5, d5d)
    check("c05-limit-value-changed",
          r["status"] == "INCOMPLETE"
          and any("macro CF_HACL_KDF_INFO_LIMIT" in x for x in problems),
          "%s / %s" % (r["status"], problems))

    # 6: new calling function added
    g6 = copy.deepcopy(graph)
    g6["newcomer"] = {SYMBOL}
    r, problems, _ = run_case(doc, frames, g6, machine, diags, case_dir)
    check("c06-new-caller", r["status"] == "INCOMPLETE"
          and any("unlisted function" in x for x in problems),
          "%s / %s" % (r["status"], problems))

    # 7: bypass call path - the validation statement is gone from the wrapper
    # (hashes re-pinned; the guard-count premise is what must catch it)
    d7d = os.path.join(tmp, "bypass")
    os.makedirs(d7d)
    d7, f7, g7, m7, dg7, _p7 = build_case(
        d7d, wrapper_text=STUB_WRAPPER.replace(GUARD_LINE, "/* guard removed */"))
    r, problems, _ = run_case(d7, f7, g7, m7, dg7, d7d)
    check("c07-bypass-removes-guard", r["status"] == "INCOMPLETE"
          and any("guard" in x for x in problems),
          "%s / %s" % (r["status"], problems))
    # graph-side bypass: an allowed caller is replaced by an unvalidated one
    g7b = copy.deepcopy(graph)
    g7b["evil_direct"] = {SYMBOL}
    g7b["wrapper_b"] = set()
    r, problems, _ = run_case(doc, frames, g7b, machine, diags, case_dir)
    check("c07b-graph-bypass", r["status"] == "INCOMPLETE"
          and any("caller closure" in x for x in problems),
          "%s / %s" % (r["status"], problems))

    # 8: unknown indirect call reaching the frame; and address taken
    dg8 = {"indirect": {"wrapper_a"}, "addrtaken": set()}
    r, problems, _ = run_case(doc, frames, graph, machine, dg8, case_dir)
    check("c08-indirect-call", r["status"] == "INCOMPLETE"
          and any("indirect" in x for x in problems),
          "%s / %s" % (r["status"], problems))
    dg8b = {"indirect": set(), "addrtaken": {SYMBOL}}
    r, problems, _ = run_case(doc, frames, graph, machine, dg8b, case_dir)
    check("c08b-address-taken", r["status"] == "INCOMPLETE"
          and any("materialized function address" in x for x in problems),
          "%s / %s" % (r["status"], problems))

    # 9: build configuration changed (same compiler, different flags)
    m9 = copy.deepcopy(machine)
    for k in m9["flags_by_source"]:
        m9["flags_by_source"][k] = m9["flags_by_source"][k].replace("-O2", "-O0")
    r, problems, _ = run_case(doc, frames, graph, m9, diags, case_dir)
    check("c09-build-config-changed", r["status"] == "INCOMPLETE"
          and any("required flag" in x for x in problems),
          "%s / %s" % (r["status"], problems))

    # 10: bound applied on another architecture / another compiler version
    m10 = copy.deepcopy(machine)
    m10["arch"] = "aarch64"
    r, problems, _ = run_case(doc, frames, graph, m10, diags, case_dir)
    check("c10-other-architecture", r["status"] == "INCOMPLETE"
          and any("machine profile" in x for x in problems),
          "%s / %s" % (r["status"], problems))
    m10b = copy.deepcopy(machine)
    m10b["compiler_version"] = "12.2.0"
    r, problems, _ = run_case(doc, frames, graph, m10b, diags, case_dir)
    check("c10b-other-compiler-version", r["status"] == "INCOMPLETE"
          and any("version prefix" in x for x in problems),
          "%s / %s" % (r["status"], problems))

    # 11: required .su record missing
    f11 = dict(frames)
    del f11[SYMBOL]
    r, problems, _ = run_case(doc, f11, graph, machine, diags, case_dir)
    check("c11-su-record-missing", r["status"] == "INCOMPLETE"
          and any("no .su record" in x for x in problems),
          "%s / %s" % (r["status"], problems))

    # 12: recursion with unproven bound -> INCOMPLETE, never UNBOUNDED or PASS
    g12 = copy.deepcopy(graph)
    g12[SYMBOL].add("wrapper_a")
    r, _p, _ = run_case(doc, frames, g12, machine, diags, case_dir)
    check("c12-recursion-incomplete",
          r["status"] == "INCOMPLETE" and "wrapper_a" in r["recursive"],
          "%s / %s" % (r["status"], r["recursive"]))
    d12 = copy.deepcopy(doc)
    d12["unbounded_claims"] = [{"id": "stub-cycle@1",
                                "cycle_members": [SYMBOL, "wrapper_a"],
                                "evidence": [{"kind": "synthetic",
                                              "ref": "controls"}]}]
    r, _p, _ = run_case(d12, frames, g12, machine, diags, case_dir,
                        cycles={SYMBOL, "wrapper_a"})
    check("c12b-recursion-evidenced-unbounded", r["status"] == "UNBOUNDED",
          r["status"])

    # 13: corrupted proof file
    bad1 = os.path.join(tmp, "bad1.json")
    with open(bad1, "w", encoding="utf-8") as f:
        f.write("{ not json")
    try:
        stack_bound.load_proofs(bad1)
        ok13a = False
    except stack_bound.ProofError:
        ok13a = True
    check("c13-corrupt-json", ok13a)
    d13 = copy.deepcopy(doc)
    d13["backdoor"] = {"*": "any"}
    p13 = os.path.join(tmp, "d13.json")
    with open(p13, "w", encoding="utf-8") as f:
        json.dump(d13, f)
    try:
        stack_bound.load_proofs(p13)
        ok13b = False
    except stack_bound.ProofError:
        ok13b = True
    check("c13b-unknown-key", ok13b)
    d13c = copy.deepcopy(doc)
    d13c["proofs"][0]["formula"] = 12345
    p13c = os.path.join(tmp, "d13c.json")
    with open(p13c, "w", encoding="utf-8") as f:
        json.dump(d13c, f)
    try:
        stack_bound.load_proofs(p13c)
        ok13c = False
    except stack_bound.ProofError:
        ok13c = True
    check("c13c-wrong-type", ok13c)

    # 14: wrong numeric bound in a well-formed proof
    d14 = copy.deepcopy(doc)
    d14["proofs"][0]["max_dynamic_bytes"] = 4145
    r, problems, _ = run_case(d14, frames, graph, machine, diags, case_dir)
    check("c14-wrong-bound", r["status"] == "INCOMPLETE"
          and any("claimed max_dynamic_bytes" in x for x in problems),
          "%s / %s" % (r["status"], problems))

    # 15: unknown external frame demotes the scope, never the bound claim
    g15 = copy.deepcopy(graph)
    g15["wrapper_a"].add("weird_ext")
    r, _p, _ = run_case(doc, frames, g15, machine, diags, case_dir)
    check("c15-unknown-external-internal-scope",
          r["status"] == "CONTRACT_BOUNDED"
          and r["scope"] == "internal-chain"
          and any(x.startswith("weird_ext") for x in r["ext_unknown"]),
          "%s %s %s" % (r["status"], r["scope"], r["ext_unknown"]))
    d15 = copy.deepcopy(doc)
    d15["external_frames"] = {"weird_ext": {"class": "pinned_lib",
                                            "bound": "constant", "bytes": 8}}
    r, _p, _ = run_case(d15, frames, g15, machine, diags, case_dir)
    check("c15b-known-external-full-path",
          r["status"] == "CONTRACT_BOUNDED"
          and r["scope"] == "full-examined-path"
          and r["total"] == r["internal_total"] + 8,
          "%s %s %d/%d" % (r["status"], r["scope"], r["total"],
                           r["internal_total"]))

    # 16/17: real compiled GCC kind fixtures
    cc = _find_gcc(cc_hint)
    fdir = os.path.join(tmp, "kinds")
    os.makedirs(fdir)
    compiled = False
    if cc:
        shutil.copyfile(FIXTURE_C, os.path.join(fdir, "kinds.c"))
        p = subprocess.run([cc, "-O2", "-fstack-usage", "-c", "kinds.c",
                            "-o", "kinds.o"], cwd=fdir,
                           capture_output=True, text=True, timeout=120)
        if p.returncode == 0 and os.path.isfile(os.path.join(fdir, "kinds.su")):
            compiled = True
        else:
            print("NOTE fixture compile did not produce .su (%s): %s"
                  % (p.returncode, (p.stderr or "").strip()[:200]))
    if not cc:
        print("NOTE no C compiler found: the two real-compiled kind fixtures "
              "are skipped; the synthetic controls still ran")
    if compiled:
        recs, unparsed = stack_analysis.parse_su_files(fdir)
        check("c16-fixture-parses", unparsed == 0 and len(recs) == 3,
              "recs=%s unparsed=%d" % (sorted(recs), unparsed))
        k_static = recs.get("stack_usage_static", (None, None, None))[2]
        k_dyn = recs.get("stack_usage_dynamic", (None, None, None))[2]
        k_bnd = recs.get("stack_usage_dynamic_bounded", (None, None, None))[2]
        check("c16-static-kind", k_static == "static", str(k_static))
        check("c16-dynamic-kind", k_dyn == "dynamic", str(k_dyn))
        check("c16-bounded-kind", k_bnd == "dynamic,bounded", str(k_bnd))
        if k_bnd == "dynamic,bounded":
            rec = recs["stack_usage_dynamic_bounded"]
            r = stack_analysis.classify_root(
                "stack_usage_dynamic_bounded",
                {"stack_usage_dynamic_bounded": set()}, recs, {}, doc, set())
            check("c16b-compiler-bounded-single-count",
                  r["status"] == "COMPILER_BOUNDED"
                  and r["internal_total"] == rec[0]
                  and r["compiler_ct"] == 1,
                  "%s %d vs %d" % (r["status"], r["internal_total"], rec[0]))
            check("c16c-bound-ge-static-part", rec[0] >= 400, str(rec[0]))
        if k_dyn == "dynamic":
            r = stack_analysis.classify_root(
                "stack_usage_dynamic",
                {"stack_usage_dynamic": set()}, recs, {}, doc, set())
            check("c17-plain-dynamic-incomplete",
                  r["status"] == "INCOMPLETE", r["status"])

    # ------------------------------------------------------------------
    # real-repo premise tripwire: the shipped proof file must match the
    # sources in this checkout (digests, macro value, guard occurrences)
    try:
        live = stack_bound.load_proofs(stack_bound.DEFAULT_PROOFS)
        oklive, why = True, []
        for pr in live["proofs"]:
            for s in pr["sources"]:
                p = os.path.join(REPO, *s["path"].split("/"))
                if not os.path.isfile(p) or stack_bound.sha256_file(p) != \
                        s["sha256"]:
                    oklive = False
                    why.append("hash %s" % s["path"])
            for mn, ms in pr["macro_values"].items():
                v = stack_bound.read_macro_value(
                    os.path.join(REPO, *ms["file"].split("/")), mn)
                if v != ms["value"]:
                    oklive = False
                    why.append("macro %s=%r" % (mn, v))
            for g in pr["guards"]:
                p = os.path.join(REPO, *g["file"].split("/"))
                with open(p, encoding="utf-8", errors="replace") as f:
                    n = len(re.findall(g["pattern"], f.read(), re.MULTILINE))
                if n != g["count"]:
                    oklive = False
                    why.append("guard %s x%d" % (g["file"], n))
        check("live-repo-premises-match-pin", oklive, ", ".join(why))
    except stack_bound.ProofError as e:
        check("live-repo-premises-match-pin", False, str(e))

    # evaluator hardening: no eval, and unknown identifiers are refused
    ok_eval = False
    try:
        stack_bound.eval_int_expr("__import__('os').system('echo x')")
    except ValueError:
        ok_eval = True
    check("expr-rejects-code", ok_eval)
    check("expr-align-up", stack_bound.eval_int_expr(
        "align_up(info_len + 33, 16)", {"info_len": 4096}) == 4144)
    check("expr-macro-cast", stack_bound.eval_int_expr(
        "((size_t)4096)") == 4096)
    check("macro-reader", stack_bound.read_macro_value(
        paths[HEADER], "CF_HACL_KDF_INFO_LIMIT") == 4096)

    print("STACK_BOUND_CONTROLS: %d check(s), %d failure(s)"
          % (_checks, len(_failures)))
    return 0 if not _failures else 1


if __name__ == "__main__":
    sys.exit(main())
