#!/usr/bin/env python3
"""Deterministic generator for the frozen CRC lookup tables of the Foundation
checksum components (owner decisions RD-7 and RD-8).

Emits three CryptoLab-authored headers under
src/foundation/wrappers/crc/:

  cf_crc32_table.h     256 x uint32, CRC-32  (table as libcrc's own precalc
                                                  program produces it)
  cf_crc32c_table.h    256 x uint32, CRC-32C (table from this generator only)
  cf_crc64_xz_table.h  4 x 256 x uint64, CRC-64/XZ slice-by-4

Every value is derived here from the catalogue polynomial by the bit-by-bit
recurrence, so the tables have a stated origin and no runtime generation ever
happens in the library. The output is byte-stable: the same parameters always
produce the same file, which is what lets the digests below be pinned.

Canonical digest convention (the number RD-7 calls "SHA-256 результата"): the
SHA-256 of the table values serialized in little-endian order, each value
width_bytes wide, slice after slice for the 4-slice table. That form is
independent of C formatting, so a re-spelled header still proves the values.
The same digest is pinned in C by tests/foundation/test_crc.c, which hashes the
words exactly as they are compiled.

Cross-checks, all optional and all reported as failures when asked for:

  --precalc FILE   parse a gentab32.inc emitted by the imported libcrc precalc
                   program and require the same 256 CRC-32 values.
  --xz-table FILE  parse an upstream crc64_table_le.h and require the same 1024
                   CRC-64/XZ values.

Usage:
  python gen_crc_tables.py write [--repo ROOT] [--precalc F] [--xz-table F]
  python gen_crc_tables.py check [--repo ROOT] [--precalc F] [--xz-table F]
                          [--only KEY[,KEY]]

CTest registers `check` as the gate `check_crc_tables`, so header drift fails
the suite without needing an external evidence file; --only narrows the set to
the tables that exist in this configuration. --precalc and --xz-table are the
deeper cross-checks against upstream and are run by hand, because they need the
pinned bundles.

Parameter provenance note, CRC-64/XZ: the normal-form polynomial is
0x42F0E1EBA9EA3693. That is what XZ's own interface documents ("CRC64 using the
polynomial from the ECMA-182 standard", src/liblzma/api/lzma/check.h) and it is
the only value consistent with the reflected constant 0xC96C5795D7870F42 that
crc64_small.c steps with and with the published check value 0x995DC9BBDF1939FA.
The number 0x42F0B113DF78E16E circulates for this row in several CRC listings;
its own reversal is 0x76871EFBC88D0F42, which produces none of those values, so
it is a transcription error. selftest() now asserts
rev_bits(poly, width) == rev_poly for every row, which is what catches that
class of mistake at generation time instead of in the shipped descriptor.
"""
import argparse
import hashlib
import io
import os
import re
import sys

M32 = 0xFFFFFFFF
M64 = (1 << 64) - 1

# Catalogue parameters (CRC RevEng / ISO / XZ). The reflected forms are what the
# bit-by-bit recurrence consumes; both are recorded in the emitted headers.
PARAMS = {
    "crc32": dict(
        name="CRC-32 (ISO 3309 / ITU-T V.42, as libcrc implements it)",
        width=32, poly=0x04C11DB7, rev_poly=0xEDB88320,
        init=0xFFFFFFFF, xorout=0xFFFFFFFF, check=0xCBF43926,
    ),
    "crc32c": dict(
        name="CRC-32/ISCSI (Castagnoli)",
        width=32, poly=0x1EDC6F41, rev_poly=0x82F63B78,
        init=0xFFFFFFFF, xorout=0xFFFFFFFF, check=0xE3069283,
    ),
    "crc64-xz": dict(
        name="CRC-64/XZ",
        width=64, poly=0x42F0E1EBA9EA3693, rev_poly=0xC96C5795D7870F42,
        init=0xFFFFFFFFFFFFFFFF, xorout=0xFFFFFFFFFFFFFFFF,
        check=0x995DC9BBDF1939FA,
    ),
}

SLICES = 4  # slice-by-4, the layout XZ's own table uses


def rev_bits(v, width):
    """Reverse the low `width` bits of v: the catalogue's normal-form polynomial
    becomes the form the reflected register actually steps with."""
    r = 0
    for i in range(width):
        r = (r << 1) | ((v >> i) & 1)
    return r


