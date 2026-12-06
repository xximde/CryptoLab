#!/usr/bin/env python3
"""Deterministic generator for the RFC 10032 AEGIS-256 known-answer vectors.

Input (verbatim, byte-pinned): rfc10032-aegis256.txt beside this script. It is
the exact section A.3 of RFC 10032, "The AEGIS Authenticated Encryption
Algorithms" (F. Denis, S. Lucas, IRTF CFRG, September 2026), sliced out of the
plain-text publication at https://www.rfc-editor.org/rfc/rfc10032.txt without
reformatting:

  full document  85598 bytes, SHA-256 3c11210d76562af23f45ee879d107f88cbe4b17dff4344bc8ab0fdcf531f2dc4
  section A.3     4973 bytes, SHA-256 5a674c5db62466db24e20a822a1a4935d77af7a81a3bc1ffe2a90b091b7af49f

The slice covers A.3.2..A.3.10, the nine AEGIS-256 AEAD vectors. Five are
encrypt/decrypt answers; four are the vectors the document states "MUST return
a 'verification failed' error" (wrong key, tampered ciphertext, tampered
associated data, tampered tag). A.3.1 is the state-update vector; it is kept in
the slice for provenance but is not emitted, because the update function is a
static internal of the kernel and CryptoLab exposes no context API for AEGIS
(D-7: the wrapper offers what upstream provides), so there is no public call
through which it could be checked.

Each vector carries both published tags, tag128 and tag256, which RFC 10032
defines as two distinct tag lengths of the same state, not as a truncation of
one another. Both are emitted: the 256-bit tag is what this wrapper produces,
the 128-bit tag is what it accepts on the decrypt side.

Output: kat_aegis256.h, byte-stable, so the file in the tree can be pinned by
digest and re-derived by the CTest gate check_aegis_vectors.

Usage:
  python gen_aegis_vectors.py write [--repo ROOT]
  python gen_aegis_vectors.py check [--repo ROOT]
  python gen_aegis_vectors.py selftest
"""

import argparse
import hashlib
import io
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SRC_NAME = "rfc10032-aegis256.txt"
HDR_NAME = "kat_aegis256.h"

SRC_SHA256 = ("5a674c5db62466db24e20a822a1a4935d77af7a81a3bc1ffe2a90b091b7af49f",
              4973)
DOC_SHA256 = ("3c11210d76562af23f45ee879d107f88cbe4b17dff4344bc8ab0fdcf531f2dc4",
              85598)

FIELDS = ("key", "nonce", "ad", "msg", "ct", "tag128", "tag256")
HEX_LINE = re.compile(r"^(%s)\s*:\s*(.*)$" % "|".join(FIELDS))
VECTOR_HEAD = re.compile(r"^A\.3\.(\d+)\.\s+Test Vector (\d+)$")
FAIL_TEXT = "MUST return a"
FAIL_WORD = "verification failed"


def parse(text):
    """Parse section A.3 into vector dicts. Raises ValueError on anything that
    does not match the published shape -- a silent skip would shrink the suite
    without anyone noticing."""
    vectors = []
    cur = None
    last_field = None
    for raw in text.splitlines():
        line = raw.strip()
        m = VECTOR_HEAD.match(line)
        if m:
            if int(m.group(1)) < 2:
                cur = None
                continue
            if int(m.group(2)) != len(vectors) + 1:
                raise ValueError("unexpected vector number %s" % line)
            if int(m.group(1)) != int(m.group(2)) + 1:
                raise ValueError("section and vector numbering disagree: %s" % line)
            if int(m.group(1)) != int(m.group(2)) + 1:
                raise ValueError("section/vector numbering disagree: %s" % line)
            cur = {"num": int(m.group(2)), "fail": False}
            vectors.append(cur)
            last_field = None
            continue
        if cur is None:
            continue
        if line.startswith("A.4."):
            break
        if FAIL_TEXT in line and FAIL_WORD in line:
            cur["fail"] = True
            last_field = None
            continue
        m = HEX_LINE.match(line)
        if m:
            field = m.group(1)
            if field in cur:
                raise ValueError("duplicate %s in vector %d" % (field, cur["num"]))
            cur[field] = m.group(2).replace(" ", "")
            last_field = field
            continue
        if not line:
            last_field = None
            continue
        if re.fullmatch(r"[0-9a-fA-F]+", line) and last_field:
            cur[last_field] += line.strip()
            continue
        raise ValueError("unparsed line in vector %d: %r" % (cur["num"], line))
    if len(vectors) != 9:
        raise ValueError("expected 9 AEGIS-256 vectors, found %d" % len(vectors))
    if sum(1 for v in vectors if v["fail"]) != 4:
        # A lost "MUST return a verification failed error." sentence would turn a
        # negative vector into a positive one, which the suite would then check
        # against nothing. The published set states four of them.
        raise ValueError("expected 4 verification-failure vectors, found %d"
                         % sum(1 for v in vectors if v["fail"]))
    for v in vectors:
        for f in FIELDS:
            v.setdefault(f, "")
            if re.fullmatch(r"[0-9a-f]*", v[f]) is None:
                raise ValueError("vector %d: non-hex in %s" % (v["num"], f))
        if len(v["key"]) != 64:
            raise ValueError("vector %d: key is not 32 bytes" % v["num"])
        if len(v["nonce"]) != 64:
            raise ValueError("vector %d: nonce is not 32 bytes" % v["num"])
        if len(v["tag128"]) != 32 or len(v["tag256"]) != 64:
            raise ValueError("vector %d: tag lengths drifted" % v["num"])
        if v["fail"]:
            if v["msg"]:
                raise ValueError("vector %d: negative vector carries a plaintext"
                                 % v["num"])
            if not v["ct"]:
                raise ValueError("vector %d: negative vector carries no ciphertext"
                                 % v["num"])
        elif len(v["ct"]) != len(v["msg"]):
            raise ValueError("vector %d: ct/msg length mismatch" % v["num"])
    return vectors


