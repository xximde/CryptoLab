"""Derive the SLH-DSA-SHA2-256f KAT header from the official CAVP vectors.

The vectors are NIST's published SLH-DSA (FIPS 205) sample results, kept in the
audited source catalog under FINAL/slh-dsa-sha2-256f/test/acvp/.acvp-data. Two
interfaces are derivable:

  internal (default)  -- the no-context interface the kernel-level KAT
                         (test_kat_slhdsa.c) drives directly; kept exactly as
                         it was before the OQ-1 adapter change.
  pure (--interface pure) -- the external/pure interface (preHash=pure), empty
                         context for the cases the CryptoLab API can drive and
                         one context-carrying case for the kernel's context
                         machinery. This is the interface the public adapter
                         exposes since owner decision OQ-1.

Every embedded signature was produced by NIST's reference implementation, so
no vector is a signature created by this wrapper: the header cannot become a
self-referential oracle.

Usage:
    python tests/gen_slh_kat.py <acvp-data-dir> [out-header] [--interface pure]
Where <acvp-data-dir> is the directory holding SLH-DSA-keyGen-FIPS205/,
SLH-DSA-sigGen-FIPS205/ and SLH-DSA-sigVer-FIPS205/.
"""
import hashlib
import json
import os
import sys

ALG = "SLH-DSA-SHA2-256f"
OUT_DEFAULT = "tests/data/slh-dsa-sha2-256f/expected_test_vectors.h"
OUT_PURE_DEFAULT = "tests/data/slh-dsa-sha2-256f/pure_test_vectors.h"
# Re-deriving must produce the same file, so the selection is explicit rather
# than "the first few cases the iterator happened to yield".
KEYGEN_CASES = 3
SIGGEN_DETERMINISTIC_CASES = 3
SIGGEN_RANDOMIZED_CASES = 1
SIGVER_CASES = 4
LINE_BYTES = 12


def load(files_dir, mode):
    base = os.path.join(files_dir, "SLH-DSA-%s-FIPS205" % mode)
    with open(os.path.join(base, "prompt.json"), encoding="utf-8") as f:
        prompt = json.load(f)
    with open(os.path.join(base, "expectedResults.json"), encoding="utf-8") as f:
        expect = json.load(f)
    return prompt, expect, base


def digest(path):
    with open(path, "rb") as f:
        return hashlib.sha256(f.read()).hexdigest()


def pick_interface(prompt, expect, interface, deterministic=None):
    """One group with the requested signatureInterface, optionally by determinism.

    sigVer carries no determinism flag, so None means "whichever group exists"
    and the uniqueness requirement still applies. "external" additionally
    requires preHash=pure, so a future pre-hash group cannot be picked up
    silently by this selector.
    """
    groups = [g for g in prompt["testGroups"]
              if g.get("signatureInterface") == interface
              and (interface != "external" or g.get("preHash") == "pure")
              and (deterministic is None
                   or bool(g.get("deterministic")) == deterministic)
              and g.get("parameterSet") == ALG]
    if len(groups) != 1:
        raise SystemExit("expected one %s interface=%s group, got %d"
                         % ("deterministic" if deterministic else "randomized"
                            if deterministic is not None else "any",
                            interface, len(groups)))
    g = groups[0]
    by_id = {t["tcId"]: t for t in next(e for e in expect["testGroups"]
                                        if e["tgId"] == g["tgId"])["tests"]}
    out = []
    for t in g["tests"]:
        e = by_id.get(t["tcId"])
        if e is None:
            raise SystemExit("no expected result for tcId %s" % t["tcId"])
        out.append((t, e))
    return g, out


def pick_internal(prompt, expect, deterministic=None):
    """Backward-compatible wrapper for the internal-interface selection."""
    return pick_interface(prompt, expect, "internal", deterministic)


def rows(hexed):
    """Byte-literal rows; one row per LINE_BYTES bytes, always terminated."""
    out = []
    for i in range(0, len(hexed), LINE_BYTES * 2):
        vals = ", ".join("0x" + hexed[j:j + 2]
                         for j in range(i, min(i + LINE_BYTES * 2, len(hexed)), 2))
        out.append("    %s," % vals)
    return out or ["    /* empty */,"]