def step8(r, poly, mask):
    """Eight iterations of the reflected shift-register recurrence."""
    for _ in range(8):
        r = (r >> 1) ^ poly if r & 1 else r >> 1
    return r & mask


def crc_table(rev_poly, width, slices=1):
    """Slice 0 is the byte index table; slice s>0 folds the previous slice."""
    mask = (1 << width) - 1
    tab = []
    prev = None
    for s in range(slices):
        row = []
        for b in range(256):
            start = b if s == 0 else prev[b]
            row.append(step8(start, rev_poly, mask))
        tab.append(row)
        prev = row
    return tab


def digest(rows, width):
    nbytes = width // 8
    blob = b"".join(v.to_bytes(nbytes, "little") for row in rows for v in row)
    return hashlib.sha256(blob).hexdigest()


def catalogue_check(rows, width, init, xorout):
    """CRC of "123456789" through the table, i.e. the catalogue check value."""
    mask = (1 << width) - 1
    crc = init & mask
    for byte in b"123456789":
        crc = (crc >> 8) ^ rows[0][(crc ^ byte) & 0xFF]
    return (crc ^ xorout) & mask


def selftest():
    """The generator must reproduce the published check values, or nothing
    derived from it is worth pinning."""
    want = {"crc32": 0xCBF43926, "crc32c": 0xE3069283,
            "crc64-xz": 0x995DC9BBDF1939FA}
    bad = []
    for key, p in PARAMS.items():
        # The two polynomial spellings must be the same number seen from the two
        # ends. This is not decoration: it is what catches a mis-transcribed
        # catalogue row, and it fired for crc64-xz, whose normal form is
        # 0x42F0E1EBA9EA3693 (XZ's own API doc calls it "the polynomial from the
        # ECMA-182 standard"), not the 0x42F0B113DF78E16E that circulates for it.
        if rev_bits(p["poly"], p["width"]) != p["rev_poly"]:
            bad.append("%s: rev(%0*X) = %0*X != rev_poly %0*X"
                       % (key, p["width"] // 4, p["poly"], p["width"] // 4,
                          rev_bits(p["poly"], p["width"]),
                          p["width"] // 4, p["rev_poly"]))
        rows = crc_table(p["rev_poly"], p["width"],
                         SLICES if key == "crc64-xz" else 1)
        got = catalogue_check(rows, p["width"], p["init"], p["xorout"])
        if got != want[key]:
            bad.append("%s: check %0*X != %0*X" % (key, p["width"] // 4, got,
                                                   p["width"] // 4, want[key]))
    # slice 0 of the 64-bit table must equal the byte index table of the
    # generator in crc64_small.c, which is the other half of the XZ evidence.
    xz = crc_table(PARAMS["crc64-xz"]["rev_poly"], 64, SLICES)
    if xz[0][1] != 0xB32E4CBE03A75F6F:
        bad.append("crc64-xz: slice0[1] = %016x" % xz[0][1])
    return bad


# ----------------------------------------------------------------------
# parsing of external evidence
# ----------------------------------------------------------------------

def parse_libcrc_inc(path):
    txt = io.open(path, encoding="utf-8", errors="strict").read()
    vals = [int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{8})ul", txt)]
    if len(vals) != 256:
        raise ValueError("%s: expected 256 values, found %d" % (path, len(vals)))
    return vals


def parse_xz_header(path):
    txt = io.open(path, encoding="utf-8", errors="strict").read()
    vals = [int(x, 16) for x in
            re.findall(r"UINT64_C\(0x([0-9A-Fa-f]{16})\)", txt)]
    if len(vals) != 256 * SLICES:
        raise ValueError("%s: expected %d values, found %d"
                         % (path, 256 * SLICES, len(vals)))
    return vals


def parse_own_header(path, ctype, count):
    txt = io.open(path, encoding="utf-8", errors="strict").read()
    hexw = 16 if ctype == "uint64_t" else 8
    vals = [int(x, 16) for x in
            re.findall(r"0x([0-9A-Fa-f]{%d})u%s" % (hexw, "l" * (hexw // 8)),
                       txt)]
    if len(vals) != count:
        raise ValueError("%s: expected %d values, found %d" % (path, count,
                                                               len(vals)))
    return vals


# ----------------------------------------------------------------------
# emission
# ----------------------------------------------------------------------

GUARD = {"crc32": "CF_CRC32_TABLE_H", "crc32c": "CF_CRC32C_TABLE_H",
         "crc64-xz": "CF_CRC64_XZ_TABLE_H"}
SYM = {"crc32": "cf_crc32_tab", "crc32c": "cf_crc32c_tab",
       "crc64-xz": "cf_crc64_xz_tab"}
HDR = {"crc32": "cf_crc32_table.h", "crc32c": "cf_crc32c_table.h",
       "crc64-xz": "cf_crc64_xz_table.h"}
TYPE = {"crc32": "uint32_t", "crc32c": "uint32_t", "crc64-xz": "uint64_t"}


def suffix(ctype):
    return "ull" if ctype == "uint64_t" else "ul"


def emit(key, rows, per_line):
    p = PARAMS[key]
    ctype = TYPE[key]
    hexw = p["width"] // 4
    dig = digest(rows, p["width"])
    chk = catalogue_check(rows, p["width"], p["init"], p["xorout"])
    out = io.StringIO()
    w = out.write
    w("/*\n")
    w(" * %s -- frozen lookup table for %s.\n" % (HDR[key], p["name"]))
    w(" *\n")
    w(" * Generated by tests/foundation/data/crc/gen_crc_tables.py; do not edit\n")
    w(" * by hand. The CTest gate check_crc_tables runs this script in check\n")
    w(" * mode, which re-derives every value and compares the file byte for\n")
    w(" * byte; tests/foundation/test_crc.c re-derives the same words in C and\n")
    w(" * hashes them against the digest recorded below.\n")
    w(" *\n")
    w(" * Catalogue parameters: width %d, polynomial 0x%0*X (normal form),\n"
      % (p["width"], hexw, p["poly"]))
    w(" * reflected form 0x%0*X, init 0x%0*X, xorout 0x%0*X, refin 1, "
      "refout 1,\n" % (hexw, p["rev_poly"], hexw, p["init"], hexw,
                       p["xorout"]))
    w(" * check value 0x%0*X (CRC of \"123456789\"), computed with this "
      "table.\n" % (hexw, chk))
    w(" *\n")
    w(" * Value digest, SHA-256 over %d little-endian words of %d bytes:\n"
      % (len(rows) * 256, p["width"] // 8))
    w(" *   %s\n" % dig)
    if key == "crc32":
        w(" *\n")
        w(" * RD-7 fixes the origin of these 256 values as libcrc's own table\n")
        w(" * generator: precalc/precalc.c plus precalc/crc32_table.c at\n")
        w(" * lammertb/libcrc@7719e2112a9a960b1bba130d02bebdf58e8701f1, run as\n")
        w(" * 'prc --crc32 <file>' outside the library build. The same values are\n")
        w(" * re-derived here from the polynomial, so the table has two\n")
        w(" * independent derivations and the shipped object needs no upstream\n")
        w(" * code, no runtime generation and no initialization.\n")
    if key == "crc32c":
        w(" *\n")
        w(" * RD-7 fixes the origin of these 256 values as this generator: the\n")
        w(" * parameters above are the record, and the digest is the result.\n")
        w(" * There is no upstream source for this table.\n")
    if key == "crc64-xz":
        w(" *\n")
        w(" * RD-8 keeps the values of XZ's own table (tukaani-project/xz@\n")
        w(" * 4ff438ec456af147cd881dc2e168c7d555ef5b51, src/liblzma/check/\n")
        w(" * crc64_table_le.h, 0BSD). That byte-identical file is kept in the\n")
        w(" * tree as the source of provenance and tests/foundation/test_crc.c\n")
        w(" * compares all %d values against this header; only the symbol name\n"
          % (len(rows) * 256))
        w(" * and the formatting are CryptoLab's, so no lzma_* name reaches the\n")
        w(" * library and no XZ infrastructure is imported.\n")
    w(" */\n")
    w("#ifndef %s\n" % GUARD[key])
    w("#define %s\n" % GUARD[key])
    w("\n#include <stdint.h>\n\n")
    if len(rows) == 1:
        w("static const %s %s[256] = {\n" % (ctype, SYM[key]))
    else:
        w("static const %s %s[%d][256] = {\n" % (ctype, SYM[key], len(rows)))
    for si, row in enumerate(rows):
        if len(rows) > 1:
            w("    /* slice %d */\n" % si)
            w("    {\n")
        ind = "        " if len(rows) > 1 else "    "
        for i in range(0, 256, per_line):
            chunk = row[i:i + per_line]
            body = ", ".join("0x%0*X%s" % (hexw, v, suffix(ctype))
                             for v in chunk)
            last = (i + per_line) >= 256
            w("%s%s%s\n" % (ind, body, "" if last else ","))
        if len(rows) > 1:
            w("    }%s\n" % ("" if si == len(rows) - 1 else ","))
    w("};\n\n")
    w("#endif /* %s */\n" % GUARD[key])
    return out.getvalue()


def repo_root():
    # <root>/tests/foundation/data/crc/gen_crc_tables.py
    return os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(
        os.path.dirname(os.path.abspath(__file__))))))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("mode", choices=["write", "check", "selftest"])
    ap.add_argument("--repo", default=None)
    ap.add_argument("--precalc", default=None)
    ap.add_argument("--xz-table", default=None)
    ap.add_argument("--out", default=None, help="write headers here instead")
    ap.add_argument("--only", default=None,
                    help="comma separated subset of crc32,crc32c,crc64-xz")
    a = ap.parse_args()

    bad = selftest()
    if bad:
        for b in bad:
            print("SELFTEST_FAIL %s" % b)
        return 1
    print("SELFTEST ok: three catalogue check values reproduced")

    root = a.repo or repo_root()
    outdir = a.out or os.path.join(root, "src", "foundation", "wrappers", "crc")

    keys = tuple(k.strip() for k in a.only.split(",")) if a.only else (
        "crc32", "crc32c", "crc64-xz")
    for k in keys:
        if k not in PARAMS:
            print("UNKNOWN table %s" % k)
            return 1

    tables = {}
    for key in keys:
        p = PARAMS[key]
        tables[key] = crc_table(p["rev_poly"], p["width"],
                                SLICES if key == "crc64-xz" else 1)

    if a.precalc:
        up = parse_libcrc_inc(a.precalc)
        if up != tables["crc32"][0]:
            print("MISMATCH crc32 values against libcrc precalc output %s"
                  % a.precalc)
            for i, (x, y) in enumerate(zip(up, tables["crc32"][0])):
                if x != y:
                    print("  [%d] upstream %08X generated %08X" % (i, x, y))
                    break
            return 1
        print("PRECALC ok: 256/256 CRC-32 values equal the imported generator")
    if a.xz_table:
        up = parse_xz_header(a.xz_table)
        flat = [v for row in tables["crc64-xz"] for v in row]
        if up != flat:
            print("MISMATCH crc64-xz values against upstream table %s"
                  % a.xz_table)
            for i, (x, y) in enumerate(zip(up, flat)):
                if x != y:
                    print("  [%d] upstream %016X generated %016X" % (i, x, y))
                    break
            return 1
        print("XZTABLE ok: 1024/1024 CRC-64/XZ values equal the pinned file")

    rc = 0
    for key, rows in tables.items():
        text = emit(key, rows, 4 if TYPE[key] == "uint64_t" else 8)
        path = os.path.join(outdir, HDR[key])
        if a.mode == "write":
            old = None
            if os.path.exists(path):
                old = io.open(path, encoding="utf-8", newline="").read()
            if old != text:
                with io.open(path, "w", encoding="utf-8", newline="") as f:
                    f.write(text)
                print("WROTE %s" % path)
            else:
                print("UNCHANGED %s" % path)
        else:
            if not os.path.exists(path):
                print("MISSING %s" % path)
                rc = 1
                continue
            disk = io.open(path, encoding="utf-8", newline="").read()
            print("%s %s" % ("OK " if disk == text else "STALE", path))
            if disk != text:
                rc = 1
    if a.mode == "check":
        print("CHECK_%s" % ("PASS" if rc == 0 else "FAIL"))
    return rc


if __name__ == "__main__":
    sys.exit(main())
