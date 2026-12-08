/*
 * Foundation wrapper tests: checksum family (crc32, crc32c, crc64-xz).
 * Group H suite -- exercises src/foundation/wrappers/crc/ (RD-7, RD-8).
 *
 * Expectation sources, in the order of strength:
 *   1. Published catalogue constants, read back out of the descriptor's own
 *      params: check value CRC("123456789") (0xCBF43926, 0xE3069283,
 *      0x995DC9BBDF1939FA), init and xorout all-ones for the register width,
 *      refin = refout = 1, and the normal-form polynomial. The test asserts the
 *      params themselves, so a descriptor cannot be quietly re-pointed at a
 *      different catalogue row.
 *   2. Published digests of specific messages: CRC-32("The quick brown fox
 *      jumps over the lazy dog") = 0x414FA339 and CRC-32("abc") = 0x352441C2,
 *      both widely printed alongside the algorithm definition. Only values with
 *      an external source are hard-coded here; nothing is checked against the
 *      implementation that produces it. CRC-64/XZ has no such widely published
 *      fox/abc value, so its rows carry NULL anchors and the catalogue check
 *      value plus the corpus below carry the weight.
 *   3. A table-free, bit-by-bit CRC computed inside this test from the
 *      descriptor parameters alone -- the reversed polynomial is derived from
 *      the normal-form polynomial the catalogue publishes, so this expectation
 *      consumes no table, no wrapper code and no generator output. It is then
 *      required to agree with the shipped implementation over a corpus that
 *      covers every length boundary a sliced loop can hide, every single-byte
 *      index and a 1-bit walking across a 64-byte message.
 *      This is what would catch a wrong table entry, a wrong reflection or a
 *      broken composition rule.
 *   4. For CRC-64/XZ only: the byte-identical upstream table
 *      tests/oracle/xz-crc64/crc64_table_le.h is included and all 1024 of its
 *      words required to equal the shipped ones (owner decision RD-8 pins that
 *      file as the provenance of the values), and
 *      tests/foundation/test_oracle_xz_crc64.c drives XZ's own compiled
 *      lzma_crc64() as a live differential oracle.
 *
 * The frozen table values are checked in-suite by test_tables() and
 * test_table64(): every word is re-derived from the descriptor's polynomial and
 * the whole table is hashed against the SHA-256 recorded in its header.
 * gen_crc_tables.py reproduces the same values from the parameters (and, with
 * --precalc/--xz-table, against the libcrc generator and the pinned upstream XZ
 * header).
 *
 * No constant-time claim: CRCs are unkeyed error-detection codes over public
 * data (class N).
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "cf_crc.h"
#include "cf_crc32_table.h"
#include "cf_crc32c_table.h"
#include "cf_crc64_xz_table.h"
#include "crypto.h"
#include "tf_composition.h"

/* XZ's own crc64_table_le.h, byte-identical (RD-8 provenance copy). It defines
 * the const object, not a macro, so this include is what pulls 8 KiB of
 * upstream table into this test TU; no library object sees it. */
#include "crc64_table_le.h"

static int fails;
static int checks;

#define CHECK(cond, tag)                                    \
    do {                                                    \
        checks++;                                           \
        if (!(cond)) { fails++; printf("FAIL %s\n", tag); } \
    } while (0)

#define SECTION(name) printf("SECTION %s\n", name)

#define MAXIN 1024u

/* One buffer large enough for every context this suite declares; each
 * descriptor's own context_size is re-checked against it below, so growing a
 * context without growing this one is a compile error. */
#define CTX_MAX 32u

/* Wider than any output this family produces: the "oversized output buffer"
 * probe below needs a length strictly greater than the largest output_size,
 * which is 8 for CRC-64/XZ. */
#define OUT_MAX 16u

static uint8_t buf[MAXIN];
static uint8_t got[OUT_MAX];
static uint8_t other[OUT_MAX];

struct crc_alg {
    const char *name;
    size_t out;
    size_t ctx_size;
    size_t ctx_align;
    uint64_t poly_normal;
    uint64_t poly_reflected;
    uint64_t init_value;
    uint64_t xor_value;
    uint32_t width;
    uint64_t check_value;
    const char *fox; /* non-NULL only where a published digest exists */
    uint64_t fox_crc;
    const char *abc;
    uint64_t abc_crc;
};

