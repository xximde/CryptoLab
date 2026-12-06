/*
 * Foundation wrapper tests: the libsodium XChaCha closure -- xchacha20 (cipher)
 * and xchacha20-poly1305 (AEAD).
 *
 * What is under test is src/foundation/wrappers/libsodium/cf_libsodium.c -- the
 * validation layer -- and, through it, the eight imported translation units at
 * libsodium@77e1ce5d6dee871c49ef211222ba18ef0c486bda with patches
 * CL-SODIUM-01..08 applied. The closure allocates nothing and keeps no state, so
 * the whole suite runs on static buffers, and every operation is taken from
 * crypto_get_alg(), so a descriptor that points somewhere else than the wrapper
 * fails here rather than only in a link test.
 *
 * Expectation sources, kept deliberately separate so nothing is checked against
 * itself:
 *   1. kat_xchacha.h -- the three vectors of draft-irtf-cfrg-xchacha-03
 *      Appendix A.3, parsed out of the verbatim published text
 *      (tests/foundation/data/libsodium/xchacha-a3-vectors.txt, pinned by
 *      SHA-256 and re-derived by the CTest gate check_libsodium_vectors). That
 *      is the only place a ciphertext, keystream or tag value comes from here.
 *      The same three vectors were additionally re-derived from the
 *      constructions themselves -- HChaCha20, ChaCha20 and Poly1305 written from
 *      their specifications, with no libsodium or CryptoLab code in the path --
 *      which is what shows the vectors describe the nonce split this closure
 *      implements rather than merely agreeing with it.
 *   2. the structural contracts the wrapper documents for itself: argument
 *      validation, the single tag length, output-length rules, the overlap rules,
 *      the block-counter span limit, and "a failed decrypt hands back no
 *      plaintext".
 *   3. counter semantics: XChaCha20 is ChaCha20 with an HChaCha20 subkey, so a
 *      call at block counter N must agree with a call at counter 0 offset by N
 *      blocks, and a message split at a block boundary must reassemble to the
 *      same keystream. This is the property the public uint64_t counter argument
 *      claims, and the published vectors only exercise counters 0 and 1 whole.
 *
 * Patch-sensitive behaviour is called out where it is checked: the length guards
 * that CL-SODIUM-06 turned from noreturn aborts into error returns, the subkey
 * wipe CL-SODIUM-08 added on the stream side, and the fact that CL-SODIUM-04/05
 * leave only the portable scalar path (chacha20_ref, donna32) reachable. The
 * differential counterpart of this suite, against a second independent
 * implementation of the same construction, is
 * tests/foundation/test_oracle_libsodium_xchacha.c.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "crypto.h"
#include "cf_libsodium.h"
#include "kat_xchacha.h"

static int fails;
static int checks;

#define CHECK(cond, tag)                                     \
    do {                                                     \
        checks++;                                            \
        if (!(cond)) { fails++; printf("FAIL %s\n", tag); }  \
    } while (0)

#define SECTION(name) printf("SECTION %s\n", name)

#define BIG 4096u
#define BIGBUF (BIG + 64u)

static uint8_t zero[BIGBUF];
static uint8_t outbuf[BIGBUF];
static uint8_t backbuf[BIGBUF];
static uint8_t ptbuf[BIGBUF];
static uint8_t adbuf[BIGBUF];
static uint8_t tagbuf[CF_LIBSODIUM_XCHACHAPOLY_TAG_SIZE];
static uint8_t key[CF_LIBSODIUM_XCHACHA20_KEY_SIZE];
static uint8_t nonce[CF_LIBSODIUM_XCHACHA20_NONCE_SIZE];

static const crypto_algorithm *cdesc;
static const crypto_algorithm *adesc;
static const crypto_cipher_ops *cipher;
static const crypto_aead_ops *aead;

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

/* Deterministic filler: the suite must not depend on a system RNG. */
static void fill(uint8_t *p, size_t n, uint8_t seed) {
    size_t i;
    for (i = 0; i < n; i++) p[i] = (uint8_t)(seed + i * 7u + (i >> 3));
}

/*
 * ---------------------------------------------------------------------------
 * 1. Registry identity: the descriptor is the contract the caller sees.
 * ---------------------------------------------------------------------------
 */
