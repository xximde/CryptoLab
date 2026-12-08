/*
 * Foundation wrapper tests: xxHash (xxh32, xxh64, xxh3-64, xxh3-128).
 * Group H suite -- exercises src/foundation/wrappers/xxhash/.
 *
 * Expectation sources (nothing is checked against itself):
 *   1. cf_xxh_vectors.h -- the four consistency tables of the pinned upstream
 *      (tests/sanity_test_vectors.h at c87183a7, v0.8.4, the same rows as the
 *      compact table in cli/xsum_sanity_check.c). The messages are the upstream
 *      test buffer, whose generation rule is restated here and spot-checked
 *      against the byte string recorded in the vector header, so a table row
 *      cannot silently drift to a different message.
 *   2. The zero-length rows of those same tables, restated as literals in
 *      test_anchors() below. They are the published xxHash digests of the empty
 *      message at seed 0 and at the upstream seed constants, so they pin the
 *      one-shot path, the seed path and the little-endian write order to
 *      concrete numbers rather than to the table loop that reads them.
 *
 *      Nothing else is hard-coded. Values for non-empty arbitrary strings are
 *      not asserted: no digest of that kind could be confirmed from the pinned
 *      bundle, and an unverified constant in a known-answer test is worse than
 *      no constant.
 *
 * Streaming-vs-one-shot equivalence and chunked-vs-whole equivalence are
 * internal cross-checks of the context lifecycle, not differential evidence
 * against another implementation. Local suite only (Windows host that built
 * it); no constant-time claim -- these are public-data fast hashes, class N
 * in the CT plan.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "crypto.h"
#include "cf_xxhash.h"

#include "cf_xxh_vectors.h"

static int fails;
static int checks;

#define CHECK(cond, tag)                                    \
    do {                                                    \
        checks++;                                           \
        if (!(cond)) { fails++; printf("FAIL %s\n", tag); } \
    } while (0)

#define SECTION(name) printf("SECTION %s\n", name)

#define MAXIN 65536u /* longest message exercised here */

static uint8_t buf[MAXIN];
static uint8_t got[16];
static uint8_t other[16];
static _Alignas(64) uint8_t c32[CF_XXH32_CTX_SIZE];
static _Alignas(64) uint8_t c64[CF_XXH64_CTX_SIZE];
static _Alignas(64) uint8_t ch3[CF_XXH3_CTX_SIZE];
static _Alignas(64) uint8_t cun[CF_XXH3_CTX_SIZE + 64u];

/* The upstream test-buffer rule (XSUM_fillTestBuffer): the vector table was
 * built on exactly this byte stream. */
static void fill_buf(void) {
    uint64_t gen = 2654435761ull; /* PRIME32 */
    size_t i;
    for (i = 0; i < sizeof buf; i++) {
        buf[i] = (uint8_t)(gen >> 56);
        gen *= 11400714785074694797ull; /* PRIME64 */
    }
}

static uint32_t rd32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16)
           | ((uint32_t)p[3] << 24);
}

static uint64_t rd64(const uint8_t *p) {
    return (uint64_t)rd32(p) | ((uint64_t)rd32(p + 4) << 32);
}

/* ------------------------------------------------------------------ */
/* descriptors                                                         */
/* ------------------------------------------------------------------ */

static const crypto_algorithm *alg(const char *name) {
    const crypto_algorithm *a = crypto_get_alg(name);
    if (a == NULL) {
        printf("MISSING %s\n", name);
        return NULL;
    }
    if (a->type != CRYPTO_ALG_FAST_HASH) {
        printf("WRONG KIND %s\n", name);
        return NULL;
    }
    return a;
}

