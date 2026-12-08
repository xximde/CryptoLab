/*
 * Foundation wrapper tests: AEGIS-256 (RFC 10032).
 *
 * What is under test is src/foundation/wrappers/aegis/cf_aegis.c -- the
 * validation layer -- and, through it, the imported bitsliced kernel at
 * aegis-bitsliced@1ac46c4868b749d67221ef8bc76977705a333389 with the single
 * patch CL-AEGIS-01 applied. The wrapper allocates nothing and keeps no state,
 * so the whole suite runs on static buffers.
 *
 * Expectation sources, kept deliberately separate so nothing is checked
 * against itself:
 *   1. kat_aegis256.h -- the nine AEGIS-256 vectors of RFC 10032 section A.3,
 *      parsed out of the verbatim published text
 *      (tests/foundation/data/aegis/rfc10032-aegis256.txt, pinned by SHA-256
 *      and re-derived by the CTest gate check_aegis_vectors). Five are
 *      encrypt/decrypt answers with both tag lengths published; four are the
 *      vectors the document states MUST fail verification. This is the only
 *      place a ciphertext or tag value comes from.
 *   2. structural contracts of the wrapper's own documentation: argument
 *      validation, the closed tag-length set {16, 32}, output-length rules,
 *      overlap rules, and "a failed decrypt hands back no plaintext".
 *   3. round-trip agreement between the detached and combined forms for
 *      messages the published vectors do not reach (rate boundaries, 4 KiB).
 *      Agreement between two representations of one implementation is
 *      corroboration of the wrapper, not of the kernel; the kernel is
 *      corroborated independently by the libsodium differential oracle
 *      (tests/oracle/libsodium-aegis, CTest test_oracle_libsodium_aegis).
 *
 * The registry surface is what the known-answer loops drive: the operations are
 * taken from crypto_get_alg("aegis-256"), so a descriptor that points somewhere
 * else than the wrapper fails here rather than only in a link test.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "crypto.h"
#include "cf_aegis.h"
#include "kat_aegis256.h"

static int fails;
static int checks;

#define CHECK(cond, tag)                                     \
    do {                                                     \
        checks++;                                            \
        if (!(cond)) { fails++; printf("FAIL %s\n", tag); } \
    } while (0)

#define SECTION(name) printf("SECTION %s\n", name)

/* Longest message exercised below, plus the widest tag region. */
#define BIG 4096u
#define BIGBUF (BIG + 64u)

static uint8_t bigout[BIGBUF];
static uint8_t bigback[BIGBUF];
static uint8_t bigpt[BIGBUF];
static uint8_t bigad[BIGBUF];
static uint8_t outbuf[KAT_AEGIS256_MAX_CT + KAT_AEGIS256_TAG256_SIZE];
static uint8_t decbuf[KAT_AEGIS256_MAX_MSG + 16u];
static uint8_t tagbuf[KAT_AEGIS256_TAG256_SIZE];
static uint8_t keybuf[KAT_AEGIS256_KEY_SIZE];
static uint8_t noncebuf[KAT_AEGIS256_NONCE_SIZE];

static const crypto_algorithm *desc;
static const crypto_aead_ops *ops;

static int is_zero(const uint8_t *p, size_t n) {
    size_t i;
    for (i = 0; i < n; i++) if (p[i] != 0u) return 0;
    return 1;
}

static int is_full(const uint8_t *p, size_t n, uint8_t byte) {
    size_t i;
    for (i = 0; i < n; i++) if (p[i] != byte) return 0;
    return 1;
}

/*
 * ---------------------------------------------------------------------------
 * 1. Registry identity: the descriptor is the contract the caller sees.
 * ---------------------------------------------------------------------------
 */
static void test_registry(void) {
    SECTION("registry");
    desc = crypto_get_alg("aegis-256");
    CHECK(desc != NULL, "aegis-256 is in the registry");
    if (desc == NULL) return;
    CHECK(desc->type == CRYPTO_ALG_AEAD, "aegis-256 is an AEAD");
    CHECK(desc->name != NULL && strcmp(desc->name, "aegis-256") == 0,
          "the descriptor carries the registry name");
    CHECK(desc->aead.key_size == 32u, "descriptor key size is 32");
    CHECK(desc->aead.nonce_size == 32u, "descriptor nonce size is 32 (RFC 10032)");
    CHECK(desc->aead.tag_size == 32u, "descriptor produces the 256-bit tag");
    CHECK(desc->aead.min_tag_size == 16u, "descriptor accepts the 128-bit tag");
    CHECK(desc->aead.max_tag_size == 32u, "descriptor tag upper bound is 32");
    CHECK(desc->aead.max_plaintext_size == CF_AEGIS256_MAX_DATA,
          "descriptor leaves the message length unbounded");
    CHECK(desc->aead.max_ad_size == CF_AEGIS256_MAX_DATA,
          "descriptor leaves the associated-data length unbounded");
    CHECK(desc->aead.nonce_policy == CRYPTO_NONCE_UNIQUE_REQUIRED,
          "nonce policy is uniqueness under a key");
    CHECK((desc->aead.capabilities & CRYPTO_CAP_ONESHOT) != 0u, "oneshot advertised");
    CHECK((desc->aead.capabilities & CRYPTO_CAP_DETACHED) != 0u, "detached advertised");
    CHECK((desc->aead.capabilities & CRYPTO_CAP_COMBINED) != 0u, "combined advertised");
    CHECK((desc->aead.capabilities & CRYPTO_CAP_INPLACE) != 0u, "in-place advertised");
    CHECK((desc->aead.capabilities & (CRYPTO_CAP_STREAMING | CRYPTO_CAP_RESET |
                                      CRYPTO_CAP_CLONE)) == 0u,
          "no streaming capability: the kernel has no context");
    CHECK(desc->aead.encrypt_detached == cf_aegis256_encrypt_detached,
          "descriptor encrypt_detached is the wrapper");
    CHECK(desc->aead.decrypt_detached == cf_aegis256_decrypt_detached,
          "descriptor decrypt_detached is the wrapper");
    CHECK(desc->aead.encrypt_combined == cf_aegis256_encrypt_combined,
          "descriptor encrypt_combined is the wrapper");
    CHECK(desc->aead.decrypt_combined == cf_aegis256_decrypt_combined,
          "descriptor decrypt_combined is the wrapper");
    ops = &desc->aead;
}

