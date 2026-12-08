/*
 * Foundation wrapper: BearSSL 0.6 AES block primitive and AES-GCM.
 *
 * Own code (CryptoLab): allocation-free, strict C17, no globals, no
 * initialization requirement. It validates every call according to the
 * descriptor contract and drives the imported bitsliced constant-time
 * BearSSL kernels (src/foundation/upstream/bearssl, D-4 compliant: only
 * aes_ct64*, gcm.c and ghash_ctmul.c are linked; no table-based AES is
 * imported).
 *
 * Offered algorithms (fixed):
 *   aes-128 / aes-192 / aes-256  CRYPTO_ALG_CIPHER, single 16-byte block
 *       encrypt/decrypt only. No CBC/CTR/OFB/CFB/ECB mode is exposed
 *       (spec section 5.5); the CTR path exists only inside AES-GCM.
 *   aes-128-gcm / aes-192-gcm / aes-256-gcm  CRYPTO_ALG_AEAD, 96-bit
 *       nonce only, 128-bit tag only. Other nonce lengths and shorter
 *       tags are deliberately not offered: GCM nonce hashing outside the
 *       96-bit domain is length-extension sensitive in some proofs, and
 *       truncated tags weaken authentication; both are excluded.
 */
#ifndef CF_BEARSSL_H
#define CF_BEARSSL_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Fixed sizes of the offered surface (authoritative: the registry
 * descriptors in src/crypto.c). */
#define CF_BEARSSL_AES_BLOCK_SIZE   16u
#define CF_BEARSSL_AES_GCM_NONCE_SIZE 12u
#define CF_BEARSSL_AES_GCM_TAG_SIZE   16u

/*
 * Largest plaintext the wrapper accepts for AES-GCM.
 *
 * BearSSL's CTR core advances a uint32_t block counter (J0 = nonce||1,
 * encryption starts at counter 2, the tag uses counter 1), so at most
 * 2^32-2 counter blocks may be consumed per invocation. 2^39-256 bytes is
 * the NIST SP 800-38D limit; the counter bound is stricter and is the one
 * enforced here. 68719476704 = 16 * (2^32 - 2).
 */
#define CF_BEARSSL_AES_GCM_MAX_PT 68719476704u
#define CF_BEARSSL_AES_GCM_MAX_AD                                 \
    ((size_t)((uint64_t)0xFFFFFFFFFFFFFFFFu >> 3))

/*
 * Streaming contexts.
 *
 * AES is registered as a single-block primitive and AES-GCM as a one-shot
 * AEAD: neither exposes ctx_* operations, so every context size below is
 * 0 with alignment 1. The macros exist for registry uniformity; no caller
 * memory is ever required.
 */
#define CF_BEARSSL_AES128_CTX_SIZE 0u
#define CF_BEARSSL_AES128_CTX_ALIGN 1u
#define CF_BEARSSL_AES192_CTX_SIZE 0u
#define CF_BEARSSL_AES192_CTX_ALIGN 1u
#define CF_BEARSSL_AES256_CTX_SIZE 0u
#define CF_BEARSSL_AES256_CTX_ALIGN 1u
#define CF_BEARSSL_AES128_GCM_CTX_SIZE 0u
#define CF_BEARSSL_AES128_GCM_CTX_ALIGN 1u
#define CF_BEARSSL_AES192_GCM_CTX_SIZE 0u
#define CF_BEARSSL_AES192_GCM_CTX_ALIGN 1u
#define CF_BEARSSL_AES256_GCM_CTX_SIZE 0u
#define CF_BEARSSL_AES256_GCM_CTX_ALIGN 1u

/*
 * Single-block AES (FIPS-197). out/in are exactly 16 bytes, key exactly
 * the ID's key size. out == in (in-place) is defined; partially aliasing
 * buffers are rejected. On success CRYPTO_OK; on any rejected argument
 * CRYPTO_ERR_INVALID_ARG and the output is scrubbed when writable.
 */
int cf_bearssl_aes128_encrypt(uint8_t *out, const uint8_t *in,
                              const uint8_t *key);
int cf_bearssl_aes128_decrypt(uint8_t *out, const uint8_t *in,
                              const uint8_t *key);
int cf_bearssl_aes192_encrypt(uint8_t *out, const uint8_t *in,
                              const uint8_t *key);
int cf_bearssl_aes192_decrypt(uint8_t *out, const uint8_t *in,
                              const uint8_t *key);
int cf_bearssl_aes256_encrypt(uint8_t *out, const uint8_t *in,
                              const uint8_t *key);
int cf_bearssl_aes256_decrypt(uint8_t *out, const uint8_t *in,
                              const uint8_t *key);

/*
 * AES-GCM, detached form: tag is written to its own 16-byte buffer.
 * nonce_len MUST be 12, tag_len (decrypt) MUST be 16, key_len MUST be the
 * ID's key size. A zero-length plaintext may pass pt == NULL; AAD may be
 * empty (ad == NULL, ad_len == 0). ct == pt is NOT accepted (in-place is
 * not offered). On decrypt authentication failure the plaintext output is
 * fully scrubbed and CRYPTO_ERR_VERIFY is returned; no unauthenticated
 * plaintext ever survives in the output.
 */
