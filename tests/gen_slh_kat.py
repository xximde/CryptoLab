"""Derive the SLH-DSA-SHA2-256f KAT header from the official CAVP vectors.

The vectors are NIST's published SLH-DSA (FIPS 205) sample results, kept in the
audited source catalog under FINAL/slh-dsa-sha2-256f/test/acvp/.acvp-data. Only
the *internal* signature interface is taken from them: that is the interface
without a context string, which is what the CryptoLab sign API exposes. The
external-interface groups stay unused here rather than being smuggled in through
an API that documents no context.

Usage:
    python tests/gen_slh_kat.py <acvp-data-dir> [out-header]
Where <acvp-data-dir> is the directory holding SLH-DSA-keyGen-FIPS205/,
SLH-DSA-sigGen-FIPS205/ and SLH-DSA-sigVer-FIPS205/.
"""
import hashlib
import json
import os
import sys

ALG = "SLH-DSA-SHA2-256f"
OUT_DEFAULT = "tests/data/slh-dsa-sha2-256f/expected_test_vectors.h"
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


def pick_internal(prompt, expect, deterministic=None):
    """The no-context (internal interface) group, optionally by determinism.

    sigVer carries no determinism flag, so None means "whichever internal group
    exists" and the uniqueness requirement still applies.
    """
    groups = [g for g in prompt["testGroups"]
              if g.get("signatureInterface") == "internal"
              and (deterministic is None
                   or bool(g.get("deterministic")) == deterministic)
              and g.get("parameterSet") == ALG]
    if len(groups) != 1:
        raise SystemExit("expected one internal interface=%s group, got %d"
                         % ("deterministic" if deterministic else "randomized",
                            len(groups)))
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


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 2
    files_dir = argv[1]
    out = argv[2] if len(argv) > 2 else OUT_DEFAULT

    keygen_prompt, keygen_expect, keygen_dir = load(files_dir, "keyGen")
    siggen_prompt, siggen_expect, siggen_dir = load(files_dir, "sigGen")
    sigver_prompt, sigver_expect, sigver_dir = load(files_dir, "sigVer")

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

    def tc_ids(prefix, cases):
        return ["#define %s_COUNT %d" % (prefix, len(cases)),
                "static const unsigned %s_tc[] = {%s};" %
                (prefix.lower(), ", ".join(str(t["tcId"]) for t, _ in cases))]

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