/*
 * ---------------------------------------------------------------------------
 * 2. Known answers: RFC 10032 A.3.2..A.3.10, both representations, through the
 *    descriptor.
 * ---------------------------------------------------------------------------
 */
static void test_kat(void) {
    size_t i;
    int enc128 = 0, enc256 = 0, dec256 = 0, dec128 = 0, comb = 0, combrt = 0;
    int neg = 0, neg_scrub = 0, neg_comb = 0, shape = 0;
    size_t written = 0;

    SECTION("kat");
    if (ops == NULL) { CHECK(0, "registry available before the KAT loop"); return; }

    for (i = 0; i < KAT_AEGIS256_COUNT; i++) {
        size_t adlen = kat_aegis_adlen[i];
        size_t msglen = kat_aegis_msglen[i];
        size_t ctlen = kat_aegis_ctlen[i];
        size_t total = ctlen + KAT_AEGIS256_TAG256_SIZE;
        int rc;

        if (total > sizeof outbuf || msglen > sizeof decbuf) { shape++; continue; }

        if (!kat_aegis_fail[i]) {
            /* detached encrypt: ciphertext and the full 256-bit tag */
            memset(outbuf, 0xA5, sizeof outbuf);
            memset(tagbuf, 0xC3, sizeof tagbuf);
            rc = ops->encrypt_detached(outbuf, tagbuf, kat_aegis_msg[i], msglen,
                                       kat_aegis_nonce[i], KAT_AEGIS256_NONCE_SIZE,
                                       kat_aegis_ad[i], adlen,
                                       kat_aegis_key[i], KAT_AEGIS256_KEY_SIZE);
            if (rc != CRYPTO_OK || memcmp(outbuf, kat_aegis_ct[i], ctlen) != 0 ||
                memcmp(tagbuf, kat_aegis_tag256[i], KAT_AEGIS256_TAG256_SIZE) != 0) {
                enc256++;
            }

            /* the published 128-bit tag is NOT what encrypt produces: the two
             * tags differ for one message, so this check cannot pass by
             * truncating. */
            if (memcmp(tagbuf, kat_aegis_tag128[i], KAT_AEGIS256_TAG128_SIZE) == 0) {
                enc128++;
            }

            /* decrypt with the 256-bit tag */
            memset(decbuf, 0x5A, sizeof decbuf);
            rc = ops->decrypt_detached(decbuf, kat_aegis_ct[i], ctlen,
                                       kat_aegis_tag256[i],
                                       KAT_AEGIS256_TAG256_SIZE,
                                       kat_aegis_nonce[i], KAT_AEGIS256_NONCE_SIZE,
                                       kat_aegis_ad[i], adlen,
                                       kat_aegis_key[i], KAT_AEGIS256_KEY_SIZE);
            if (rc != CRYPTO_OK || memcmp(decbuf, kat_aegis_msg[i], msglen) != 0) {
                dec256++;
            }

            /* decrypt with the 128-bit tag: accepted, same plaintext */
            memset(decbuf, 0x5A, sizeof decbuf);
            rc = ops->decrypt_detached(decbuf, kat_aegis_ct[i], ctlen,
                                       kat_aegis_tag128[i],
                                       KAT_AEGIS256_TAG128_SIZE,
                                       kat_aegis_nonce[i], KAT_AEGIS256_NONCE_SIZE,
                                       kat_aegis_ad[i], adlen,
                                       kat_aegis_key[i], KAT_AEGIS256_KEY_SIZE);
            if (rc != CRYPTO_OK || memcmp(decbuf, kat_aegis_msg[i], msglen) != 0) {
                dec128++;
            }

            /* combined: ct immediately followed by the 256-bit tag */
            memset(outbuf, 0xA5, sizeof outbuf);
            written = 1;
            rc = ops->encrypt_combined(outbuf, sizeof outbuf, &written,
                                       kat_aegis_msg[i], msglen,
                                       kat_aegis_nonce[i], KAT_AEGIS256_NONCE_SIZE,
                                       kat_aegis_ad[i], adlen,
                                       kat_aegis_key[i], KAT_AEGIS256_KEY_SIZE);
            if (rc != CRYPTO_OK || written != total ||
                memcmp(outbuf, kat_aegis_ct[i], ctlen) != 0 ||
                memcmp(outbuf + ctlen, kat_aegis_tag256[i],
                       KAT_AEGIS256_TAG256_SIZE) != 0) {
                comb++;
                continue;
            }

            /* combined decrypt, and in-place on a copy of the same image */
            memset(decbuf, 0x5A, sizeof decbuf);
            rc = ops->decrypt_combined(decbuf, sizeof decbuf, &written, outbuf,
                                       total, kat_aegis_nonce[i],
                                       KAT_AEGIS256_NONCE_SIZE, kat_aegis_ad[i],
                                       adlen, kat_aegis_key[i],
                                       KAT_AEGIS256_KEY_SIZE);
            if (rc != CRYPTO_OK || written != msglen ||
                memcmp(decbuf, kat_aegis_msg[i], msglen) != 0) {
                combrt++;
            }
            memcpy(bigback, outbuf, total);
            rc = ops->decrypt_combined(bigback, sizeof bigback, &written,
                                       bigback, total,
                                       kat_aegis_nonce[i],
                                       KAT_AEGIS256_NONCE_SIZE, kat_aegis_ad[i],
                                       adlen, kat_aegis_key[i],
                                       KAT_AEGIS256_KEY_SIZE);
            if (rc != CRYPTO_OK || written != msglen ||
                memcmp(bigback, kat_aegis_msg[i], msglen) != 0) {
                combrt++;
            }
            continue;
        }

        /* --- the four vectors RFC 10032 states MUST fail verification --- */
        memset(decbuf, 0x5A, sizeof decbuf);
        rc = ops->decrypt_detached(decbuf, kat_aegis_ct[i], ctlen,
                                   kat_aegis_tag256[i],
                                   KAT_AEGIS256_TAG256_SIZE,
                                   kat_aegis_nonce[i], KAT_AEGIS256_NONCE_SIZE,
                                   kat_aegis_ad[i], adlen,
                                   kat_aegis_key[i], KAT_AEGIS256_KEY_SIZE);
        if (rc != CRYPTO_ERR_VERIFY) neg++;
        if (!is_zero(decbuf, ctlen)) neg_scrub++;

        memset(decbuf, 0x5A, sizeof decbuf);
        rc = ops->decrypt_detached(decbuf, kat_aegis_ct[i], ctlen,
                                   kat_aegis_tag128[i],
                                   KAT_AEGIS256_TAG128_SIZE,
                                   kat_aegis_nonce[i], KAT_AEGIS256_NONCE_SIZE,
                                   kat_aegis_ad[i], adlen,
                                   kat_aegis_key[i], KAT_AEGIS256_KEY_SIZE);
        if (rc != CRYPTO_ERR_VERIFY) neg++;
        if (!is_zero(decbuf, ctlen)) neg_scrub++;

        /* the same message in the combined representation */
        memcpy(outbuf, kat_aegis_ct[i], ctlen);
        memcpy(outbuf + ctlen, kat_aegis_tag256[i], KAT_AEGIS256_TAG256_SIZE);
        memset(decbuf, 0x5A, sizeof decbuf);
        rc = ops->decrypt_combined(decbuf, sizeof decbuf, &written, outbuf, total,
                                   kat_aegis_nonce[i], KAT_AEGIS256_NONCE_SIZE,
                                   kat_aegis_ad[i], adlen, kat_aegis_key[i],
                                   KAT_AEGIS256_KEY_SIZE);
        if (rc != CRYPTO_ERR_VERIFY || written != 0 || !is_zero(decbuf, ctlen)) {
            neg_comb++;
        }
    }
    CHECK(shape == 0, "kat vector shape fits the buffers");
    CHECK(enc256 == 0, "kat detached encrypt matches RFC 10032 (256-bit tag)");
    CHECK(enc128 == 0, "kat produced tag is not the 128-bit tag");
    CHECK(dec256 == 0, "kat detached decrypt with the 256-bit tag");
    CHECK(dec128 == 0, "kat detached decrypt with the 128-bit tag");
    CHECK(comb == 0, "kat combined encrypt is ct||tag exactly");
    CHECK(combrt == 0, "kat combined decrypt, including in-place");
    CHECK(neg == 0, "kat verification-failure vectors rejected (both tags)");
    CHECK(neg_scrub == 0, "kat failed decrypt leaves no plaintext");
    CHECK(neg_comb == 0, "kat failure also in the combined form");
    printf("INFO kat vectors: %d (%d positive, %d must-fail)\n",
           KAT_AEGIS256_COUNT,
           (int)(KAT_AEGIS256_COUNT - 4), 4);
}

