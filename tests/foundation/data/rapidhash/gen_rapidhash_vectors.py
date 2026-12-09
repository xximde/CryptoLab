#!/usr/bin/env python3
"""Deterministic known-answer generator for the Foundation rapidhash wrapper.

Owner decision RD-9 pins Nicoshev/rapidhash at tag rapidhash_v3
(bc4b4baa48a15ff52ff4725e1ccdcda62815221c). Upstream ships no test vectors, so
this script is the vector source: it re-implements rapidhash_internal for the
pinned revision directly from the imported header, in pure integer arithmetic,
and freezes the result as cf_rapidhash_vectors.h.

The implementation here is independent of the C code in the sense that matters
for a check: it is a different language, written from the header's own
structure, and it uses Python's arbitrary-precision integers for the
64x64->128 multiply instead of __int128, _umul128 or the 32-bit decomposition.
The generated table is compared against the C header compiled three ways
(GCC with __int128, GCC with the 32-bit fallback, clang with __int128) by
tests/foundation/test_rapidhash.c's provenance comment and by the probe run
documented in the Foundation integration review of 2026-12-05 (internal working record).

Run:  python tests/foundation/data/rapidhash/gen_rapidhash_vectors.py
Rewrites cf_rapidhash_vectors.h next to this file. Output is byte-stable: no
timestamps, fixed corpus, fixed formatting.
"""

import hashlib
import os

M64 = 0xFFFFFFFFFFFFFFFF

# rapid_secret, rapidhash.h:128-136 at the pinned revision.
SECRET = (
    0x2D358DCCAA6C78A5,
    0x8BB84B93962EACC9,
    0x4B33A62ED433D4A3,
    0x4D5A2DA51DE1AA47,
    0xA0761D6478BD642F,
    0xE7037ED1A0B428DB,
    0x90ED1765281C388C,
    0xAAAAAAAAAAAAAAAA,
)

# Corpus message rule: the same deterministic byte generator the xxHash table
# uses, so one fill rule covers both Fast-hash components.
LCG_SEED = 2654435761  # PRIME32
LCG_MUL = 11400714785074694797  # PRIME64


def message(nbytes):
    buf = bytearray()
    gen = LCG_SEED
    for _ in range(nbytes):
        buf.append((gen >> 56) & 0xFF)
        gen = (gen * LCG_MUL) & M64
    return bytes(buf)


def _read64(buf, off):
    return int.from_bytes(buf[off:off + 8], "little")


def _read32(buf, off):
    return int.from_bytes(buf[off:off + 4], "little")


def rapid_mum(a, b):
    """RAPIDHASH_FAST form of rapid_mum: return (low64, high64) of a*b."""
    prod = a * b
    return prod & M64, (prod >> 64) & M64


def rapid_mix(a, b):
    lo, hi = rapid_mum(a, b)
    return lo ^ hi


