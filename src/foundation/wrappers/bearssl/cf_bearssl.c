/*
 * Foundation wrapper implementation: BearSSL 0.6 AES / AES-GCM kernels.
 *
 * Validation order everywhere: pointer sanity -> sizes -> overlap -> kernel.
 * All imported kernels are the constant-time bitsliced ones (aes_ct64,
 * gcm.c, ghash_ctmul.c); no table-driven AES is linked (D-4).
 *
 * Single-block AES note: BearSSL exposes the bitsliced core through its
 * CBC/CTR class runners; there is no raw one-block entry point in the
 * public API. The cipher path therefore calls br_aes_ct64_cbcenc_run() /
 * br_aes_ct64_cbcdec_run() on exactly one block with an all-zero IV,
 * which is mathematically the FIPS-197 block cipher: CBC with IV = 0 over
 * 16 bytes is C = E(P), and CBC decryption with IV = 0 is P = D(C). No
 * chaining mode is exposed; this is the block primitive only. The CTR
 * runner (br_aes_ct64_ctr_vtable) is used solely inside AES-GCM.
 */
#include <string.h>

#include "cf_bearssl.h"
#include "cf_util.h"
#include "crypto.h"

#include "bearssl_aead.h"
#include "bearssl_block.h"
#include "bearssl_hash.h"

/* Scrub an output span on an error path. NULL outputs (legal only for
 * zero-length results) and unbounded lengths are skipped. */
static void scrub_out(uint8_t *p, size_t n)
{
    if (p != NULL && n != 0u) {
        cf_scrub(p, n);
    }
}

static int is_valid_key_len(size_t key_len)
{
    return key_len == 16u || key_len == 24u || key_len == 32u;
}

/*
 * One raw AES block. dec == 0 selects encryption. Buffers are validated
 * by the public entry points before this is reached.
 */
static int aes_block(uint8_t *out, const uint8_t *in, const uint8_t *key,
                     size_t key_len, int dec)
{
    unsigned char iv[16];

    memset(iv, 0, sizeof iv);
    if (out != in) {
        memcpy(out, in, 16u);
    }
    if (!dec) {
        br_aes_ct64_cbcenc_keys ek;
        br_aes_ct64_cbcenc_init(&ek, key, key_len);
        br_aes_ct64_cbcenc_run(&ek, iv, out, 16u);
        cf_scrub(&ek, sizeof ek);
    } else {
        br_aes_ct64_cbcdec_keys dk;
        br_aes_ct64_cbcdec_init(&dk, key, key_len);
        br_aes_ct64_cbcdec_run(&dk, iv, out, 16u);
        cf_scrub(&dk, sizeof dk);
    }
    cf_scrub(iv, sizeof iv);
    return CRYPTO_OK;
}

/* ---- public cipher entries ------------------------------------------- */

#define CF_AES_BLOCK_ENTRY(name, kl, dec)                                     \
    int name(uint8_t *out, const uint8_t *in, const uint8_t *key)              \
    {                                                                         \
        if (out == NULL || in == NULL || key == NULL) {                        \
            return CRYPTO_ERR_INVALID_ARG;                                     \
        }                                                                      \
        if (out != in && cf_spans_overlap(out, 16u, in, 16u)) {                \
            return CRYPTO_ERR_INVALID_ARG;                                     \
        }                                                                      \
        /* aes_block() copies in over out before it expands the key, so an     \
         * output that shares bytes with key would encrypt under data this     \
         * call just wrote and destroy the caller's key. Rejected with the     \
         * buffer untouched: scrubbing out here would be that write. */         \
        if (cf_spans_overlap(out, 16u, key, (kl))) {                           \
            return CRYPTO_ERR_INVALID_ARG;                                     \
        }                                                                      \
        return aes_block(out, in, key, (kl), (dec));                           \
    }

CF_AES_BLOCK_ENTRY(cf_bearssl_aes128_encrypt, 16u, 0)
CF_AES_BLOCK_ENTRY(cf_bearssl_aes128_decrypt, 16u, 1)
CF_AES_BLOCK_ENTRY(cf_bearssl_aes192_encrypt, 24u, 0)
CF_AES_BLOCK_ENTRY(cf_bearssl_aes192_decrypt, 24u, 1)
CF_AES_BLOCK_ENTRY(cf_bearssl_aes256_encrypt, 32u, 0)
CF_AES_BLOCK_ENTRY(cf_bearssl_aes256_decrypt, 32u, 1)