/*
 * ---------------------------------------------------------------------------
 * 3. Argument contract: sizes, NULL spans, the closed tag set, output room.
 * ---------------------------------------------------------------------------
 */
static void test_args(void) {
    static const uint8_t k32[32] = {
        0x10, 0x01, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
    };
    static const uint8_t n32[32] = {
        0x10, 0x00, 0x02, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
    };
    static const uint8_t tg64[64] = {
        0x11, 0x81, 0xa1, 0xd1, 0x80, 0x91, 0x08, 0x2b, 0xf0, 0x26, 0x6f, 0x66,
        0x29, 0x7d, 0x16, 0x7d, 0x2e, 0x68, 0xb8, 0x45, 0xf6, 0x1a, 0x3b, 0x05,
        0x27, 0xd3, 0x1f, 0xc7, 0xb7, 0xb8, 0x9f, 0x13
    };
    static const size_t bad_sizes[] = { 0u, 1u, 16u, 31u, 33u, 64u, (size_t)-1 };
    size_t i;
    int rc;
    size_t written = 1;

    SECTION("args");
    if (ops == NULL) { CHECK(0, "registry available before the argument tests"); return; }

    /* wrong key length: only 32 is defined */
    for (i = 0; i < sizeof bad_sizes / sizeof bad_sizes[0]; i++) {
        if (bad_sizes[i] == 32u) continue;
        rc = ops->encrypt_detached(bigout, tagbuf, bigpt, 16u, n32, 32u, NULL, 0u,
                                   k32, bad_sizes[i]);
        CHECK(rc == CRYPTO_ERR_INVALID_ARG, "encrypt_detached rejects a wrong key_len");
        rc = ops->decrypt_detached(bigout, bigpt, 16u, tg64, 32u, n32, 32u, NULL, 0u,
                                   k32, bad_sizes[i]);
        CHECK(rc == CRYPTO_ERR_INVALID_ARG, "decrypt_detached rejects a wrong key_len");
    }
    /* wrong nonce length: AEGIS-256 takes 32, not the 16 of Ascon */
    for (i = 0; i < sizeof bad_sizes / sizeof bad_sizes[0]; i++) {
        if (bad_sizes[i] == 32u) continue;
        rc = ops->encrypt_detached(bigout, tagbuf, bigpt, 16u, n32, bad_sizes[i],
                                   NULL, 0u, k32, 32u);
        CHECK(rc == CRYPTO_ERR_INVALID_ARG, "encrypt_detached rejects a wrong nonce_len");
        rc = ops->decrypt_detached(bigout, bigpt, 16u, tg64, 32u, n32, bad_sizes[i],
                                   NULL, 0u, k32, 32u);
        CHECK(rc == CRYPTO_ERR_INVALID_ARG, "decrypt_detached rejects a wrong nonce_len");
    }

    /* the accepted tag set is exactly {16, 32}: every other length, in range or
     * not, is an argument error and must not touch the output. The loop covers
     * the whole advertised [min_tag_size, max_tag_size] window and the two
     * neighbours outside it, because a range test would pass on the 20-byte tag
     * the kernel silently zeroes to all-zero bytes (src/aegis256.c:400-402). */
    for (i = 0; i <= 63u; i++) {
        memset(bigout, 0x5A, 64u);
        rc = ops->decrypt_detached(bigout, bigpt, 16u, tg64, i, n32, 32u, NULL, 0u,
                                   k32, 32u);
        if (i == 16u || i == 32u) {
            CHECK(rc == CRYPTO_ERR_VERIFY, "tag length 16 and 32 reach verification");
        } else {
            CHECK(rc == CRYPTO_ERR_INVALID_ARG,
                  "tag length outside {16,32} is an argument error");
            CHECK(is_full(bigout, 64u, 0x5Au),
                  "a rejected tag length writes nothing");
        }
    }
    rc = ops->decrypt_detached(bigout, bigpt, 16u, tg64, (size_t)-1, n32, 32u,
                               NULL, 0u, k32, 32u);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "a saturating tag length is refused");

    /* NULL spans with non-zero length, and NULL required pointers */
    rc = ops->encrypt_detached(NULL, tagbuf, bigpt, 16u, n32, 32u, NULL, 0u, k32, 32u);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "NULL ciphertext pointer refused");
    rc = ops->encrypt_detached(bigout, NULL, bigpt, 16u, n32, 32u, NULL, 0u, k32, 32u);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "NULL tag pointer refused");
    rc = ops->encrypt_detached(bigout, tagbuf, NULL, 16u, n32, 32u, NULL, 0u, k32, 32u);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "NULL plaintext with length refused");
    rc = ops->encrypt_detached(bigout, tagbuf, NULL, 0u, n32, 32u, NULL, 0u, k32, 32u);
    CHECK(rc == CRYPTO_OK, "NULL plaintext with zero length is empty input");
    rc = ops->encrypt_detached(bigout, tagbuf, bigpt, 16u, n32, 32u, NULL, 8u, k32, 32u);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "NULL associated data with length refused");
    rc = ops->encrypt_detached(bigout, tagbuf, bigpt, 16u, NULL, 32u, NULL, 0u, k32, 32u);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "NULL nonce refused");
    rc = ops->encrypt_detached(bigout, tagbuf, bigpt, 16u, n32, 32u, NULL, 0u, NULL, 32u);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "NULL key refused");

    /* output room in the combined form: pt_len + 32 exactly, never less */
    written = 999u;
    rc = ops->encrypt_combined(NULL, 0u, &written, NULL, 0u, n32, 32u, NULL, 0u,
                               k32, 32u);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG && written == 0u,
          "combined encrypt with no output pointer reports the error");
    memset(bigout, 0x5A, 64u);
    rc = ops->encrypt_combined(bigout, 31u, &written, NULL, 0u, n32, 32u, NULL, 0u,
                               k32, 32u);
    CHECK(rc == CRYPTO_ERR_OUTPUT_TOO_SMALL && written == 0u,
          "combined encrypt one byte short is OUTPUT_TOO_SMALL");
    CHECK(is_full(bigout, 64u, 0x5Au), "OUTPUT_TOO_SMALL wrote nothing");
    memset(bigout, 0x5A, 64u);
    rc = ops->encrypt_combined(bigout, 32u, &written, NULL, 0u, n32, 32u, NULL, 0u,
                               k32, 32u);
    CHECK(rc == CRYPTO_OK && written == 32u,
          "combined encrypt of an empty message writes exactly the tag");
    rc = ops->decrypt_combined(bigback, sizeof bigback, &written, bigout, 31u, n32,
                               32u, NULL, 0u, k32, 32u);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG && written == 0u,
          "combined decrypt below the tag length is an argument error");
    memset(bigback, 0x5A, 64u);
    rc = ops->decrypt_combined(bigback, 31u, &written, bigout, 64u, n32, 32u, NULL,
                               0u, k32, 32u);
    CHECK(rc == CRYPTO_ERR_OUTPUT_TOO_SMALL && written == 0u,
          "combined decrypt with no room for the plaintext is OUTPUT_TOO_SMALL");
    CHECK(is_full(bigback, 64u, 0x5Au), "OUTPUT_TOO_SMALL wrote no plaintext");
}

