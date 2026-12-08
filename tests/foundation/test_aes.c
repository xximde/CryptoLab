/*
 * tests/foundation/test_aes.c -- Group E (BearSSL 0.6) AES / AES-GCM.
 *
 * Vector sources (cited per brief section 5):
 *   - AES block KATs: FIPS-197 appendices C.1/C.2/C.3 and NIST CAVP
 *     ECBVarTxt128, taken from the BearSSL 0.6 test suite file
 *     test/test_crypto.c, table KAT_AES.
 *   - AES-GCM KATs: NIST/McGrew-Viega GCM test vectors as shipped in the
 *     BearSSL 0.6 test suite file test/test_crypto.c, table KAT_GCM
 *     (only the 96-bit-nonce vectors are exercised: the wrapper offers
 *     12-byte nonces exclusively; the 8-byte and 60-byte IV vectors are
 *     used as a negative case instead -- wrong nonce length).
 *
 * Harness object: fixed static buffers, no dynamic allocation.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "crypto.h"
#include "cf_bearssl.h"

static int fails;

/*
 * CHECK evaluates COND exactly once: the conditions carry side effects (an
 * RNG call consumes an injected fault), so a twice-expanded COND is wrong.
 */
#define CHECK(cond, tag) \
    do {\
        int check_ok_ = !!(cond);\
        printf("%s %s\n", check_ok_ ? "PASS" : "FAIL", tag);\
        if (!check_ok_) fails++;\
    } while (0)

#define MAXP 100000u        /* long-plaintext size (not a block multiple) */

static uint8_t pt[MAXP + 32];
static uint8_t ct[MAXP + 32];
static uint8_t buf[MAXP + 48];
static uint8_t tag[16];
static uint8_t key[32];
static uint8_t nonce[12];
static uint8_t aad[64];

static size_t hex2bin(uint8_t *b, const char *s)
{
    size_t n = 0;
    while (*s != '\0') {
        unsigned hi = (unsigned char)s[0], lo = (unsigned char)s[1];
        hi = (hi >= '0' && hi <= '9') ? hi - '0'
             : (hi >= 'a' && hi <= 'f') ? hi - 'a' + 10u
             : hi - 'A' + 10u;
        lo = (lo >= '0' && lo <= '9') ? lo - '0'
             : (lo >= 'a' && lo <= 'f') ? lo - 'a' + 10u
             : lo - 'A' + 10u;
        b[n++] = (uint8_t)((hi << 4) | lo);
        s += 2;
    }
    return n;
}

static int all_zero(const uint8_t *p, size_t n)
{
    size_t i;
    for (i = 0; i < n; i++) {
        if (p[i] != 0u) {
            return 0;
        }
    }
    return 1;
}

/* Guard-pattern check: 1 when every byte of the span still holds v, i.e. a call
 * that was supposed to refuse left the buffer alone. */
static int is_full(const uint8_t *p, size_t n, uint8_t v)
{
    size_t i;
    for (i = 0; i < n; i++) {
        if (p[i] != v) {
            return 0;
        }
    }
    return 1;
}

/* ---- registry descriptor mirrors (must match the crypto.c blocks) ----- */

