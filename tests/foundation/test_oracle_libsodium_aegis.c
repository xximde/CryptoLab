/*
 * Differential test: AEGIS-256, CryptoLab wrapper vs libsodium's own backend.
 *
 * Owner requirement 5 of the RD-5 ruling: "add an independent differential
 * oracle for AEGIS-256 based on original libsodium, strictly in test
 * infrastructure". Owner decision D-3 is what makes that legal: an external
 * implementation may be used as a reference, but only below tests/, and the
 * import here is byte-identical upstream code (tests/oracle/libsodium-aegis/
 * ORACLE_MANIFEST.json, libsodium@77e1ce5d6dee871c49ef211222ba18ef0c486bda)
 * compiled into its own object target that no library references.
 *
 * Why this is not a tautology. The shipped kernel is aegis-bitsliced's bitsliced
 * AES over a byte-sliced state; the oracle is libsodium's table-driven soft AES
 * (private/softaes.h, softaes.c) running the same RFC 10032 construction. They
 * share no code, no data layout and no author. Agreement between them therefore
 * says something the nine published vectors cannot: that the wrapper's kernel
 * computes AEGIS-256 on messages the RFC does not publish.
 *
 * The oracle is validated before it is trusted: section 1 runs it against the
 * same RFC 10032 vectors the suite of record uses. A reference implementation
 * that disagrees with the publication is not a reference, and the whole file
 * reports ORACLE_SELFTEST_FAILED rather than quietly differential-testing
 * against it.
 *
 * Expectation source for sections 2..5: the oracle's own output, cross-checked
 * in both directions (our encrypt verified by the oracle, the oracle's encrypt
 * verified by us), plus the tag-fold property of RFC 10032 section 4.3 that the
 * 128-bit tag is a different value from the leading half of the 256-bit one.
 * Nothing here feeds a known-answer value into the AEGIS-256 vectors of record;
 * those stay in tests/foundation/data/aegis.
 *
 * The CryptoLab side is driven through the registry, not by calling the wrapper
 * directly, so a descriptor wired to a different implementation would show up
 * here as a differential failure.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "crypto.h"
#include "aegis256_soft.h"
#include "kat_aegis256.h"

/* The oracle's entry points, exactly as upstream declares them: CAESAR-style
 * argument order, with the tag length as an explicit argument. */
extern struct aegis256_implementation aegis256_soft_implementation;

static int fails;
static int checks;
static int oracle_trusted = 1;

#define CHECK(cond, tag)                                     \
    do {                                                     \
        checks++;                                            \
        if (!(cond)) { fails++; printf("FAIL %s\n", tag); } \
    } while (0)

#define SECTION(name) printf("SECTION %s\n", name)

#define MAX_MSG 4096u
#define ORACLE_KEY 32u
#define ORACLE_NONCE 32u
#define ORACLE_TAG16 16u
#define ORACLE_TAG32 32u

static uint8_t pt[MAX_MSG + 64u];
static uint8_t ad[MAX_MSG + 64u];
static uint8_t ct_ours[MAX_MSG + 64u];
static uint8_t ct_orcl[MAX_MSG + 64u];
static uint8_t back_ours[MAX_MSG + 64u];
static uint8_t back_orcl[MAX_MSG + 64u];
static uint8_t tag_ours[ORACLE_TAG32];
static uint8_t tag_orcl[ORACLE_TAG32];
static uint8_t key[ORACLE_KEY];
static uint8_t nonce[ORACLE_NONCE];
static const crypto_algorithm *desc;

static int is_zero_span(const uint8_t *p, size_t n) {
    size_t i;
    for (i = 0; i < n; i++) if (p[i] != 0u) return 0;
    return 1;
}

static int is_full_span(const uint8_t *p, size_t n, uint8_t byte) {
    size_t i;
    for (i = 0; i < n; i++) if (p[i] != byte) return 0;
    return 1;
}

/*
 * Deterministic fill. No randombytes, no time, no allocator: two runs of this
 * file must exercise identical bytes, otherwise a disagreement that appears once
 * cannot be reproduced. xorshift64* over a fixed seed.
 */
static uint64_t rng_state;

static void rng_seed(uint64_t s) { rng_state = s; }

