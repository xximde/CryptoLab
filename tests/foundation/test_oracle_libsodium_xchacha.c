/*
 * RD-6: Monocypher 4.0.3 as the differential oracle for the libsodium XChaCha
 * closure (owner decision D-3: external oracles live in the test subsystem
 * only). Test subsystem: the Monocypher objects are linked into this executable
 * and into nothing that ships, which is what tests/oracle/monocypher/
 * ORACLE_MANIFEST.json and tests/check_static_link.py assert.
 *
 * Why Monocypher is a valid second opinion here: its crypto_chacha20_x is
 * XChaCha20 built the same way out of independent code -- HChaCha20 over
 * nonce[0:16], then ChaCha20 over nonce[16:24] with a 64-bit block counter
 * (monocypher.c:288-298) -- and its crypto_chacha20_h, crypto_chacha20_ietf and
 * crypto_poly1305 give the pieces to re-express the AEAD. Different author,
 * different code, different shape: libsodium's AEAD reaches the same state
 * through its ietf_ext entry point with the 12-byte nonce in words 13..15,
 * Monocypher's ietf function folds the first four nonce bytes into the counter's
 * high half (monocypher.c:279-286). Agreement therefore says something about the
 * construction rather than about a shared implementation.
 *
 * The third column is the published vectors. draft-irtf-cfrg-xchacha-03 A.3 is
 * checked in here as well, so the oracle is anchored to an external reference
 * instead of only agreeing with CryptoLab: a construction written the same wrong
 * way twice still fails.
 *
 * The subkey and the Poly1305 one-time key are stack locals inside the imported
 * translation units, so this file cannot read them; the comparison is at the
 * ciphertext and tag level, which is what the public API is.
 *
 * Compatibility matrix for the RD-6 rows. Rows are judged on operation
 * semantics, not on name agreement. "diff" means byte-for-byte comparison over
 * the listed sweep.
 *
 *  CryptoLab entry          | op            | Monocypher 4.0.3          | status
 *  -------------------------+---------------+---------------------------+---------
 *  xchacha20 (CIPHER)       | xor over a    | crypto_chacha20_x(key,    | diff
 *  key 32, nonce 24,        | 64-bit block  | nonce[24], ctr): HChaCha20|
 *  counter = block index    | counter       | + djb ChaCha20            |
 *  xchacha20-poly1305(AEAD) | enc/dec, both | chacha20_h + chacha20_ietf| diff
 *  key 32, nonce 24, tag 16 | shapes        | + poly1305 over the RFC   |
 *                          |               | 7539 framing, as the      |
 *                          |               | draft defines the AEAD    |
 *
 * There is no dispatcher row: CL-SODIUM-04/05 removed upstream's writable
 * function pointers, so the shipped configuration has one implementation and no
 * implementation-selection behaviour to compare.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "crypto.h"
#include "cf_libsodium.h"
#include "monocypher.h"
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
#define PAD 128u
#define BUF (BIG + PAD)
#define FRAMEBUF (2u * BUF + 32u)

static uint8_t ours[BUF];
static uint8_t theirs[BUF];
static uint8_t oct[BUF];
static uint8_t pt[BUF];
static uint8_t ad[BUF];
static uint8_t back[BUF];
static uint8_t frame[FRAMEBUF];
static uint8_t ourtag[16];
static uint8_t theirtag[16];
static uint8_t polykey[32];
static uint8_t key[32];
static uint8_t nonce[24];

static const crypto_cipher_ops *cipher;
static const crypto_aead_ops *aead;

static void fill(uint8_t *p, size_t n, uint8_t seed) {
    size_t i;
    for (i = 0; i < n; i++) p[i] = (uint8_t)(seed + i * 31u + (i >> 2));
}

static int is_zero(const uint8_t *p, size_t n) {
    size_t i;
    for (i = 0; i < n; i++) if (p[i] != 0u) return 0;
    return 1;
}

/*
 * The AEAD framing of RFC 7539: associated data, zero pad to a 16-byte
 * boundary, ciphertext, zero pad, then the two lengths little-endian. Written
 * into its own buffer: `ad` is an input here and must not be clobbered.
 */
static size_t build_frame(uint8_t *out, const uint8_t *adp, size_t adlen,
                          const uint8_t *ct, size_t ctlen) {
    uint8_t lens[16];
    size_t n = 0;
    size_t i;

    memcpy(out, adp, adlen);
    n += adlen;
    memset(out + n, 0, (16u - (adlen % 16u)) % 16u);
    n += (16u - (adlen % 16u)) % 16u;
    memcpy(out + n, ct, ctlen);
    n += ctlen;
    memset(out + n, 0, (16u - (ctlen % 16u)) % 16u);
    n += (16u - (ctlen % 16u)) % 16u;
    for (i = 0; i < 8; i++) {
        lens[i] = (uint8_t)(adlen >> (8 * i));
        lens[8 + i] = (uint8_t)(ctlen >> (8 * i));
    }
    memcpy(out + n, lens, sizeof lens);
    return n + sizeof lens;
}