static const crypto_algorithm desc_mirror[] = {
    { "aes-128", CRYPTO_ALG_CIPHER, 0, 0,
      .cipher = { .key_size = 16, .nonce_size = 0, .block_size = 16,
                  .max_data_size = 0,
                  .context_size = CF_BEARSSL_AES128_CTX_SIZE,
                  .context_alignment = CF_BEARSSL_AES128_CTX_ALIGN,
                  .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_INPLACE,
                  .block_encrypt = cf_bearssl_aes128_encrypt,
                  .block_decrypt = cf_bearssl_aes128_decrypt,
                  .xor = NULL, .ctx_init = NULL, .ctx_xor = NULL,
                  .ctx_clear = NULL } },
    { "aes-192", CRYPTO_ALG_CIPHER, 0, 0,
      .cipher = { .key_size = 24, .nonce_size = 0, .block_size = 16,
                  .max_data_size = 0,
                  .context_size = CF_BEARSSL_AES192_CTX_SIZE,
                  .context_alignment = CF_BEARSSL_AES192_CTX_ALIGN,
                  .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_INPLACE,
                  .block_encrypt = cf_bearssl_aes192_encrypt,
                  .block_decrypt = cf_bearssl_aes192_decrypt,
                  .xor = NULL, .ctx_init = NULL, .ctx_xor = NULL,
                  .ctx_clear = NULL } },
    { "aes-256", CRYPTO_ALG_CIPHER, 0, 0,
      .cipher = { .key_size = 32, .nonce_size = 0, .block_size = 16,
                  .max_data_size = 0,
                  .context_size = CF_BEARSSL_AES256_CTX_SIZE,
                  .context_alignment = CF_BEARSSL_AES256_CTX_ALIGN,
                  .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_INPLACE,
                  .block_encrypt = cf_bearssl_aes256_encrypt,
                  .block_decrypt = cf_bearssl_aes256_decrypt,
                  .xor = NULL, .ctx_init = NULL, .ctx_xor = NULL,
                  .ctx_clear = NULL } },
    { "aes-128-gcm", CRYPTO_ALG_AEAD, 0, 0,
      .aead = { .key_size = 16, .nonce_size = 12, .tag_size = 16,
                .min_tag_size = 16, .max_tag_size = 16,
                .max_plaintext_size = CF_BEARSSL_AES_GCM_MAX_PT,
                .max_ad_size = CF_BEARSSL_AES_GCM_MAX_AD,
                .nonce_policy = CRYPTO_NONCE_UNIQUE_REQUIRED,
                .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_DETACHED
                              | CRYPTO_CAP_COMBINED,
                .encrypt_detached = cf_bearssl_aes128_gcm_encrypt_detached,
                .decrypt_detached = cf_bearssl_aes128_gcm_decrypt_detached,
                .encrypt_combined = cf_bearssl_aes128_gcm_encrypt_combined,
                .decrypt_combined = cf_bearssl_aes128_gcm_decrypt_combined } },
    { "aes-192-gcm", CRYPTO_ALG_AEAD, 0, 0,
      .aead = { .key_size = 24, .nonce_size = 12, .tag_size = 16,
                .min_tag_size = 16, .max_tag_size = 16,
                .max_plaintext_size = CF_BEARSSL_AES_GCM_MAX_PT,
                .max_ad_size = CF_BEARSSL_AES_GCM_MAX_AD,
                .nonce_policy = CRYPTO_NONCE_UNIQUE_REQUIRED,
                .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_DETACHED
                              | CRYPTO_CAP_COMBINED,
                .encrypt_detached = cf_bearssl_aes192_gcm_encrypt_detached,
                .decrypt_detached = cf_bearssl_aes192_gcm_decrypt_detached,
                .encrypt_combined = cf_bearssl_aes192_gcm_encrypt_combined,
                .decrypt_combined = cf_bearssl_aes192_gcm_decrypt_combined } },
    { "aes-256-gcm", CRYPTO_ALG_AEAD, 0, 0,
      .aead = { .key_size = 32, .nonce_size = 12, .tag_size = 16,
                .min_tag_size = 16, .max_tag_size = 16,
                .max_plaintext_size = CF_BEARSSL_AES_GCM_MAX_PT,
                .max_ad_size = CF_BEARSSL_AES_GCM_MAX_AD,
                .nonce_policy = CRYPTO_NONCE_UNIQUE_REQUIRED,
                .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_DETACHED
                              | CRYPTO_CAP_COMBINED,
                .encrypt_detached = cf_bearssl_aes256_gcm_encrypt_detached,
                .decrypt_detached = cf_bearssl_aes256_gcm_decrypt_detached,
                .encrypt_combined = cf_bearssl_aes256_gcm_encrypt_combined,
                .decrypt_combined = cf_bearssl_aes256_gcm_decrypt_combined } },
};

static void test_descriptor_shape(void)
{
    const crypto_algorithm *m, *a;
    size_t i;
    int ok = 1;
    int gold = 1;

    /* The mirror is only a golden copy of what the registry must hold, so it
     * is compared with the live descriptor first; the shape rules are then
     * evaluated on the shipped object. Asserting them against the mirror
     * alone compares this file with itself and survives any registry edit. */
    for (i = 0u; i < 6u; i++) {
        m = &desc_mirror[i];
        a = crypto_get_alg(m->name);
        if (a == NULL || a->type != m->type || strcmp(a->name, m->name) != 0) {
            gold = 0;
            continue;
        }
        if (i < 3u) {
            if (a->cipher.key_size != m->cipher.key_size ||
                a->cipher.nonce_size != m->cipher.nonce_size ||
                a->cipher.block_size != m->cipher.block_size ||
                a->cipher.max_data_size != m->cipher.max_data_size ||
                a->cipher.context_size != m->cipher.context_size ||
                a->cipher.context_alignment != m->cipher.context_alignment ||
                a->cipher.capabilities != m->cipher.capabilities ||
                a->cipher.block_encrypt != m->cipher.block_encrypt ||
                a->cipher.block_decrypt != m->cipher.block_decrypt) {
                gold = 0;
            }
        } else if (a->aead.key_size != m->aead.key_size ||
                   a->aead.nonce_size != m->aead.nonce_size ||
                   a->aead.tag_size != m->aead.tag_size ||
                   a->aead.min_tag_size != m->aead.min_tag_size ||
                   a->aead.max_tag_size != m->aead.max_tag_size ||
                   a->aead.max_plaintext_size != m->aead.max_plaintext_size ||
                   a->aead.max_ad_size != m->aead.max_ad_size ||
                   a->aead.nonce_policy != m->aead.nonce_policy ||
                   a->aead.capabilities != m->aead.capabilities) {
            gold = 0;
        }
    }
    CHECK(gold, "registry descriptors match the aes mirror field by field");
    for (i = 0u; i < 3u; i++) {
        a = crypto_get_alg(desc_mirror[i].name);
        if (a == NULL ||
            a->cipher.block_encrypt == NULL ||
            a->cipher.block_decrypt == NULL ||
            a->cipher.xor != NULL ||
            a->cipher.ctx_init != NULL ||
            a->cipher.ctx_xor != NULL ||
            a->cipher.ctx_clear != NULL ||
            a->cipher.block_size != 16 ||
            a->cipher.context_size != 0 ||
            a->cipher.context_alignment != 1) {
            ok = 0;
        }
    }
    /* AES is a block primitive: no xor/stream path exists (spec 5.5);
     * the streaming-equivalence requirement is N/A and asserted here. */
    CHECK(ok, "cipher descriptors: block ops set, xor/ctx path NULL by design");
    ok = 1;
    for (i = 3u; i < 6u; i++) {
        a = crypto_get_alg(desc_mirror[i].name);
        if (a == NULL ||
            a->aead.encrypt_detached == NULL ||
            a->aead.decrypt_detached == NULL ||
            a->aead.encrypt_combined == NULL ||
            a->aead.decrypt_combined == NULL ||
            a->aead.nonce_size != 12 ||
            a->aead.tag_size != 16 ||
            a->aead.min_tag_size != 16 ||
            a->aead.max_tag_size != 16 ||
            a->aead.nonce_policy != CRYPTO_NONCE_UNIQUE_REQUIRED) {
            ok = 0;
        }
    }
    CHECK(ok, "aead descriptors: 96-bit nonce, 128-bit tag only");
}

