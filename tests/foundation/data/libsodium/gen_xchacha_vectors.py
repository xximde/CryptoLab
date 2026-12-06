#!/usr/bin/env python3
"""Deterministic generator for the XChaCha20 / XChaCha20-Poly1305 known-answer
vectors of draft-irtf-cfrg-xchacha-03, Appendix A.3.

Input (verbatim, byte-pinned): xchacha-a3-vectors.txt beside this script. It is
Appendix A.3 ("Developer-Friendly Test Vectors", the hex form of the worked
examples in A.1 and A.2) sliced out of the plain-text Internet-Draft at
  https://www.ietf.org/archive/id/draft-irtf-cfrg-xchacha-03.txt
without reformatting:

  full document  36930 bytes, SHA-256 fa796b50265eeee383d40e82fed880267c7835e1b3d64c50c4f06162adaa1cfd
  section A.3     6228 bytes, SHA-256 dc1ec73e0fde6844a7491ee068dc9d370f344099810c6266899ea0f6344116e6

The document is an expired IRTF Internet-Draft, not a published RFC, and saying
so matters: it is the only public vector set for AEAD_XChaCha20_Poly1305, and
the same three vectors are reproduced independently by libsodium's own test
suite and by Go's x/crypto. Three vectors are emitted -- one AEAD vector
(A.3.1) and two XChaCha20 stream vectors with block counter 0 and 1
(A.3.2.1, A.3.2.2). The counter-1 vector is what puts a non-zero block index on
the wrapper's counter argument, which the counter-0 vector cannot reach.

A.3.1 also publishes "Poly1305 Key", the one-time key the AEAD derives from
block 0 of the inner ChaCha20-Poly1305 stream, and the draft states the inner
12-byte nonce as "IV[16:24]" behind a "32-bit fixed-common part" of zeros.
Neither is reachable through CryptoLab's API: the subkey and the one-time key
are stack locals inside the imported translation units, and D-7 keeps the
wrapper to what upstream exposes. Both are parsed, checked and then dropped, so
the header carries no field nothing consumes.

The generator does not trust the draft to be self-consistent; it checks it:
  - every field is hex, and every fixed length matches the construction (32-byte
    key, 24-byte nonce, 16-byte tag, the "fixed-common part" is four zero bytes),
  - plaintext XOR keystream equals ciphertext for both stream vectors,
  - ciphertext length equals plaintext length for the AEAD vector,
  - the two stream vectors are one keystream read at different block offsets:
    keystream(counter=1)[0:240] == keystream(counter=0)[64:304].
That last relation is the statement that XChaCha20 is counter mode over a
64-byte block and that the wrapper's counter argument means a block index.
Separately, all three vectors were re-derived from the constructions
themselves -- HChaCha20, ChaCha20 and Poly1305 written from their specifications
with no libsodium or CryptoLab code -- and matched byte for byte, including the
AEAD ciphertext, the tag and the one-time key, which is what confirms that the
nonce split the draft documents is the split libsodium implements.

Output: kat_xchacha.h, byte-stable, so the file in the tree can be pinned by
digest and re-derived by the CTest gate check_libsodium_vectors.

Usage:
  python gen_xchacha_vectors.py write
  python gen_xchacha_vectors.py check
  python gen_xchacha_vectors.py selftest
"""

import argparse
import hashlib
import io
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SRC_NAME = "xchacha-a3-vectors.txt"
HDR_NAME = "kat_xchacha.h"

SRC_SHA256 = ("dc1ec73e0fde6844a7491ee068dc9d370f344099810c6266899ea0f6344116e6",
              6228)
DOC_SHA256 = ("fa796b50265eeee383d40e82fed880267c7835e1b3d64c50c4f06162adaa1cfd",
              36930)

SECTION = {("1",): "aead", ("2", "1"): "stream0", ("2", "2"): "stream1"}
# Longest label first: "Poly1305 Key:" must not be read as "Key:".
LABELS = ("Plaintext", "Keystream", "Ciphertext", "Poly1305 Key",
          "32-bit fixed-common part", "AAD", "Tag", "Key", "IV", "Counter")