def arrays(vectors, field, width=None):
    """Byte-array rows, hex-decoded; width forces a fixed row length."""
    rows = []
    for v in vectors:
        b = bytes.fromhex(v[field])
        if width is not None and len(b) != width:
            raise ValueError("%s: vector %d has %d bytes" % (field, v["num"], len(b)))
        if width is not None:
            b = b[:width]
        rows.append(b)
    return rows


def emit(vectors):
    ad = arrays(vectors, "ad")
    msg = arrays(vectors, "msg")
    ct = arrays(vectors, "ct")
    max_ad = max(len(r) for r in ad)
    max_msg = max(len(r) for r in msg)
    max_ct = max(len(r) for r in ct)

    def table(name, rows, width):
        out = ["static const uint8_t %s[KAT_AEGIS256_COUNT][%d] = {" % (name, width)]
        for i, row in enumerate(rows):
            body = ", ".join("0x%02x" % c for c in row)
            if width and len(row) < width:
                body += (", " if body else "") + ", ".join("0x00" for _ in range(width - len(row)))
            out.append("    { %s }," % body if body else "    { 0x00 },")
        out.append("};")
        return "\n".join(out)

    lens = lambda rows: ", ".join(str(len(r)) for r in rows)
    return """/*
 * AEGIS-256 known-answer vectors (generated file, do not edit).
 *
 * Source: RFC 10032 section A.3 (A.3.2..A.3.10), verbatim copy
 *   rfc10032-aegis256.txt (SHA-256 %(srcsha)s, %(srcbytes)s bytes) taken from
 *   https://www.rfc-editor.org/rfc/rfc10032.txt (SHA-256 %(docsha)s,
 *   %(docbytes)s bytes).
 * Generator: tests/foundation/data/aegis/gen_aegis_vectors.py; the CTest gate
 *   check_aegis_vectors re-derives this file and fails on any byte of drift.
 *
 * Nine vectors: five encrypt/decrypt answers and the four the document states
 * MUST return a "verification failed" error (wrong key, tampered ciphertext,
 * tampered associated data, tampered tag). kat_aegis_fail records that
 * distinction, so the suite cannot read a negative vector as a positive one.
 * Both published tags are carried: tag128 is the 128-bit tag (accepted on
 * decrypt only), tag256 is the 256-bit tag (what this wrapper produces).
 * Unused tail bytes of the padded rows are zero and are never read: the length
 * tables say exactly how far the vector goes.
 */
#ifndef KAT_AEGIS256_H
#define KAT_AEGIS256_H

#include <stdint.h>

#define KAT_AEGIS256_COUNT 9
#define KAT_AEGIS256_KEY_SIZE 32
#define KAT_AEGIS256_NONCE_SIZE 32
#define KAT_AEGIS256_TAG128_SIZE 16
#define KAT_AEGIS256_TAG256_SIZE 32
#define KAT_AEGIS256_MAX_AD %(max_ad)d
#define KAT_AEGIS256_MAX_MSG %(max_msg)d
#define KAT_AEGIS256_MAX_CT %(max_ct)d

static const uint8_t kat_aegis_key[KAT_AEGIS256_COUNT][KAT_AEGIS256_KEY_SIZE] = {
%(keys)s
};

static const uint8_t kat_aegis_nonce[KAT_AEGIS256_COUNT][KAT_AEGIS256_NONCE_SIZE] = {
%(nonces)s
};

%(adtab)s

static const uint8_t kat_aegis_adlen[KAT_AEGIS256_COUNT] = { %(adlen)s };

%(msgtab)s

static const uint8_t kat_aegis_msglen[KAT_AEGIS256_COUNT] = { %(msglen)s };

%(cttab)s

static const uint8_t kat_aegis_ctlen[KAT_AEGIS256_COUNT] = { %(ctlen)s };

%(tag128tab)s

%(tag256tab)s

/* 1 for the vectors RFC 10032 states MUST fail verification. */
static const uint8_t kat_aegis_fail[KAT_AEGIS256_COUNT] = { %(fails)s };

#endif /* KAT_AEGIS256_H */
""" % dict(
        srcsha=SRC_SHA256[0], srcbytes=SRC_SHA256[1],
        docsha=DOC_SHA256[0], docbytes=DOC_SHA256[1],
        max_ad=max_ad, max_msg=max_msg, max_ct=max_ct,
        keys="\n".join("    { %s }," % ", ".join("0x%02x" % c for c in r)
                       for r in arrays(vectors, "key", 32)),
        nonces="\n".join("    { %s }," % ", ".join("0x%02x" % c for c in r)
                         for r in arrays(vectors, "nonce", 32)),
        adtab=table("kat_aegis_ad", ad, max_ad), adlen=lens(ad),
        msgtab=table("kat_aegis_msg", msg, max_msg), msglen=lens(msg),
        cttab=table("kat_aegis_ct", ct, max_ct), ctlen=lens(ct),
        tag128tab=table("kat_aegis_tag128", arrays(vectors, "tag128", 16), 16),
        tag256tab=table("kat_aegis_tag256", arrays(vectors, "tag256", 32), 32),
        fails=", ".join(str(int(v["fail"])) for v in vectors),
    )