/*
 * ---------------------------------------------------------------------------
 * 4. Overlap rules: exact in-place allowed, partial overlap refused.
 * ---------------------------------------------------------------------------
 */
static void test_overlap(void) {
    static uint8_t buf[1024];
    static const uint8_t k32[32] = { 1, 2, 3, 4 }, n32[32] = { 5, 6, 7, 8 };
    size_t written = 0;
    int rc;

    SECTION("overlap");
    if (ops == NULL) { CHECK(0, "registry available before the overlap tests"); return; }

    memset(buf, 0x11, sizeof buf);
    /* in-place encrypt: out == pt is the documented case */
    rc = ops->encrypt_detached(buf + 128, tagbuf, buf + 128, 64u, n32, 32u, NULL, 0u,
                               k32, 32u);
    CHECK(rc == CRYPTO_OK, "in-place detached encrypt accepted");
    CHECK(!is_full(buf + 128, 64u, 0x11u), "in-place encrypt really replaced the input");
    /* in-place decrypt restores the same bytes in the same buffer */
    rc = ops->decrypt_detached(buf + 128, buf + 128, 64u, tagbuf, 32u, n32, 32u,
                               NULL, 0u, k32, 32u);
    CHECK(rc == CRYPTO_OK, "in-place detached decrypt accepted");
    CHECK(is_full(buf + 128, 64u, 0x11u), "in-place round-trip restores the plaintext");

    /* partial overlap of output and input: refused, and refuses to guess */
    rc = ops->encrypt_detached(buf + 128, tagbuf, buf + 129, 64u, n32, 32u, NULL, 0u,
                               k32, 32u);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "shifted ct/pt overlap refused");
    rc = ops->encrypt_detached(buf + 80, tagbuf, buf + 100, 64u, n32, 32u, NULL, 0u,
                               k32, 32u);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "ct spanning into the pt span refused");

    /* the tag buffer must not share bytes with anything the kernel still has to
     * read: writing it first would corrupt the message or the key material. */
    rc = ops->encrypt_detached(buf, buf + 210, buf + 200, 64u, n32, 32u, NULL, 0u,
                               k32, 32u);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "tag inside the plaintext span refused");
    rc = ops->encrypt_detached(buf, buf + 300, buf + 200, 64u, n32, 32u, buf + 305,
                               16u, k32, 32u);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "tag inside the associated-data span refused");
    rc = ops->decrypt_detached(buf + 400, buf + 200, 64u, buf + 430, 32u, n32, 32u,
                               NULL, 0u, k32, 32u);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "plaintext output inside the tag refused");
    /* tag bytes inside the ciphertext span are NOT refused, and that is the
     * intended shape: it is the combined representation, where the kernel reads
     * the tag from the tail of the same buffer (cf_aegis256_decrypt_combined). */
    rc = ops->decrypt_detached(buf, buf + 600, 96u, buf + 664, 32u, n32, 32u, NULL,
                               0u, k32, 32u);
    CHECK(rc != CRYPTO_ERR_INVALID_ARG, "tag inside the ciphertext span is a legal read");

    /* output over the key or the nonce */
    rc = ops->encrypt_detached(keybuf, tagbuf, buf, 64u, noncebuf, 32u, NULL, 0u,
                               keybuf, 32u);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "ct over the key refused");
    rc = ops->encrypt_detached(noncebuf, tagbuf, buf, 64u, noncebuf, 32u, NULL, 0u,
                               keybuf, 32u);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "ct over the nonce refused");

    /* combined output over the plaintext, in-place allowed, shifted refused */
    rc = ops->encrypt_combined(buf + 300, 64u + 32u, &written, buf + 300, 64u, n32,
                               32u, NULL, 0u, k32, 32u);
    CHECK(rc == CRYPTO_OK, "in-place combined encrypt accepted");
    rc = ops->encrypt_combined(buf + 301, 64u + 32u, &written, buf + 300, 64u, n32,
                               32u, NULL, 0u, k32, 32u);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "shifted combined output refused");
    /* the combined image is wider than the plaintext by the tag, so it can
     * reach a buffer that the plaintext alone does not touch: here the output
     * spans into the associated data while the plaintext stays clear of it. */
    rc = ops->encrypt_combined(buf + 700, 64u + 32u, &written, buf + 100, 64u, n32,
                               32u, buf + 750, 32u, k32, 32u);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "combined output over the associated data refused");

    /* The two outputs of one call may not share bytes either. With ct == tag the
     * kernel writes the ciphertext and then the tag over the same span, so the
     * call would return success on a tag of bytes that no longer exist -- an
     * AEAD image that decrypts to something else than what was encrypted. */
    memset(buf + 500, 0x77, 64u);
    rc = ops->encrypt_detached(buf + 500, buf + 500, buf, 64u, n32, 32u, NULL, 0u,
                               k32, 32u);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "ct == tag refused");
    CHECK(is_full(buf + 500, 64u, 0x77u), "a refused ct/tag alias writes nothing");
    rc = ops->encrypt_detached(buf + 500, buf + 520, buf, 64u, n32, 32u, NULL, 0u,
                               k32, 32u);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "tag inside the ciphertext span refused");
    CHECK(is_full(buf + 500, 64u, 0x77u), "a refused partial ct/tag alias writes nothing");
    memset(buf + 850, 0x77, 96u);
    rc = ops->encrypt_combined(buf + 850, 64u + 32u, &written, buf, 64u, n32, 32u,
                               NULL, 0u, buf + 860, 32u);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "combined output over the key refused");
    CHECK(is_full(buf + 850, 96u, 0x77u),
          "a refused combined output/key alias writes nothing");
}