HEAD = re.compile(r"^A\.3(?:\.(\d+))?(?:\.(\d+))?(?:\.(\d+))?\.\s*(.*)$")
HEAD_CTR = re.compile(r"Block Counter = (\d)")
# The slice is kept as published, page furniture included.
FURNITURE = re.compile(r"^(Internet-Draft|Arciszewski)")
HEX = re.compile(r"[0-9a-f]+")
FIELDS = ("key", "nonce", "ad", "pt", "ct", "tag", "ks", "counter")


def parse(text):
    """Parse Appendix A.3 into {section: {label: value}}.

    Raises on anything that does not match the published shape -- a silent skip
    would shrink the suite without anyone noticing.
    """
    out, cur, last = {}, None, None

    def open_section(ids, title):
        nonlocal cur, last
        if cur is not None:
            _close(out[cur])
        name = SECTION.get(ids)
        if name is None:
            cur = None
            return None
        if name in out:
            raise ValueError("section %s appears twice" % name)
        out[name] = {}
        cur = name
        last = None
        m = HEAD_CTR.search(title)
        if m:
            out[name]["HeadCounter"] = m.group(1)
        return name

    for raw in text.splitlines():
        line = raw.strip()
        m = HEAD.match(line)
        if m:
            open_section(tuple(g for g in m.groups()[:3] if g), m.group(4))
            continue
        if FURNITURE.match(line) or not line:
            continue
        for lab in LABELS:
            if line.startswith(lab + ":"):
                if cur is None:
                    raise ValueError("%s outside a known A.3 subsection" % lab)
                if lab in out[cur]:
                    raise ValueError("duplicate %s in %s" % (lab, cur))
                out[cur][lab] = line[len(lab) + 1:].strip().replace(" ", "")
                last = lab
                break
        else:
            if cur is None:
                continue
            if last is not None and not HEX.fullmatch(line):
                raise ValueError("unexpected line while reading %s in %s: %r"
                                 % (last, cur, line))
            if not HEX.fullmatch(line):
                continue                        # prose, outside any field
            if last is None:
                raise ValueError("bare hex with no open field in %s: %r" % (cur, line))
            if len(out[cur][last]) >= 1024:
                raise ValueError("%s in %s exceeds any published field" % (last, cur))
            out[cur][last] += line
    if cur is not None:
        _close(out[cur])
    for name in SECTION.values():
        if name not in out:
            raise ValueError("section %s not found in the pinned slice" % name)
    return _normalize(out)


def _close(fields):
    """Every field has to have received a value; an empty one means the label
    survived and its hex did not."""
    for lab, val in fields.items():
        if not val:
            raise ValueError("empty value for %s" % lab)
        if HEX.fullmatch(val) is None:
            raise ValueError("non-hex in %s: %r" % (lab, val))