/* ---- AES-GCM cores ---------------------------------------------------- */

/*
 * Encrypt pt_len bytes of pt into dst and write the 16-byte tag to
 * tag_dst. dst must already contain the data to be transformed in place
 * (callers copy deliberately or pass pt == NULL for the empty case).
 * nonce has been validated as 12 bytes.
 */
static int gcm_encrypt(uint8_t *dst, const uint8_t *pt, size_t pt_len,
                       uint8_t *tag_dst, const uint8_t *nonce,
                       const uint8_t *ad, size_t ad_len, const uint8_t *key,
                       size_t key_len)
{
    br_aes_ct64_ctr_keys ak;
    br_gcm_context gc;

    memset(&ak, 0, sizeof ak);
    memset(&gc, 0, sizeof gc);
    br_aes_ct64_ctr_init(&ak, key, key_len);
    br_gcm_init(&gc, &ak.vtable, br_ghash_ctmul);
    br_gcm_reset(&gc, nonce, 12u);
    if (ad_len != 0u) {
        br_gcm_aad_inject(&gc, ad, ad_len);
    }
    br_gcm_flip(&gc);
    if (pt != NULL && dst != NULL && pt != dst && pt_len != 0u) {
        memcpy(dst, pt, pt_len);
    }
    if (pt_len != 0u) {
        br_gcm_run(&gc, 1, dst, pt_len);
    }
    br_gcm_get_tag(&gc, tag_dst);
    cf_scrub(&gc, sizeof gc);
    cf_scrub(&ak, sizeof ak);
    return CRYPTO_OK;
}

/*
 * Decrypt ct_len bytes into pt_dst and authenticate against the 16-byte
 * tag at tag_src. On tag mismatch the whole plaintext output is scrubbed
 * before CRYPTO_ERR_VERIFY is returned, so no unauthenticated plaintext
 * ever survives in caller memory.
 */
static int gcm_decrypt(uint8_t *pt_dst, const uint8_t *ct, size_t ct_len,
                       const uint8_t *tag_src, const uint8_t *nonce,
                       const uint8_t *ad, size_t ad_len, const uint8_t *key,
                       size_t key_len)
{
    br_aes_ct64_ctr_keys ak;
    br_gcm_context gc;
    unsigned char tag[16];
    uint32_t ok;

    memset(&ak, 0, sizeof ak);
    memset(&gc, 0, sizeof gc);
    br_aes_ct64_ctr_init(&ak, key, key_len);
    br_gcm_init(&gc, &ak.vtable, br_ghash_ctmul);
    br_gcm_reset(&gc, nonce, 12u);
    if (ad_len != 0u) {
        br_gcm_aad_inject(&gc, ad, ad_len);
    }
    br_gcm_flip(&gc);
    if (ct_len != 0u) {
        memcpy(pt_dst, ct, ct_len);
        br_gcm_run(&gc, 0, pt_dst, ct_len);
    }
    memset(tag, 0, sizeof tag);
    br_gcm_get_tag(&gc, tag);
    ok = cf_ct_eq(tag, tag_src, 16u);
    cf_scrub(tag, sizeof tag);
    cf_scrub(&gc, sizeof gc);
    cf_scrub(&ak, sizeof ak);
    if (ok != 1u) {
        scrub_out(pt_dst, ct_len);
        return CRYPTO_ERR_VERIFY;
    }
    return CRYPTO_OK;
}

/*
 * Validate the detached-form arguments. out is the writable output span
 * (ct for encrypt, pt for decrypt, span length dlen); in is the message
 * input (span length dlen as well: encrypt reads pt[dlen], decrypt reads
 * ct[dlen]). tag is the separate tag buffer (16 bytes: written by
 * encrypt, read by decrypt).
 */