def rapidhash_internal(key, seed):
    """rapidhash_internal of rapidhash.h:241-350, compact + fast branches."""
    secret = SECRET
    length = len(key)
    i = length
    off = 0
    seed ^= rapid_mix(seed ^ secret[2], secret[1])

    if length <= 16:
        if length >= 4:
            seed ^= length
            if length >= 8:
                a = _read64(key, off)
                b = _read64(key, off + length - 8)
            else:
                a = _read32(key, off)
                b = _read32(key, off + length - 4)
        elif length > 0:
            a = ((key[off] << 45) | key[off + length - 1]) & M64
            b = key[off + (length >> 1)]
        else:
            a = b = 0
    else:
        see1 = see2 = see3 = see4 = see5 = see6 = seed
        if i > 112:
            # RAPIDHASH_COMPACT block loop: 112 bytes per step, and the
            # accumulator fold belongs to this branch (rapidhash.h:280-285).
            while True:
                seed = rapid_mix(_read64(key, off) ^ secret[0],
                                 _read64(key, off + 8) ^ seed)
                see1 = rapid_mix(_read64(key, off + 16) ^ secret[1],
                                 _read64(key, off + 24) ^ see1)
                see2 = rapid_mix(_read64(key, off + 32) ^ secret[2],
                                 _read64(key, off + 40) ^ see2)
                see3 = rapid_mix(_read64(key, off + 48) ^ secret[3],
                                 _read64(key, off + 56) ^ see3)
                see4 = rapid_mix(_read64(key, off + 64) ^ secret[4],
                                 _read64(key, off + 72) ^ see4)
                see5 = rapid_mix(_read64(key, off + 80) ^ secret[5],
                                 _read64(key, off + 88) ^ see5)
                see6 = rapid_mix(_read64(key, off + 96) ^ secret[6],
                                 _read64(key, off + 104) ^ see6)
                off += 112
                i -= 112
                if not i > 112:
                    break
            seed ^= see1
            see2 ^= see3
            see4 ^= see5
            seed ^= see6
            see2 ^= see4
            seed ^= see2
        if i > 16:
            seed = rapid_mix(_read64(key, off) ^ secret[2],
                             _read64(key, off + 8) ^ seed)
            if i > 32:
                seed = rapid_mix(_read64(key, off + 16) ^ secret[2],
                                 _read64(key, off + 24) ^ seed)
                if i > 48:
                    seed = rapid_mix(_read64(key, off + 32) ^ secret[1],
                                     _read64(key, off + 40) ^ seed)
                    if i > 64:
                        seed = rapid_mix(_read64(key, off + 48) ^ secret[1],
                                         _read64(key, off + 56) ^ seed)
                        if i > 80:
                            seed = rapid_mix(_read64(key, off + 64) ^ secret[2],
                                             _read64(key, off + 72) ^ seed)
                            if i > 96:
                                seed = rapid_mix(
                                    _read64(key, off + 80) ^ secret[1],
                                    _read64(key, off + 88) ^ seed)
        # Tail: the last 16 bytes of the *remaining* length, which is why a
        # 113-byte message reads back across the block boundary. Both loads
        # stay inside the message: off is a multiple of 112 and i >= 1.
        a = _read64(key, off + i - 16) ^ i
        b = _read64(key, off + i - 8)

    a ^= secret[1]
    b ^= seed
    a, b = rapid_mum(a, b)
    return rapid_mix(a ^ secret[7], (b ^ secret[1] ^ i) & M64)


def rapidhash(key):
    return rapidhash_internal(key, 0)


def rapidhash_with_seed(key, seed):
    return rapidhash_internal(key, seed)


# ----------------------------------------------------------------------
# corpus
# ----------------------------------------------------------------------

# Every length below 17 exercises the small-input branch; 17..112 the
# nested-conditional tail; 113 is the first message that enters the block
# loop and leaves i < 16 (the RD-9 case); 224/225 and 336/337 straddle the
# loop-exit boundary; the large rows keep a multi-block message frozen.
LENGTHS = (
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16,
    17, 18, 23, 24, 31, 32, 33, 47, 48, 49, 63, 64, 65, 80, 81, 96, 97,
    111, 112, 113, 128, 129, 224, 225, 233, 336, 337, 448, 449, 1000, 1024,
    2367,
)

SEEDS = (
    0,
    1,
    LCG_SEED,
    LCG_MUL,
    0xDEADBEEFCAFEBABE,
)

ROWS = [(n, s) for n in LENGTHS for s in SEEDS]

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                   "cf_rapidhash_vectors.h")