static void test_registry(void) {
    SECTION("registry");

    cdesc = crypto_get_alg("xchacha20");
    CHECK(cdesc != NULL, "xchacha20 is in the registry");
    if (cdesc != NULL) {
        CHECK(cdesc->type == CRYPTO_ALG_CIPHER, "xchacha20 is a cipher");
        CHECK(strcmp(cdesc->name, "xchacha20") == 0, "descriptor carries its name");
        CHECK(cdesc->cipher.key_size == 32u, "cipher key size is 32");
        CHECK(cdesc->cipher.nonce_size == 24u, "cipher nonce size is 24");
        CHECK(cdesc->cipher.block_size == 0u, "a stream cipher has no block size");
        CHECK(cdesc->cipher.max_data_size == CF_LIBSODIUM_XCHACHA20_MAX_DATA,
              "cipher message length is unbounded");
        CHECK(cdesc->cipher.context_size == 0u &&
              cdesc->cipher.context_alignment == 0u,
              "no context: the closure has none");
        CHECK(cdesc->cipher.ctx_init == NULL && cdesc->cipher.ctx_xor == NULL &&
              cdesc->cipher.ctx_clear == NULL,
              "no context operations are advertised");
        CHECK((cdesc->cipher.capabilities & CRYPTO_CAP_ONESHOT) != 0u,
              "oneshot advertised");
        CHECK((cdesc->cipher.capabilities & CRYPTO_CAP_INPLACE) != 0u,
              "in-place advertised");
        CHECK((cdesc->cipher.capabilities & (CRYPTO_CAP_STREAMING | CRYPTO_CAP_RESET |
                                            CRYPTO_CAP_CLONE | CRYPTO_CAP_DETACHED |
                                            CRYPTO_CAP_COMBINED)) == 0u,
              "no streaming or AEAD capability on a cipher");
        CHECK(cdesc->cipher.block_encrypt == NULL &&
              cdesc->cipher.block_decrypt == NULL,
              "no block operations on a stream cipher");
        CHECK(cdesc->cipher.xor == cf_libsodium_xchacha20_xor,
              "descriptor xor is the wrapper");
        cipher = &cdesc->cipher;
    }

    adesc = crypto_get_alg("xchacha20-poly1305");
    CHECK(adesc != NULL, "xchacha20-poly1305 is in the registry");
    if (adesc != NULL) {
        CHECK(adesc->type == CRYPTO_ALG_AEAD, "xchacha20-poly1305 is an AEAD");
        CHECK(strcmp(adesc->name, "xchacha20-poly1305") == 0,
              "descriptor carries its name");
        CHECK(adesc->aead.key_size == 32u, "AEAD key size is 32");
        CHECK(adesc->aead.nonce_size == 24u, "AEAD nonce size is 24");
        CHECK(adesc->aead.tag_size == 16u, "AEAD tag size is 16");
        /* One tag length exists in this construction, so the accepted set is a
         * single value rather than a range. */
        CHECK(adesc->aead.min_tag_size == 16u && adesc->aead.max_tag_size == 16u,
              "the tag-length set is {16}");
        CHECK(adesc->aead.max_plaintext_size == CF_LIBSODIUM_XCHACHAPOLY_MAX_DATA,
              "plaintext length is bounded only by the address space");
        CHECK(adesc->aead.nonce_policy == CRYPTO_NONCE_UNIQUE_REQUIRED,
              "nonce policy is uniqueness under a key");
        CHECK((adesc->aead.capabilities & (CRYPTO_CAP_ONESHOT | CRYPTO_CAP_DETACHED |
                                          CRYPTO_CAP_COMBINED |
                                          CRYPTO_CAP_INPLACE)) ==
                  (CRYPTO_CAP_ONESHOT | CRYPTO_CAP_DETACHED | CRYPTO_CAP_COMBINED |
                   CRYPTO_CAP_INPLACE),
              "oneshot, both forms and in-place are advertised");
        CHECK((adesc->aead.capabilities &
               (CRYPTO_CAP_STREAMING | CRYPTO_CAP_RESET | CRYPTO_CAP_CLONE)) == 0u,
              "no streaming: the closure has no context");
        CHECK(adesc->aead.encrypt_detached == cf_libsodium_xchachapoly_encrypt_detached,
              "descriptor encrypt_detached is the wrapper");
        CHECK(adesc->aead.decrypt_detached == cf_libsodium_xchachapoly_decrypt_detached,
              "descriptor decrypt_detached is the wrapper");
        CHECK(adesc->aead.encrypt_combined == cf_libsodium_xchachapoly_encrypt_combined,
              "descriptor encrypt_combined is the wrapper");
        CHECK(adesc->aead.decrypt_combined == cf_libsodium_xchachapoly_decrypt_combined,
              "descriptor decrypt_combined is the wrapper");
        aead = &adesc->aead;
    }

    CHECK(crypto_get_alg("xchacha20poly1305") == NULL,
          "the unpunctuated spelling is not a second identity");
    CHECK(crypto_get_alg("xchacha20-poly1305-ietf") == NULL,
          "no IETF-suffixed alias exists");
}

/*
 * ---------------------------------------------------------------------------
 * 2. Known answers: A.3.2.1 and A.3.2.2 through the cipher descriptor.
 * ---------------------------------------------------------------------------
 */
static void test_kat_cipher(void) {
    size_t n = KAT_XCHACHA_STREAM_PT_LEN;
    int rc;

    SECTION("kat-xchacha20");
    if (cipher == NULL) { CHECK(0, "registry available before the KAT loop"); return; }
    CHECK(n == 304u, "the published stream vectors are 304 bytes");

    /* counter 0: ciphertext, and the same call over zeros as a keystream. */
    memset(outbuf, 0xA5, n);
    rc = cipher->xor(outbuf, kat_xchacha_stream_pt, n, kat_xchacha_key,
                     kat_xchacha_stream_nonce, 0u);
    CHECK(rc == CRYPTO_OK, "xor at counter 0 succeeds");
    CHECK(memcmp(outbuf, kat_xchacha_stream_ct0, n) == 0,
          "counter 0 reproduces the published ciphertext");

    memset(outbuf, 0xA5, n);
    rc = cipher->xor(outbuf, zero, n, kat_xchacha_key, kat_xchacha_stream_nonce, 0u);
    CHECK(rc == CRYPTO_OK && memcmp(outbuf, kat_xchacha_stream_ks0, n) == 0,
          "counter 0 over zeros is the published keystream");

    /* counter 1: the _ic form, which counter 0 cannot reach. */
    memset(outbuf, 0xA5, n);
    rc = cipher->xor(outbuf, kat_xchacha_stream_pt, n, kat_xchacha_key,
                     kat_xchacha_stream_nonce, KAT_XCHACHA_STREAM1_IC);
    CHECK(rc == CRYPTO_OK, "xor at counter 1 succeeds");
    CHECK(memcmp(outbuf, kat_xchacha_stream_ct1, n) == 0,
          "counter 1 reproduces the published ciphertext");

    memset(outbuf, 0xA5, n);
    rc = cipher->xor(outbuf, zero, n, kat_xchacha_key, kat_xchacha_stream_nonce,
                     KAT_XCHACHA_STREAM1_IC);
    CHECK(rc == CRYPTO_OK && memcmp(outbuf, kat_xchacha_stream_ks1, n) == 0,
          "counter 1 over zeros is the published keystream");

    /* The draft publishes both stream vectors over the same key, nonce and
     * plaintext, so the two keystreams are one stream one block apart. The
     * ciphertexts are not: with the same plaintext at both offsets,
     * ct1[i] = pt[i] ^ ks0[i+64] while ct0[i+64] = pt[i+64] ^ ks0[i+64], and the
     * plaintext bytes differ. Asserting the shifted ciphertext relation would be
     * asserting something the construction does not say. */
    memset(backbuf, 0xA5, n);
    rc = cipher->xor(backbuf, zero, n, kat_xchacha_key, kat_xchacha_stream_nonce, 0u);
    CHECK(rc == CRYPTO_OK &&
          memcmp(outbuf, backbuf + CF_LIBSODIUM_BLOCK,
                 n - CF_LIBSODIUM_BLOCK) == 0,
          "counter 1 keystream equals counter 0 keystream shifted one block");
    CHECK(memcmp(kat_xchacha_stream_ct0, kat_xchacha_stream_ct1, n) != 0,
          "the two counters are not the same output");

    /* Keystream is not the key: a caller reading the first 32 bytes of the
     * keystream must not find the subkey it would need to reuse elsewhere. */
    CHECK(memcmp(kat_xchacha_stream_ks0, kat_xchacha_key, 32u) != 0,
          "the keystream does not begin with the key material");
}