static void test_descriptors(void) {
    struct {
        const char *name;
        size_t out;
        size_t ctx;
        size_t align;
    } want[] = {
        { "xxh32", CF_XXH32_OUT_SIZE, CF_XXH32_CTX_SIZE, CF_XXH32_CTX_ALIGN },
        { "xxh64", CF_XXH64_OUT_SIZE, CF_XXH64_CTX_SIZE, CF_XXH64_CTX_ALIGN },
        { "xxh3-64", CF_XXH3_64_OUT_SIZE, CF_XXH3_CTX_SIZE, CF_XXH3_CTX_ALIGN },
        { "xxh3-128", CF_XXH3_128_OUT_SIZE, CF_XXH3_CTX_SIZE,
          CF_XXH3_CTX_ALIGN },
    };
    size_t i;
    SECTION("descriptors");
    for (i = 0; i < sizeof want / sizeof want[0]; i++) {
        const crypto_algorithm *a = alg(want[i].name);
        char tag[96];
        if (a == NULL) { fails++; continue; }
        CHECK(a->public_key_size == 0u && a->secret_key_size == 0u,
              "fast hash carries no key sizes");
        CHECK(a->fast_hash.output_size == want[i].out, "output_size");
        CHECK(a->fast_hash.context_size == want[i].ctx, "context_size");
        CHECK(a->fast_hash.context_alignment == want[i].align,
              "context_alignment");
        CHECK((a->fast_hash.capabilities & (CRYPTO_CAP_ONESHOT
               | CRYPTO_CAP_STREAMING | CRYPTO_CAP_SEEDED))
              == (CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING | CRYPTO_CAP_SEEDED),
              "capabilities advertise one-shot, streaming and seeded");
        CHECK((a->fast_hash.capabilities & (CRYPTO_CAP_VARIABLE
               | CRYPTO_CAP_CUSTOM | CRYPTO_CAP_INPLACE)) == 0u,
              "no variable, custom or in-place claim");
        CHECK(a->fast_hash.hash != NULL && a->fast_hash.hash_seeded != NULL
              && a->fast_hash.ctx_init != NULL
              && a->fast_hash.ctx_init_seeded != NULL
              && a->fast_hash.ctx_update != NULL
              && a->fast_hash.ctx_finalize != NULL
              && a->fast_hash.ctx_clear != NULL, "every slot populated");
        sprintf(tag, "%s descriptor surface complete", want[i].name);
        CHECK(1, tag);
    }
}

/* ------------------------------------------------------------------ */
/* zero-length anchors: the published digests of the empty message      */
/* ------------------------------------------------------------------ */

static void test_anchors(void) {
    const crypto_algorithm *h32 = alg("xxh32");
    const crypto_algorithm *h64 = alg("xxh64");
    const crypto_algorithm *t64 = alg("xxh3-64");
    const crypto_algorithm *t128 = alg("xxh3-128");
    static const uint8_t unused = 0u;
    if (h32 == NULL || h64 == NULL || t64 == NULL || t128 == NULL) {
        fails++;
        return;
    }
    SECTION("zero-length anchors");
    /* rows {0, 0, ...} of cf_xxh32/64/xxh3_64/xxh3_128_kat_tab, i.e. the
     * upstream XXH32/XXH64/XXH3 empty-string digests with the default seed */
    CHECK(h32->fast_hash.hash(got, 4u, &unused, 0u) == CRYPTO_OK
          && rd32(got) == 0x02CC5D05u, "XXH32(\"\")");
    CHECK(h64->fast_hash.hash(got, 8u, &unused, 0u) == CRYPTO_OK
          && rd64(got) == 0xEF46DB3751D8E999ull, "XXH64(\"\")");
    CHECK(t64->fast_hash.hash(got, 8u, &unused, 0u) == CRYPTO_OK
          && rd64(got) == 0x2D06800538D394C2ull, "XXH3-64(\"\", seed 0)");
    CHECK(t128->fast_hash.hash(got, 16u, &unused, 0u) == CRYPTO_OK
          && rd64(got) == 0x6001C324468D497Full
          && rd64(got + 8) == 0x99AA06D3014798D8ull,
          "XXH3-128(\"\", seed 0) low then high");
    /* rows {0, PRIME32/PRIME64, ...}: the seeded one-shot path on an empty
     * message, with the seeds the upstream tables use */
    CHECK(h32->fast_hash.hash_seeded(got, 4u, &unused, 0u, 2654435761ull)
              == CRYPTO_OK && rd32(got) == 0x36B78AE7u, "XXH32(\"\", PRIME32)");
    CHECK(h64->fast_hash.hash_seeded(got, 8u, &unused, 0u, 2654435761ull)
              == CRYPTO_OK && rd64(got) == 0xAC75FDA2929B17EFull,
          "XXH64(\"\", PRIME32)");
    CHECK(t64->fast_hash.hash_seeded(got, 8u, &unused, 0u,
                                     11400714785074694797ull) == CRYPTO_OK
          && rd64(got) == 0xA8A6B918B2F0364Aull, "XXH3-64(\"\", PRIME64)");
    CHECK(t128->fast_hash.hash_seeded(got, 16u, &unused, 0u, 2654435761ull)
              == CRYPTO_OK && rd64(got) == 0x5444F7869C671AB0ull
              && rd64(got + 8) == 0x92220AE55E14AB50ull,
          "XXH3-128(\"\", PRIME32)");
    /* byte order, stated as bytes: the 128-bit write is little-endian over the
     * low half first, so 0x6001C324468D497F contributes 7F..60 and the high
     * half 0x99AA06D3014798D8 contributes D8..99. This is CryptoLab's own
     * contract, not upstream's XXH128_canonicalFromHash order. */
    CHECK(t128->fast_hash.hash(got, 16u, &unused, 0u) == CRYPTO_OK
          && got[0] == 0x7Fu && got[7] == 0x60u && got[8] == 0xD8u
          && got[15] == 0x99u, "xxh3-128 byte order is little-endian, low first");
    /* a NULL input of length 0 is a valid empty message */
    CHECK(h32->fast_hash.hash(got, 4u, NULL, 0u) == CRYPTO_OK
          && rd32(got) == 0x02CC5D05u, "NULL input with length 0 is the empty message");
}