/* ---- AES block: FIPS-197 + NIST CAVP ECBVarTxt (BearSSL KAT_AES) ------ */

static const char *const aes_kat[][4] = {
    { "16", "000102030405060708090a0b0c0d0e0f",
      "00112233445566778899aabbccddeeff", "69c4e0d86a7b0430d8cdb78070b4c55a" },
    { "24", "000102030405060708090a0b0c0d0e0f1011121314151617",
      "00112233445566778899aabbccddeeff", "dda97ca4864cdfe06eaf70a0ec0d7191" },
    { "32", "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f",
      "00112233445566778899aabbccddeeff", "8ea2b7ca516745bfeafc49904b496089" },
    { "16", "00000000000000000000000000000000",
      "80000000000000000000000000000000", "3ad78e726c1ec02b7ebfe92b23d9ec34" },
    { "16", "00000000000000000000000000000000",
      "c0000000000000000000000000000000", "aae5939c8efdf2f04e60b9fe7117b2c2" },
};

static void test_aes_block(void)
{
    size_t i;
    uint8_t inb[16], outb[16], back[16];
    uint8_t k[32];
    int st;

    for (i = 0; i < sizeof aes_kat / sizeof aes_kat[0]; i++) {
        size_t d = strtoul(aes_kat[i][0], NULL, 10);
        hex2bin(k, aes_kat[i][1]);
        hex2bin(inb, aes_kat[i][2]);
        hex2bin(outb, aes_kat[i][3]);
        memset(back, 0, sizeof back);
        st = (d == 16u) ? cf_bearssl_aes128_encrypt(back, inb, k)
           : (d == 24u) ? cf_bearssl_aes192_encrypt(back, inb, k)
                        : cf_bearssl_aes256_encrypt(back, inb, k);
        if (st != CRYPTO_OK || memcmp(back, outb, 16) != 0) {
            printf("FAIL AES-%zu encrypt KAT %zu\n", d * 8u, i);
            fails++;
            continue;
        }
        memset(back, 0, sizeof back);
        st = (d == 16u) ? cf_bearssl_aes128_decrypt(back, outb, k)
           : (d == 24u) ? cf_bearssl_aes192_decrypt(back, outb, k)
                        : cf_bearssl_aes256_decrypt(back, outb, k);
        if (st != CRYPTO_OK || memcmp(back, inb, 16) != 0) {
            printf("FAIL AES-%zu decrypt KAT %zu\n", d * 8u, i);
            fails++;
            continue;
        }
        /* in-place equivalence */
        memcpy(back, inb, 16);
        st = (d == 16u) ? cf_bearssl_aes128_encrypt(back, back, k)
           : (d == 24u) ? cf_bearssl_aes192_encrypt(back, back, k)
                        : cf_bearssl_aes256_encrypt(back, back, k);
        if (st != CRYPTO_OK || memcmp(back, outb, 16) != 0) {
            printf("FAIL AES-%zu in-place encrypt %zu\n", d * 8u, i);
            fails++;
            continue;
        }
        /* round trip */
        st = (d == 16u) ? cf_bearssl_aes128_decrypt(back, back, k)
           : (d == 24u) ? cf_bearssl_aes192_decrypt(back, back, k)
                        : cf_bearssl_aes256_decrypt(back, back, k);
        if (st != CRYPTO_OK || memcmp(back, inb, 16) != 0) {
            printf("FAIL AES-%zu round trip %zu\n", d * 8u, i);
            fails++;
            continue;
        }
    }
    CHECK(1, "AES block KATs (FIPS-197 C.1-C.3, NIST ECBVarTxt128)");

    /* negatives through the descriptor ops pointers */
    CHECK(cf_bearssl_aes128_encrypt(NULL, inb, k) == CRYPTO_ERR_INVALID_ARG,
          "cipher NULL output rejected");
    CHECK(cf_bearssl_aes128_encrypt(outb, NULL, k) == CRYPTO_ERR_INVALID_ARG,
          "cipher NULL input with length rejected");
    CHECK(cf_bearssl_aes128_encrypt(outb, outb + 1, k) == CRYPTO_ERR_INVALID_ARG,
          "cipher partial overlap rejected");
    CHECK(cf_bearssl_aes128_encrypt(outb, inb, NULL) == CRYPTO_ERR_INVALID_ARG,
          "cipher NULL key rejected");

    /* The output must not share a byte with the key: aes_block() copies the
     * input over the output before BearSSL expands the key, so an alias here
     * encrypts under bytes this call just wrote -- a wrong ciphertext reported
     * as success, with the caller's key destroyed. The padded buffer turns a
     * regression into a failed comparison instead of an overrun, and every
     * refusal is checked against the key bytes themselves. */
    {
        static uint8_t kp[64];
        uint8_t saved[32];

        memset(kp, 0x5c, sizeof kp);
        memcpy(kp + 16, k, 16);
        memcpy(saved, kp + 16, 16);
        CHECK(cf_bearssl_aes128_encrypt(kp + 16, inb, kp + 16)
                  == CRYPTO_ERR_INVALID_ARG,
              "cipher output equal to the key rejected");
        CHECK(cf_bearssl_aes128_encrypt(kp + 8, inb, kp + 16)
                  == CRYPTO_ERR_INVALID_ARG,
              "cipher output partly over the key rejected");
        CHECK(cf_bearssl_aes192_encrypt(kp + 24, inb, kp + 16)
                  == CRYPTO_ERR_INVALID_ARG,
              "AES-192 output over the key tail rejected");
        CHECK(cf_bearssl_aes256_encrypt(kp + 40, inb, kp + 16)
                  == CRYPTO_ERR_INVALID_ARG,
              "AES-256 output over the key tail rejected");
        CHECK(memcmp(kp + 16, saved, 16) == 0,
              "a refused output/key alias leaves the key alone");
        CHECK(is_full(kp, 16u, 0x5cu) && is_full(kp + 32, 32u, 0x5cu),
              "a refused output/key alias writes nothing anywhere");
        CHECK(cf_bearssl_aes128_encrypt(kp, inb, kp + 16) == CRYPTO_OK,
              "cipher output adjacent to the key accepted");
    }
}