static const struct crc_alg algs[] = {
    { "crc32", 4u, CF_CRC32_CTX_SIZE, CF_CRC32_CTX_ALIGN, 0x04C11DB7ull,
      0xEDB88320ull, 0xFFFFFFFFull, 0xFFFFFFFFull, 32u, 0xCBF43926ull,
      "The quick brown fox jumps over the lazy dog", 0x414FA339ull,
      "abc", 0x352441C2ull },
    { "crc32c", 4u, CF_CRC32C_CTX_SIZE, CF_CRC32C_CTX_ALIGN, 0x1EDC6F41ull,
      0x82F63B78ull, 0xFFFFFFFFull, 0xFFFFFFFFull, 32u, 0xE3069283ull,
      NULL, 0u, NULL, 0u },
    { "crc64-xz", 8u, CF_CRC64_XZ_CTX_SIZE, CF_CRC64_XZ_CTX_ALIGN,
      0x42F0E1EBA9EA3693ull, 0xC96C5795D7870F42ull, 0xFFFFFFFFFFFFFFFFull,
      0xFFFFFFFFFFFFFFFFull, 64u, 0x995DC9BBDF1939FAull, NULL, 0u, NULL, 0u },
};

static const crypto_algorithm *alg(const char *name) {
    const crypto_algorithm *a = crypto_get_alg(name);
    /* sha256 is used as a tool for the frozen-table digests, and a composition
     * without the HASH family does not ship it; a lookup of an ID that this
     * build never claims is therefore not a failure. */
    if (a == NULL && tf_alg_present(name)) {
        printf("FAIL missing %s\n", name);
        fails++;
        checks++;
    }
    return a;
}

/* Little-endian read of a digest the test just produced. */
static uint64_t rdval(const uint8_t *p, size_t n) {
    uint64_t v = 0;
    size_t i;
    for (i = 0; i < n; i++) v |= (uint64_t)p[i] << (8u * i);
    return v;
}

/* A deterministic byte stream with an explicit rule, restated here so the
 * corpus is not "whatever the generator happened to produce": the Borland/Num
 * Recipes linear congruential generator (multiplier 0x000343FD, increment
 * 0x50D13499, modulus 2^64) taken eight bits at a time from bits 48..55. Its
 * head is asserted in main(), so the corpus cannot drift without failing.
 * 0x00 and 0xFF appear often enough to exercise the extreme table indices. */
static void fill_buf(void) {
    uint64_t g = 0x9E3779B97F4A7C15ull;
    size_t i;
    for (i = 0; i < sizeof buf; i++) {
        g = g * 0x000343FDull + 0x50D13499ull;
        buf[i] = (uint8_t)(g >> 48);
    }
}

/* ------------------------------------------------------------------ */
/* table-free expectation, derived only from the catalogue parameters  */
/* ------------------------------------------------------------------ */

/* Reverse the low `width` bits of v: the normal-form polynomial of the
 * catalogue becomes the reflected form the register actually walks. */
static uint64_t reflect_bits(uint64_t v, uint32_t width) {
    uint64_t r = 0;
    uint32_t i;
    for (i = 0; i < width; i++) {
        r <<= 1u;
        r |= (v >> i) & 1u;
    }
    return r;
}

/*
 * The bit-by-bit form of the same definition the frozen tables accelerate,
 * with no table and no wrapper code involved. Every algorithm registered here
 * is reflected (refin = refout = 1), which is asserted from the descriptor
 * before it is used, so only that form is implemented -- an unexercised
 * non-reflected branch here would be a liability, not a check.
 */
static uint64_t crc_bitwise(const crypto_crc_params *p, const uint8_t *m,
                            size_t n) {
    const uint32_t w = p->width_bits;
    const uint64_t mask = (w == 64u) ? 0xFFFFFFFFFFFFFFFFull
                                     : ((1ull << w) - 1ull);
    const uint64_t poly = reflect_bits(p->polynomial, w);
    /* The three shipped rows are all reflected with an all-ones init and
     * xorout, so the register needs no re-ordering here and the LSB-first walk
     * is the whole model. The descriptor's refin/refout fields are metadata
     * only - no API in this library takes caller-supplied CRC parameters - so
     * this reference is not a parameter-driven CRC engine and would not follow
     * a non-reflected row. */
    uint64_t crc = p->init_value & mask;
    size_t i;
    uint32_t k;
    for (i = 0; i < n; i++) {
        crc ^= (uint64_t)m[i]; /* into the low byte of a reflected register */
        for (k = 0; k < 8u; k++)
            crc = (crc & 1u) ? ((crc >> 1) ^ poly) : (crc >> 1);
    }
    return (crc ^ p->xor_value) & mask;
}

/* ------------------------------------------------------------------ */
/* descriptor shape and published parameters                           */
/* ------------------------------------------------------------------ */