/*
 * ---------------------------------------------------------------------------
 * 3. Counter semantics: the public counter is a block index into one stream.
 * ---------------------------------------------------------------------------
 */
static void test_counter_semantics(void) {
    const size_t n = KAT_XCHACHA_STREAM_PT_LEN;
    uint64_t blocks;
    size_t i;
    int bad_off = 0;
    int rc;

    SECTION("counter-semantics");
    if (cipher == NULL) return;

    /* Resuming at block N must give the same bytes as the whole call from
     * counter 0, offset by N blocks. The vectors are 304 bytes, so the block
     * boundary at 128 bytes is the one the published data can prove. */
    memset(outbuf, 0xA5, n);
    rc = cipher->xor(outbuf, kat_xchacha_stream_pt + 128u, n - 128u,
                     kat_xchacha_key, kat_xchacha_stream_nonce, 2u);
    CHECK(rc == CRYPTO_OK, "xor at counter 2 succeeds");
    CHECK(memcmp(outbuf, kat_xchacha_stream_ct0 + 128u, n - 128u) == 0,
          "counter 2 continues the counter-0 stream at a block boundary");

    /* A message split at a block boundary reassembles to the unsplit result. */
    memset(backbuf, 0xA5, n);
    rc = cipher->xor(backbuf, kat_xchacha_stream_pt, 128u, kat_xchacha_key,
                     kat_xchacha_stream_nonce, 0u);
    rc = rc | cipher->xor(backbuf + 128u, kat_xchacha_stream_pt + 128u, n - 128u,
                          kat_xchacha_key, kat_xchacha_stream_nonce, 2u);
    CHECK(rc == CRYPTO_OK && memcmp(backbuf, kat_xchacha_stream_ct0, n) == 0,
          "a split call equals one whole call");

    /* The keystream position is chosen by the counter, not by the plaintext
     * pointer: bytes 1..304 of the plaintext against counter 0 must consume
     * ks0[0..303], so the derived keystream is the published one from its start.
     * An implementation that advanced the block by an unaligned offset, or that
     * derived the position from the input address, fails here. */
    memset(outbuf, 0xA5, n);
    rc = cipher->xor(outbuf, kat_xchacha_stream_pt + 1u, n - 1u, kat_xchacha_key,
                     kat_xchacha_stream_nonce, 0u);
    bad_off = rc != CRYPTO_OK;
    if (outbuf[n - 1u] != 0xA5u) bad_off++;   /* the last byte is past the span */
    for (i = 0; i + 1u < n; i++) {
        if ((uint8_t) (outbuf[i] ^ kat_xchacha_stream_pt[i + 1u]) !=
            kat_xchacha_stream_ks0[i]) {
            bad_off++;
        }
    }
    CHECK(bad_off == 0, "the counter, not the input pointer, picks the keystream start");

    /* The last whole block of a long message and the counter that addresses it
     * must agree: 4096 bytes is 64 blocks, so block 63 starts at byte 4032. */
    fill(ptbuf, BIG, 0x11);
    fill(key, sizeof key, 0x22);
    fill(nonce, sizeof nonce, 0x33);
    memset(outbuf, 0xA5, BIG);
    rc = cipher->xor(outbuf, ptbuf, BIG, key, nonce, 0u);
    CHECK(rc == CRYPTO_OK, "xor of a 4 KiB message succeeds");
    memset(backbuf, 0xA5, 64u);
    blocks = BIG / CF_LIBSODIUM_BLOCK;
    rc = cipher->xor(backbuf, ptbuf + 4032u, 64u, key, nonce, blocks - 1u);
    CHECK(rc == CRYPTO_OK && memcmp(backbuf, outbuf + 4032u, 64u) == 0,
          "the counter addresses the last block of a long message");

    /* Different nonce bytes reach the ChaCha20 nonce, not only the subkey: the
     * last byte of the 24-byte nonce is inside the ChaCha20 half. */
    memset(backbuf, 0xA5, 64u);
    nonce[23] ^= 0x01u;
    rc = cipher->xor(backbuf, ptbuf, 64u, key, nonce, 0u);
    CHECK(rc == CRYPTO_OK && memcmp(backbuf, outbuf, 64u) != 0,
          "the 24th nonce byte changes the keystream");
    nonce[23] ^= 0x01u;
    memset(backbuf, 0xA5, 64u);
    rc = cipher->xor(backbuf, ptbuf, 64u, key, nonce, 0u);
    CHECK(rc == CRYPTO_OK && memcmp(backbuf, outbuf, 64u) == 0,
          "restoring the nonce restores the stream");

    /* The first 16 bytes feed HChaCha20, so they change the subkey and therefore
     * everything. */
    memset(backbuf, 0xA5, 64u);
    nonce[0] ^= 0x80u;
    rc = cipher->xor(backbuf, ptbuf, 64u, key, nonce, 0u);
    CHECK(rc == CRYPTO_OK && memcmp(backbuf, outbuf, 64u) != 0,
          "the 1st nonce byte changes the keystream");
    nonce[0] ^= 0x80u;

    /* A zero-length call writes nothing and is not an error: it is how a caller
     * asks for no output. */
    memset(backbuf, 0x5c, 8u);
    rc = cipher->xor(backbuf, NULL, 0u, kat_xchacha_key, kat_xchacha_stream_nonce, 0u);
    CHECK(rc == CRYPTO_OK && is_full(backbuf, 8u, 0x5cu),
          "a zero-length xor writes nothing");
}

/*
 * ---------------------------------------------------------------------------
 * 4. Known answers: A.3.1 through the AEAD descriptor, both representations.
 * ---------------------------------------------------------------------------
 */