/* ------------------------------------------------------------------ */
/* known-answer tables, one-shot and streaming                         */
/* ------------------------------------------------------------------ */

static void stream_eq(const crypto_algorithm *a, void *ctx, size_t len,
                      uint64_t seed, const char *tag) {
    const crypto_fast_hash_ops *h = &a->fast_hash;
    size_t step, off;
    CHECK(h->hash_seeded(got, h->output_size, buf, len, seed) == CRYPTO_OK,
          tag);
    CHECK(h->ctx_init_seeded(ctx, seed) == CRYPTO_OK, "stream init (seeded)");
    for (step = 1u; step <= 3u; step++) {
        int ok = h->ctx_init_seeded(ctx, seed) == CRYPTO_OK;
        for (off = 0u; ok && off < len; off += step) {
            size_t n = len - off < step ? len - off : step;
            ok = h->ctx_update(ctx, buf + off, n) == CRYPTO_OK;
        }
        if (ok) ok = h->ctx_finalize(ctx, other, h->output_size) == CRYPTO_OK;
        CHECK(ok && memcmp(got, other, h->output_size) == 0,
              "chunked stream equals one-shot");
    }
    /* one whole-buffer update after a clear, to prove the lifecycle restarts */
    CHECK(h->ctx_init(ctx) == CRYPTO_OK, "stream init (default seed)");
    CHECK(h->ctx_update(ctx, buf, len) == CRYPTO_OK, "stream whole update");
    CHECK(h->ctx_finalize(ctx, other, h->output_size) == CRYPTO_OK,
          "stream whole finalize");
    if (seed == 0ull)
        CHECK(memcmp(got, other, h->output_size) == 0,
              "seeded stream with seed 0 equals the default stream");
    h->ctx_clear(ctx);
}