/* ---- AES-GCM KATs (NIST, via BearSSL test/test_crypto.c KAT_GCM) ------ */

struct gcm_kat {
    size_t klen;
    const char *key, *pt, *aad, *iv, *ct, *tag;
};

static const struct gcm_kat gcm_kats[] = {
    { 16, "00000000000000000000000000000000", "", "",
      "000000000000000000000000", "", "58e2fccefa7e3061367f1d57a4e7455a" },
    { 16, "00000000000000000000000000000000", "00000000000000000000000000000000",
      "", "000000000000000000000000",
      "0388dace60b6a392f328c2b971b2fe78", "ab6e47d42cec13bdf53a67b21257bddf" },
    { 16, "feffe9928665731c6d6a8f9467308308",
      "d9313225f88406e5a55909c5aff5269a86a7a9531534f7da2e4c303d8a318a721c3c0c95956809532fcf0e2449a6b525b16aedf5aa0de657ba637b391aafd255",
      "", "cafebabefacedbaddecaf888",
      "42831ec2217774244b7221b784d0d49ce3aa212f2c02a4e035c17e2329aca12e21d514b25466931c7d8f6a5aac84aa051ba30b396a0aac973d58e091473f5985",
      "4d5c2af327cd64a62cf35abd2ba6fab4" },
    { 16, "feffe9928665731c6d6a8f9467308308",
      "d9313225f88406e5a55909c5aff5269a86a7a9531534f7da2e4c303d8a318a721c3c0c95956809532fcf0e2449a6b525b16aedf5aa0de657ba637b39",
      "feedfacedeadbeeffeedfacedeadbeefabaddad2", "cafebabefacedbaddecaf888",
      "42831ec2217774244b7221b784d0d49ce3aa212f2c02a4e035c17e2329aca12e21d514b25466931c7d8f6a5aac84aa051ba30b396a0aac973d58e091",
      "5bc94fbc3221a5db94fae95ae7121a47" },
    { 24, "000000000000000000000000000000000000000000000000", "", "",
      "000000000000000000000000", "", "cd33b28ac773f74ba00ed1f312572435" },
    { 24, "000000000000000000000000000000000000000000000000",
      "00000000000000000000000000000000", "", "000000000000000000000000",
      "98e7247c07f0fe411c267e4384b0f600", "2ff58d80033927ab8ef4d4587514f0fb" },
    { 24, "feffe9928665731c6d6a8f9467308308feffe9928665731c",
      "d9313225f88406e5a55909c5aff5269a86a7a9531534f7da2e4c303d8a318a721c3c0c95956809532fcf0e2449a6b525b16aedf5aa0de657ba637b391aafd255",
      "", "cafebabefacedbaddecaf888",
      "3980ca0b3c00e841eb06fac4872a2757859e1ceaa6efd984628593b40ca1e19c7d773d00c144c525ac619d18c84a3f4718e2448b2fe324d9ccda2710acade256",
      "9924a7c8587336bfb118024db8674a14" },
    { 24, "feffe9928665731c6d6a8f9467308308feffe9928665731c",
      "d9313225f88406e5a55909c5aff5269a86a7a9531534f7da2e4c303d8a318a721c3c0c95956809532fcf0e2449a6b525b16aedf5aa0de657ba637b39",
      "feedfacedeadbeeffeedfacedeadbeefabaddad2", "cafebabefacedbaddecaf888",
      "3980ca0b3c00e841eb06fac4872a2757859e1ceaa6efd984628593b40ca1e19c7d773d00c144c525ac619d18c84a3f4718e2448b2fe324d9ccda2710",
      "2519498e80f1478f37ba55bd6d27618c" },
    { 32, "0000000000000000000000000000000000000000000000000000000000000000",
      "", "", "000000000000000000000000", "", "530f8afbc74536b9a963b4f1c4cb738b" },
    { 32, "0000000000000000000000000000000000000000000000000000000000000000",
      "00000000000000000000000000000000", "", "000000000000000000000000",
      "cea7403d4d606b6e074ec5d3baf39d18", "d0d1c8a799996bf0265b98b5d48ab919" },
    { 32, "feffe9928665731c6d6a8f9467308308feffe9928665731c6d6a8f9467308308",
      "d9313225f88406e5a55909c5aff5269a86a7a9531534f7da2e4c303d8a318a721c3c0c95956809532fcf0e2449a6b525b16aedf5aa0de657ba637b391aafd255",
      "", "cafebabefacedbaddecaf888",
      "522dc1f099567d07f47f37a32a84427d643a8cdcbfe5c0c97598a2bd2555d1aa8cb08e48590dbb3da7b08b1056828838c5f61e6393ba7a0abcc9f662898015ad",
      "b094dac5d93471bdec1a502270e3cc6c" },
    { 32, "feffe9928665731c6d6a8f9467308308feffe9928665731c6d6a8f9467308308",
      "d9313225f88406e5a55909c5aff5269a86a7a9531534f7da2e4c303d8a318a721c3c0c95956809532fcf0e2449a6b525b16aedf5aa0de657ba637b39",
      "feedfacedeadbeeffeedfacedeadbeefabaddad2", "cafebabefacedbaddecaf888",
      "522dc1f099567d07f47f37a32a84427d643a8cdcbfe5c0c97598a2bd2555d1aa8cb08e48590dbb3da7b08b1056828838c5f61e6393ba7a0abcc9f662",
      "76fc6ece0f4e1768cddf8853bb2d551b" },
};