static uint8_t rng_byte(void) {
    rng_state ^= rng_state >> 12;
    rng_state ^= rng_state << 25;
    rng_state ^= rng_state >> 27;
    return (uint8_t)((rng_state * 2685821657736338717ull) >> 56);
}

static void rng_fill(uint8_t *p, size_t n) {
    size_t i;
    for (i = 0; i < n; i++) p[i] = rng_byte();
}

/*
 * ---------------------------------------------------------------------------
 * 1. Is the oracle itself a correct AEGIS-256? Checked against the published
 *    RFC 10032 answers, not against our implementation.
 * ---------------------------------------------------------------------------
 */
static void test_oracle_selfcheck(void) {
    size_t i;
    int bad_ct = 0, bad_tag32 = 0, bad_tag16 = 0, bad_neg = 0, bad_api = 0;
    uint8_t tag[ORACLE_TAG32];

    SECTION("oracle selfcheck");
    if (aegis256_soft_implementation.encrypt_detached == NULL ||
        aegis256_soft_implementation.decrypt_detached == NULL) {
        CHECK(0, "the oracle implementation struct is populated");
        oracle_trusted = 0;
        return;
    }
    desc = crypto_get_alg("aegis-256");
    CHECK(desc != NULL, "aegis-256 is in the registry");
    if (desc == NULL) { oracle_trusted = 0; return; }

    for (i = 0; i < KAT_AEGIS256_COUNT; i++) {
        size_t msglen = kat_aegis_msglen[i];
        size_t ctlen = kat_aegis_ctlen[i];
        int rc;

        if (!kat_aegis_fail[i]) {
            memset(ct_orcl, 0xA5, ctlen);
            memset(tag, 0xC3, sizeof tag);
            rc = aegis256_soft_implementation.encrypt_detached(
                ct_orcl, tag, ORACLE_TAG32, kat_aegis_msg[i], msglen,
                kat_aegis_ad[i], kat_aegis_adlen[i], kat_aegis_nonce[i],
                kat_aegis_key[i]);
            if (rc != 0) { bad_api++; continue; }
            if (memcmp(ct_orcl, kat_aegis_ct[i], ctlen) != 0) bad_ct++;
            if (memcmp(tag, kat_aegis_tag256[i], ORACLE_TAG32) != 0) bad_tag32++;

            /* the same state, the shorter published tag */
            memset(tag, 0xC3, sizeof tag);
            rc = aegis256_soft_implementation.encrypt_detached(
                ct_orcl, tag, ORACLE_TAG16, kat_aegis_msg[i], msglen,
                kat_aegis_ad[i], kat_aegis_adlen[i], kat_aegis_nonce[i],
                kat_aegis_key[i]);
            if (rc != 0) { bad_api++; continue; }
            if (memcmp(tag, kat_aegis_tag128[i], ORACLE_TAG16) != 0) bad_tag16++;
            continue;
        }

        memset(back_orcl, 0x5A, ctlen);
        rc = aegis256_soft_implementation.decrypt_detached(
            back_orcl, kat_aegis_ct[i], ctlen, kat_aegis_tag256[i], ORACLE_TAG32,
            kat_aegis_ad[i], kat_aegis_adlen[i], kat_aegis_nonce[i],
            kat_aegis_key[i]);
        if (rc == 0) bad_neg++;
    }
    CHECK(bad_api == 0, "the oracle returns success on the published vectors");
    CHECK(bad_ct == 0, "ORACLE_SELFTEST: ciphertexts match RFC 10032");
    CHECK(bad_tag32 == 0, "ORACLE_SELFTEST: 256-bit tags match RFC 10032");
    CHECK(bad_tag16 == 0, "ORACLE_SELFTEST: 128-bit tags match RFC 10032");
    CHECK(bad_neg == 0, "ORACLE_SELFTEST: the must-fail vectors fail for the oracle");
    if (bad_api || bad_ct || bad_tag32 || bad_tag16 || bad_neg) {
        oracle_trusted = 0;
        printf("ORACLE_SELFTEST_FAILED -- differential sections skipped\n");
    }
}

/*
 * ---------------------------------------------------------------------------
 * 2. Differential over the length ladder: ciphertext, both tags, and
 *    verification in both directions.
 * ---------------------------------------------------------------------------
 */