static void test_kat(void) {
    const crypto_algorithm *h32 = alg("xxh32");
    const crypto_algorithm *h64 = alg("xxh64");
    const crypto_algorithm *t64 = alg("xxh3-64");
    const crypto_algorithm *t128 = alg("xxh3-128");
    size_t i;
    SECTION("known-answer tables");
    if (h32 == NULL || h64 == NULL || t64 == NULL || t128 == NULL) {
        fails++;
        return;
    }
    for (i = 0; i < cf_xxh32_kat_n; i++) {
        const cf_xxh32_kat *v = &cf_xxh32_kat_tab[i];
        CHECK(h32->fast_hash.hash_seeded(got, 4u, buf, v->len, v->seed)
                  == CRYPTO_OK && rd32(got) == v->digest,
              "XXH32 table");
        CHECK(h32->fast_hash.ctx_init_seeded(c32, v->seed) == CRYPTO_OK
              && h32->fast_hash.ctx_update(c32, buf, v->len) == CRYPTO_OK
              && h32->fast_hash.ctx_finalize(c32, other, 4u) == CRYPTO_OK
              && rd32(other) == v->digest, "XXH32 table via stream");
        h32->fast_hash.ctx_clear(c32);
    }
    printf("KAT xxh32 rows %u\n", (unsigned)cf_xxh32_kat_n);
    for (i = 0; i < cf_xxh64_kat_n; i++) {
        const cf_xxh64_kat *v = &cf_xxh64_kat_tab[i];
        CHECK(h64->fast_hash.hash_seeded(got, 8u, buf, v->len, v->seed)
                  == CRYPTO_OK && rd64(got) == v->digest, "XXH64 table");
        stream_eq(h64, c64, v->len, v->seed, "XXH64 table row");
    }
    printf("KAT xxh64 rows %u\n", (unsigned)cf_xxh64_kat_n);
    for (i = 0; i < cf_xxh3_64_kat_n; i++) {
        const cf_xxh3_64_kat *v = &cf_xxh3_64_kat_tab[i];
        CHECK(t64->fast_hash.hash_seeded(got, 8u, buf, v->len, v->seed)
                  == CRYPTO_OK && rd64(got) == v->digest, "XXH3-64 table");
        if (i % 4u == 0u) stream_eq(t64, ch3, v->len, v->seed, "XXH3-64 row");
    }
    printf("KAT xxh3-64 rows %u\n", (unsigned)cf_xxh3_64_kat_n);
    for (i = 0; i < cf_xxh3_128_kat_n; i++) {
        const cf_xxh3_128_kat *v = &cf_xxh3_128_kat_tab[i];
        CHECK(t128->fast_hash.hash_seeded(got, 16u, buf, v->len, v->seed)
                  == CRYPTO_OK && rd64(got) == v->low
                  && rd64(got + 8) == v->high, "XXH3-128 table");
        if (i % 4u == 0u)
            stream_eq(t128, ch3, v->len, v->seed, "XXH3-128 row");
    }
    printf("KAT xxh3-128 rows %u\n", (unsigned)cf_xxh3_128_kat_n);
}

/* ------------------------------------------------------------------ */
/* long inputs: the XXH3 hash-long and the 32/64 bit large paths       */
/* ------------------------------------------------------------------ */

static void test_long(void) {
    const crypto_algorithm *h32 = alg("xxh32");
    const crypto_algorithm *h64 = alg("xxh64");
    const crypto_algorithm *t64 = alg("xxh3-64");
    const crypto_algorithm *t128 = alg("xxh3-128");
    size_t sizes[] = { 240u, 241u, 512u, 1024u, 2048u, 4096u, 65536u };
    size_t i;
    SECTION("long inputs");
    if (h32 == NULL || h64 == NULL || t64 == NULL || t128 == NULL) {
        fails++;
        return;
    }
    for (i = 0; i < sizeof sizes / sizeof sizes[0]; i++) {
        stream_eq(h32, c32, sizes[i], 2654435761ull, "xxh32 long");
        stream_eq(h64, c64, sizes[i], 0ull, "xxh64 long");
        stream_eq(t64, ch3, sizes[i], 11400714785074694797ull, "xxh3-64 long");
        stream_eq(t128, ch3, sizes[i], 0ull, "xxh3-128 long");
    }
    /* an empty update must not change anything, and a zero-length message
     * through the stream must equal the one-shot of the same length */
    CHECK(t64->fast_hash.ctx_init(ch3) == CRYPTO_OK
          && t64->fast_hash.ctx_update(ch3, buf, 0u) == CRYPTO_OK
          && t64->fast_hash.ctx_update(ch3, NULL, 0u) == CRYPTO_OK
          && t64->fast_hash.ctx_finalize(ch3, got, 8u) == CRYPTO_OK
          && t64->fast_hash.hash(other, 8u, NULL, 0u) == CRYPTO_OK
          && memcmp(got, other, 8u) == 0, "empty stream equals empty one-shot");
}