/* BearSSL KAT_GCM case 5 (AES-128): identical material with an 8-byte IV.
 * Used here to prove a non-96-bit nonce is refused, never hashed. */
#define KAT8_IV_HEX "cafebabefacedbad"

typedef int (*enc_det_fn)(uint8_t *, uint8_t *, const uint8_t *, size_t,
                          const uint8_t *, size_t, const uint8_t *, size_t,
                          const uint8_t *, size_t);
typedef int (*dec_det_fn)(uint8_t *, const uint8_t *, size_t,
                          const uint8_t *, size_t, const uint8_t *, size_t,
                          const uint8_t *, size_t, const uint8_t *, size_t);
typedef int (*enc_com_fn)(uint8_t *, size_t, size_t *, const uint8_t *, size_t,
                          const uint8_t *, size_t, const uint8_t *, size_t,
                          const uint8_t *, size_t);
typedef int (*dec_com_fn)(uint8_t *, size_t, size_t *, const uint8_t *, size_t,
                          const uint8_t *, size_t, const uint8_t *, size_t,
                          const uint8_t *, size_t);

static enc_det_fn enc_det_by_kl(size_t kl)
{
    return kl == 16u ? cf_bearssl_aes128_gcm_encrypt_detached
         : kl == 24u ? cf_bearssl_aes192_gcm_encrypt_detached
                     : cf_bearssl_aes256_gcm_encrypt_detached;
}
static dec_det_fn dec_det_by_kl(size_t kl)
{
    return kl == 16u ? cf_bearssl_aes128_gcm_decrypt_detached
         : kl == 24u ? cf_bearssl_aes192_gcm_decrypt_detached
                     : cf_bearssl_aes256_gcm_decrypt_detached;
}
static enc_com_fn enc_com_by_kl(size_t kl)
{
    return kl == 16u ? cf_bearssl_aes128_gcm_encrypt_combined
         : kl == 24u ? cf_bearssl_aes192_gcm_encrypt_combined
                     : cf_bearssl_aes256_gcm_encrypt_combined;
}
static dec_com_fn dec_com_by_kl(size_t kl)
{
    return kl == 16u ? cf_bearssl_aes128_gcm_decrypt_combined
         : kl == 24u ? cf_bearssl_aes192_gcm_decrypt_combined
                     : cf_bearssl_aes256_gcm_decrypt_combined;
}

static void test_gcm_kats(void)
{
    size_t i;
    int bad = 0;
    size_t wrote;

    for (i = 0; i < sizeof gcm_kats / sizeof gcm_kats[0]; i++) {
        const struct gcm_kat *v = &gcm_kats[i];
        size_t pt_len = hex2bin(pt, v->pt);
        size_t ad_len = hex2bin(aad, v->aad);
        size_t ct_len = hex2bin(ct, v->ct);   /* ct = expected ciphertext */
        size_t kl = hex2bin(key, v->key);
        hex2bin(nonce, v->iv);
        hex2bin(buf, v->tag);                 /* buf = expected tag */
        memset(tag, 0, sizeof tag);

        /* detached encrypt */
        memset(ct + ct_len, 0xA5, 8);
        if (enc_det_by_kl(kl)(ct, tag, pt, pt_len, nonce, 12, aad, ad_len,
                              key, kl) != CRYPTO_OK) bad = 1;
        if (memcmp(tag, buf, 16) != 0) bad = 1;
        memset(ct + ct_len, 0, 8);
        /* re-encode expected ct for comparison after it was overwritten */
        hex2bin(buf + 16, v->ct);
        if (memcmp(ct, buf + 16, ct_len) != 0) bad = 1;
        hex2bin(buf, v->tag);

        /* detached decrypt */
        memset(buf, 0, sizeof buf);
        if (dec_det_by_kl(kl)(buf, ct, ct_len, tag, 16, nonce, 12, aad, ad_len,
                              key, kl) != CRYPTO_OK) bad = 1;
        if (memcmp(buf, pt, pt_len) != 0) bad = 1;

        /* combined encrypt: ciphertext||tag must match */
        memset(buf, 0, sizeof buf);
        wrote = 0;
        if (enc_com_by_kl(kl)(buf, pt_len + 16, &wrote, pt, pt_len, nonce, 12,
                              aad, ad_len, key, kl) != CRYPTO_OK ||
            wrote != pt_len + 16) bad = 1;
        if (memcmp(buf, ct, pt_len) != 0 || memcmp(buf + pt_len, tag, 16) != 0)
            bad = 1;

        /* combined decrypt: build a contiguous ct||tag input blob */
        memcpy(buf, ct, ct_len);
        memcpy(buf + ct_len, tag, 16);
        hex2bin(buf + 96, v->pt);   /* expected plaintext, re-decoded */
        wrote = 0;
        if (dec_com_by_kl(kl)(pt, pt_len + 32, &wrote, buf, ct_len + 16,
                              nonce, 12, aad, ad_len, key, kl) != CRYPTO_OK ||
            wrote != pt_len) bad = 1;
        if (memcmp(pt, buf + 96, pt_len) != 0) bad = 1;
    }
    CHECK(bad == 0, "GCM KATs need/detached/combined (NIST via BearSSL KAT_GCM)");
}