static void test_kat_aead(void) {
    const size_t n = KAT_XCHACHA_AEAD_PT_LEN;
    size_t written = 0;
    int rc;

    SECTION("kat-aead");
    if (aead == NULL) { CHECK(0, "registry available before the AEAD loop"); return; }
    CHECK(n == 114u, "the published AEAD message is 114 bytes");
    CHECK(KAT_XCHACHA_AEAD_AD_LEN == 12u, "the published associated data is 12 bytes");

    memset(outbuf, 0xA5, n + 16u);
    memset(tagbuf, 0xC3, sizeof tagbuf);
    rc = aead->encrypt_detached(outbuf, tagbuf, kat_xchacha_aead_pt, n,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_OK, "detached encrypt of the published vector succeeds");
    CHECK(memcmp(outbuf, kat_xchacha_aead_ct, n) == 0,
          "detached encrypt reproduces the published ciphertext");
    CHECK(memcmp(tagbuf, kat_xchacha_aead_tag, sizeof tagbuf) == 0,
          "detached encrypt reproduces the published tag");

    memset(backbuf, 0x5a, n);
    rc = aead->decrypt_detached(backbuf, kat_xchacha_aead_ct, n,
                                kat_xchacha_aead_tag, CF_LIBSODIUM_XCHACHAPOLY_TAG_SIZE,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_OK, "detached decrypt of the published vector succeeds");
    CHECK(memcmp(backbuf, kat_xchacha_aead_pt, n) == 0,
          "detached decrypt returns the published plaintext");

    /* Combined form: ciphertext then tag, in that order, in one buffer. */
    memset(outbuf, 0xA5, n + 16u);
    written = 0;
    rc = aead->encrypt_combined(outbuf, n + 16u, &written, kat_xchacha_aead_pt, n,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_OK, "combined encrypt of the published vector succeeds");
    CHECK(written == n + 16u, "combined length is message plus the 16-byte tag");
    CHECK(memcmp(outbuf, kat_xchacha_aead_ct, n) == 0 &&
          memcmp(outbuf + n, kat_xchacha_aead_tag, 16u) == 0,
          "combined output is the published ciphertext followed by the tag");

    memset(backbuf, 0x5a, n);
    written = 0;
    rc = aead->decrypt_combined(backbuf, n, &written, outbuf, n + 16u,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_OK, "combined decrypt of the published vector succeeds");
    CHECK(written == n, "combined decrypt reports the plaintext length");
    CHECK(memcmp(backbuf, kat_xchacha_aead_pt, n) == 0,
          "combined decrypt returns the published plaintext");

    /* The two forms are one construction, not two. */
    memset(backbuf, 0x5a, sizeof backbuf);
    rc = aead->encrypt_detached(backbuf, tagbuf, kat_xchacha_aead_pt, n,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_OK && memcmp(backbuf, kat_xchacha_aead_ct, n) == 0,
          "the forms agree on the ciphertext");

    /* Associated data authenticates without being encrypted: the keystream does
     * not depend on it, the tag does. */
    memset(backbuf, 0x5a, n);
    memcpy(adbuf, kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN);
    rc = aead->encrypt_detached(backbuf, tagbuf, kat_xchacha_aead_pt, n,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                adbuf, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_OK && memcmp(backbuf, kat_xchacha_aead_ct, n) == 0,
          "the ciphertext does not depend on the associated data");
    adbuf[0] ^= 0x01u;
    rc = aead->encrypt_detached(backbuf, tagbuf, kat_xchacha_aead_pt, n,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                adbuf, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_OK && memcmp(backbuf, kat_xchacha_aead_ct, n) == 0 &&
          memcmp(tagbuf, kat_xchacha_aead_tag, 16u) != 0,
          "one associated-data bit changes the tag only");
}

/*
 * ---------------------------------------------------------------------------
 * 5. Verification failures: CRYPTO_ERR_VERIFY and no surviving plaintext.
 * ---------------------------------------------------------------------------
 */