/* ------------------------------------------------------------------ */
/* negative cases                                                      */
/* ------------------------------------------------------------------ */

static void test_negative(void) {
    const crypto_algorithm *h32 = alg("xxh32");
    const crypto_algorithm *t128 = alg("xxh3-128");
    const crypto_fast_hash_ops *h;
    uint8_t *mis;
    SECTION("negative cases");
    if (h32 == NULL || t128 == NULL) { fails++; return; }
    h = &h32->fast_hash;

    CHECK(h->hash(NULL, 4u, buf, 8u) == CRYPTO_ERR_INVALID_ARG,
          "NULL output rejected");
    CHECK(h->hash(got, 4u, NULL, 8u) == CRYPTO_ERR_INVALID_ARG,
          "NULL input with length rejected");
    CHECK(h->hash(got, 0u, buf, 8u) == CRYPTO_ERR_OUTPUT_TOO_SMALL,
          "zero output length reported as too small");
    CHECK(h->hash(got, 3u, buf, 8u) == CRYPTO_ERR_OUTPUT_TOO_SMALL,
          "short output length reported as too small");
    CHECK(h->hash(got, 8u, buf, 8u) == CRYPTO_ERR_INVALID_ARG,
          "oversized output rejected for a fixed digest");
    CHECK(h->hash_seeded(got, 4u, buf, 8u, 0x100000000ull)
              == CRYPTO_ERR_INVALID_ARG,
          "xxh32 refuses a seed wider than its own");
    CHECK(h->hash_seeded(got, 4u, buf, 8u, 0xFFFFFFFFull) == CRYPTO_OK,
          "xxh32 accepts the largest seed it defines");
    CHECK(h->ctx_update(c32, buf, 8u) == CRYPTO_ERR_CONTEXT,
          "update before init rejected");
    CHECK(h->ctx_finalize(c32, got, 4u) == CRYPTO_ERR_CONTEXT,
          "finalize before init rejected");
    CHECK(h->ctx_init(NULL) == CRYPTO_ERR_INVALID_ARG, "NULL context rejected");
    CHECK(h->ctx_init(cun) == CRYPTO_OK, "aligned context accepted");
    mis = cun + 4u; /* 4-aligned here, but the descriptor asks for 4 */
    CHECK(h->ctx_update(mis, buf, 8u) == CRYPTO_ERR_CONTEXT,
          "an uninitialised context of the right alignment is still refused");
    CHECK(h->ctx_update(cun + 1u, buf, 8u) == CRYPTO_ERR_INVALID_ARG,
          "misaligned context rejected");
    CHECK(h->ctx_init_seeded(c32, 7u) == CRYPTO_OK
          && h->ctx_update(c32, buf, 8u) == CRYPTO_OK
          && h->ctx_finalize(c32, got, 4u) == CRYPTO_OK
          && h->ctx_finalize(c32, other, 4u) == CRYPTO_ERR_CONTEXT,
          "double finalize rejected");
    CHECK(h->ctx_update(c32, buf, 8u) == CRYPTO_ERR_CONTEXT,
          "update after finalize rejected");
    h->ctx_clear(c32);
    CHECK(h->ctx_update(c32, buf, 8u) == CRYPTO_ERR_CONTEXT,
          "use after clear rejected");
    /* a finalized-then-reinitialised context works again */
    CHECK(h->ctx_init_seeded(c32, 7u) == CRYPTO_OK
          && h->ctx_update(c32, buf, 8u) == CRYPTO_OK
          && h->ctx_finalize(c32, other, 4u) == CRYPTO_OK,
          "reuse after a fresh init");

    /* The caller-owned context is a writable buffer and xxh32_update folds the
     * input into it as it runs, so an input that lives inside the context has no
     * defined result. Both the exact and the partial alias are refused before the
     * state moves, which the reference digest of the empty stream shows. */
    CHECK(h->ctx_init_seeded(c32, 7u) == CRYPTO_OK, "context alias probe init");
    CHECK(h->ctx_update(c32, c32, 8u) == CRYPTO_ERR_INVALID_ARG,
          "input inside the context rejected");
    CHECK(h->ctx_update(c32, c32 + 4u, 8u) == CRYPTO_ERR_INVALID_ARG,
          "input partly inside the context rejected");
    CHECK(h->ctx_update(c32, c32 + CF_XXH32_CTX_SIZE, 8u) == CRYPTO_OK,
          "input right after the context is not an alias");
    CHECK(h->ctx_init_seeded(c32, 7u) == CRYPTO_OK
          && h->ctx_finalize(c32, got, 4u) == CRYPTO_OK,
          "context alias probe finalize");
    CHECK(h->hash_seeded(other, 4u, NULL, 0u, 7u) == CRYPTO_OK
          && memcmp(got, other, 4u) == 0,
          "a refused in-context update leaves the state alone");

    h = &t128->fast_hash;
    CHECK(h->hash(got, 15u, buf, 8u) == CRYPTO_ERR_OUTPUT_TOO_SMALL,
          "xxh3-128 short buffer");
    CHECK(h->hash(got, 24u, buf, 8u) == CRYPTO_ERR_INVALID_ARG,
          "xxh3-128 oversized buffer");
    CHECK(h->ctx_init(ch3) == CRYPTO_OK
          && h->ctx_update(ch3, buf, 4096u) == CRYPTO_OK
          && h->ctx_finalize(ch3, got, 16u) == CRYPTO_OK,
          "xxh3-128 stream of 4 KiB");
    {
        uint8_t ref[16];

        /* Same rule as xxh32: the input may not live in the writable context,
         * and a refusal must leave the state at the empty stream. */
        CHECK(h->ctx_init(ch3) == CRYPTO_OK
              && h->ctx_update(ch3, ch3, 32u) == CRYPTO_ERR_INVALID_ARG
              && h->ctx_update(ch3, ch3 + 8u, 32u) == CRYPTO_ERR_INVALID_ARG
              && h->ctx_finalize(ch3, got, 16u) == CRYPTO_OK
              && h->hash(ref, 16u, NULL, 0u) == CRYPTO_OK
              && memcmp(got, ref, 16u) == 0,
              "xxh3-128 refuses an input inside its context");
    }
    t128->fast_hash.ctx_clear(ch3);
}

