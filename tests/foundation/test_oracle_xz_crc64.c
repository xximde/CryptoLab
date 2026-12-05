/*
 * RD-8: XZ's own CRC-64 module as an external differential oracle (owner
 * decision D-3). Test subsystem only: tests/oracle/xz-crc64/crc64_small.c is
 * compiled into the crypto_oracle_xz_crc64 object target, which nothing else
 * links, and tests/check_static_link.py fails if lzma_crc64 ever appears in a
 * shipped object. See tests/oracle/xz-crc64/ORACLE_MANIFEST.json for the pin,
 * the licence and the shim that keeps liblzma's infrastructure out of the tree.
 *
 * What is compared. XZ publishes one function here, lzma_crc64(buf, size, crc),
 * whose contract is "the CRC-64/XZ of buf, continuing from the value crc" -- it
 * inverts the register on entry and on exit, so the value it returns is exactly
 * the value our registry entry writes, and feeding it back as `crc` continues
 * the message. That is the same composition rule CryptoLab's streaming context
 * uses, so the two sides are directly comparable with no adaptation layer:
 *
 *   one-shot    crypto crc64-xz checksum  <->  lzma_crc64(buf, n, 0)
 *   split       ctx_init/update/finalize   <->  lzma_crc64(part2, n2,
 *                                                        lzma_crc64(part1, n1, 0))
 *
 * The oracle is the size-optimized variant, the byte-at-a-time loop; XZ's
 * CLMUL path (crc64_fast.c) is deliberately not imported -- it is
 * hardware-dependent and RD-8 requires the portable scalar form. Both are
 * implementations of the same catalogue row, so the smaller one is the better
 * oracle: it shares no code shape with the slice-by-4 loop under test.
 *
 * The published anchors (CRC-64/XZ("123456789") = 0x995DC9BBDF1939FA) are
 * asserted by tests/foundation/test_crc.c; this file adds no expectation of its
 * own beyond "the two implementations agree", which is why it is a differential
 * test and not a KAT.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "crypto.h"

/* Declared rather than included: the oracle is built from crc64_small.c with
 * the LZMA_API() macro expanded to nothing, so this is the plain external
 * definition. The signature is upstream's own. */
uint64_t lzma_crc64(const uint8_t *buf, size_t size, uint64_t crc);

static int fails;
static int checks;

#define CHECK(cond, tag)                                       \
    do {                                                       \
        checks++;                                              \
        if (!(cond)) {                                         \
            fails++;                                           \
            printf("FAIL %s [line %d]\n", tag, __LINE__);      \
        }                                                      \
    } while (0)

#define MAXIN 1024u
static uint8_t buf[MAXIN];
static uint8_t got[8];

/* The same corpus rule as tests/foundation/test_crc.c: the Borland/Num Recipes
 * LCG taken eight bits at a time, so a divergence between the two suites cannot
 * come from different input. */
static void fill_buf(void) {
    uint64_t g = 0x9E3779B97F4A7C15ull;
    size_t i;
    for (i = 0; i < sizeof buf; i++) {
        g = g * 0x000343FDull + 0x50D13499ull;
        buf[i] = (uint8_t)(g >> 48);
    }
}

static uint64_t rdval64(const uint8_t *p) {
    uint64_t v = 0;
    size_t i;
    for (i = 0; i < 8u; i++) v |= (uint64_t)p[i] << (8u * i);
    return v;
}