static void test_descriptors(void) {
    size_t j;
    SECTION("descriptors");
    for (j = 0; j < sizeof algs / sizeof algs[0]; j++) {
        const struct crc_alg *e = &algs[j];
        const crypto_algorithm *a = alg(e->name);
        char tag[96];
        const crypto_crc_params *p;
        if (a == NULL) continue;
        CHECK(a->type == CRYPTO_ALG_CHECKSUM, "type is CHECKSUM");
        p = a->checksum.params;
        CHECK(p != NULL, "params present");
        if (p == NULL) continue;
        CHECK(a->checksum.output_size == e->out, "output_size");
        CHECK(a->checksum.context_size == e->ctx_size, "context_size");
        CHECK(a->checksum.context_alignment == e->ctx_align, "context_alignment");
        CHECK(a->checksum.capabilities ==
                  (CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING),
              "capabilities are ONESHOT|STREAMING only");
        CHECK(a->checksum.checksum != NULL && a->checksum.ctx_init != NULL &&
                  a->checksum.ctx_update != NULL &&
                  a->checksum.ctx_finalize != NULL &&
                  a->checksum.ctx_clear != NULL,
              "every advertised op is present");
        /* The catalogue row itself. */
        CHECK(p->polynomial == e->poly_normal, "polynomial matches the catalogue");
        CHECK(p->width_bits == e->width, "width_bits matches the catalogue");
        CHECK(p->init_value == e->init_value, "init_value all ones for the width");
        CHECK(p->xor_value == e->xor_value, "xor_value all ones for the width");
        CHECK(p->refin == 1u && p->refout == 1u, "refin and refout set");
        CHECK(p->check_value == e->check_value, "check_value published");
        (void)snprintf(tag, sizeof tag, "%s reflected poly", e->name);
        CHECK(reflect_bits(p->polynomial, p->width_bits) == e->poly_reflected,
              tag);
    }
}

static void test_anchors(void) {
    size_t j;
    SECTION("anchors");
    for (j = 0; j < sizeof algs / sizeof algs[0]; j++) {
        const struct crc_alg *e = &algs[j];
        const crypto_algorithm *a = alg(e->name);
        char tag[96];
        if (a == NULL) continue;
        /* The empty message: init ^ xorout is zero for every row here, and the
         * published value of CRC of nothing at all. */
        memset(got, 0xA5, sizeof got);
        CHECK(a->checksum.checksum(got, e->out, (const uint8_t *)"", 0u) ==
                  CRYPTO_OK,
              "empty message accepted");
        CHECK(rdval(got, e->out) == 0ull, "empty message checksum is zero");
        /* The catalogue check string, as raw bytes this time. */
        CHECK(a->checksum.checksum(got, e->out, (const uint8_t *)"123456789",
                                   9u) == CRYPTO_OK,
              "check string accepted");
        CHECK(rdval(got, e->out) == e->check_value,
              "CRC(\"123456789\") equals the published check value");
        /* Little-endian write order, pinned byte by byte. */
        (void)snprintf(tag, sizeof tag, "%s writes little-endian", e->name);
        CHECK(got[0] == (uint8_t)(e->check_value & 0xFFu) &&
                  got[1] == (uint8_t)((e->check_value >> 8) & 0xFFu),
              tag);
        if (e->fox != NULL) {
            CHECK(a->checksum.checksum(got, e->out,
                                       (const uint8_t *)e->fox,
                                       strlen(e->fox)) == CRYPTO_OK,
                  "fox message accepted");
            CHECK(rdval(got, e->out) == e->fox_crc,
                  "CRC-32 of the fox sentence matches the published value");
        }
        if (e->abc != NULL) {
            CHECK(a->checksum.checksum(got, e->out, (const uint8_t *)e->abc,
                                       3u) == CRYPTO_OK,
                  "abc message accepted");
            CHECK(rdval(got, e->out) == e->abc_crc,
                  "CRC-32(\"abc\") matches the published value");
        }
    }
}

/* ------------------------------------------------------------------ */
/* bitwise cross-check over the corpus                                 */
/* ------------------------------------------------------------------ */