static int gcm_check_detached(int enc, const uint8_t *out,
                              const uint8_t *in, size_t dlen,
                              const uint8_t *tag, size_t tag_len,
                              const uint8_t *nonce, size_t nonce_len,
                              const uint8_t *ad, size_t ad_len,
                              const uint8_t *key, size_t key_len)
{
    /* 1. pointer sanity */
    if (out == NULL && dlen != 0u) {
        return CRYPTO_ERR_INVALID_ARG;
    }
    if (!enc && (tag == NULL || key == NULL || nonce == NULL)) {
        return CRYPTO_ERR_INVALID_ARG;
    }
    if (enc && (key == NULL || nonce == NULL)) {
        return CRYPTO_ERR_INVALID_ARG;
    }
    /* encrypt always writes the 16-byte tag even for an empty message */
    if (enc && tag == NULL) {
        return CRYPTO_ERR_INVALID_ARG;
    }
    if (in == NULL && dlen != 0u) {
        return CRYPTO_ERR_INVALID_ARG;
    }
    if (ad == NULL && ad_len != 0u) {
        return CRYPTO_ERR_INVALID_ARG;
    }
    /* 2. sizes */
    if (nonce_len != CF_BEARSSL_AES_GCM_NONCE_SIZE) {
        return CRYPTO_ERR_INVALID_ARG;
    }
    if (tag_len != CF_BEARSSL_AES_GCM_TAG_SIZE) {
        return CRYPTO_ERR_INVALID_ARG;
    }
    if (dlen > CF_BEARSSL_AES_GCM_MAX_PT || ad_len > CF_BEARSSL_AES_GCM_MAX_AD) {
        return CRYPTO_ERR_INVALID_ARG;
    }
    if (!is_valid_key_len(key_len)) {
        return CRYPTO_ERR_INVALID_ARG;
    }
    /* 3. overlap: outputs must not alias any other buffer */
    if (out != NULL && in != NULL && cf_spans_overlap(out, dlen, in, dlen)) {
        return CRYPTO_ERR_INVALID_ARG;
    }
    if (out != NULL && ad != NULL && cf_spans_overlap(out, dlen, ad, ad_len)) {
        return CRYPTO_ERR_INVALID_ARG;
    }
    if (out != NULL &&
        (cf_spans_overlap(out, dlen, key, key_len) ||
         cf_spans_overlap(out, dlen, nonce, 12u))) {
        return CRYPTO_ERR_INVALID_ARG;
    }
    if (ad != NULL && cf_spans_overlap(tag, 16u, ad, ad_len)) {
        return CRYPTO_ERR_INVALID_ARG;
    }
    if (cf_spans_overlap(tag, 16u, in, dlen) ||
        cf_spans_overlap(tag, 16u, key, key_len) ||
        cf_spans_overlap(tag, 16u, nonce, 12u) ||
        cf_spans_overlap(tag, 16u, out, dlen)) {
        return CRYPTO_ERR_INVALID_ARG;
    }
    return CRYPTO_OK;
}

/*
 * Validate the combined-form arguments. out is the writable output span
 * of length need; in is the message input span (pt for encrypt, the full
 * ct||tag blob for decrypt) of length in_len.
 */
static int gcm_check_combined(int enc, const uint8_t *out, const uint8_t *in,
                              size_t in_len, size_t need,
                              const uint8_t *nonce, size_t nonce_len,
                              const uint8_t *ad, size_t ad_len,
                              const uint8_t *key, size_t key_len)
{
    /* 1. pointer sanity: combined encrypt always writes need >= 16 */
    if (out == NULL && (enc || need != 0u)) {
        return CRYPTO_ERR_INVALID_ARG;
    }
    if (in == NULL && in_len != 0u) {
        return CRYPTO_ERR_INVALID_ARG;
    }
    if (nonce == NULL || key == NULL) {
        return CRYPTO_ERR_INVALID_ARG;
    }
    if (ad == NULL && ad_len != 0u) {
        return CRYPTO_ERR_INVALID_ARG;
    }
    /* 2. sizes */
    if (nonce_len != CF_BEARSSL_AES_GCM_NONCE_SIZE) {
        return CRYPTO_ERR_INVALID_ARG;
    }
    if (in_len > CF_BEARSSL_AES_GCM_MAX_PT || ad_len > CF_BEARSSL_AES_GCM_MAX_AD) {
        return CRYPTO_ERR_INVALID_ARG;
    }
    if (!is_valid_key_len(key_len)) {
        return CRYPTO_ERR_INVALID_ARG;
    }
    /* 3. overlap */
    if (out != NULL && in != NULL && cf_spans_overlap(out, need, in, in_len)) {
        return CRYPTO_ERR_INVALID_ARG;
    }
    if (out != NULL && ad != NULL && cf_spans_overlap(out, need, ad, ad_len)) {
        return CRYPTO_ERR_INVALID_ARG;
    }
    if (out != NULL &&
        (cf_spans_overlap(out, need, key, key_len) ||
         cf_spans_overlap(out, need, nonce, 12u))) {
        return CRYPTO_ERR_INVALID_ARG;
    }
    return CRYPTO_OK;
}