/*
 * ---------------------------------------------------------------------------
 * 5. Forgery behaviour: one flipped bit anywhere must fail and must scrub.
 * ---------------------------------------------------------------------------
 */
static void test_verify(void) {
    static const uint8_t pt[40] = {
        0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
        16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29,
        30, 31, 32, 33, 34, 35, 36, 37, 38, 39
    };
    size_t i, b;
    int misses = 0, leaks = 0, ad_misses = 0, rc;
    size_t written = 0;
    uint8_t tag[KAT_AEGIS256_TAG256_SIZE];

    SECTION("verify");
    if (ops == NULL) { CHECK(0, "registry available before the forgery tests"); return; }

    memset(keybuf, 0x2a, sizeof keybuf);
    memset(noncebuf, 0x5c, sizeof noncebuf);

    /* every ciphertext byte position: flipping its low bit must fail */
    for (b = 0; b < 2u; b++) {
        size_t msglen = b == 0u ? 40u : 16u;   /* full block and partial tail */
        ops->encrypt_detached(bigout, tag, pt, msglen, noncebuf,
                              KAT_AEGIS256_NONCE_SIZE, NULL, 0u, keybuf,
                              KAT_AEGIS256_KEY_SIZE);
        for (i = 0; i < msglen; i++) {
            uint8_t save = bigout[i];
            bigout[i] ^= 0x01u;
            memset(bigback, 0x5A, msglen);
            rc = ops->decrypt_detached(bigback, bigout, msglen, tag,
                                       KAT_AEGIS256_TAG256_SIZE, noncebuf,
                                       KAT_AEGIS256_NONCE_SIZE, NULL, 0u, keybuf,
                                       KAT_AEGIS256_KEY_SIZE);
            if (rc != CRYPTO_ERR_VERIFY) misses++;
            else if (!is_zero(bigback, msglen)) leaks++;
            bigout[i] = save;
        }
        /* every tag byte position */
        for (i = 0; i < KAT_AEGIS256_TAG256_SIZE; i++) {
            uint8_t save = tag[i];
            tag[i] ^= 0x80u;
            memset(bigback, 0x5A, msglen);
            rc = ops->decrypt_detached(bigback, bigout, msglen, tag,
                                       KAT_AEGIS256_TAG256_SIZE, noncebuf,
                                       KAT_AEGIS256_NONCE_SIZE, NULL, 0u, keybuf,
                                       KAT_AEGIS256_KEY_SIZE);
            if (rc != CRYPTO_ERR_VERIFY) misses++;
            else if (!is_zero(bigback, msglen)) leaks++;
            tag[i] = save;
        }
    }
    /* a truncated tag (128-bit) must not authenticate a 256-bit-tag message */
    ops->encrypt_detached(bigout, tag, pt, 40u, noncebuf, KAT_AEGIS256_NONCE_SIZE,
                          NULL, 0u, keybuf, KAT_AEGIS256_KEY_SIZE);
    rc = ops->decrypt_detached(bigback, bigout, 40u, tag,
                               KAT_AEGIS256_TAG128_SIZE, noncebuf,
                               KAT_AEGIS256_NONCE_SIZE, NULL, 0u, keybuf,
                               KAT_AEGIS256_KEY_SIZE);
    CHECK(rc == CRYPTO_ERR_VERIFY, "the first 16 tag bytes are not a 128-bit tag");

    /* associated data is covered: flip one AD byte, expect failure */
    memset(bigad, 0x77, 100u);
    ops->encrypt_detached(bigout, tag, pt, 40u, noncebuf, KAT_AEGIS256_NONCE_SIZE,
                          bigad, 100u, keybuf, KAT_AEGIS256_KEY_SIZE);
    for (i = 0; i < 100u; i += 7u) {
        uint8_t save = bigad[i];
        bigad[i] ^= 0x01u;
        rc = ops->decrypt_detached(bigback, bigout, 40u, tag,
                                   KAT_AEGIS256_TAG256_SIZE, noncebuf,
                                   KAT_AEGIS256_NONCE_SIZE, bigad, 100u, keybuf,
                                   KAT_AEGIS256_KEY_SIZE);
        if (rc != CRYPTO_ERR_VERIFY) ad_misses++;
        bigad[i] = save;
    }
    /* a different nonce and a different key must both fail */
    noncebuf[0] ^= 0x01u;
    rc = ops->decrypt_detached(bigback, bigout, 40u, tag, KAT_AEGIS256_TAG256_SIZE,
                               noncebuf, KAT_AEGIS256_NONCE_SIZE, NULL, 0u, keybuf,
                               KAT_AEGIS256_KEY_SIZE);
    CHECK(rc == CRYPTO_ERR_VERIFY, "a different nonce fails");
    noncebuf[0] ^= 0x01u;
    keybuf[31] ^= 0x01u;
    rc = ops->decrypt_detached(bigback, bigout, 40u, tag, KAT_AEGIS256_TAG256_SIZE,
                               noncebuf, KAT_AEGIS256_NONCE_SIZE, NULL, 0u, keybuf,
                               KAT_AEGIS256_KEY_SIZE);
    CHECK(rc == CRYPTO_ERR_VERIFY, "a different key fails");
    keybuf[31] ^= 0x01u;

    /* combined form, tampered tag byte */
    ops->encrypt_combined(bigout, sizeof bigout, &written, pt, 40u, noncebuf,
                          KAT_AEGIS256_NONCE_SIZE, NULL, 0u, keybuf,
                          KAT_AEGIS256_KEY_SIZE);
    bigout[written - 1] ^= 0x01u;
    memset(bigback, 0x5A, 64u);
    rc = ops->decrypt_combined(bigback, sizeof bigback, &written, bigout, 40u + 32u,
                               noncebuf, KAT_AEGIS256_NONCE_SIZE, NULL, 0u, keybuf,
                               KAT_AEGIS256_KEY_SIZE);
    CHECK(rc == CRYPTO_ERR_VERIFY && written == 0u && is_zero(bigback, 40u),
          "combined tamper fails and scrubs");

    CHECK(misses == 0, "every single-bit forgery rejected");
    CHECK(leaks == 0, "no plaintext survives a failed decrypt");
    CHECK(ad_misses == 0, "associated data is authenticated");
}