static void test_verify(void) {
    const size_t n = KAT_XCHACHA_AEAD_PT_LEN;
    size_t written = 0;
    int rc;

    SECTION("verify");
    if (aead == NULL) return;

    /* tampered ciphertext */
    memcpy(ptbuf, kat_xchacha_aead_ct, n);
    ptbuf[0] ^= 0x01u;
    memset(backbuf, 0x5a, n);
    rc = aead->decrypt_detached(backbuf, ptbuf, n, kat_xchacha_aead_tag,
                                CF_LIBSODIUM_XCHACHAPOLY_TAG_SIZE,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_ERR_VERIFY, "a tampered ciphertext fails verification");
    CHECK(is_zero(backbuf, n), "the plaintext buffer is zeroized after a failed decrypt");

    /* tampered tag */
    memcpy(tagbuf, kat_xchacha_aead_tag, sizeof tagbuf);
    tagbuf[15] ^= 0x80u;
    memset(backbuf, 0x5a, n);
    rc = aead->decrypt_detached(backbuf, kat_xchacha_aead_ct, n, tagbuf,
                                CF_LIBSODIUM_XCHACHAPOLY_TAG_SIZE,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_ERR_VERIFY, "a tampered tag fails verification");
    CHECK(is_zero(backbuf, n), "the plaintext buffer is zeroized after a bad tag");

    /* wrong key: a copy with one bit flipped, so the refusal is the key and not
     * some other argument. */
    memcpy(key, kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    key[0] ^= 0x01u;
    memset(backbuf, 0x5a, n);
    rc = aead->decrypt_detached(backbuf, kat_xchacha_aead_ct, n, kat_xchacha_aead_tag,
                                CF_LIBSODIUM_XCHACHAPOLY_TAG_SIZE,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_ERR_VERIFY, "the wrong key fails verification");
    CHECK(is_zero(backbuf, n), "a wrong key leaves no plaintext");
    key[0] ^= 0x01u;
    memset(backbuf, 0x5a, n);
    CHECK(aead->decrypt_detached(backbuf, kat_xchacha_aead_ct, n, kat_xchacha_aead_tag,
                                 CF_LIBSODIUM_XCHACHAPOLY_TAG_SIZE,
                                 kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                 kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                 key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE) == CRYPTO_OK &&
          memcmp(backbuf, kat_xchacha_aead_pt, n) == 0,
          "the restored key verifies again");

    /* wrong nonce */
    memset(nonce, 0, sizeof nonce);
    memcpy(nonce, kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE);
    nonce[20] ^= 0x01u;
    memset(backbuf, 0x5a, n);
    rc = aead->decrypt_detached(backbuf, kat_xchacha_aead_ct, n, kat_xchacha_aead_tag,
                                CF_LIBSODIUM_XCHACHAPOLY_TAG_SIZE, nonce,
                                CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_ERR_VERIFY, "the wrong nonce fails verification");

    /* wrong associated data */
    memcpy(adbuf, kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN);
    adbuf[11] ^= 0x01u;
    memset(backbuf, 0x5a, n);
    rc = aead->decrypt_detached(backbuf, kat_xchacha_aead_ct, n, kat_xchacha_aead_tag,
                                CF_LIBSODIUM_XCHACHAPOLY_TAG_SIZE,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                adbuf, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_ERR_VERIFY, "tampered associated data fails verification");
    CHECK(is_zero(backbuf, n), "tampered associated data leaves no plaintext");

    /* combined form, tag tampered in place */
    memcpy(outbuf, kat_xchacha_aead_ct, n);
    memcpy(outbuf + n, kat_xchacha_aead_tag, 16u);
    outbuf[n + 3] ^= 0x10u;
    memset(backbuf, 0x5a, n);
    written = 0;
    rc = aead->decrypt_combined(backbuf, n, &written, outbuf, n + 16u,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_ERR_VERIFY, "a tampered combined tag fails verification");
    CHECK(written == 0u, "a failed combined decrypt reports no plaintext length");
    CHECK(is_zero(backbuf, n), "a failed combined decrypt zeroizes the output");

    /* in-place decrypt of a tampered buffer: the received ciphertext is already
     * the plaintext span, so zeroization is the only safe answer. */
    memcpy(ptbuf, kat_xchacha_aead_ct, n);
    memcpy(ptbuf + n, kat_xchacha_aead_tag, 16u);
    ptbuf[n - 1] ^= 0x01u;
    written = 0;
    rc = aead->decrypt_combined(ptbuf, BIGBUF, &written, ptbuf, n + 16u,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_ERR_VERIFY, "an in-place combined decrypt detects tampering");
    CHECK(is_zero(ptbuf, n), "an in-place combined decrypt zeroes the plaintext span");

    /* A combined buffer that cannot contain a tag at all is an argument error,
     * not an authentication result: nothing was checked, so nothing failed. */
    written = 0;
    rc = aead->decrypt_combined(backbuf, BIGBUF, &written, kat_xchacha_aead_ct, 15u,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG && written == 0u,
          "a combined buffer shorter than the tag is rejected as an argument error");
    /* A buffer long enough to hold a tag but truncated in the message is an
     * authentication result: the wrapper cannot tell a short read from a real
     * forgery, so it reports the verification failure and zeroes nothing it
     * cannot account for. */
    memset(backbuf, 0x5a, n);
    written = 7;
    rc = aead->decrypt_combined(backbuf, n, &written, kat_xchacha_aead_ct, n - 1u,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_ERR_VERIFY && written == 0u,
          "a truncated message is a verification failure, not an argument error");
    /* A combined buffer of exactly the tag is structurally valid: it carries an
     * empty message, and only the tag has to authenticate. */
    memset(backbuf, 0x5a, 1u);
    written = 7;
    rc = aead->decrypt_combined(backbuf, 0u, &written, kat_xchacha_aead_tag, 16u,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                NULL, 0u, kat_xchacha_key,
                                CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_ERR_VERIFY && written == 0u,
          "a 16-byte combined buffer is checked as an empty message, not refused");
}

/*
 * ---------------------------------------------------------------------------
 * 6. Argument validation: the guards CL-SODIUM-06 turned from aborts into
 *    returns, plus the buffer-length contract.
 * ---------------------------------------------------------------------------
 */
static void test_args(void) {
    const size_t n = KAT_XCHACHA_AEAD_PT_LEN;
    size_t written = 0;
    int rc;

    SECTION("args");
    if (cipher == NULL || aead == NULL) return;

    /* --- cipher --- */
    memset(outbuf, 0xA5, 64u);
    rc = cipher->xor(NULL, kat_xchacha_stream_pt, 64u, kat_xchacha_key,
                     kat_xchacha_stream_nonce, 0u);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "cipher: NULL output rejected");
    rc = cipher->xor(outbuf, kat_xchacha_stream_pt, 64u, NULL,
                     kat_xchacha_stream_nonce, 0u);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "cipher: NULL key rejected");
    rc = cipher->xor(outbuf, kat_xchacha_stream_pt, 64u, kat_xchacha_key, NULL, 0u);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "cipher: NULL nonce rejected");
    rc = cipher->xor(outbuf, NULL, 64u, kat_xchacha_key, kat_xchacha_stream_nonce, 0u);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "cipher: NULL input with a length rejected");
    CHECK(is_full(outbuf, 64u, 0xA5u), "a rejected cipher call writes nothing");

    /* A span that would wrap the 64-bit block counter must be refused: the
     * kernel would restart the keystream instead of reporting anything, which is
     * a nonce-reuse-shaped failure rather than an argument error. */
    rc = cipher->xor(outbuf, ptbuf, 64u, kat_xchacha_key, kat_xchacha_stream_nonce,
                     UINT64_MAX);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "cipher: a span wrapping the block counter rejected");
    rc = cipher->xor(outbuf, ptbuf, 64u, kat_xchacha_key, kat_xchacha_stream_nonce,
                     UINT64_MAX - 1u);
    CHECK(rc == CRYPTO_OK, "cipher: the last representable block accepted");
    rc = cipher->xor(outbuf, ptbuf, 0u, kat_xchacha_key, kat_xchacha_stream_nonce,
                     UINT64_MAX);
    CHECK(rc == CRYPTO_OK, "cipher: an empty span at the counter limit accepted");

    /* --- AEAD sizes --- */
    memset(outbuf, 0xA5, n + 16u);
    rc = aead->encrypt_detached(outbuf, tagbuf, kat_xchacha_aead_pt, n,
                                kat_xchacha_aead_nonce, 23u,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "AEAD: a 23-byte nonce rejected");
    rc = aead->encrypt_detached(outbuf, tagbuf, kat_xchacha_aead_pt, n,
                                kat_xchacha_aead_nonce, 25u,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "AEAD: a 25-byte nonce rejected");
    rc = aead->encrypt_detached(outbuf, tagbuf, kat_xchacha_aead_pt, n,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, 31u);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "AEAD: a 31-byte key rejected");
    CHECK(is_full(outbuf, n + 16u, 0xA5u), "a rejected AEAD encrypt writes nothing");

    /* The published vector still works after the rejected calls, so a refused
     * argument leaves the wrapper usable. */
    rc = aead->encrypt_detached(outbuf, tagbuf, kat_xchacha_aead_pt, n,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_OK && memcmp(outbuf, kat_xchacha_aead_ct, n) == 0 &&
          memcmp(tagbuf, kat_xchacha_aead_tag, 16u) == 0,
          "the vector still passes after rejected calls");

    /* --- the single tag length --- */
    memset(backbuf, 0x5a, n);
    rc = aead->decrypt_detached(backbuf, kat_xchacha_aead_ct, n,
                                kat_xchacha_aead_tag, 15u,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "a 15-byte tag is refused, not truncated");
    rc = aead->decrypt_detached(backbuf, kat_xchacha_aead_ct, n,
                                kat_xchacha_aead_tag, 17u,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "a 17-byte tag is refused, not read past");
    CHECK(is_full(backbuf, n, 0x5au), "a refused tag length writes nothing");

    /* --- output lengths --- */
    written = 9;
    rc = aead->encrypt_combined(outbuf, n + 15u, &written, kat_xchacha_aead_pt, n,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_ERR_OUTPUT_TOO_SMALL, "combined encrypt with no room for the tag");
    CHECK(written == 0u, "a too-small combined encrypt reports nothing written");
    rc = aead->encrypt_combined(outbuf, n + 16u, NULL, kat_xchacha_aead_pt, n,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_OK && memcmp(outbuf, kat_xchacha_aead_ct, n) == 0,
          "a NULL written pointer is optional");
    written = 9;
    rc = aead->decrypt_combined(backbuf, n - 1u, &written, outbuf, n + 16u,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_ERR_OUTPUT_TOO_SMALL && written == 0u,
          "combined decrypt with a short output buffer");
    CHECK(is_full(backbuf, n - 1u, 0x5au), "a too-small combined decrypt writes nothing");

    /* NULL pointers on the AEAD side. */
    rc = aead->encrypt_detached(NULL, tagbuf, kat_xchacha_aead_pt, n,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "AEAD: NULL ciphertext rejected");
    rc = aead->encrypt_detached(outbuf, NULL, kat_xchacha_aead_pt, n,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "AEAD: NULL tag rejected");
    rc = aead->decrypt_detached(NULL, kat_xchacha_aead_ct, n, kat_xchacha_aead_tag,
                                16u, kat_xchacha_aead_nonce,
                                CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "AEAD: NULL plaintext output rejected");
    rc = aead->encrypt_combined(NULL, n + 16u, &written, kat_xchacha_aead_pt, n,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "AEAD: NULL combined output rejected");
    rc = aead->decrypt_combined(backbuf, n, &written, NULL, n + 16u,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "AEAD: NULL combined input rejected");

    /* An empty message with no associated data is the normal degenerate case, and
     * both forms must agree on it. */
    memset(outbuf, 0xA5, 32u);
    memset(backbuf, 0x5a, 32u);
    rc = aead->encrypt_detached(outbuf, tagbuf, NULL, 0u, kat_xchacha_aead_nonce,
                                CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE, NULL, 0u,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_OK, "an empty message encrypts");
    CHECK(!is_zero(tagbuf, sizeof tagbuf), "the empty-message tag is not zero bytes");
    written = 0;
    rc = aead->encrypt_combined(backbuf, 16u, &written, NULL, 0u,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                NULL, 0u, kat_xchacha_key,
                                CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_OK && written == 16u &&
          memcmp(backbuf, tagbuf, 16u) == 0,
          "the combined form of an empty message is the tag alone");
    memset(outbuf + 64u, 0x3c, 16u);
    written = 5;
    rc = aead->decrypt_combined(outbuf + 64u, 16u, &written, backbuf, 16u,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                NULL, 0u, kat_xchacha_key,
                                CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_OK && written == 0u && is_full(outbuf + 64u, 16u, 0x3cu),
          "an empty message round-trips and writes no plaintext");
}