static int run_pair(size_t msglen, size_t adlen, int *ct_diff, int *tag_diff,
                    int *xverify, int *tag16_accept, int *fold_same)
{
    int rc;

    *ct_diff = *tag_diff = *xverify = *tag16_accept = *fold_same = 0;

    rng_seed(0x9e3779b97f4a7c15ull ^ ((uint64_t)msglen << 16) ^ (uint64_t)adlen);
    rng_fill(key, sizeof key);
    rng_fill(nonce, sizeof nonce);
    rng_fill(pt, msglen);
    rng_fill(ad, adlen);

    /* our side always produces the 256-bit tag */
    rc = desc->aead.encrypt_detached(ct_ours, tag_ours, pt, msglen, nonce,
                                     ORACLE_NONCE, adlen ? ad : NULL, adlen, key,
                                     ORACLE_KEY);
    if (rc != CRYPTO_OK) return 0;
    rc = aegis256_soft_implementation.encrypt_detached(
        ct_orcl, tag_orcl, ORACLE_TAG32, pt, msglen, adlen ? ad : NULL, adlen,
        nonce, key);
    if (rc != 0) return 0;

    if (memcmp(ct_ours, ct_orcl, msglen) != 0) *ct_diff = 1;
    if (memcmp(tag_ours, tag_orcl, ORACLE_TAG32) != 0) *tag_diff = 1;

    /* cross-verification: the oracle decrypts what we produced, we decrypt what
     * the oracle produced. A one-way agreement would still be possible if the
     * two finalisation folds were merely transposed. */
    memset(back_orcl, 0x5A, msglen);
    rc = aegis256_soft_implementation.decrypt_detached(
        back_orcl, ct_ours, msglen, tag_ours, ORACLE_TAG32, adlen ? ad : NULL,
        adlen, nonce, key);
    if (rc != 0 || memcmp(back_orcl, pt, msglen) != 0) *xverify = 1;

    memset(back_ours, 0x5A, msglen);
    rc = desc->aead.decrypt_detached(back_ours, ct_orcl, msglen, tag_orcl,
                                     ORACLE_TAG32, nonce, ORACLE_NONCE,
                                     adlen ? ad : NULL, adlen, key, ORACLE_KEY);
    if (rc != CRYPTO_OK || memcmp(back_ours, pt, msglen) != 0) *xverify = 1;

    /* the oracle's genuine 128-bit tag: our API cannot produce it, so this is
     * the only way the decrypt side of that length gets external corroboration */
    memcpy(ct_orcl, ct_ours, msglen);
    memset(tag_orcl, 0xC3, sizeof tag_orcl);
    rc = aegis256_soft_implementation.encrypt_detached(
        ct_ours, tag_orcl, ORACLE_TAG16, pt, msglen, adlen ? ad : NULL, adlen,
        nonce, key);
    if (rc != 0) return 0;
    /* the tag length must not change the ciphertext: it is a fold of the same
     * state, not a mode of the cipher */
    if (memcmp(ct_ours, ct_orcl, msglen) != 0) *ct_diff = 1;
    memset(back_ours, 0x5A, msglen);
    rc = desc->aead.decrypt_detached(back_ours, ct_orcl, msglen, tag_orcl,
                                     ORACLE_TAG16, nonce, ORACLE_NONCE,
                                     adlen ? ad : NULL, adlen, key, ORACLE_KEY);
    if (rc != CRYPTO_OK || memcmp(back_ours, pt, msglen) != 0) *tag16_accept = 1;
    if (memcmp(tag_orcl, tag_ours, ORACLE_TAG16) == 0) *fold_same = 1;
    return 1;
}