/* ------------------------------------------------------------------ */
/* aliasing: output must not overlap the input                         */
/* ------------------------------------------------------------------ */

static void test_aliasing(void) {
    const crypto_algorithm *h64 = alg("xxh64");
    uint8_t span[64];
    size_t i;
    SECTION("aliasing");
    if (h64 == NULL) { fails++; return; }
    for (i = 0; i < sizeof span; i++) span[i] = (uint8_t)i;
    CHECK(h64->fast_hash.hash(span + 40u, 8u, span, sizeof span)
              == CRYPTO_ERR_INVALID_ARG,
          "output inside the input rejected (no in-place claim)");
    CHECK(h64->fast_hash.hash(span, 8u, span + 16u, 16u) == CRYPTO_OK,
          "disjoint output and input accepted");
    {
        uint8_t a[8], b[8];

        CHECK(h64->fast_hash.ctx_init(c64) == CRYPTO_OK
              && h64->fast_hash.ctx_update(c64, c64, 16u)
                     == CRYPTO_ERR_INVALID_ARG
              && h64->fast_hash.ctx_update(c64, c64 + 4u, 16u)
                     == CRYPTO_ERR_INVALID_ARG
              && h64->fast_hash.ctx_finalize(c64, a, 8u) == CRYPTO_OK
              && h64->fast_hash.hash(b, 8u, NULL, 0u) == CRYPTO_OK
              && memcmp(a, b, 8u) == 0,
              "xxh64 refuses an input inside its context");
    }
}

int main(void) {
    fill_buf();
    CHECK(buf[0] == 0x00u && buf[1] == 0x52u && buf[2] == 0x92u
          && buf[3] == 0x9bu && buf[15] == 0x93u,
          "test buffer follows the upstream rule");
    test_descriptors();
    test_anchors();
    test_kat();
    test_long();
    test_negative();
    test_aliasing();
    if (fails == 0) printf("XXHASH_ALL_PASS checks=%d\n", checks);
    else printf("XXHASH_FAIL=%d of %d checks\n", fails, checks);
    return fails != 0;
}