int main(void) {
    static const size_t lens[] = {
        0u,   1u,   2u,   3u,   4u,   5u,   6u,   7u,   8u,   9u,   10u,
        15u,  16u,  17u,  31u,  32u,  33u,  63u,  64u,  65u,  127u, 128u,
        129u, 255u, 256u, 257u, 300u, 511u, 512u, 513u, 1023u, MAXIN
    };
    /* Split points inside a 1023-byte message: the first span is what the
     * oracle receives as its starting `crc`, so a wrong composition shows up as
     * a mismatch of the final value rather than as an error return. */
    static const size_t cuts[] = { 0u,   1u,  2u,  3u,  4u,  5u,  7u,
                                   8u,   9u, 16u, 17u, 32u, 63u, 64u,
                                   65u, 100u, 512u, 1022u };
    const crypto_algorithm *a = crypto_get_alg("crc64-xz");
    char tag[96];
    size_t i, c;

    if (a == NULL) {
        printf("FAIL crc64-xz is not in the registry\n");
        return 1;
    }
    fill_buf();
    CHECK(buf[0] == 0xDBu && buf[1] == 0xF1u && buf[40] == 0x9Bu,
          "corpus follows the stated LCG rule");

    /* The catalogue anchor, straight from upstream's implementation, so the
     * comparison below starts from two sides that agree on one known value. */
    CHECK(lzma_crc64((const uint8_t *)"123456789", 9u, 0) ==
              0x995DC9BBDF1939FAull,
          "oracle reproduces the published CRC-64/XZ check value");
    CHECK(a->checksum.checksum(got, 8u, (const uint8_t *)"123456789", 9u) ==
              CRYPTO_OK,
          "wrapper accepts the check string");
    CHECK(rdval64(got) == 0x995DC9BBDF1939FAull,
          "wrapper reproduces the published CRC-64/XZ check value");

    for (i = 0; i < sizeof lens / sizeof lens[0]; i++) {
        const size_t n = lens[i];
        uint64_t want;
        if (a->checksum.checksum(got, 8u, buf, n) != CRYPTO_OK) {
            fails++;
            checks++;
            printf("FAIL one-shot rejected at len=%lu\n", (unsigned long)n);
            continue;
        }
        want = lzma_crc64(buf, n, 0);
        (void)snprintf(tag, sizeof tag, "one-shot agrees at len=%lu",
                       (unsigned long)n);
        CHECK(rdval64(got) == want, tag);
    }

    for (c = 0; c < sizeof cuts / sizeof cuts[0]; c++) {
        const size_t cut = cuts[c];
        const size_t n = 1023u;
        _Alignas(8) uint8_t ctx[32];
        uint64_t want;
        CHECK(a->checksum.ctx_init(ctx) == CRYPTO_OK, "ctx_init");
        CHECK(a->checksum.ctx_update(ctx, buf, cut) == CRYPTO_OK, "first span");
        CHECK(a->checksum.ctx_update(ctx, buf + cut, n - cut) == CRYPTO_OK,
              "second span");
        CHECK(a->checksum.ctx_finalize(ctx, got, 8u) == CRYPTO_OK, "finalize");
        want = lzma_crc64(buf + cut, n - cut, lzma_crc64(buf, cut, 0));
        (void)snprintf(tag, sizeof tag, "streaming split at %lu agrees",
                       (unsigned long)cut);
        CHECK(rdval64(got) == want, tag);
        a->checksum.ctx_clear(ctx);
    }

    /* Byte-at-a-time through the wrapper against a single oracle call: the
     * composition rule has to hold at the finest granularity too. */
    {
        _Alignas(8) uint8_t ctx[32];
        size_t k;
        uint64_t want = lzma_crc64(buf, MAXIN, 0);
        CHECK(a->checksum.ctx_init(ctx) == CRYPTO_OK, "byte-wise ctx_init");
        for (k = 0; k < MAXIN; k++) {
            if (a->checksum.ctx_update(ctx, buf + k, 1u) != CRYPTO_OK) break;
        }
        CHECK(k == MAXIN, "every single-byte update accepted");
        CHECK(a->checksum.ctx_finalize(ctx, got, 8u) == CRYPTO_OK,
              "byte-wise finalize");
        CHECK(rdval64(got) == want, "byte-wise equals one oracle call");
    }

    if (fails == 0) printf("ORACLE_XZ_CRC64_PASS checks=%d\n", checks);
    else printf("ORACLE_XZ_CRC64_FAIL=%d of %d checks\n", fails, checks);
    return fails != 0;
}