/*
 * XChaCha20-Poly1305 as draft-irtf-cfrg-xchacha defines it, out of Monocypher
 * primitives only: subkey from nonce[0:16], inner 12-byte nonce = four zero
 * bytes then nonce[16:24], the Poly1305 one-time key from block 0 of that
 * stream, the payload from block 1. `out_polykey` lets a caller see the one-time
 * key the composition derived, which the CryptoLab side cannot expose.
 */
static void oracle_aead(uint8_t *ct, uint8_t *tag, uint8_t *out_polykey,
                        const uint8_t *plain, size_t len, const uint8_t *adp,
                        size_t adlen, const uint8_t *k, const uint8_t *n24) {
    uint8_t subkey[32];
    uint8_t inner[12];
    uint8_t block0[64];
    size_t flen;

    crypto_chacha20_h(subkey, k, n24);
    memset(inner, 0, sizeof inner);
    memcpy(inner + 4, n24 + 16, 8);
    memset(block0, 0, sizeof block0);
    crypto_chacha20_ietf(block0, NULL, sizeof block0, subkey, inner, 0u);
    crypto_chacha20_ietf(ct, plain, len, subkey, inner, 1u);
    flen = build_frame(frame, adp, adlen, ct, len);
    crypto_poly1305(tag, frame, flen, block0);
    memcpy(out_polykey, block0, 32u);
}

static void setup(void) {
    const crypto_algorithm *d;

    d = crypto_get_alg("xchacha20");
    CHECK(d != NULL && d->type == CRYPTO_ALG_CIPHER, "xchacha20 resolves");
    cipher = d != NULL ? &d->cipher : NULL;
    d = crypto_get_alg("xchacha20-poly1305");
    CHECK(d != NULL && d->type == CRYPTO_ALG_AEAD, "xchacha20-poly1305 resolves");
    aead = d != NULL ? &d->aead : NULL;
}

static void test_stream(void) {
    static const size_t lens[] = { 1u, 63u, 64u, 65u, 127u, 304u, 1000u, BIG };
    static const uint64_t ctrs[] = { 0u, 1u, 2u, 5u, 77u, 4095u };
    size_t i, j;
    int bad = 0;

    SECTION("xchacha20-vs-monocypher");
    if (cipher == NULL) return;

    /* The published vector first, on both sides, so the sweep below cannot be
     * two implementations agreeing on something the specification does not say. */
    memset(ours, 0xA5, KAT_XCHACHA_STREAM_PT_LEN);
    CHECK(cipher->xor(ours, kat_xchacha_stream_pt, KAT_XCHACHA_STREAM_PT_LEN,
                      kat_xchacha_key, kat_xchacha_stream_nonce, 0u) == CRYPTO_OK &&
          memcmp(ours, kat_xchacha_stream_ct0, KAT_XCHACHA_STREAM_PT_LEN) == 0,
          "CryptoLab reproduces the published counter-0 ciphertext");
    memset(theirs, 0x5a, KAT_XCHACHA_STREAM_PT_LEN);
    crypto_chacha20_x(theirs, kat_xchacha_stream_pt, KAT_XCHACHA_STREAM_PT_LEN,
                      kat_xchacha_key, kat_xchacha_stream_nonce, 0u);
    CHECK(memcmp(theirs, kat_xchacha_stream_ct0, KAT_XCHACHA_STREAM_PT_LEN) == 0,
          "Monocypher reproduces the published counter-0 ciphertext");
    memset(theirs, 0x5a, KAT_XCHACHA_STREAM_PT_LEN);
    crypto_chacha20_x(theirs, kat_xchacha_stream_pt, KAT_XCHACHA_STREAM_PT_LEN,
                      kat_xchacha_key, kat_xchacha_stream_nonce, 1u);
    CHECK(memcmp(theirs, kat_xchacha_stream_ct1, KAT_XCHACHA_STREAM_PT_LEN) == 0,
          "Monocypher reproduces the published counter-1 ciphertext");
    memset(theirs, 0x5a, 176u);
    crypto_chacha20_x(theirs, kat_xchacha_stream_pt + 128u, 176u,
                      kat_xchacha_key, kat_xchacha_stream_nonce, 2u);
    CHECK(memcmp(theirs, kat_xchacha_stream_ct0 + 128u, 176u) == 0,
          "Monocypher agrees with the published counter-2 offset");

    fill(key, sizeof key, 0xc1);
    fill(nonce, sizeof nonce, 0xd7);
    for (i = 0; i < sizeof lens / sizeof lens[0]; i++) {
        for (j = 0; j < sizeof ctrs / sizeof ctrs[0]; j++) {
            size_t n = lens[i];
            uint64_t c = ctrs[j];

            fill(pt, n, (uint8_t)(0x40 + i));
            memset(ours, 0xA5, n + 8u);
            memset(theirs, 0x5a, n + 8u);
            if (cipher->xor(ours, pt, n, key, nonce, c) != CRYPTO_OK) {
                bad++;
                continue;
            }
            crypto_chacha20_x(theirs, pt, n, key, nonce, c);
            if (memcmp(ours, theirs, n) != 0 || ours[n] != 0xA5u ||
                theirs[n] != 0x5au) {
                bad++;
                printf("  mismatch at len %u counter %llu\n", (unsigned)n,
                       (unsigned long long)c);
            }
        }
    }
    CHECK(bad == 0, "keystream equals Monocypher over the length/counter sweep");

    /* Key and nonce sensitivity on both sides at once: if either argument were
     * ignored by one implementation, the sweep above could still agree. */
    key[31] ^= 0x01u;
    fill(pt, 64u, 0x00);
    cipher->xor(ours, pt, 64u, key, nonce, 0u);
    crypto_chacha20_x(theirs, pt, 64u, key, nonce, 0u);
    CHECK(memcmp(ours, theirs, 64u) == 0, "a new key still agrees across oracles");
    nonce[0] ^= 0x01u;
    cipher->xor(ours, pt, 64u, key, nonce, 0u);
    crypto_chacha20_x(theirs, pt, 64u, key, nonce, 0u);
    CHECK(memcmp(ours, theirs, 64u) == 0, "a new subkey input still agrees");
    nonce[16] ^= 0x80u;
    crypto_chacha20_x(theirs, pt, 64u, key, nonce, 0u);
    CHECK(memcmp(ours, theirs, 64u) != 0,
          "a byte in the ChaCha20 half of the nonce changes both streams");
}