def read_source(path):
    with io.open(path, "rb") as f:
        blob = f.read()
    if hashlib.sha256(blob).hexdigest() != SRC_SHA256[0]:
        raise ValueError("vector source digest drifted from the pinned RFC slice")
    return blob.decode("utf-8-sig")


def selftest():
    """Negative controls: every mutation of the published text that could shrink
    or reinterpret the vector set must make the parser fail. A control counts
    only when its anchor is present, so a reworded RFC cannot pass by doing
    nothing."""
    text = read_source(os.path.join(HERE, SRC_NAME))
    base = parse(text)
    print("SELFTEST parsed %d vectors (%d positive, %d negative)"
          % (len(base), sum(1 for v in base if not v["fail"]),
             sum(1 for v in base if v["fail"])))
    cases = []

    def rejects(label, old, new):
        if old not in text:
            cases.append((label, False, "anchor missing"))
            return
        try:
            parse(text.replace(old, new, 1))
            cases.append((label, False, "mutation accepted"))
        except ValueError as exc:
            cases.append((label, True, str(exc)))

    NL = chr(10)
    rejects("section/vector numbering desync caught", "A.3.2.", "A.3.3.")
    rejects("non-hex tag digits caught",
            "1181a1d18091082bf0266f66297d167d", "1181a1z18091082b")
    rejects("short key caught",
            "   key   : 10010000000000000000000000000000", "   key   : 10010000")
    rejects("truncated vector set caught", "A.3.10.", "A.3.12.")
    rejects("verification-failure marker removed",
            '   This test MUST return a "verification failed" error.' + NL + NL
            + "   key   : 10000200000000000000000000000000",
            NL + "   key   : 10000200000000000000000000000000")
    rejects("plaintext span removed from a positive vector",
            "   msg   : 00000000000000000000000000000000" + NL + NL
            + "   ct    : 754fc3d8c973246dcc6d741412a4b236",
            "   msg   :" + NL + NL + "   ct    : 754fc3d8c973246dcc6d741412a4b236")
    size = len(open(os.path.join(HERE, SRC_NAME), "rb").read())
    cases.append(("pinned source byte count", size == SRC_SHA256[1],
                  "%d bytes" % size))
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
    ap.add_argument("--repo", default=os.path.dirname(HERE))
    a = ap.parse_args()
    if a.mode == "selftest":
        return selftest()
    vectors = parse(read_source(os.path.join(HERE, SRC_NAME)))
    text = emit(vectors)
    path = os.path.join(HERE, HDR_NAME)
    rc = 0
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
    else:
        if not os.path.exists(path):
            print("MISSING %s" % path)
            return 1
        with io.open(path, encoding="utf-8", newline="") as f:
            disk = f.read()
        print("%s %s" % ("OK " if disk == text else "STALE", path))
        rc = 0 if disk == text else 1
        print("CHECK_%s" % ("PASS" if rc == 0 else "FAIL"))
    return rc


if __name__ == "__main__":
    sys.exit(main())