static void test_against_bitwise(void) {
    static const size_t lens[] = {
        0u,   1u,   2u,   3u,   4u,   5u,   7u,   8u,   9u,   15u,  16u,
        17u,  31u,  32u,  33u,  63u,  64u,  65u,  127u, 128u, 129u, 255u,
        256u, 257u, 511u, 512u, 1023u, MAXIN
    };
    size_t j, i, k;
    SECTION("bitwise cross-check");
    for (j = 0; j < sizeof algs / sizeof algs[0]; j++) {
        const struct crc_alg *e = &algs[j];
        const crypto_algorithm *a = alg(e->name);
        char tag[96];
        if (a == NULL) continue;
        for (i = 0; i < sizeof lens / sizeof lens[0]; i++) {
            const size_t n = lens[i];
            if (a->checksum.checksum(got, e->out, buf, n) != CRYPTO_OK) {
                fails++;
                checks++;
                printf("FAIL one-shot rejected at len=%lu\n", (unsigned long)n);
                continue;
            }
            checks++;
            if (rdval(got, e->out) != crc_bitwise(a->checksum.params, buf, n)) {
                fails++;
                (void)snprintf(tag, sizeof tag,
                               "%s table result != bitwise at len=%lu",
                               e->name, (unsigned long)n);
                printf("FAIL %s\n", tag);
            }
        }
        /* Single-byte messages: every value a reflected index can take. */
        for (k = 0; k < 256u; k++) {
            uint8_t one = (uint8_t)k;
            (void)a->checksum.checksum(got, e->out, &one, 1u);
            checks++;
            if (rdval(got, e->out) != crc_bitwise(a->checksum.params, &one, 1u)) {
                fails++;
                (void)snprintf(tag, sizeof tag, "%s single byte %u wrong",
                               e->name, (unsigned)k);
                printf("FAIL %s\n", tag);
            }
        }
        /* A 1-bit walking across a 64-byte message: catches a table whose
         * entries are shifted or whose reflection direction is inverted. */
        for (k = 0; k < 64u; k++) {
            uint8_t sparse[64];
            memset(sparse, 0, sizeof sparse);
            sparse[k >> 3u] = (uint8_t)(1u << (k & 7u));
            (void)a->checksum.checksum(got, e->out, sparse, sizeof sparse);
            checks++;
            if (rdval(got, e->out) !=
                crc_bitwise(a->checksum.params, sparse, sizeof sparse)) {
                fails++;
                (void)snprintf(tag, sizeof tag, "%s walking bit %u wrong",
                               e->name, (unsigned)k);
                printf("FAIL %s\n", tag);
            }
        }
        /* The 64-bit wrapper consumes four bytes per step and indexes all four
         * sub-tables, so the sweeps above only ever reach sub-table 0. Holding
         * the other lanes at 0xFF and walking one lane over every byte value
         * drives each entry of each sub-table at least once. */
        if (e->out == 8u) {
            size_t lane;
            for (lane = 0u; lane < 4u; lane++) {
                for (k = 0u; k < 256u; k++) {
                    uint8_t lanes[4];
                    memset(lanes, 0xFF, sizeof lanes);
                    lanes[lane] = (uint8_t)k;
                    (void)a->checksum.checksum(got, e->out, lanes,
                                               sizeof lanes);
                    checks++;
                    if (rdval(got, e->out) !=
                        crc_bitwise(a->checksum.params, lanes, sizeof lanes)) {
                        fails++;
                        (void)snprintf(tag, sizeof tag,
                                       "%s lane %u byte %u wrong", e->name,
                                       (unsigned)lane, (unsigned)k);
                        printf("FAIL %s\n", tag);
                    }
                }
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/* the frozen tables themselves                                        */
/* ------------------------------------------------------------------ */

/*
 * Two independent expectations on the shipped lookup words:
 *
 *   - Every entry re-derived here from the descriptor's own normal-form
 *     polynomial, eight shift-register steps per byte index. This needs no
 *     table, no generator and no upstream code, so a hand-edited or truncated
 *     header fails even though it still "looks like" a CRC table.
 *   - The SHA-256 over the values serialized little-endian, which is the digest
 *     RD-7 records in the header. The re-derivation proves the values are right;
 *     the digest additionally pins them to the recorded output of
 *     gen_crc_tables.py, so a differently-spelled header with the same numbers
 *     still passes while any change to the numbers fails.
 *
 * The tables are `static const` inside each header, so including them here
 * reaches the same words the wrapper compiles against without adding a symbol.
 */
struct table_pin {
    const char *name;
    const uint32_t *tab;
    uint64_t poly_normal;
    const char *digest;
};

static const struct table_pin table_pins[] = {
    { "crc32", cf_crc32_tab, 0x04C11DB7ull,
      "12f3e0576d447eb37b36d82ba0c1c5481b8f0d12fdc70347ce4a076b229d4c86" },
    { "crc32c", cf_crc32c_tab, 0x1EDC6F41ull,
      "80e69247cbc7e738ecdb10a5dcf3ef62bb27b3ab61c6ecf146b2c57ceffb212f" },
};

static void test_tables(void) {
    static uint8_t le[256u * 4u];
    static uint8_t dg[32];
    static char hex[65];
    const crypto_algorithm *s = alg("sha256");
    size_t j, i;
    uint32_t k;
    SECTION("frozen tables");
    if (s == NULL) {
        printf("NOTE sha256 is not in this composition: the frozen tables\n"
               "NOTE are still derived from their polynomials, but their\n"
               "NOTE pinned digests are not re-hashed here\n");
    }
    for (j = 0; j < sizeof table_pins / sizeof table_pins[0]; j++) {
        const struct table_pin *t = &table_pins[j];
        const uint64_t poly = reflect_bits(t->poly_normal, 32u);
        char tag[96];
        /* Index 0 of a reflected table is all-zero by construction; the loop
         * below is what pins the remaining 255 words. */
        CHECK(t->tab[0] == 0u, "table[0] is zero");
        for (i = 0; i < 256u; i++) {
            uint32_t v = (uint32_t)i;
            for (k = 0; k < 8u; k++)
                v = (v & 1u) ? ((v >> 1) ^ (uint32_t)poly) : (v >> 1);
            checks++;
            if (t->tab[i] != v) {
                fails++;
                (void)snprintf(tag, sizeof tag, "%s table[%zu] = %08X, "
                               "polynomial gives %08X", t->name, i,
                               (unsigned)t->tab[i], (unsigned)v);
                printf("FAIL %s\n", tag);
            }
            le[i * 4u + 0u] = (uint8_t)(t->tab[i] & 0xFFu);
            le[i * 4u + 1u] = (uint8_t)((t->tab[i] >> 8) & 0xFFu);
            le[i * 4u + 2u] = (uint8_t)((t->tab[i] >> 16) & 0xFFu);
            le[i * 4u + 3u] = (uint8_t)(t->tab[i] >> 24);
        }
        if (s == NULL) continue;
        if (s->hash.hash(dg, 32u, le, sizeof le) != CRYPTO_OK) {
            fails++;
            checks++;
            printf("FAIL sha256 over %s table rejected\n", t->name);
            continue;
        }
        for (i = 0; i < 32u; i++) {
            (void)snprintf(hex + i * 2u, 3, "%02x", (unsigned)dg[i]);
        }
        checks++;
        if (strcmp(hex, t->digest) != 0) {
            fails++;
            (void)snprintf(tag, sizeof tag, "%s table digest %s != pinned",
                           t->name, hex);
            printf("FAIL %s\n", tag);
        }
    }
}

/* ------------------------------------------------------------------ */
/* the CRC-64/XZ slice-by-4 table                                      */
/* ------------------------------------------------------------------ */

/*
 * The same two expectations as test_tables(), in the shape this table has:
 * four slices of 256 words of 64 bits. Slice 0 is the byte index table, slice s
 * is slice s-1 pushed through eight more shift-register steps, which is the
 * construction that makes a four-byte step equal four one-byte steps. Nothing
 * here reads the shipped header or the generator.
 *
 * The third expectation is the provenance one RD-8 asks for: the upstream
 * crc64_table_le.h kept in tests/oracle/xz-crc64/ is included above, so all
 * 1024 of its words are compared with the words that actually ship.
 */
static void test_table64(void) {
    /* The digest RD-8 records in cf_crc64_xz_table.h. */
    static const char tab64_digest[] =
        "099e9f85a09f5a71641905e3214ac565b63647049baa2dc362102fb16fb0bf77";
    static uint64_t derived[4][256];
    static uint8_t le[4u * 256u * 8u];
    static uint8_t dg[32];
    static char hex[65];
    /* reflect(0x42F0E1EBA9EA3693, 64): the ECMA-182 polynomial XZ documents. */
    const uint64_t poly = 0xC96C5795D7870F42ull;
    const crypto_algorithm *s = alg("sha256");
    char tag[128]; /* room for a full 64-character digest in the message */
    size_t i, w, n;
    uint32_t k;
    SECTION("crc64-xz table");
    if (s == NULL) {
        printf("NOTE sha256 is not in this composition: the crc64-xz table\n"
               "NOTE is still compared with upstream, but its pinned digest is\n"
               "NOTE not re-hashed here\n");
    }
    for (i = 0; i < 256u; i++) {
        uint64_t v = (uint64_t)i;
        for (k = 0; k < 8u; k++) v = (v & 1u) ? ((v >> 1) ^ poly) : (v >> 1);
        derived[0][i] = v;
    }
    for (w = 1u; w < 4u; w++) {
        for (i = 0; i < 256u; i++) {
            uint64_t v = derived[w - 1u][i];
            for (k = 0; k < 8u; k++) v = (v & 1u) ? ((v >> 1) ^ poly) : (v >> 1);
            derived[w][i] = v;
        }
    }
    /* Slice 0[1] is the value crc64_small.c's own generator prints first after
     * zero, so this single anchor ties the derivation above to upstream's. */
    CHECK(derived[0][1] == 0xB32E4CBE03A75F6Full,
          "slice 0 index 1 is the published CRC-64/XZ step value");
    n = 0;
    for (w = 0; w < 4u; w++) {
        for (i = 0; i < 256u; i++) {
            checks++;
            if (cf_crc64_xz_tab[w][i] != derived[w][i]) {
                fails++;
                (void)snprintf(tag, sizeof tag,
                               "cf_crc64_xz_tab[%zu][%zu] = %016llX, polynomial "
                               "gives %016llX", w, i,
                               (unsigned long long)cf_crc64_xz_tab[w][i],
                               (unsigned long long)derived[w][i]);
                printf("FAIL %s\n", tag);
            }
            checks++;
            if (cf_crc64_xz_tab[w][i] != lzma_crc64_table[w][i]) {
                fails++;
                (void)snprintf(tag, sizeof tag,
                               "cf_crc64_xz_tab[%zu][%zu] != upstream table "
                               "[%016llX vs %016llX]", w, i,
                               (unsigned long long)cf_crc64_xz_tab[w][i],
                               (unsigned long long)lzma_crc64_table[w][i]);
                printf("FAIL %s\n", tag);
            }
            le[n++] = (uint8_t)(cf_crc64_xz_tab[w][i] & 0xFFu);
            le[n++] = (uint8_t)((cf_crc64_xz_tab[w][i] >> 8) & 0xFFu);
            le[n++] = (uint8_t)((cf_crc64_xz_tab[w][i] >> 16) & 0xFFu);
            le[n++] = (uint8_t)((cf_crc64_xz_tab[w][i] >> 24) & 0xFFu);
            le[n++] = (uint8_t)((cf_crc64_xz_tab[w][i] >> 32) & 0xFFu);
            le[n++] = (uint8_t)((cf_crc64_xz_tab[w][i] >> 40) & 0xFFu);
            le[n++] = (uint8_t)((cf_crc64_xz_tab[w][i] >> 48) & 0xFFu);
            le[n++] = (uint8_t)((cf_crc64_xz_tab[w][i] >> 56) & 0xFFu);
        }
    }
    CHECK(n == sizeof le, "every word was serialized for the digest");
    if (s == NULL) return;
    if (s->hash.hash(dg, 32u, le, sizeof le) != CRYPTO_OK) {
        fails++;
        checks++;
        printf("FAIL sha256 over crc64-xz table rejected\n");
        return;
    }
    for (i = 0; i < 32u; i++) {
        (void)snprintf(hex + i * 2u, 3, "%02x", (unsigned)dg[i]);
    }
    checks++;
    if (strcmp(hex, tab64_digest) != 0) {
        fails++;
        (void)snprintf(tag, sizeof tag, "crc64-xz table digest %s != pinned",
                       hex);
        printf("FAIL %s\n", tag);
    }
}

/* ------------------------------------------------------------------ */
/* streaming lifecycle                                                 */
/* ------------------------------------------------------------------ */

static void test_streaming(void) {
    static const size_t cuts[] = { 0u,  1u,  2u,  3u,  4u,  5u,  8u,
                                   9u, 16u, 31u, 33u, 64u, 100u };
    size_t j, c, i;
    SECTION("streaming");
    for (j = 0; j < sizeof algs / sizeof algs[0]; j++) {
        const struct crc_alg *e = &algs[j];
        const crypto_algorithm *a = alg(e->name);
        const crypto_algorithm *b =
            alg(algs[(j + 1u) % (sizeof algs / sizeof algs[0])].name);
        _Alignas(64) uint8_t ctx[CTX_MAX];
        char tag[96];
        if (a == NULL) continue;
        for (c = 0; c < sizeof cuts / sizeof cuts[0]; c++) {
            const size_t cut = cuts[c];
            const size_t n = 300u;
            if (cut > n) continue;
            CHECK(a->checksum.ctx_init(ctx) == CRYPTO_OK, "ctx_init");
            CHECK(a->checksum.ctx_update(ctx, buf, cut) == CRYPTO_OK,
                  "first span");
            CHECK(a->checksum.ctx_update(ctx, buf + cut, n - cut) == CRYPTO_OK,
                  "second span");
            CHECK(a->checksum.ctx_finalize(ctx, got, e->out) == CRYPTO_OK,
                  "finalize");
            (void)a->checksum.checksum(other, e->out, buf, n);
            (void)snprintf(tag, sizeof tag, "%s split at %lu equals one-shot",
                           e->name, (unsigned long)cut);
            CHECK(memcmp(got, other, e->out) == 0, tag);
            /* Byte-at-a-time over the same message: associativity at the
             * finest granularity, and the empty update must be neutral. */
            CHECK(a->checksum.ctx_init(ctx) == CRYPTO_OK, "re-init");
            CHECK(a->checksum.ctx_update(ctx, buf, 0u) == CRYPTO_OK,
                  "empty update accepted");
            for (i = 0; i < n; i++)
                if (a->checksum.ctx_update(ctx, buf + i, 1u) != CRYPTO_OK) break;
            CHECK(i == n, "byte-wise updates all accepted");
            CHECK(a->checksum.ctx_finalize(ctx, got, e->out) == CRYPTO_OK,
                  "byte-wise finalize");
            (void)snprintf(tag, sizeof tag, "%s byte-wise equals one-shot",
                           e->name);
            CHECK(memcmp(got, other, e->out) == 0, tag);
            /* Finalize twice, and update after finalize. */
            CHECK(a->checksum.ctx_finalize(ctx, other, e->out) ==
                      CRYPTO_ERR_CONTEXT,
                  "double finalize rejected");
            CHECK(a->checksum.ctx_update(ctx, buf, 4u) == CRYPTO_ERR_CONTEXT,
                  "update after finalize rejected");
            a->checksum.ctx_clear(ctx);
            CHECK(a->checksum.ctx_update(ctx, buf, 4u) == CRYPTO_ERR_CONTEXT,
                  "use after clear rejected");
            CHECK(a->checksum.ctx_finalize(ctx, other, e->out) ==
                      CRYPTO_ERR_CONTEXT,
                  "finalize after clear rejected");
        }
        /* A context initialised by the other descriptor must be refused: the
         * magic is what distinguishes them, not the struct layout. */
        if (b != NULL && b != a) {
            memset(ctx, 0, sizeof ctx);
            CHECK(b->checksum.ctx_init(ctx) == CRYPTO_OK,
                  "foreign context initialised");
            CHECK(a->checksum.ctx_update(ctx, buf, 8u) == CRYPTO_ERR_CONTEXT,
                  "foreign descriptor's context rejected");
            CHECK(a->checksum.ctx_finalize(ctx, other, e->out) ==
                      CRYPTO_ERR_CONTEXT,
                  "foreign descriptor's finalize rejected");
        }
    }
}

/* ------------------------------------------------------------------ */
/* argument and state errors                                           */
/* ------------------------------------------------------------------ */

static void test_negative(void) {
    size_t j;
    SECTION("negative");
    for (j = 0; j < sizeof algs / sizeof algs[0]; j++) {
        const struct crc_alg *e = &algs[j];
        const crypto_algorithm *a = alg(e->name);
        _Alignas(64) uint8_t ctx[CTX_MAX];
        /* _Alignas(8) makes pool+1 misaligned for every context alignment
         * this suite registers, whatever follows it in memory. */
        _Alignas(8) uint8_t pool[CTX_MAX + 8u];
        uint8_t span[64];
        size_t i;
        if (a == NULL) continue;
        for (i = 0; i < sizeof span; i++) span[i] = (uint8_t)i;
        CHECK(a->checksum.checksum(NULL, e->out, span, 16u) ==
                  CRYPTO_ERR_INVALID_ARG,
              "NULL output rejected");
        CHECK(a->checksum.checksum(got, 0u, span, 16u) ==
                  CRYPTO_ERR_OUTPUT_TOO_SMALL,
              "zero-length output buffer rejected");
        CHECK(a->checksum.checksum(got, e->out - 1u, span, 16u) ==
                  CRYPTO_ERR_OUTPUT_TOO_SMALL,
              "short output buffer rejected");
        CHECK(a->checksum.checksum(got, sizeof got, span, 16u) ==
                  CRYPTO_ERR_INVALID_ARG,
              "oversized output buffer rejected");
        CHECK(a->checksum.checksum(got, e->out, NULL, 8u) ==
                  CRYPTO_ERR_INVALID_ARG,
              "NULL input with length rejected");
        CHECK(a->checksum.checksum(got, e->out, NULL, 0u) == CRYPTO_OK,
              "NULL input of zero length accepted");
        CHECK(a->checksum.checksum(span, e->out, span + 2u, 16u) ==
                  CRYPTO_ERR_INVALID_ARG,
              "output inside input rejected (no in-place claim)");
        CHECK(a->checksum.checksum(span + 12u, e->out, span, 16u) ==
                  CRYPTO_ERR_INVALID_ARG,
              "input overlapping the output rejected");
        CHECK(a->checksum.ctx_init(NULL) == CRYPTO_ERR_INVALID_ARG,
              "ctx_init(NULL) rejected");
        CHECK(a->checksum.ctx_update(NULL, span, 8u) == CRYPTO_ERR_INVALID_ARG,
              "ctx_update(NULL) rejected");
        CHECK(a->checksum.ctx_finalize(NULL, got, e->out) ==
                  CRYPTO_ERR_INVALID_ARG,
              "ctx_finalize(NULL) rejected");
        CHECK(((uintptr_t)(pool + 1u) % e->ctx_align) != 0u,
              "the misaligned probe really is misaligned");
        CHECK(a->checksum.ctx_update(pool + 1u, buf, 8u) ==
                  CRYPTO_ERR_INVALID_ARG,
              "misaligned context rejected");
        CHECK(a->checksum.ctx_init(pool + 1u) == CRYPTO_ERR_INVALID_ARG,
              "misaligned ctx_init rejected");
        a->checksum.ctx_clear(NULL); /* documented as a no-op, must not crash */
        memset(ctx, 0, sizeof ctx);
        CHECK(a->checksum.ctx_update(ctx, span, 8u) == CRYPTO_ERR_CONTEXT,
              "uninitialised context rejected");
        CHECK(a->checksum.ctx_finalize(ctx, got, e->out) == CRYPTO_ERR_CONTEXT,
              "uninitialised finalize rejected");
        CHECK(a->checksum.ctx_init(ctx) == CRYPTO_OK, "init on zeroed buffer");
        CHECK(a->checksum.ctx_update(ctx, NULL, 8u) == CRYPTO_ERR_INVALID_ARG,
              "update with NULL input rejected");
        CHECK(a->checksum.ctx_update(ctx, span, 0u) == CRYPTO_OK,
              "update with empty span accepted");
        CHECK(a->checksum.ctx_finalize(ctx, got, e->out - 1u) ==
                  CRYPTO_ERR_OUTPUT_TOO_SMALL,
              "short finalize buffer rejected");
        /* A caller-owned context is a writable buffer and these kernels read
         * the input while they fold it into the state, so an input that lives
         * inside the context has no defined result. It is refused, and the
         * state must not move: the digest after the refusal is still the
         * empty-message one. */
        {
            uint8_t ref[OUT_MAX];

            CHECK(a->checksum.checksum(ref, e->out, NULL, 0u) == CRYPTO_OK,
                  "empty one-shot reference computed");
            CHECK(a->checksum.ctx_update(ctx, ctx, 8u) ==
                      CRYPTO_ERR_INVALID_ARG,
                  "input inside the context rejected");
            CHECK(a->checksum.ctx_finalize(ctx, got, e->out) == CRYPTO_OK &&
                      memcmp(got, ref, e->out) == 0,
                  "a refused in-context update leaves the state alone");
        }
    }
}

int main(void) {
    _Static_assert(CTX_MAX >= CF_CRC32_CTX_SIZE, "CTX_MAX below crc32 context");
    _Static_assert(CTX_MAX >= CF_CRC32C_CTX_SIZE, "CTX_MAX below crc32c context");
    _Static_assert(CTX_MAX >= CF_CRC64_XZ_CTX_SIZE,
                   "CTX_MAX below crc64-xz context");
    _Static_assert(OUT_MAX > CF_CRC64_XZ_OUT_SIZE,
                   "OUT_MAX must exceed every output size the oversized probe uses");
    fill_buf();
    CHECK(buf[0] == 0xDBu && buf[1] == 0xF1u && buf[2] == 0x08u &&
              buf[3] == 0x33u && buf[40] == 0x9Bu,
          "corpus follows the stated LCG rule");
    test_descriptors();
    test_anchors();
    test_against_bitwise();
    test_tables();
    test_table64();
    test_streaming();
    test_negative();
    if (fails == 0) printf("CRC_ALL_PASS checks=%d\n", checks);
    else printf("CRC_FAIL=%d of %d checks\n", fails, checks);
    return fails != 0;
}