static void test_differential(void) {
    static const size_t msglens[] = {
        0u, 1u, 2u, 7u, 15u, 16u, 17u, 31u, 32u, 33u, 47u, 48u, 49u, 63u, 64u, 65u,
        79u, 80u, 96u, 127u, 128u, 129u, 255u, 256u, 257u, 384u, 511u, 512u, 1023u,
        1024u, 1025u, 2048u, 4095u, 4096u
    };
    static const size_t adlens[] = { 0u, 1u, 15u, 16u, 17u, 63u, 64u, 65u, 255u, 1024u };
    size_t a, m;
    int ran = 0, ct = 0, tg = 0, xv = 0, t16 = 0, fold = 0, pairs = 0;

    SECTION("differential");
    if (!oracle_trusted) { CHECK(0, "oracle validated before use"); return; }

    for (a = 0; a < sizeof adlens / sizeof adlens[0]; a++) {
        for (m = 0; m < sizeof msglens / sizeof msglens[0]; m++) {
            int ctd, tgd, xvd, t16d, foldd;
            if (adlens[a] > MAX_MSG) continue;
            pairs++;
            if (!run_pair(msglens[m], adlens[a], &ctd, &tgd, &xvd, &t16d, &foldd)) {
                ran++;
                continue;
            }
            ct += ctd;
            tg += tgd;
            xv += xvd;
            t16 += t16d;
            fold += foldd;
        }
    }
    CHECK(pairs > 0, "the differential grid has content");
    CHECK(ran == 0, "every differential pair ran to completion");
    CHECK(ct == 0, "libsodium agrees with the wrapper on every ciphertext");
    CHECK(tg == 0, "libsodium agrees on the 256-bit tag");
    CHECK(xv == 0, "each implementation authenticates the other's message");
    CHECK(t16 == 0, "the oracle's genuine 128-bit tag verifies through the wrapper");
    CHECK(fold == 0, "the 128-bit tag differs from the leading half of the 256-bit one");
    printf("INFO differential pairs: %d (%u messages x up to %u ad lengths)\n", pairs,
           (unsigned)(sizeof msglens / sizeof msglens[0]),
           (unsigned)(sizeof adlens / sizeof adlens[0]));
}

/*
 * ---------------------------------------------------------------------------
 * 3. Combined form against the oracle's detached output: the wrapper's combined
 *    buffer must be ct followed by the 256-bit tag and nothing else.
 * ---------------------------------------------------------------------------
 */
static void test_combined_form(void) {
    static const size_t lens[] = { 0u, 1u, 16u, 17u, 64u, 200u, 1000u, 4096u };
    size_t i;
    int bad = 0, ran = 0;

    SECTION("combined form");
    if (!oracle_trusted) { CHECK(0, "oracle validated before use"); return; }

    for (i = 0; i < sizeof lens / sizeof lens[0]; i++) {
        size_t n = lens[i];
        size_t written = 0;
        uint8_t otag[ORACLE_TAG32];
        int rc;

        rng_seed(0x2545f4914f6cdd1dull ^ (uint64_t)n);
        rng_fill(key, sizeof key);
        rng_fill(nonce, sizeof nonce);
        rng_fill(pt, n);

        memset(ct_orcl, 0xA5, n);
        memset(otag, 0xC3, sizeof otag);
        rc = aegis256_soft_implementation.encrypt_detached(
            ct_orcl, otag, ORACLE_TAG32, pt, n, NULL, 0u, nonce, key);
        if (rc != 0) { ran++; continue; }

        memset(back_ours, 0x5A, n + ORACLE_TAG32);
        rc = desc->aead.encrypt_combined(back_ours, sizeof back_ours, &written,
                                         pt, n, nonce, ORACLE_NONCE, NULL, 0u,
                                         key, ORACLE_KEY);
        if (rc != CRYPTO_OK || written != n + ORACLE_TAG32 ||
            memcmp(back_ours, ct_orcl, n) != 0 ||
            memcmp(back_ours + n, otag, ORACLE_TAG32) != 0) {
            bad++;
        }
    }
    CHECK(ran == 0, "the oracle encrypted every combined case");
    CHECK(bad == 0, "combined output is the oracle's ct then the oracle's tag");
}

/*
 * ---------------------------------------------------------------------------
 * 4. Both implementations must reject the same forgeries. A pair that agrees on
 *    valid messages but differs on tampering is a real difference, and the one
 *    that accepts is broken.
 * ---------------------------------------------------------------------------
 */