static void test_gcm_negative(void)
{
    uint8_t k[16], iv[12], p[32], c[48], tg[16], out[64];
    size_t wrote;

    uint8_t hx[12];

    hex2bin(k, "feffe9928665731c6d6a8f9467308308");
    hex2bin(iv, "cafebabefacedbaddecaf888");
    memset(p, 0x01, sizeof p);
    memset(tg, 0, sizeof tg);
    memset(out, 0xA5, sizeof out);
    CHECK(cf_bearssl_aes128_gcm_encrypt_detached(c, tg, p, 32, iv, 12,
                                                 NULL, 0, k, 16)
          == CRYPTO_OK, "gcm baseline encrypt");

    /* tampered tag -> VERIFY + scrubbed plaintext */
    memset(out, 0, sizeof out);
    tg[0] ^= 1u;
    CHECK(cf_bearssl_aes128_gcm_decrypt_detached(out, c, 32, tg, 16, iv, 12,
                                                 NULL, 0, k, 16)
              == CRYPTO_ERR_VERIFY && all_zero(out, 32),
          "tag flip: VERIFY and plaintext scrubbed");
    tg[0] ^= 1u;

    /* tampered ciphertext */
    c[5] ^= 0x80u;
    CHECK(cf_bearssl_aes128_gcm_decrypt_detached(out, c, 32, tg, 16, iv, 12,
                                                 NULL, 0, k, 16)
              == CRYPTO_ERR_VERIFY && all_zero(out, 32),
          "ct flip: VERIFY and plaintext scrubbed");
    c[5] ^= 0x80u;

    /* wrong nonce */
    iv[0] ^= 1u;
    CHECK(cf_bearssl_aes128_gcm_decrypt_detached(out, c, 32, tg, 16, iv, 12,
                                                 NULL, 0, k, 16)
              == CRYPTO_ERR_VERIFY && all_zero(out, 32),
          "wrong nonce: VERIFY and plaintext scrubbed");
    iv[0] ^= 1u;

    /* wrong key */
    k[0] ^= 1u;
    CHECK(cf_bearssl_aes128_gcm_decrypt_detached(out, c, 32, tg, 16, iv, 12,
                                                 NULL, 0, k, 16)
              == CRYPTO_ERR_VERIFY && all_zero(out, 32),
          "wrong key: VERIFY and plaintext scrubbed");
    k[0] ^= 1u;

    /* tampered combined blob (tag at the end) */
    memcpy(out, c, 32);
    memcpy(out + 32, tg, 16);
    out[33] ^= 4u;
    wrote = 7;
    CHECK(cf_bearssl_aes128_gcm_decrypt_combined(out, 32, &wrote, out, 48,
                                                 iv, 12, NULL, 0, k, 16)
              == CRYPTO_ERR_INVALID_ARG,
          "combined decrypt with overlapping out/ct rejected");
    (void)wrote;
    /* same but disjoint */
    memcpy(out, c, 32);
    memcpy(out + 32, tg, 16);
    memset(buf, 0, 64);
    out[40] ^= 1u;
    CHECK(cf_bearssl_aes128_gcm_decrypt_combined(buf, 32, &wrote, out, 48,
                                                 iv, 12, NULL, 0, k, 16)
              == CRYPTO_ERR_VERIFY && wrote == 0 && all_zero(buf, 32),
          "combined tag flip: VERIFY, written 0, output scrubbed");
    out[40] ^= 1u;

    /* truncated combined blob: ct_len < 16 */
    CHECK(cf_bearssl_aes128_gcm_decrypt_combined(buf, 32, &wrote, out, 15,
                                                 iv, 12, NULL, 0, k, 16)
              == CRYPTO_ERR_INVALID_ARG,
          "combined blob shorter than tag rejected");

    /* combined output too small: nothing written */
    memset(buf, 0x3c, 64);
    wrote = 9;
    CHECK(cf_bearssl_aes128_gcm_encrypt_combined(buf, 32, &wrote, p, 32, iv,
                                                 12, NULL, 0, k, 16)
              == CRYPTO_ERR_OUTPUT_TOO_SMALL && buf[0] == 0x3cu && wrote == 0,
          "combined OUTPUT_TOO_SMALL leaves output untouched");

    /* wrong nonce length: the 8-byte-IV NIST vector must be refused, not
     * hashed (BearSSL KAT_GCM case 5 IV) */
    hex2bin(hx, KAT8_IV_HEX);
    CHECK(cf_bearssl_aes128_gcm_encrypt_detached(c, tg, p, 32, hx, 8,
                                                 NULL, 0, k, 16)
              == CRYPTO_ERR_INVALID_ARG,
          "8-byte nonce rejected (96-bit nonce only)");
    CHECK(cf_bearssl_aes128_gcm_encrypt_detached(c, tg, p, 32, iv, 13,
                                                 NULL, 0, k, 16)
              == CRYPTO_ERR_INVALID_ARG,
          "13-byte nonce rejected");

    /* wrong tag length (detached decrypt) */
    CHECK(cf_bearssl_aes128_gcm_decrypt_detached(out, c, 32, tg, 15, iv, 12,
                                                 NULL, 0, k, 16)
              == CRYPTO_ERR_INVALID_ARG,
          "15-byte tag rejected (128-bit tag only)");

    /* wrong key length per registry ID */
    CHECK(cf_bearssl_aes128_gcm_encrypt_detached(c, tg, p, 32, iv, 12,
                                                 NULL, 0, k, 15)
              == CRYPTO_ERR_INVALID_ARG,
          "key_len 15 rejected");
    CHECK(cf_bearssl_aes128_gcm_encrypt_detached(c, tg, p, 32, iv, 12,
                                                 NULL, 0, k, 32)
              == CRYPTO_ERR_INVALID_ARG,
          "aes-128-gcm with 32-byte key rejected (per-ID key size)");
    CHECK(cf_bearssl_aes256_gcm_encrypt_detached(c, tg, p, 32, iv, 12,
                                                 NULL, 0, key, 16)
              == CRYPTO_ERR_INVALID_ARG,
          "aes-256-gcm with 16-byte key rejected (per-ID key size)");

    /* NULL with non-zero length */
    CHECK(cf_bearssl_aes128_gcm_encrypt_detached(NULL, tg, p, 32, iv, 12,
                                                 NULL, 0, k, 16)
              == CRYPTO_ERR_INVALID_ARG,
          "NULL ct with non-zero length rejected");
    CHECK(cf_bearssl_aes128_gcm_encrypt_detached(c, tg, NULL, 10, iv, 12,
                                                 NULL, 0, k, 16)
              == CRYPTO_ERR_INVALID_ARG,
          "NULL pt with non-zero length rejected");
    CHECK(cf_bearssl_aes128_gcm_encrypt_detached(c, tg, p, 10, iv, 12,
                                                 NULL, 5, k, 16)
              == CRYPTO_ERR_INVALID_ARG,
          "NULL ad with non-zero length rejected");
    CHECK(cf_bearssl_aes128_gcm_encrypt_detached(c, NULL, p, 10, iv, 12,
                                                 NULL, 0, k, 16)
              == CRYPTO_ERR_INVALID_ARG,
          "NULL tag rejected");

    /* empty plaintext with NULL ct is legal */
    CHECK(cf_bearssl_aes128_gcm_encrypt_detached(NULL, tg, NULL, 0, iv, 12,
                                                 NULL, 0, k, 16)
              == CRYPTO_OK,
          "empty pt: NULL ct accepted when length is 0");

    /* oversized length (checked before any buffer access) */
    CHECK(cf_bearssl_aes128_gcm_encrypt_detached(c, tg, p,
              (size_t)CF_BEARSSL_AES_GCM_MAX_PT + 16u, iv, 12, NULL, 0,
              k, 16) == CRYPTO_ERR_INVALID_ARG,
          "plaintext over 2^32-2 blocks rejected");

    /* overlap rejections */
    CHECK(cf_bearssl_aes128_gcm_encrypt_detached(p, tg, p, 32, iv, 12,
                                                 NULL, 0, k, 16)
              == CRYPTO_ERR_INVALID_ARG,
          "ct == pt rejected (no in-place AEAD)");
    CHECK(cf_bearssl_aes128_gcm_encrypt_detached(p + 4, tg, p, 32, iv, 12,
                                                 NULL, 0, k, 16)
              == CRYPTO_ERR_INVALID_ARG,
          "ct overlapping pt rejected");
    CHECK(cf_bearssl_aes128_gcm_encrypt_detached(c, p, p, 32, iv, 12,
                                                 NULL, 0, k, 16)
              == CRYPTO_ERR_INVALID_ARG,
          "tag overlapping pt rejected");
}