/*
 * ---------------------------------------------------------------------------
 * 6. Beyond the published vectors: rate boundaries and a 4 KiB message. The
 *    expectation here is round-trip plus byte-for-byte agreement between the two
 *    representations, and the tag-fold property of RFC 10032 that a 128-bit tag
 *    is a different value from the leading half of the 256-bit one. Cross-
 *    implementation agreement is the oracle's job, not this file's.
 * ---------------------------------------------------------------------------
 */
static void test_long(void) {
    static const size_t lens[] = {
        0u, 1u, 15u, 16u, 17u, 31u, 32u, 33u, 47u, 48u, 63u, 64u, 65u, 255u, 256u,
        257u, 1023u, 1024u, 4096u
    };
    size_t i, j;
    int rt = 0, agree = 0, comb = 0, trunc = 0, trunc2 = 0;
    size_t written = 0;
    uint8_t tag[KAT_AEGIS256_TAG256_SIZE], tag16[KAT_AEGIS256_TAG128_SIZE];

    SECTION("long");
    if (ops == NULL) { CHECK(0, "registry available before the long-message tests"); return; }

    memset(keybuf, 0x31, sizeof keybuf);
    memset(noncebuf, 0x42, sizeof noncebuf);
    for (i = 0; i < sizeof lens / sizeof lens[0]; i++) {
        size_t n = lens[i];
        int rc;
        for (j = 0; j < n; j++) {
            bigpt[j] = (uint8_t)(j * 7u + n);
            bigad[j] = (uint8_t)(j * 3u + 1u);
        }
        /* detached */
        rc = ops->encrypt_detached(bigout, tag, bigpt, n, noncebuf,
                                   KAT_AEGIS256_NONCE_SIZE, bigad, n, keybuf,
                                   KAT_AEGIS256_KEY_SIZE);
        if (rc != CRYPTO_OK) { rt++; continue; }
        memset(bigback, 0x5A, n);
        rc = ops->decrypt_detached(bigback, bigout, n, tag,
                                   KAT_AEGIS256_TAG256_SIZE, noncebuf,
                                   KAT_AEGIS256_NONCE_SIZE, bigad, n, keybuf,
                                   KAT_AEGIS256_KEY_SIZE);
        if (rc != CRYPTO_OK || memcmp(bigback, bigpt, n) != 0) rt++;

        /* a 16-byte tag length is accepted as an argument, but the leading 16
         * bytes of a 256-bit tag are not the 128-bit tag of the same message:
         * RFC 10032 computes them from different state folds, so this must fail
         * verification rather than truncate. */
        rc = ops->decrypt_detached(bigback, bigout, n, tag,
                                   KAT_AEGIS256_TAG128_SIZE, noncebuf,
                                   KAT_AEGIS256_NONCE_SIZE, bigad, n, keybuf,
                                   KAT_AEGIS256_KEY_SIZE);
        if (rc != CRYPTO_ERR_VERIFY) trunc++;

        /* combined agrees byte for byte with detached */
        rc = ops->encrypt_combined(bigback, sizeof bigback, &written, bigpt, n,
                                   noncebuf, KAT_AEGIS256_NONCE_SIZE, bigad, n,
                                   keybuf, KAT_AEGIS256_KEY_SIZE);
        if (rc != CRYPTO_OK || written != n + KAT_AEGIS256_TAG256_SIZE ||
            memcmp(bigback, bigout, n) != 0 ||
            memcmp(bigback + n, tag, KAT_AEGIS256_TAG256_SIZE) != 0) {
            comb++;
            continue;
        }
        /* detached decrypt of the combined image halves */
        rc = ops->decrypt_detached(bigout, bigback, n, bigback + n,
                                   KAT_AEGIS256_TAG256_SIZE, noncebuf,
                                   KAT_AEGIS256_NONCE_SIZE, bigad, n, keybuf,
                                   KAT_AEGIS256_KEY_SIZE);
        if (rc != CRYPTO_OK || memcmp(bigout, bigpt, n) != 0) agree++;

        /* the same for a tag copied out of the combined image: this API always
         * produces the 256-bit tag, so its first half is a 16-byte value that
         * no AEGIS-256 encryptor would have published, and it must not verify. */
        rc = ops->encrypt_combined(bigout, sizeof bigout, &written, bigpt, n,
                                   noncebuf, KAT_AEGIS256_NONCE_SIZE, NULL, 0u,
                                   keybuf, KAT_AEGIS256_KEY_SIZE);
        if (rc != CRYPTO_OK || written != n + KAT_AEGIS256_TAG256_SIZE) {
            comb++;
            continue;
        }
        memcpy(tag16, bigout + n, KAT_AEGIS256_TAG128_SIZE);
        rc = ops->decrypt_detached(bigback, bigout, n, tag16,
                                   KAT_AEGIS256_TAG128_SIZE, noncebuf,
                                   KAT_AEGIS256_NONCE_SIZE, NULL, 0u, keybuf,
                                   KAT_AEGIS256_KEY_SIZE);
        if (rc != CRYPTO_ERR_VERIFY) trunc2++;
    }
    CHECK(rt == 0, "long messages round-trip");
    CHECK(comb == 0, "combined and detached ciphertexts agree");
    CHECK(agree == 0, "detached decrypt of a combined image works");
    CHECK(trunc == 0, "the leading half of a 256-bit tag never authenticates");
    CHECK(trunc2 == 0, "a copied-out tag half from the combined image never authenticates");
}