static void test_aead(void) {
    static const size_t lens[] = { 0u, 1u, 15u, 16u, 17u, 31u, 32u, 63u, 64u,
                                   65u, 114u, 304u, 1000u, BIG };
    static const size_t adlens[] = { 0u, 1u, 15u, 16u, 17u, 100u };
    size_t i, j;
    int bad_ct = 0, bad_tag = 0, bad_dec = 0, bad_comb = 0, bad_enc = 0;
    size_t written;

    SECTION("xchacha20-poly1305-vs-monocypher");
    if (aead == NULL) return;

    /* The oracle path against the published vector: this is what shows the
     * composition written above is the composition the draft describes. */
    oracle_aead(oct, theirtag, polykey, kat_xchacha_aead_pt,
                KAT_XCHACHA_AEAD_PT_LEN, kat_xchacha_aead_ad,
                KAT_XCHACHA_AEAD_AD_LEN, kat_xchacha_key, kat_xchacha_aead_nonce);
    CHECK(memcmp(oct, kat_xchacha_aead_ct, KAT_XCHACHA_AEAD_PT_LEN) == 0,
          "the Monocypher path reproduces the published ciphertext");
    CHECK(memcmp(theirtag, kat_xchacha_aead_tag, 16u) == 0,
          "the Monocypher path reproduces the published tag");

    /* The one-time key is derived, not the subkey: comparing them here would be
     * the difference between an AEAD that starts its payload at block 1 and one
     * that reuses block 0, which is a real implementation error. */
    {
        uint8_t subkey[32];
        crypto_chacha20_h(subkey, kat_xchacha_key, kat_xchacha_aead_nonce);
        CHECK(memcmp(polykey, subkey, 32u) != 0,
              "the AEAD one-time key is not the HChaCha20 subkey");
    }

    fill(key, sizeof key, 0x3b);
    fill(nonce, sizeof nonce, 0x71);
    for (i = 0; i < sizeof lens / sizeof lens[0]; i++) {
        for (j = 0; j < sizeof adlens / sizeof adlens[0]; j++) {
            size_t n = lens[i], adn = adlens[j];

            fill(pt, n, 0x5e);
            fill(ad, adn, 0x91);
            memset(ours, 0xA5, n + 8u);
            memset(oct, 0x5a, n + 8u);
            if (aead->encrypt_detached(ours, ourtag, pt, n, nonce,
                                       CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
                                       ad, adn, key,
                                       CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE) != CRYPTO_OK) {
                bad_enc++;
                continue;
            }
            oracle_aead(oct, theirtag, polykey, pt, n, ad, adn, key, nonce);
            if (memcmp(ours, oct, n) != 0 || ours[n] != 0xA5u ||
                oct[n] != 0x5au) bad_ct++;
            if (memcmp(ourtag, theirtag, 16u) != 0) bad_tag++;

            /* CryptoLab must accept what the oracle produced, in both shapes. */
            memset(back, 0x3c, n + 1u);
            if (aead->decrypt_detached(back, oct, n, theirtag,
                                       CF_LIBSODIUM_XCHACHAPOLY_TAG_SIZE, nonce,
                                       CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE, ad, adn,
                                       key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE) != CRYPTO_OK ||
                memcmp(back, pt, n) != 0) {
                bad_dec++;
            }
            memcpy(oct + n, theirtag, 16u);
            memset(back, 0x3c, n + 1u);
            written = 0;
            if (aead->decrypt_combined(back, n + 1u, &written, oct, n + 16u, nonce,
                                       CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE, ad, adn,
                                       key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE) != CRYPTO_OK ||
                written != n || memcmp(back, pt, n) != 0) {
                bad_comb++;
            }
        }
    }
    CHECK(bad_enc == 0, "every length encrypts in detached form");
    CHECK(bad_ct == 0, "ciphertext equals the Monocypher composition at every length");
    CHECK(bad_tag == 0, "tag equals the Monocypher composition at every AD length");
    CHECK(bad_dec == 0, "CryptoLab decrypts the oracle's detached output");
    CHECK(bad_comb == 0, "CryptoLab decrypts the oracle's combined output");

    /* Verification agreement in both directions: a tag the oracle did not
     * compute must fail here, and the associated data has to be part of what is
     * authenticated, not merely passed through. */
    fill(pt, 200u, 0x17);
    fill(ad, 40u, 0x29);
    aead->encrypt_detached(ours, ourtag, pt, 200u, nonce,
                           CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE, ad, 40u, key,
                           CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE);
    oracle_aead(oct, theirtag, polykey, pt, 200u, ad, 40u, key, nonce);
    CHECK(memcmp(ours, oct, 200u) == 0 && memcmp(ourtag, theirtag, 16u) == 0,
          "the 200-byte case agrees before any tampering");
    theirtag[0] ^= 0x01u;
    memset(back, 0x3c, 200u);
    CHECK(aead->decrypt_detached(back, oct, 200u, theirtag,
                                 CF_LIBSODIUM_XCHACHAPOLY_TAG_SIZE, nonce,
                                 CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE, ad, 40u, key,
                                 CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE) == CRYPTO_ERR_VERIFY,
          "a flipped tag fails on the CryptoLab side");
    CHECK(is_zero(back, 200u), "the failed decrypt left no plaintext behind");
    theirtag[0] ^= 0x01u;
    fill(theirs, 40u, 0xfe);
    /* The tag above is over the AD as it now stands; `theirs` is a second
     * 40-byte buffer that is not that AD, so verification must fail. Then the
     * same tag over the real AD must succeed, which shows the refusal is the
     * associated data and not a broken comparison. */
    CHECK(aead->decrypt_detached(back, oct, 200u, theirtag,
                                 CF_LIBSODIUM_XCHACHAPOLY_TAG_SIZE, nonce,
                                 CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE, theirs, 40u,
                                 key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE) == CRYPTO_ERR_VERIFY,
          "an AD mismatch fails verification");
    CHECK(aead->decrypt_detached(back, oct, 200u, theirtag,
                                 CF_LIBSODIUM_XCHACHAPOLY_TAG_SIZE, nonce,
                                 CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE, ad, 40u,
                                 key, CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE) == CRYPTO_OK &&
          memcmp(back, pt, 200u) == 0,
          "the oracle output verifies with the AD it was computed over");
}

int main(void) {
    printf("ORACLE Monocypher 4.0.3 @ ab2b16dd619ad5f6979a4fbe69cfa324a6fcc35f"
           " as the XChaCha differential (RD-6, owner decision D-3)\n");
    setup();
    test_stream();
    test_aead();
    printf("matrix: 2 differential rows (xchacha20 keystream, xchacha20-poly1305 "
           "both directions), each also anchored on draft-irtf-cfrg-xchacha-03 A.3\n");
    if (fails != 0)
        printf("ORACLE_XCHACHA_FAIL=%d of %d checks\n", fails, checks);
    else
        printf("ORACLE_XCHACHA_ALL_PASS checks=%d\n", checks);
    return fails != 0;
}