static void test_gcm_long_roundtrip(void)
{
    size_t i;
    int ok = 1;
    uint8_t t2[16];
    size_t wrote;

    for (i = 0; i < MAXP; i++) {
        pt[i] = (uint8_t)(i * 7u + 3u);
    }
    memset(key, 0x2b, 32);
    memset(nonce, 0x11, 12);
    if (cf_bearssl_aes256_gcm_encrypt_detached(ct, tag, pt, MAXP, nonce, 12,
                                               aad, 64, key, 32)
        != CRYPTO_OK) ok = 0;
    memset(buf, 0, MAXP);
    if (cf_bearssl_aes256_gcm_decrypt_detached(buf, ct, MAXP, tag, 16, nonce,
                                               12, aad, 64, key, 32)
        != CRYPTO_OK) ok = 0;
    if (memcmp(buf, pt, MAXP) != 0) ok = 0;
    /* combined path on the same material must agree */
    memset(buf, 0, MAXP + 16);
    wrote = 0;
    if (cf_bearssl_aes256_gcm_encrypt_combined(buf, MAXP + 16, &wrote, pt,
                                               MAXP, nonce, 12, aad, 64,
                                               key, 32) != CRYPTO_OK
        || wrote != MAXP + 16) ok = 0;
    if (memcmp(buf, ct, MAXP) != 0 || memcmp(buf + MAXP, tag, 16) != 0) ok = 0;
    /* aad-only (empty pt) with non-empty aad */
    memset(t2, 0, sizeof t2);
    if (cf_bearssl_aes256_gcm_encrypt_detached(NULL, t2, NULL, 0, nonce, 12,
                                               aad, 64, key, 32) != CRYPTO_OK)
        ok = 0;
    if (cf_bearssl_aes256_gcm_decrypt_detached(buf, NULL, 0, t2, 16, nonce, 12,
                                               aad, 64, key, 32)
        != CRYPTO_OK) ok = 0;
    CHECK(ok == 1, "GCM long pt (100000 B, partial block) + aad-only round trips");
}