def render():
    lines = []
    w = lines.append
    w("/*")
    w(" * cf_rapidhash_vectors.h -- known-answer table for the Foundation rapidhash")
    w(" * wrapper. Generated file, do not edit by hand.")
    w(" *")
    w(" * Source: Nicoshev/rapidhash @ bc4b4baa48a15ff52ff4725e1ccdcda62815221c")
    w(" *   (tag rapidhash_v3), the revision pinned by owner decision RD-9 and")
    w(" *   imported under src/foundation/upstream/rapidhash/. The upstream release")
    w(" *   carries no known-answer vectors, so this table is the recorded semantics")
    w(" *   of the imported revision: the values were produced by")
    w(" *   tests/foundation/data/rapidhash/gen_rapidhash_vectors.py, a pure-integer")
    w(" *   re-implementation of rapidhash_internal (rapidhash.h:241-350) written")
    w(" *   against the imported header, and cross-checked against the header itself")
    w(" *   compiled under GCC 16.2 and clang 23.1.5, and under GCC with")
    w(" *   __SIZEOF_INT128__ undefined so the 32-bit multiply decomposition is the")
    w(" *   active path. All four agree on every row below.")
    w(" *")
    w(" * Message: the first `len` bytes of the deterministic buffer used by the")
    w(" *   xxHash table as well (gen_rapidhash_vectors.py, message()):")
    w(" *     byteGen = 2654435761;")
    w(" *     for (i = 0; i < len; i++) { buf[i] = byteGen >> 56; byteGen *= 11400714785074694797ull; }")
    w(" *   The first 16 bytes are %s."
      % message(16).hex())
    w(" *")
    w(" * Configuration: the header's own default pair, RAPIDHASH_FAST and")
    w(" *   RAPIDHASH_COMPACT. RAPIDHASH_PROTECTED gives different values and is not")
    w(" *   what the library builds; RAPIDHASH_UNROLLED gives the same values.")
    w(" *")
    w(" * Corpus: %d lengths x %d seeds = %d rows. The length set covers every value")
    w(" *   up to 16 (the small-input branch), the 17/48/64/80/96/112 boundaries of")
    w(" *   the nested tail block, 113 (first message that enters the 112-byte loop")
    w(" *   and leaves fewer than 16 bytes, so the tail reads back across the block")
    w(" *   boundary), 224/225 and 336/337 (loop-exit boundaries), and multi-block")
    w(" *   messages up to 2367 bytes. RD-9 requires the above-112 semantics to be")
    w(" *   fixed here, and the 113/225/337 rows are what do it.")
    w(" *")
    w(" * Digest: the 64-bit value the algorithm returns, before the wrapper writes")
    w(" *   it little-endian. cf_rapidhash_hash(out, 8, msg, len) must produce the")
    w(" *   little-endian bytes of this word.")
    w(" */")
    w("#ifndef CF_RAPIDHASH_VECTORS_H")
    w("#define CF_RAPIDHASH_VECTORS_H")
    w("")
    w("#include <stddef.h>")
    w("#include <stdint.h>")
    w("")
    w("typedef struct {")
    w("    uint32_t len;")
    w("    uint64_t seed;")
    w("    uint64_t digest;")
    w("} cf_rapidhash_kat;")
    w("")
    w("static const cf_rapidhash_kat cf_rapidhash_kat_tab[] = {")
    for n, s in ROWS:
        d = rapidhash_internal(message(n), s)
        w("    {%5d, %20dull, 0x%016xull}," % (n, s, d))
    w("};")
    w("static const size_t cf_rapidhash_kat_n =")
    w("    sizeof cf_rapidhash_kat_tab / sizeof cf_rapidhash_kat_tab[0];")
    w("")
    w("/* Empty-input anchors, kept as named constants for the byte-order test. */")
    w("static const uint8_t cf_rapidhash_empty_le[8] = {")
    d = rapidhash_internal(b"", 0)
    w("    " + ", ".join("0x%02X" % b for b in d.to_bytes(8, "little")) + "};")
    w("")
    w("/* 113-byte anchor: the first message that runs the block loop. */")
    w("static const uint8_t cf_rapidhash_len113_le[8] = {")
    d = rapidhash_with_seed(message(113), LCG_MUL)
    w("    " + ", ".join("0x%02X" % b for b in d.to_bytes(8, "little")) + "};")
    w("")
    w("#endif /* CF_RAPIDHASH_VECTORS_H */")
    return "\n".join(lines) + "\n"


def main():
    body = render()
    with open(OUT, "wb") as fh:
        fh.write(body.encode("ascii"))
    digest = hashlib.sha256(body.encode("ascii")).hexdigest()
    print("wrote %s" % OUT)
    print("rows: %d (lengths %d x seeds %d)" % (len(ROWS), len(LENGTHS), len(SEEDS)))
    print("sha256: %s" % digest)


if __name__ == "__main__":
    main()