#define CF_AES_GCM_DETACHED_ENC(name, kl)                                     \
    int name(uint8_t *ct, uint8_t *tag, const uint8_t *pt, size_t pt_len,      \
             const uint8_t *nonce, size_t nonce_len, const uint8_t *ad,        \
             size_t ad_len, const uint8_t *key, size_t key_len)                \
    {                                                                         \
        int st;                                                                \
        st = gcm_check_detached(1, ct, pt, pt_len, tag, 16u, nonce,            \
                                nonce_len, ad, ad_len, key, key_len);          \
        if (key_len != (kl) && st == CRYPTO_OK) {                              \
            st = CRYPTO_ERR_INVALID_ARG;                                       \
        }                                                                      \
        if (st != CRYPTO_OK) {                                                 \
            return st;                                                         \
        }                                                                      \
        return gcm_encrypt(ct, pt, pt_len, tag, nonce, ad, ad_len, key,        \
                           key_len);                                           \
    }

#define CF_AES_GCM_DETACHED_DEC(name, kl)                                     \
    int name(uint8_t *pt, const uint8_t *ct, size_t ct_len,                    \
             const uint8_t *tag, size_t tag_len, const uint8_t *nonce,         \
             size_t nonce_len, const uint8_t *ad, size_t ad_len,               \
             const uint8_t *key, size_t key_len)                               \
    {                                                                         \
        int st;                                                                \
        st = gcm_check_detached(0, pt, ct, ct_len, tag, tag_len, nonce,        \
                                nonce_len, ad, ad_len, key, key_len);          \
        if (key_len != (kl) && st == CRYPTO_OK) {                              \
            st = CRYPTO_ERR_INVALID_ARG;                                       \
        }                                                                      \
        if (st != CRYPTO_OK) {                                                 \
            return st;                                                         \
        }                                                                      \
        return gcm_decrypt(pt, ct, ct_len, tag, nonce, ad, ad_len, key,        \
                           key_len);                                           \
    }

/*
 * Combined encryption. The total is computed in uint64_t and bounded against
 * SIZE_MAX before it is narrowed: the MAX_PT check inside is inert on a 32-bit
 * size_t, because 2^36-32 does not fit in one, so without the bound the
 * plaintext-plus-tag total could wrap into a small length that the capacity
 * check would then accept.
 */
#define CF_AES_GCM_COMBINED_ENC(name, kl)                                     \
    int name(uint8_t *out, size_t out_len, size_t *written,                    \
             const uint8_t *pt, size_t pt_len, const uint8_t *nonce,           \
             size_t nonce_len, const uint8_t *ad, size_t ad_len,               \
             const uint8_t *key, size_t key_len)                               \
    {                                                                         \
        int st;                                                                \
        uint64_t need64;                                                       \
        size_t need;                                                           \
        if (written != NULL) {                                                 \
            /* OQ-2: the counter is optional; an aliased counter is refused    \
             * before anything is written through it. */                       \
            if (cf_spans_overlap(written, sizeof *written, out, out_len) ||    \
                cf_spans_overlap(written, sizeof *written, pt, pt_len) ||      \
                cf_spans_overlap(written, sizeof *written, nonce, nonce_len) ||\
                cf_spans_overlap(written, sizeof *written, ad, ad_len) ||      \
                cf_spans_overlap(written, sizeof *written, key, key_len)) {    \
                return CRYPTO_ERR_INVALID_ARG;                                 \
            }                                                                  \
            *written = 0u;                                                     \
        }                                                                      \
        if (pt_len > CF_BEARSSL_AES_GCM_MAX_PT) {                              \
            return CRYPTO_ERR_INVALID_ARG;                                     \
        }                                                                      \
        if (cf_add_overflow_u64((uint64_t)pt_len,                              \
                                (uint64_t)CF_BEARSSL_AES_GCM_TAG_SIZE,          \
                                &need64) != 0 ||                               \
            need64 > (uint64_t)SIZE_MAX) {                                     \
            return CRYPTO_ERR_INVALID_ARG;                                     \
        }                                                                      \
        need = (size_t)need64;                                                 \
        st = gcm_check_combined(1, out, pt, pt_len, need, nonce, nonce_len,    \
                                ad, ad_len, key, key_len);                     \
        if (key_len != (kl) && st == CRYPTO_OK) {                              \
            st = CRYPTO_ERR_INVALID_ARG;                                       \
        }                                                                      \
        if (st != CRYPTO_OK) {                                                 \
            return st;                                                         \
        }                                                                      \
        if (out_len < need) {                                                  \
            return CRYPTO_ERR_OUTPUT_TOO_SMALL;                                \
        }                                                                      \
        st = gcm_encrypt(out, pt, pt_len, out + pt_len, nonce, ad, ad_len,     \
                         key, key_len);                                        \
        if (st == CRYPTO_OK) {                                                 \
            if (written != NULL)                                                               *written = need;                                               \
        } else {                                                               \
            scrub_out(out, need);                                              \
        }                                                                      \
        return st;                                                             \
    }