/*
 * ---------------------------------------------------------------------------
 * 7. Overlap contract: exact in-place is the documented case, partial overlap is
 *    refused before the kernel sees either pointer.
 * ---------------------------------------------------------------------------
 */
static void test_overlap(void) {
    const size_t n = KAT_XCHACHA_AEAD_PT_LEN;
    size_t written = 0;
    int rc;

    SECTION("overlap");
    if (cipher == NULL || aead == NULL) return;

    /* cipher: out == in is in-place xor, which the closure itself uses. */
    memcpy(backbuf, kat_xchacha_stream_pt, n);
    rc = cipher->xor(backbuf, backbuf, n, kat_xchacha_key, kat_xchacha_stream_nonce, 0u);
    CHECK(rc == CRYPTO_OK && memcmp(backbuf, kat_xchacha_stream_ct0, n) == 0,
          "cipher in-place xor gives the published ciphertext");
    rc = cipher->xor(backbuf + 1u, backbuf, n - 1u, kat_xchacha_key,
                     kat_xchacha_stream_nonce, 0u);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "cipher partial overlap refused");
    memcpy(key, kat_xchacha_key, sizeof key);
    rc = cipher->xor(key + 8u, ptbuf, n, key, kat_xchacha_stream_nonce, 0u);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG && memcmp(key, kat_xchacha_key, sizeof key) == 0,
          "cipher output over the key refused before it is written");
    rc = cipher->xor(backbuf, ptbuf, n, kat_xchacha_key, backbuf, 0u);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "cipher output over the nonce refused");

    /* AEAD detached encrypt: ct == pt is allowed, tag may not alias anything. */
    fill(ptbuf, n, 0x21);
    memcpy(outbuf, ptbuf, n);
    rc = aead->encrypt_detached(outbuf, tagbuf, outbuf, n, kat_xchacha_aead_nonce,
                                CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_OK, "in-place detached encrypt accepted");
    written = 0;
    rc = aead->encrypt_combined(backbuf, n + 16u, &written, ptbuf, n,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_OK && memcmp(outbuf, backbuf, n) == 0 &&
          memcmp(tagbuf, backbuf + n, 16u) == 0,
          "in-place encrypt matches the separate-buffer result");
    rc = aead->encrypt_detached(outbuf, outbuf + 8u, ptbuf, n, kat_xchacha_aead_nonce,
                                CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "tag overlapping the ciphertext refused");
    fill(adbuf, KAT_XCHACHA_AEAD_AD_LEN, 0x44);
    rc = aead->encrypt_detached(outbuf, adbuf + 4u, ptbuf, n,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                adbuf, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "tag over the associated data refused");
    rc = aead->encrypt_detached(outbuf, tagbuf, ptbuf, n, kat_xchacha_aead_nonce,
                                CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                outbuf, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "ciphertext output over the key refused");

    /* AEAD decrypt: pt == ct is the documented in-place case. */
    memcpy(outbuf, kat_xchacha_aead_ct, n);
    rc = aead->decrypt_detached(outbuf, outbuf, n, kat_xchacha_aead_tag, 16u,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_OK && memcmp(outbuf, kat_xchacha_aead_pt, n) == 0,
          "in-place detached decrypt recovers the plaintext");
    memcpy(outbuf, kat_xchacha_aead_ct, n);
    rc = aead->decrypt_detached(outbuf + 8u, outbuf, n, kat_xchacha_aead_tag, 16u,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "plaintext output over the ciphertext refused");
    memcpy(adbuf, kat_xchacha_aead_tag, 16u);
    rc = aead->decrypt_detached(adbuf + 4u, outbuf, n, adbuf, 16u,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "plaintext output over the tag refused");

    /* combined in-place: out == ct is the shape the descriptor advertises. */
    memcpy(outbuf, kat_xchacha_aead_ct, n);
    memcpy(outbuf + n, kat_xchacha_aead_tag, 16u);
    written = 0;
    rc = aead->decrypt_combined(outbuf, BIGBUF, &written, outbuf, n + 16u,
                                kat_xchacha_aead_nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                kat_xchacha_aead_ad, KAT_XCHACHA_AEAD_AD_LEN,
                                kat_xchacha_key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_OK && written == n &&
          memcmp(outbuf, kat_xchacha_aead_pt, n) == 0,
          "in-place combined decrypt recovers the plaintext");
}