int cf_bearssl_aes128_gcm_encrypt_detached(uint8_t *ct, uint8_t *tag,
                                           const uint8_t *pt, size_t pt_len,
                                           const uint8_t *nonce,
                                           size_t nonce_len,
                                           const uint8_t *ad, size_t ad_len,
                                           const uint8_t *key,
                                           size_t key_len);
int cf_bearssl_aes128_gcm_decrypt_detached(uint8_t *pt,
                                           const uint8_t *ct, size_t ct_len,
                                           const uint8_t *tag,
                                           size_t tag_len,
                                           const uint8_t *nonce,
                                           size_t nonce_len,
                                           const uint8_t *ad, size_t ad_len,
                                           const uint8_t *key,
                                           size_t key_len);
int cf_bearssl_aes192_gcm_encrypt_detached(uint8_t *ct, uint8_t *tag,
                                           const uint8_t *pt, size_t pt_len,
                                           const uint8_t *nonce,
                                           size_t nonce_len,
                                           const uint8_t *ad, size_t ad_len,
                                           const uint8_t *key,
                                           size_t key_len);
int cf_bearssl_aes192_gcm_decrypt_detached(uint8_t *pt,
                                           const uint8_t *ct, size_t ct_len,
                                           const uint8_t *tag,
                                           size_t tag_len,
                                           const uint8_t *nonce,
                                           size_t nonce_len,
                                           const uint8_t *ad, size_t ad_len,
                                           const uint8_t *key,
                                           size_t key_len);
int cf_bearssl_aes256_gcm_encrypt_detached(uint8_t *ct, uint8_t *tag,
                                           const uint8_t *pt, size_t pt_len,
                                           const uint8_t *nonce,
                                           size_t nonce_len,
                                           const uint8_t *ad, size_t ad_len,
                                           const uint8_t *key,
                                           size_t key_len);
int cf_bearssl_aes256_gcm_decrypt_detached(uint8_t *pt,
                                           const uint8_t *ct, size_t ct_len,
                                           const uint8_t *tag,
                                           size_t tag_len,
                                           const uint8_t *nonce,
                                           size_t nonce_len,
                                           const uint8_t *ad, size_t ad_len,
                                           const uint8_t *key,
                                           size_t key_len);

/*
 * AES-GCM, combined form: the tag occupies the last 16 bytes of the
 * output/blob (encrypt: out[0..pt_len) ciphertext, out[pt_len..pt_len+16)
 * tag; decrypt: ct[0..ct_len-16) ciphertext, ct[ct_len-16..ct_len) tag).
 * *written receives the number of bytes produced (0 on any failure); it may
 * be NULL and must not overlap any other buffer of the call (then
 * CRYPTO_ERR_INVALID_ARG, pointer untouched).
 * encrypt_combined needs out_len >= pt_len + 16, decrypt_combined needs
 * out_len >= ct_len - 16; anything smaller returns
 * CRYPTO_ERR_OUTPUT_TOO_SMALL with the output untouched. ct_len < 16 on
 * decrypt_combined is a structural error: CRYPTO_ERR_INVALID_ARG.
 * Buffers must not overlap (see detached notes); out == ct is rejected.
 */
int cf_bearssl_aes128_gcm_encrypt_combined(uint8_t *out, size_t out_len,
                                           size_t *written,
                                           const uint8_t *pt, size_t pt_len,
                                           const uint8_t *nonce,
                                           size_t nonce_len,
                                           const uint8_t *ad, size_t ad_len,
                                           const uint8_t *key,
                                           size_t key_len);
int cf_bearssl_aes128_gcm_decrypt_combined(uint8_t *out, size_t out_len,
                                           size_t *written,
                                           const uint8_t *ct, size_t ct_len,
                                           const uint8_t *nonce,
                                           size_t nonce_len,
                                           const uint8_t *ad, size_t ad_len,
                                           const uint8_t *key,
                                           size_t key_len);
int cf_bearssl_aes192_gcm_encrypt_combined(uint8_t *out, size_t out_len,
                                           size_t *written,
                                           const uint8_t *pt, size_t pt_len,
                                           const uint8_t *nonce,
                                           size_t nonce_len,
                                           const uint8_t *ad, size_t ad_len,
                                           const uint8_t *key,
                                           size_t key_len);
int cf_bearssl_aes192_gcm_decrypt_combined(uint8_t *out, size_t out_len,
                                           size_t *written,
                                           const uint8_t *ct, size_t ct_len,
                                           const uint8_t *nonce,
                                           size_t nonce_len,
                                           const uint8_t *ad, size_t ad_len,
                                           const uint8_t *key,
                                           size_t key_len);
int cf_bearssl_aes256_gcm_encrypt_combined(uint8_t *out, size_t out_len,
                                           size_t *written,
                                           const uint8_t *pt, size_t pt_len,
                                           const uint8_t *nonce,
                                           size_t nonce_len,
                                           const uint8_t *ad, size_t ad_len,
                                           const uint8_t *key,
                                           size_t key_len);
int cf_bearssl_aes256_gcm_decrypt_combined(uint8_t *out, size_t out_len,
                                           size_t *written,
                                           const uint8_t *ct, size_t ct_len,
                                           const uint8_t *nonce,
                                           size_t nonce_len,
                                           const uint8_t *ad, size_t ad_len,
                                           const uint8_t *key,
                                           size_t key_len);

#ifdef __cplusplus
}
#endif

#endif /* CF_BEARSSL_H */