def _normalize(sections):
    """Rename the published labels onto the suite's field names and enforce the
    lengths and relations the construction implies."""
    out = {}
    for name, raw in sections.items():
        v = {"key": raw.get("Key", ""), "nonce": raw.get("IV", ""),
             "ad": raw.get("AAD", ""), "pt": raw.get("Plaintext", ""),
             "ct": raw.get("Ciphertext", ""), "tag": raw.get("Tag", ""),
             "ks": raw.get("Keystream", ""), "counter": raw.get("Counter", ""),
             "poly_key": raw.get("Poly1305 Key", ""),
             "fixed": raw.get("32-bit fixed-common part", ""),
             "head": raw.get("HeadCounter", "")}
        for f in FIELDS:
            if v[f] and not HEX.fullmatch(v[f]):
                raise ValueError("%s.%s is not hex" % (name, f))
        need = ("key", "nonce", "counter") + ("pt", "ks", "ct")
        if name == "aead":
            need = ("key", "nonce", "ad", "pt", "ct", "tag")
        for f in need:
            if not v[f]:
                raise ValueError("%s: published %s is missing" % (name, f))
        if len(v["key"]) != 64:
            raise ValueError("%s: key is not 32 bytes" % name)
        if len(v["nonce"]) != 48:
            raise ValueError("%s: nonce is not 24 bytes" % name)
        if name == "aead":
            out[name] = v
            continue
        if v["counter"] not in ("0", "1"):
            raise ValueError("%s: block counter is %r" % (name, v["counter"]))
        if v["head"] and v["head"] != v["counter"]:
            raise ValueError("%s: the section heading says counter %s, the field "
                             "says %s" % (name, v["head"], v["counter"]))
        out[name] = v
    for name in ("stream0", "stream1"):
        v = out[name]
        if not (len(v["pt"]) == len(v["ks"]) == len(v["ct"]) == 608):
            raise ValueError("%s: pt/ks/ct are not three equal 304-byte rows "
                             "(%d/%d/%d)" % (name, len(v["pt"]) // 2,
                                             len(v["ks"]) // 2, len(v["ct"]) // 2))
        if v["counter"] != name[-1]:
            raise ValueError("%s: counter %s disagrees with the section number"
                             % (name, v["counter"]))
        pt, ks, ct = (bytes.fromhex(v[f]) for f in ("pt", "ks", "ct"))
        if bytes(a ^ b for a, b in zip(pt, ks)) != ct:
            raise ValueError("%s: plaintext XOR keystream != ciphertext" % name)
    a = out["aead"]
    if len(a["tag"]) != 32:
        raise ValueError("aead: tag is not 16 bytes")
    if len(a["ct"]) != len(a["pt"]) or not a["ct"]:
        raise ValueError("aead: ct/msg length mismatch")
    if len(a["poly_key"]) != 64:
        raise ValueError("aead: the published one-time key is not 32 bytes")
    if a["fixed"] != "00000000":
        raise ValueError("aead: the fixed-common part is %r, not four zero bytes"
                         % a["fixed"])
    if a["key"] != out["stream0"]["key"]:
        raise ValueError("the AEAD and stream vectors do not share a key")
    k0 = bytes.fromhex(out["stream0"]["ks"])
    k1 = bytes.fromhex(out["stream1"]["ks"])
    # Counter 1 starts one 64-byte block further into the same keystream. Only
    # the overlapping span can be compared: the vectors stop at 304 bytes.
    if len(k1) < len(k0) - 64 or k1[:len(k0) - 64] != k0[64:]:
        raise ValueError("the two stream vectors are not the same keystream at a "
                         "one-block offset")
    return out


def unhex(v, field, name, nbytes=None):
    b = bytes.fromhex(v[field])
    if nbytes is not None and len(b) != nbytes:
        raise ValueError("%s.%s is %d bytes, expected %d" % (name, field, len(b), nbytes))
    return b


def arr(name, b, comment=None):
    row = ", ".join("0x%02x" % c for c in b)
    return "static const uint8_t %s[%d] = {\n    %s\n};%s\n" % (
        name, len(b), row, ("  /* %s */" % comment if comment else ""))


def emit(vecs):
    s0, s1, ae = vecs["stream0"], vecs["stream1"], vecs["aead"]
    pt = unhex(s0, "pt", "stream0")
    ks0 = unhex(s0, "ks", "stream0")
    ks1 = unhex(s1, "ks", "stream1")
    parts = [
        "#define KAT_XCHACHA_KEY_LEN 32u",
        "#define KAT_XCHACHA_NONCE_LEN 24u",
        "#define KAT_XCHACHA_TAG_LEN 16u",
        "#define KAT_XCHACHA_STREAM_PT_LEN %uu" % len(pt),
        "#define KAT_XCHACHA_STREAM1_IC 1u",
        "#define KAT_XCHACHA_AEAD_PT_LEN %uu" % len(unhex(ae, "pt", "aead")),
        "#define KAT_XCHACHA_AEAD_AD_LEN %uu" % len(unhex(ae, "ad", "aead")),
        "",
        arr("kat_xchacha_key", unhex(s0, "key", "stream0")),
        arr("kat_xchacha_stream_nonce", unhex(s0, "nonce", "stream0")),
        arr("kat_xchacha_stream_pt", pt),
        arr("kat_xchacha_stream_ks0", ks0, "block counter 0"),
        arr("kat_xchacha_stream_ct0", unhex(s0, "ct", "stream0")),
        arr("kat_xchacha_stream_ks1", ks1, "block counter 1"),
        arr("kat_xchacha_stream_ct1", unhex(s1, "ct", "stream1")),
        arr("kat_xchacha_aead_nonce", unhex(ae, "nonce", "aead")),
        arr("kat_xchacha_aead_ad", unhex(ae, "ad", "aead")),
        arr("kat_xchacha_aead_pt", unhex(ae, "pt", "aead")),
        arr("kat_xchacha_aead_ct", unhex(ae, "ct", "aead")),
        arr("kat_xchacha_aead_tag", unhex(ae, "tag", "aead")),
    ]
    return """/*
 * Generated by tests/foundation/data/libsodium/gen_xchacha_vectors.py -- do not
 * edit by hand; run that script with "write" and let CTest re-derive it.
 *
 * Source: draft-irtf-cfrg-xchacha-03, Appendix A.3 (S. Arciszewski, Paragon
 * Initiative Enterprises, January 2020), verbatim copy
 *   xchacha-a3-vectors.txt (SHA-256 %(srcsha)s, %(srcbytes)s bytes) taken from
 *   https://www.ietf.org/archive/id/draft-irtf-cfrg-xchacha-03.txt
 *   (SHA-256 %(docsha)s, %(docbytes)s bytes).
 * This is an expired IRTF Internet-Draft, not a published RFC: it is the only
 * public vector set for AEAD_XChaCha20_Poly1305, and the same values are
 * reproduced independently by libsodium's own tests and by Go's x/crypto.
 *
 * Three vectors: XChaCha20 with block counter 0 and 1 over the same 24-byte
 * nonce (A.3.2.1, A.3.2.2) and one AEAD vector (A.3.1). The counter-1 vector is
 * what exercises the wrapper's block-counter argument.
 *
 * Before emitting, the generator checks lengths, that plaintext XOR keystream
 * equals ciphertext in both stream vectors, and that the counter-1 keystream is
 * the counter-0 keystream advanced by exactly one 64-byte block. A.3.1's
 * "Poly1305 Key" and the inner-nonce "fixed-common part" are parsed and checked
 * but not emitted: the one-time key is a stack local inside the imported
 * translation units and CryptoLab exposes no AEGIS-style context API here
 * (D-7), so no public call could consume them.
 */
#ifndef KAT_XCHACHA_H
#define KAT_XCHACHA_H

#include <stdint.h>

%(body)s

#endif /* KAT_XCHACHA_H */
""" % dict(srcsha=SRC_SHA256[0], srcbytes=SRC_SHA256[1], docsha=DOC_SHA256[0],
           docbytes=DOC_SHA256[1], body="\n".join(parts))


def read_source(path):
    with io.open(path, "rb") as f:
        blob = f.read()
    if hashlib.sha256(blob).hexdigest() != SRC_SHA256[0] or len(blob) != SRC_SHA256[1]:
        raise ValueError("vector source drifted from the pinned draft slice "
                         "(sha256 %s, %d bytes)"
                         % (hashlib.sha256(blob).hexdigest(), len(blob)))
    return blob.decode("utf-8-sig")


def selftest():
    """Negative controls: a mutation of the published text that could shrink or
    reinterpret the vector set must make the pipeline fail. A control counts only
    when its anchor is present, so a reworded draft cannot pass by doing
    nothing."""
    text = read_source(os.path.join(HERE, SRC_NAME))
    good = emit(parse(text))
    print("SELFTEST parsed %d vectors, %d bytes of emitted header"
          % (3, len(good.encode("utf-8"))))
    cases = []
    on_disk = os.path.join(HERE, HDR_NAME)
    if os.path.exists(on_disk):
        with io.open(on_disk, encoding="utf-8", newline="") as f:
            cases.append(("emitted header matches the file in the tree",
                          f.read() == good, HDR_NAME))

    def rejects(label, old, new, expect=""):
        if old not in text:
            cases.append((label, False, "anchor missing"))
            return
        try:
            emit(parse(text.replace(old, new, 1)))
            cases.append((label, False, "mutation accepted"))
        except ValueError as exc:
            ok = expect in str(exc)
            cases.append((label, ok, str(exc) if ok else
                          "rejected for the wrong reason: %s" % exc))

    def last_replace(t, old, new):
        i = t.rindex(old)
        return t[:i] + new + t[i + len(old):]

    rejects("section renumbered away", "A.3.2.2.  Block Counter = 1",
            "A.3.2.3.  Block Counter = 1", expect="outside a known A.3 subsection")
    rejects("counter disagrees with the section", "A.3.2.2.  Block Counter = 1",
            "A.3.2.2.  Block Counter = 0", expect="the section heading says counter")
    rejects("non-hex digit in the tag", "c0875924c1c7987947deafd8780acf49",
            "c0875924c1c7987947deafd8780acf4z",
            expect="unexpected line while reading")
    rejects("short tag caught", "c0875924c1c7987947deafd8780acf49",
            "c0875924c1c7987947deafd8780acf", expect="tag is not 16 bytes")
    rejects("short key caught",
            "808182838485868788898a8b8c8d8e8f909192939495969798999a9b9c9d9e9f",
            "808182838485868788898a8b8c8d8e8f", expect="key is not 32 bytes")
    rejects("published field value deleted",
            "                     c0875924c1c7987947deafd8780acf49\n", "",
            expect="empty value for Tag")
    rejects("keystream/ciphertext contradiction caught",
            "1131ce9a2a20ae0d67c8935c7789fa1025c9e5bb720fb96f11354fb97af0bd9a",
            "0000000000000000000000000000000000000000000000000000000000000000",
            expect="plaintext XOR keystream != ciphertext")
    rejects("dropped keystream row caught",
            "     adec0863ba60cac8582c48f86cdfc48edd46a48642c5de62ccf11c7b21bf337d\n",
            "", expect="not three equal 304-byte rows")
    rejects("fixed-common part no longer zero",
            "   32-bit fixed-common part:\n\n                                 00000000",
            "   32-bit fixed-common part:\n\n                                 00000001",
            expect="not four zero bytes")
    # Break the one-block relation while keeping plaintext XOR keystream true, so
    # this control cannot pass on the cheaper check above. The published rows of
    # both vectors are identical strings, so the replacement targets the later
    # occurrence, which is the counter-1 block.
    sv = parse(text)
    ks1 = bytes.fromhex(sv["stream1"]["ks"])
    pt1 = bytes.fromhex(sv["stream1"]["pt"])
    span = slice(128, 160)                        # inside the overlap window
    ks_anchor = ks1[span].hex()
    ct_anchor = bytes(a ^ b for a, b in zip(pt1[span], ks1[span])).hex()
    if text.count(ks_anchor) < 2 or text.count(ct_anchor) != 1:
        cases.append(("block-offset relation enforced", False,
                      "anchors not in the published shape"))
    else:
        mutated = last_replace(last_replace(text, ks_anchor, "ff" * 32),
                               ct_anchor, bytes(a ^ 0xff for a in pt1[span]).hex())
        try:
            emit(parse(mutated))
            cases.append(("block-offset relation enforced", False, "mutation accepted"))
        except ValueError as exc:
            ok = "one-block offset" in str(exc)
            cases.append(("block-offset relation enforced", ok,
                          str(exc) if ok else "rejected for the wrong reason: %s" % exc))

    size = len(io.open(os.path.join(HERE, SRC_NAME), "rb").read())
    cases.append(("pinned source byte count", size == SRC_SHA256[1], "%d bytes" % size))
    rc = 0
    for label, passed, why in cases:
        print("%s %s (%s)" % ("OK  " if passed else "FAIL", label, why))
        if not passed:
            rc = 1
    print("SELFTEST_%s" % ("PASS" if rc == 0 else "FAIL"))
    return rc


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("mode", choices=("write", "check", "selftest"))
    a = ap.parse_args()
    if a.mode == "selftest":
        return selftest()
    text = emit(parse(read_source(os.path.join(HERE, SRC_NAME))))
    path = os.path.join(HERE, HDR_NAME)
    if a.mode == "write":
        old = None
        if os.path.exists(path):
            with io.open(path, encoding="utf-8", newline="") as f:
                old = f.read()
        if old != text:
            with io.open(path, "w", encoding="utf-8", newline="") as f:
                f.write(text)
            print("WROTE %s" % path)
        else:
            print("UNCHANGED %s" % path)
        return 0
    if not os.path.exists(path):
        print("MISSING %s" % path)
        return 1
    with io.open(path, encoding="utf-8", newline="") as f:
        disk = f.read()
    print("%s %s" % ("OK " if disk == text else "STALE", path))
    print("CHECK_%s" % ("PASS" if disk == text else "FAIL"))
    return 0 if disk == text else 1


if __name__ == "__main__":
    sys.exit(main())