/*
 * The block above exercises the tamper and zeroization matrix through the
 * aes-128-gcm function names only. The 192- and 256-bit variants come out of
 * the same macro, which is exactly why they need their own assertions: a
 * per-ID wiring or macro-argument mistake cannot be seen from one expansion.
 * Driven through the registry so the calls are the shipped ones.
 */
static void test_gcm_tamper_matrix(void)
{
    static const char *const ids[] = { "aes-192-gcm", "aes-256-gcm" };
    uint8_t k[32], iv[12], p[32], c[48], tg[16], comb[64], out[64];
    const crypto_algorithm *a;
    char label[96];
    size_t i, kl, wrote;

    printf("-- gcm tamper and zeroization, all key sizes\n");
    hex2bin(iv, "cafebabefacedbaddecaf888");
    for (i = 0u; i < sizeof k; i++) k[i] = (uint8_t)(i * 7u + 1u);
    memset(p, 0x11, sizeof p);
    for (i = 0u; i < sizeof ids / sizeof ids[0]; i++) {
        a = crypto_get_alg(ids[i]);
        if (a == NULL || a->aead.encrypt_detached == NULL ||
            a->aead.decrypt_detached == NULL ||
            a->aead.decrypt_combined == NULL) {
            CHECK(0, ids[i]);
            continue;
        }
        kl = a->aead.key_size;
        memset(c, 0, sizeof c);
        memset(tg, 0, sizeof tg);
        (void)snprintf(label, sizeof label, "%s baseline encrypt", ids[i]);
        CHECK(a->aead.encrypt_detached(c, tg, p, 32u, iv, 12u, NULL, 0u, k, kl)
                  == CRYPTO_OK, label);

        memset(out, 0x5a, sizeof out);
        tg[0] ^= 1u;
        (void)snprintf(label, sizeof label, "%s tag flip: VERIFY and scrubbed",
                       ids[i]);
        CHECK(a->aead.decrypt_detached(out, c, 32u, tg, 16u, iv, 12u, NULL, 0u,
                                       k, kl) == CRYPTO_ERR_VERIFY &&
              all_zero(out, 32u), label);
        tg[0] ^= 1u;

        memset(out, 0x5a, sizeof out);
        c[7] ^= 0x80u;
        (void)snprintf(label, sizeof label, "%s ct flip: VERIFY and scrubbed",
                       ids[i]);
        CHECK(a->aead.decrypt_detached(out, c, 32u, tg, 16u, iv, 12u, NULL, 0u,
                                       k, kl) == CRYPTO_ERR_VERIFY &&
              all_zero(out, 32u), label);
        c[7] ^= 0x80u;

        memcpy(comb, c, 32u);
        memcpy(comb + 32u, tg, 16u);
        memset(out, 0x5a, sizeof out);
        wrote = 9u;
        (void)snprintf(label, sizeof label, "%s combined round trip", ids[i]);
        CHECK(a->aead.decrypt_combined(out, 32u, &wrote, comb, 48u, iv, 12u,
                                       NULL, 0u, k, kl) == CRYPTO_OK &&
              wrote == 32u && memcmp(out, p, 32u) == 0, label);
        comb[40] ^= 1u;
        memset(out, 0x5a, sizeof out);
        wrote = 9u;
        (void)snprintf(label, sizeof label,
                       "%s combined flip: VERIFY, written 0, scrubbed", ids[i]);
        CHECK(a->aead.decrypt_combined(out, 32u, &wrote, comb, 48u, iv, 12u,
                                       NULL, 0u, k, kl) == CRYPTO_ERR_VERIFY &&
              wrote == 0u && all_zero(out, 32u), label);
        comb[40] ^= 1u;
    }
}

int main(void)
{
    printf("== BearSSL AES / AES-GCM (group E) ==\n");
    test_descriptor_shape();
    test_aes_block();
    test_gcm_kats();
    test_gcm_negative();
    test_gcm_tamper_matrix();
    test_gcm_long_roundtrip();
    printf("NOT RUN: constant-time audit (out of scope, D-4: local tests are "
           "not an independent audit)\n");
    printf("total failures: %d\n", fails);
    return fails != 0;
}