/*
 * ---------------------------------------------------------------------------
 * 7. Determinism: no random access to the kernel, so the same inputs must give
 *    the same bytes; and an empty message still gives a full tag.
 * ---------------------------------------------------------------------------
 */
static void test_determinism(void) {
    uint8_t a[64 + 32], b[64 + 32];
    size_t wa = 0, wb = 0;
    int i, rc;

    SECTION("determinism");
    if (ops == NULL) { CHECK(0, "registry available before the determinism tests"); return; }

    memset(keybuf, 0x0f, sizeof keybuf);
    memset(noncebuf, 0x1e, sizeof noncebuf);
    memset(bigpt, 0x33, 64u);
    for (i = 0; i < 3; i++) {
        if (ops->encrypt_combined(a, sizeof a, &wa, bigpt, 64u, noncebuf,
                                  KAT_AEGIS256_NONCE_SIZE, NULL, 0u, keybuf,
                                  KAT_AEGIS256_KEY_SIZE) != CRYPTO_OK) {
            break;
        }
    }
    CHECK(i == 3, "combined encrypt of a 64-byte message succeeds");
    CHECK(wa == 96u, "combined length is 64 + 32");
    for (i = 0; i < 3; i++) {
        if (ops->encrypt_combined(b, sizeof b, &wb, bigpt, 64u, noncebuf,
                                  KAT_AEGIS256_NONCE_SIZE, NULL, 0u, keybuf,
                                  KAT_AEGIS256_KEY_SIZE) != CRYPTO_OK) {
            break;
        }
    }
    CHECK(wb == wa && memcmp(a, b, wa) == 0, "identical inputs give identical output");

    wa = 1;
    rc = ops->encrypt_combined(a, sizeof a, &wa, NULL, 0u, noncebuf,
                               KAT_AEGIS256_NONCE_SIZE, NULL, 0u, keybuf,
                               KAT_AEGIS256_KEY_SIZE);
    CHECK(rc == CRYPTO_OK && wa == 32u, "an empty message still yields a tag");
    CHECK(!is_zero(a, 32u), "the tag of an empty message is not zero bytes");
}

int main(void) {
    test_registry();
    test_kat();
    test_args();
    test_overlap();
    test_verify();
    test_long();
    test_determinism();
    printf("checks=%d fails=%d\n", checks, fails);
    printf(fails ? "TEST_AEGIS_FAIL=%d\n" : "TEST_AEGIS_OK\n", fails);
    return fails != 0;
}