static void test_forgery_agreement(void) {
    const size_t msglen = 80u, adlen = 40u;
    size_t pos, bit, done = 0;
    int accepted_any = 0, scrubbed = 0;

    SECTION("forgery agreement");
    if (!oracle_trusted) { CHECK(0, "oracle validated before use"); return; }

    rng_seed(0x13198a2e03707344ull);
    rng_fill(key, sizeof key);
    rng_fill(nonce, sizeof nonce);
    rng_fill(pt, msglen);
    rng_fill(ad, adlen);

    if (aegis256_soft_implementation.encrypt_detached(
            ct_orcl, tag_orcl, ORACLE_TAG32, pt, msglen, ad, adlen, nonce,
            key) != 0) {
        CHECK(0, "oracle encrypted the forgery corpus");
        return;
    }

    /* every bit of the ciphertext, and every bit of the tag: one loop, both
     * implementations, identical input bytes for both */
    for (pos = 0; pos < msglen + ORACLE_TAG32; pos++) {
        for (bit = 0; bit < 8u; bit++) {
            uint8_t *target = pos < msglen ? ct_orcl : tag_orcl;
            size_t off = pos < msglen ? pos : pos - msglen;
            uint8_t save = target[off];
            int ours, orcl;

            target[off] = (uint8_t)(save ^ (1u << bit));
            memset(back_ours, 0x5A, msglen);
            ours = desc->aead.decrypt_detached(back_ours, ct_orcl, msglen, tag_orcl,
                                               ORACLE_TAG32, nonce, ORACLE_NONCE,
                                               ad, adlen, key, ORACLE_KEY);
            memset(back_orcl, 0x5A, msglen);
            orcl = aegis256_soft_implementation.decrypt_detached(
                back_orcl, ct_orcl, msglen, tag_orcl, ORACLE_TAG32, ad, adlen,
                nonce, key);
            target[off] = save;
            done++;

            if (ours != CRYPTO_ERR_VERIFY || orcl == 0) accepted_any++;
            /* both must also hand back nothing: ours zeroes on failure by
             * contract, the oracle by its own memset */
            if (ours == CRYPTO_ERR_VERIFY && !is_zero_span(back_ours, msglen)) {
                scrubbed++;
            }
        }
    }
    CHECK(done == (msglen + ORACLE_TAG32) * 8u, "the forgery sweep covered every bit");
    CHECK(accepted_any == 0, "both implementations reject all single-bit forgeries");
    CHECK(scrubbed == 0, "our side leaves no plaintext on each of those failures");
}

/*
 * ---------------------------------------------------------------------------
 * 5. The parameter the two implementations cannot share: a tag length outside
 *    {16, 32}. Both upstreams answer it by writing an all-zero tag and returning
 *    success (libsodium aegis256_common.h:63, and the bitsliced kernel does the
 *    same at src/foundation/upstream/aegis/src/aegis256.c:400-402), which the
 *    wrapper refuses before the kernel is entered. The oracle is called directly
 *    here to show the hazard is real, not hypothetical.
 * ---------------------------------------------------------------------------
 */
static void test_zero_tag_hazard(void) {
    uint8_t weird[32];
    int rc;

    SECTION("zero-tag hazard");
    if (!oracle_trusted) { CHECK(0, "oracle validated before use"); return; }

    rng_seed(0x8badf00dull);
    rng_fill(key, sizeof key);
    rng_fill(nonce, sizeof nonce);
    rng_fill(pt, 32u);
    memset(weird, 0xA5, sizeof weird);

    rc = aegis256_soft_implementation.encrypt_detached(ct_orcl, weird, 20u, pt, 32u,
                                                        NULL, 0u, nonce, key);
    CHECK(rc == 0, "the oracle accepts a 20-byte tag length");
    CHECK(is_zero_span(weird, 20u),
          "and returns an all-zero tag with success -- the reason the wrapper closes the set");

    /* the same call through the wrapper: refused, nothing written */
    memset(back_ours, 0x5A, 32u);
    memset(tag_ours, 0xA5, sizeof tag_ours);
    rc = desc->aead.decrypt_detached(back_ours, ct_orcl, 32u, weird, 20u, nonce,
                                     ORACLE_NONCE, NULL, 0u, key, ORACLE_KEY);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG,
          "the wrapper refuses a tag length outside {16, 32}");
    CHECK(is_full_span(back_ours, 32u, 0x5Au), "and writes nothing on that refusal");
}

int main(void) {
    test_oracle_selfcheck();
    test_differential();
    test_combined_form();
    test_forgery_agreement();
    test_zero_tag_hazard();
    printf("checks=%d fails=%d\n", checks, fails);
    printf(fails ? "TEST_ORACLE_LIBSODIUM_AEGIS_FAIL=%d\n"
                 : "TEST_ORACLE_LIBSODIUM_AEGIS_OK\n", fails);
    return fails != 0;
}