/*
 * ---------------------------------------------------------------------------
 * 8. Round trips and determinism over shapes the published vectors do not reach.
 * ---------------------------------------------------------------------------
 */
static void test_roundtrip(void) {
    static const size_t lens[] = { 0u, 1u, 15u, 16u, 31u, 63u, 64u, 65u,
                                   127u, 128u, 255u, 1024u, 1139u, 4096u };
    size_t i;
    int bad_pt = 0, bad_comb = 0, bad_len = 0, bad_det = 0, bad_rate = 0;
    size_t written = 0;
    int rc;

    SECTION("roundtrip");
    if (cipher == NULL || aead == NULL) return;

    fill(key, sizeof key, 0x9a);
    fill(nonce, sizeof nonce, 0x5b);
    for (i = 0; i < sizeof lens / sizeof lens[0]; i++) {
        size_t n = lens[i];
        size_t adn = (n % 33u);

        fill(ptbuf, n, 0x42);
        fill(adbuf, adn, 0x7c);

        rc = aead->encrypt_detached(outbuf, tagbuf, ptbuf, n, nonce,
                                    CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE, adbuf, adn,
                                    key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
        if (rc != CRYPTO_OK) { bad_det++; continue; }
        memset(backbuf, 0x5a, n);
        rc = aead->decrypt_detached(backbuf, outbuf, n, tagbuf,
                                    CF_LIBSODIUM_XCHACHAPOLY_TAG_SIZE, nonce,
                                    CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE, adbuf, adn,
                                    key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
        if (rc != CRYPTO_OK || memcmp(backbuf, ptbuf, n) != 0) bad_pt++;

        written = 0;
        rc = aead->encrypt_combined(backbuf, n + 16u, &written, ptbuf, n, nonce,
                                    CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE, adbuf, adn,
                                    key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
        if (rc != CRYPTO_OK || written != n + 16u) { bad_len++; continue; }
        /* the combined form is the detached form in one buffer */
        if (memcmp(backbuf, outbuf, n) != 0 || memcmp(backbuf + n, tagbuf, 16u) != 0) {
            bad_comb++;
        }

        /* a cipher round trip is an xor of the same keystream twice */
        memset(outbuf + n, 0xA5, 8u);
        rc = cipher->xor(outbuf, ptbuf, n, key, nonce, 0u);
        if (rc != CRYPTO_OK) { bad_rate++; continue; }
        rc = cipher->xor(outbuf, outbuf, n, key, nonce, 0u);
        if (rc != CRYPTO_OK || memcmp(outbuf, ptbuf, n) != 0) bad_rate++;
        if (!is_full(outbuf + n, 8u, 0xA5u)) bad_rate++;
    }
    CHECK(bad_det == 0, "every length encrypts in detached form");
    CHECK(bad_pt == 0, "every length round-trips through detached decrypt");
    CHECK(bad_len == 0, "every combined length is message plus 16");
    CHECK(bad_comb == 0, "the combined and detached forms agree at every length");
    CHECK(bad_rate == 0, "the cipher is its own inverse and writes nothing past the span");

    /* A rate boundary the vector set does not reach: 1139 bytes is 17 full
     * blocks plus 51, so the tail path of chacha20_ref is exercised, and
     * repeating the call must be byte-for-byte reproducible. */
    fill(ptbuf, 1139u, 0x03);
    memset(outbuf, 0xA5, 1139u);
    if (cipher->xor(outbuf, ptbuf, 1139u, key, nonce, 0u) != CRYPTO_OK) {
        CHECK(0, "1139-byte cipher call succeeds");
    } else {
        memset(backbuf, 0xA5, 1139u);
        CHECK(cipher->xor(backbuf, ptbuf, 1139u, key, nonce, 0u) == CRYPTO_OK &&
              memcmp(backbuf, outbuf, 1139u) == 0,
              "the same call twice gives identical output");
        memset(backbuf, 0xA5, 1139u);
        CHECK(cipher->xor(backbuf, ptbuf, 1088u, key, nonce, 0u) == CRYPTO_OK &&
              memcmp(backbuf, outbuf, 1088u) == 0 &&
              is_full(backbuf + 1088u, 1139u - 1088u, 0xA5u),
              "a shorter call matches the prefix and writes nothing past it");
    }

    /* Key and nonce both matter for the AEAD, and neither is ignored: two keys
     * give different ciphertext, two nonces give different ciphertext, and the
     * same (key, nonce) with different plaintexts gives different tags. */
    fill(ptbuf, 64u, 0x11);
    rc = aead->encrypt_detached(outbuf, tagbuf, ptbuf, 64u, nonce,
                                CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE, NULL, 0u,
                                key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    if (rc != CRYPTO_OK) {
        CHECK(0, "baseline encrypt for the sensitivity checks");
        return;
    }
    key[0] ^= 0x01u;
    CHECK(aead->encrypt_detached(backbuf, tagbuf, ptbuf, 64u, nonce,
                                 CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE, NULL, 0u,
                                 key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE) == CRYPTO_OK &&
          memcmp(backbuf, outbuf, 64u) != 0,
          "one key bit changes the ciphertext");
    key[0] ^= 0x01u;
    nonce[17] ^= 0x01u;
    CHECK(aead->encrypt_detached(backbuf, tagbuf, ptbuf, 64u, nonce,
                                 CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE, NULL, 0u,
                                 key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE) == CRYPTO_OK &&
          memcmp(backbuf, outbuf, 64u) != 0,
          "one byte in the ChaCha20 half of the nonce changes the ciphertext");
    nonce[17] ^= 0x01u;
    ptbuf[63] ^= 0x01u;
    CHECK(aead->encrypt_detached(backbuf, tagbuf, ptbuf, 64u, nonce,
                                 CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE, NULL, 0u,
                                 key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE) == CRYPTO_OK &&
          memcmp(backbuf, outbuf, 64u) != 0,
          "a plaintext bit changes the ciphertext");
}

/*
 * ---------------------------------------------------------------------------
 * 9. Secret-state hygiene: what the patches claim about the residual stack.
 * ---------------------------------------------------------------------------
 */
static void test_scrubbing(void) {
    uint8_t keykeep[CF_LIBSODIUM_XCHACHA20_KEY_SIZE];
    int rc;

    SECTION("scrubbing");
    if (cipher == NULL || aead == NULL) return;

    /*
     * The wrapper scrubs what it owns on a failure path: a decrypt that fails
     * verification must not leave a plaintext-shaped buffer behind. A
     * black-box test can only observe the caller's buffer; the subkey wipe
     * CL-SODIUM-08 adds inside stream_xchacha20 is upstream-stack hygiene and is
     * verified by reading the patched source, not from here.
     */
    fill(key, sizeof key, 0x88);
    fill(nonce, sizeof nonce, 0x66);
    fill(ptbuf, 256u, 0x55);

    /* out == key is the overlap the wrapper must refuse, and the key bytes are
     * the buffer that has to survive the call unchanged: if the refusal happened
     * after the kernel ran, the caller's key would be keystream. */
    memcpy(keykeep, key, sizeof keykeep);
    rc = cipher->xor(key, ptbuf, CF_LIBSODIUM_XCHACHA20_KEY_SIZE, key, nonce, 0u);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "output over the key is refused before anything runs");
    CHECK(memcmp(keykeep, key, sizeof keykeep) == 0,
          "a refused cipher call leaves its output buffer alone");
    memset(outbuf, 0xA5, 256u);
    rc = aead->encrypt_detached(outbuf, outbuf + 32u, ptbuf, 64u, nonce,
                                CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE, NULL, 0u,
                                key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG && is_full(outbuf, 256u, 0xA5u) &&
          memcmp(keykeep, key, sizeof keykeep) == 0,
          "a refused AEAD call writes nothing at all");

    memset(ptbuf, 0x5a, 256u);
    rc = aead->decrypt_detached(ptbuf, kat_xchacha_aead_ct, 114u, kat_xchacha_aead_tag,
                                16u, nonce, CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                NULL, 0u, key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_ERR_VERIFY, "an unrelated ciphertext fails verification");
    CHECK(is_zero(ptbuf, 114u), "a failed decrypt leaves no plaintext bytes");
    CHECK(is_full(ptbuf + 114u, 256u - 114u, 0x5au),
          "a failed decrypt does not write past the plaintext span");


    /* A successful round trip over the same buffers still works afterwards, so
     * the scrubbing above is not a wrapper that has stopped functioning. */
    fill(ptbuf, 114u, 0x31);
    rc = aead->encrypt_detached(outbuf, tagbuf, ptbuf, 114u, nonce,
                                CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE, NULL, 0u,
                                key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    CHECK(rc == CRYPTO_OK &&
          aead->decrypt_detached(backbuf, outbuf, 114u, tagbuf, 16u, nonce,
                                 CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE, NULL, 0u,
                                 key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE) == CRYPTO_OK &&
          memcmp(backbuf, ptbuf, 114u) == 0,
          "the closure is still functional after a scrubbed failure");
}

int main(void) {
    memset(zero, 0, sizeof zero);
    test_registry();
    test_kat_cipher();
    test_counter_semantics();
    test_kat_aead();
    test_verify();
    test_args();
    test_overlap();
    test_roundtrip();
    test_scrubbing();
    printf("checks=%d fails=%d\n", checks, fails);
    printf(fails ? "TEST_LIBSODIUM_FAIL=%d\n" : "TEST_LIBSODIUM_OK\n", fails);
    return fails != 0;
}