#define CF_AES_GCM_COMBINED_DEC(name, kl)                                     \
    int name(uint8_t *out, size_t out_len, size_t *written,                    \
             const uint8_t *ct, size_t ct_len, const uint8_t *nonce,           \
             size_t nonce_len, const uint8_t *ad, size_t ad_len,               \
             const uint8_t *key, size_t key_len)                               \
    {                                                                         \
        int st;                                                                \
        size_t pt_len;                                                         \
        if (written != NULL) {                                                 \
            /* OQ-2: the counter is optional; an aliased counter is refused    \
             * before anything is written through it. */                       \
            if (cf_spans_overlap(written, sizeof *written, out, out_len) ||    \
                cf_spans_overlap(written, sizeof *written, ct, ct_len) ||      \
                cf_spans_overlap(written, sizeof *written, nonce, nonce_len) ||\
                cf_spans_overlap(written, sizeof *written, ad, ad_len) ||      \
                cf_spans_overlap(written, sizeof *written, key, key_len)) {    \
                return CRYPTO_ERR_INVALID_ARG;                                 \
            }                                                                  \
            *written = 0u;                                                     \
        }                                                                      \
        if (ct_len < 16u || ct_len - 16u > CF_BEARSSL_AES_GCM_MAX_PT) {        \
            return CRYPTO_ERR_INVALID_ARG;                                     \
        }                                                                      \
        pt_len = ct_len - 16u;                                                 \
        st = gcm_check_combined(0, out, ct, ct_len, pt_len, nonce,             \
                                nonce_len, ad, ad_len, key, key_len);          \
        if (key_len != (kl) && st == CRYPTO_OK) {                              \
            st = CRYPTO_ERR_INVALID_ARG;                                       \
        }                                                                      \
        if (st != CRYPTO_OK) {                                                 \
            return st;                                                         \
        }                                                                      \
        if (out_len < pt_len) {                                                \
            return CRYPTO_ERR_OUTPUT_TOO_SMALL;                                \
        }                                                                      \
        st = gcm_decrypt(out, ct, pt_len, ct + pt_len, nonce, ad, ad_len,      \
                         key, key_len);                                        \
        if (st == CRYPTO_OK) {                                                 \
            if (written != NULL)                                                               *written = pt_len;                                             \
        }                                                                      \
        return st;                                                             \
    }

CF_AES_GCM_DETACHED_ENC(cf_bearssl_aes128_gcm_encrypt_detached, 16u)
CF_AES_GCM_DETACHED_DEC(cf_bearssl_aes128_gcm_decrypt_detached, 16u)
CF_AES_GCM_DETACHED_ENC(cf_bearssl_aes192_gcm_encrypt_detached, 24u)
CF_AES_GCM_DETACHED_DEC(cf_bearssl_aes192_gcm_decrypt_detached, 24u)
CF_AES_GCM_DETACHED_ENC(cf_bearssl_aes256_gcm_encrypt_detached, 32u)
CF_AES_GCM_DETACHED_DEC(cf_bearssl_aes256_gcm_decrypt_detached, 32u)

CF_AES_GCM_COMBINED_ENC(cf_bearssl_aes128_gcm_encrypt_combined, 16u)
CF_AES_GCM_COMBINED_DEC(cf_bearssl_aes128_gcm_decrypt_combined, 16u)
CF_AES_GCM_COMBINED_ENC(cf_bearssl_aes192_gcm_encrypt_combined, 24u)
CF_AES_GCM_COMBINED_DEC(cf_bearssl_aes192_gcm_decrypt_combined, 24u)
CF_AES_GCM_COMBINED_ENC(cf_bearssl_aes256_gcm_encrypt_combined, 32u)
CF_AES_GCM_COMBINED_DEC(cf_bearssl_aes256_gcm_decrypt_combined, 32u)