def matrix(name, values, width):
    """Emit `static const uint8_t name[count][width]`.

    The element count and the row width are written into the declaration, so a
    vector whose byte count disagrees with the CAVP record cannot compile: the
    header is self-checking without needing a decoder at run time.
    """
    for v in values:
        if len(v) // 2 != width:
            raise SystemExit("%s: entry of %d bytes, expected %d"
                             % (name, len(v) // 2, width))
    lines = ["static const uint8_t %s[%d][%d] = {" % (name, len(values), width)]
    for v in values:
        lines.append("    {")
        lines.extend(rows(v.lower()))
        lines.append("    },")
    lines.append("};")
    return "\n".join(lines)


def ragged(name, values):
    """Emit one explicitly-sized array per vector plus a pointer/length table.

    Used where the group's entries differ in length (messages, malformed
    signatures). Each array declares its own size, so the same compile-time
    guarantee holds as in matrix().
    """
    lines = []
    for i, v in enumerate(values):
        lines.append("static const uint8_t %s_%d[%d] = {"
                     % (name, i, len(v) // 2))
        lines.extend(rows(v.lower()))
        lines.append("};")
    lines.append("static const uint8_t *const %s[%d] = {%s};" %
                 (name, len(values),
                  ", ".join("%s_%d" % (name, i) for i in range(len(values)))))
    lines.append("static const size_t %s_len[%d] = {%s};" %
                 (name, len(values),
                  ", ".join("sizeof %s_%d" % (name, i)
                           for i in range(len(values)))))
    return "\n".join(lines)


def tc_ids(prefix, cases):
    return ["#define %s_COUNT %d" % (prefix, len(cases)),
            "static const unsigned %s_tc[] = {%s};" %
            (prefix.lower(), ", ".join(str(t["tcId"]) for t, _ in cases))]


def emit_pure(files_dir, out, interface, dirs,
              siggen_prompt, siggen_expect, sigver_prompt, sigver_expect):
    """The external/pure header: empty-context cases for the public API plus
    one context-carrying case for the kernel's pure context machinery, and the
    official over-long sigVer negative. Signatures are NIST-produced."""
    _keygen_dir, siggen_dir, sigver_dir = dirs
    det_g, det_all = pick_interface(siggen_prompt, siggen_expect, "external",
                                    True)
    rnd_g, rnd_all = pick_interface(siggen_prompt, siggen_expect, "external",
                                    False)
    empty_det = [(t, e) for t, e in det_all if t.get("context") == ""]
    ctx_det = [(t, e) for t, e in det_all if t.get("context") != ""]
    empty_rnd = [(t, e) for t, e in rnd_all if t.get("context") == ""]
    if len(empty_det) != 1 or len(empty_rnd) != 1 or not ctx_det:
        raise SystemExit(
            "pure sigGen groups: expected exactly one empty-context case per "
            "group and at least one context-carrying deterministic case "
            "(got %d empty det, %d empty rnd, %d ctx det)"
            % (len(empty_det), len(empty_rnd), len(ctx_det)))
    sg_cases = empty_det
    sg_rand_cases = empty_rnd
    sg_ctx = ctx_det[:1]
    _ver_g, ver_all = pick_interface(sigver_prompt, sigver_expect, "external")
    overlong = [(t, e) for t, e in ver_all
                if t.get("context") == "" and not e["testPassed"]
                and len(t["signature"]) // 2 != 49856]
    if len(overlong) != 1:
        raise SystemExit("pure sigVer: expected exactly one empty-context "
                         "malformed over-long case, got %d" % len(overlong))
    sv_cases = overlong

    provenance = [
        "/*",
        " * SLH-DSA-SHA2-256f PURE (FIPS 205 external interface) KAT vectors,",
        " * generated by tests/gen_slh_kat.py --interface pure. Do not edit by",
        " * hand; re-derive from the vector files.",
        " *",
        " * Source: NIST CAVP FIPS 205 SLH-DSA sample vectors, %s (algorithm %s)." % (
            os.path.basename(os.path.dirname(files_dir.rstrip("/"))), ALG),
        " * Interface: signatureInterface=external, preHash=pure -- the standard",
        " * pure form of FIPS 205 (domain separator 0x00 before ctx and message).",
        " * The CryptoLab public API exposes pure signing with an empty context",
        " * (owner decision OQ-1), so the empty-context cases are the ones the",
        " * API can drive; the context-carrying case exercises the kernel's",
        " * context machinery directly (test_kat_slhdsa.c).",
        " *",
        " * Every embedded signature was produced by NIST's reference",
        " * implementation; none is the product of this wrapper, so the header",
        " * cannot become a self-referential oracle.",
        " *",
        " * Selection, stated explicitly:",
        " *   sigGen deterministic, empty context: tcIds %s;"
        % ", ".join(str(t["tcId"]) for t, _ in sg_cases),
        " *   sigGen randomized (rho = additionalRandomness), empty context: tcIds %s;"
        % ", ".join(str(t["tcId"]) for t, _ in sg_rand_cases),
        " *   sigGen deterministic with non-empty context (kernel-level only): tcIds %s;"
        % ", ".join(str(t["tcId"]) for t, _ in sg_ctx),
        " *   sigVer empty-context malformed over-long signature (expected fail): tcIds %s;"
        % ", ".join(str(t["tcId"]) for t, _ in sv_cases),
        " * Same-length tampered and truncated negatives are derived in the test",
        " * from the embedded positive vectors by mutation, not embedded here.",
        " *",
        " * sha256 of the vector files this header was derived from:",
        " *   sigGen  prompt %s" % digest(os.path.join(siggen_dir, "prompt.json")),
        " *   sigGen  expect %s" % digest(os.path.join(siggen_dir, "expectedResults.json")),
        " *   sigVer  prompt %s" % digest(os.path.join(sigver_dir, "prompt.json")),
        " *   sigVer  expect %s" % digest(os.path.join(sigver_dir, "expectedResults.json")),
        " *",
        " * Each vector is an array whose declared size is the CAVP byte count, so a",
        " * truncated or extended vector is a compile error rather than a silent",
        " * mismatch; no decoder is involved.",
        " */",
        "#ifndef CRYPTO_TESTS_SLHDSA256F_PURE_VECTORS_H",
        "#define CRYPTO_TESTS_SLHDSA256F_PURE_VECTORS_H",
        "",
        "#include <stddef.h>",
        "#include <stdint.h>",
        "",
    ]

    body = (
        tc_ids("SLH_PURE_SIGN_DET", sg_cases)
        + [matrix("slh_pure_sign_det_sk", [t["sk"] for t, _ in sg_cases], 128),
           ragged("slh_pure_sign_det_msg", [t["message"] for t, _ in sg_cases]),
           matrix("slh_pure_sign_det_sig", [e["signature"] for _, e in sg_cases],
                  49856),
           "",
           ]
        + tc_ids("SLH_PURE_SIGN_RND", sg_rand_cases)
        + [matrix("slh_pure_sign_rnd_sk", [t["sk"] for t, _ in sg_rand_cases], 128),
           matrix("slh_pure_sign_rnd_addrnd",
                  [t["additionalRandomness"] for t, _ in sg_rand_cases], 32),
           ragged("slh_pure_sign_rnd_msg", [t["message"] for t, _ in sg_rand_cases]),
           matrix("slh_pure_sign_rnd_sig", [e["signature"] for _, e in sg_rand_cases],
                  49856),
           "",
           ]
        + tc_ids("SLH_PURE_SIGN_CTX", sg_ctx)
        + [matrix("slh_pure_sign_ctx_sk", [t["sk"] for t, _ in sg_ctx], 128),
           ragged("slh_pure_sign_ctx_context", [t["context"] for t, _ in sg_ctx]),
           ragged("slh_pure_sign_ctx_msg", [t["message"] for t, _ in sg_ctx]),
           matrix("slh_pure_sign_ctx_sig", [e["signature"] for _, e in sg_ctx],
                  49856),
           "",
           ]
        + tc_ids("SLH_PURE_VERIFY", sv_cases)
        + [matrix("slh_pure_verify_pk", [t["pk"] for t, _ in sv_cases], 64),
           ragged("slh_pure_verify_msg", [t["message"] for t, _ in sv_cases]),
           ragged("slh_pure_verify_sig", [t["signature"] for t, _ in sv_cases]),
           "",
           "#endif /* CRYPTO_TESTS_SLHDSA256F_PURE_VECTORS_H */",
           "",
           ])
    text = "\n".join(provenance + body)
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with open(out, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)
    print("wrote %s (%d bytes): sign det %d, sign rnd %d, sign ctx %d, verify %d"
          % (out, len(text), len(sg_cases), len(sg_rand_cases), len(sg_ctx),
             len(sv_cases)))
    return 0


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 2
    files_dir = argv[1]
    rest = argv[2:]
    interface = "internal"
    if "--interface" in rest:
        i = rest.index("--interface")
        if i + 1 >= len(rest):
            raise SystemExit("--interface requires an argument")
        interface = rest[i + 1]
        rest = rest[:i] + rest[i + 2:]
    if interface not in ("internal", "pure"):
        raise SystemExit("unknown interface %r" % interface)
    out = rest[0] if rest else OUT_DEFAULT
    if interface == "pure" and out == OUT_DEFAULT:
        out = OUT_PURE_DEFAULT

    keygen_prompt, keygen_expect, keygen_dir = load(files_dir, "keyGen")
    siggen_prompt, siggen_expect, siggen_dir = load(files_dir, "sigGen")
    sigver_prompt, sigver_expect, sigver_dir = load(files_dir, "sigVer")

    if interface == "pure":
        return emit_pure(files_dir, out, interface,
                         (keygen_dir, siggen_dir, sigver_dir),
                         siggen_prompt, siggen_expect,
                         sigver_prompt, sigver_expect)

    kgroups = [g for g in keygen_prompt["testGroups"] if g.get("parameterSet") == ALG]
    if len(kgroups) != 1:
        raise SystemExit("expected one %s keyGen group" % ALG)
    kcases = list(zip(kgroups[0]["tests"],
                      next(e for e in keygen_expect["testGroups"]
                           if e["tgId"] == kgroups[0]["tgId"])["tests"]))[:KEYGEN_CASES]
    sg_group, sg_cases = pick_internal(siggen_prompt, siggen_expect, deterministic=True)
    sg_rand_group, sg_rand_cases = pick_internal(siggen_prompt, siggen_expect,
                                                 deterministic=False)
    sg_rand_cases = sg_rand_cases[:SIGGEN_RANDOMIZED_CASES]
    sg_cases = sg_cases[:SIGGEN_DETERMINISTIC_CASES]
    sv_group, sv_cases = pick_internal(sigver_prompt, sigver_expect)
    # Take the classes that matter explicitly: one accepted signature, malformed
    # lengths, and a same-length forgery. Slicing the group instead could have
    # produced a header with no positive vector at all.
    sv_valid = [c for c in sv_cases if c[1]["testPassed"]]
    sv_badlen = [c for c in sv_cases if not c[1]["testPassed"]
                 and len(c[0]["signature"]) // 2 != 49856]
    sv_tampered = [c for c in sv_cases if not c[1]["testPassed"]
                   and len(c[0]["signature"]) // 2 == 49856]
    if not sv_valid or not sv_badlen or not sv_tampered:
        raise SystemExit("sigVer group lacks one of: accepted, wrong-length, tampered")
    sv_cases = (sv_valid[:1] + sv_badlen[:2] + sv_tampered[:1]
                + [c for c in sv_cases
                   if c not in sv_valid[:1] + sv_badlen[:2] + sv_tampered[:1]]
                )[:SIGVER_CASES]

    provenance = [
        "/*",
        " * SLH-DSA-SHA2-256f known-answer vectors, generated by tests/gen_slh_kat.py.",
        " *",
        " * Source: NIST CAVP FIPS 205 SLH-DSA sample vectors, %s (algorithm %s)." % (
            os.path.basename(os.path.dirname(files_dir.rstrip("/"))), ALG),
        " * Signature interface: internal (no context string) only, which is the interface the",
        " * CryptoLab sign API exposes. Do not edit by hand; re-derive from the vector files.",
        " *",
        " * sha256 of the vector files this header was derived from:",
        " *   keyGen  prompt %s" % digest(os.path.join(keygen_dir, "prompt.json")),
        " *   keyGen  expect %s" % digest(os.path.join(keygen_dir, "expectedResults.json")),
        " *   sigGen  prompt %s" % digest(os.path.join(siggen_dir, "prompt.json")),
        " *   sigGen  expect %s" % digest(os.path.join(siggen_dir, "expectedResults.json")),
        " *   sigVer  prompt %s" % digest(os.path.join(sigver_dir, "prompt.json")),
        " *   sigVer  expect %s" % digest(os.path.join(sigver_dir, "expectedResults.json")),
        " *",
        " * Each vector is an array whose declared size is the CAVP byte count, so a",
        " * truncated or extended vector is a compile error rather than a silent",
        " * mismatch; no decoder is involved.",
        " */",
        "#ifndef CRYPTO_TESTS_SLHDSA256F_VECTORS_H",
        "#define CRYPTO_TESTS_SLHDSA256F_VECTORS_H",
        "",
        "#include <stddef.h>",
        "#include <stdint.h>",
        "",
    ]


    body = (
        tc_ids("SLH_KAT_KEYGEN", kcases)
        + [matrix("slh_kat_keygen_skseed", [t["skSeed"] for t, _ in kcases], 32),
           matrix("slh_kat_keygen_skprf", [t["skPrf"] for t, _ in kcases], 32),
           matrix("slh_kat_keygen_pkseed", [t["pkSeed"] for t, _ in kcases], 32),
           matrix("slh_kat_keygen_sk", [e["sk"] for _, e in kcases], 128),
           matrix("slh_kat_keygen_pk", [e["pk"] for _, e in kcases], 64),
           "",
           ]
        + tc_ids("SLH_KAT_SIGN_DET", sg_cases)
        + [matrix("slh_kat_sign_det_sk", [t["sk"] for t, _ in sg_cases], 128),
           ragged("slh_kat_sign_det_msg", [t["message"] for t, _ in sg_cases]),
           matrix("slh_kat_sign_det_sig", [e["signature"] for _, e in sg_cases], 49856),
           "",
           ]
        + tc_ids("SLH_KAT_SIGN_RND", sg_rand_cases)
        + [matrix("slh_kat_sign_rnd_sk", [t["sk"] for t, _ in sg_rand_cases], 128),
           matrix("slh_kat_sign_rnd_addrnd",
                  [t["additionalRandomness"] for t, _ in sg_rand_cases], 32),
           ragged("slh_kat_sign_rnd_msg", [t["message"] for t, _ in sg_rand_cases]),
           matrix("slh_kat_sign_rnd_sig", [e["signature"] for _, e in sg_rand_cases], 49856),
           "",
           ]
        + tc_ids("SLH_KAT_VERIFY", sv_cases)
        + [matrix("slh_kat_verify_pk", [t["pk"] for t, _ in sv_cases], 64),
           ragged("slh_kat_verify_msg", [t["message"] for t, _ in sv_cases]),
           ragged("slh_kat_verify_sig", [t["signature"] for t, _ in sv_cases]),
           "static const int slh_kat_verify_pass[] = {%s};" % ", ".join(
               "1" if e["testPassed"] else "0" for _, e in sv_cases),
           "",
           "#endif /* CRYPTO_TESTS_SLHDSA256F_VECTORS_H */",
           "",
           ])
    text = "\n".join(provenance + body)
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with open(out, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)
    print("wrote %s (%d bytes): keygen %d, sign det %d, sign rnd %d, verify %d" % (
        out, len(text), len(kcases), len(sg_cases), len(sg_rand_cases), len(sv_cases)))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
