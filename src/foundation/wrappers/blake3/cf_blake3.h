/*
 * cf_blake3.h -- CryptoLab Foundation wrapper for the imported BLAKE3
 * portable implementation (Group D). Own code: allocation-free, no mutable
 * globals, no runtime CPU dispatch, strict C17.
 *
 * Registry surface:
 *   - "blake3"          CRYPTO_ALG_XOF  (one-shot xof() covers the 32-byte
 *                                        default-length hash mode; squeeze
 *                                        gives arbitrary extension)
 *   - "blake3-keyed"    CRYPTO_ALG_MAC  (32-byte key, 32-byte tag,
 *                                        constant-time verify)
 *   - "blake3-derive-key" CRYPTO_ALG_KDF (salt must be NULL/0; the context
 *                                        string is passed as info and must
 *                                        be non-empty printable ASCII)
 *
 * Contexts are caller-owned byte buffers of CF_BLAKE3_CTX_SIZE bytes,
 * 8-aligned; the wrapper stores no pointer to them. Use-before-init and
 * illegal lifecycle transitions return CRYPTO_ERR_CONTEXT (in-band magic +
 * state flags). XOF discipline: all absorb calls must precede the first
 * squeeze; squeeze may then run across any number of calls, bounded in total
 * by CF_BLAKE3_XOF_MAX_OUTPUT (tracked with a byte seek
 * offset fed to blake3_hasher_finalize_seek).
 *
 * All functions return crypto_status values; see include/crypto.h.
 */
#ifndef CF_BLAKE3_H
#define CF_BLAKE3_H

#include <stddef.h>
#include <stdint.h>

#define CF_BLAKE3_KEY_LEN 32u
#define CF_BLAKE3_OUT_LEN 32u
#define CF_BLAKE3_BLOCK_LEN 64u
#define CF_BLAKE3_CHUNK_LEN 1024u

/* Context buffer requirement (blake3_hasher is ~1912 bytes; the wrapper
 * adds a small header, see the _Static_assert in cf_blake3.c). */
#define CF_BLAKE3_CTX_SIZE 2048u
#define CF_BLAKE3_CTX_ALIGN 8u

/* Wrapper resource limits (manifest resource_limits; BLAKE3 itself is
 * unbounded): */
#define CF_BLAKE3_XOF_MAX_OUTPUT 0xFFFFFFFFu   /* 4 GiB per squeeze plan */
#define CF_BLAKE3_KDF_MAX_OUTPUT 0x00100000u   /* 1 MiB derived material */
#define CF_BLAKE3_CONTEXT_MAX 1024u            /* derive-key context string */

/* ------------------------------------------------------------------ */
/* CRYPTO_ALG_XOF: blake3                                             */
/* ------------------------------------------------------------------ */
int cf_blake3_xof(uint8_t *out, size_t out_len,
                  const uint8_t *in, size_t in_len);
int cf_blake3_ctx_init(void *ctx);
int cf_blake3_absorb(void *ctx, const uint8_t *in, size_t in_len);
int cf_blake3_finalize(void *ctx); /* optional commit step; may be called
                                      before squeezing, idempotent        */
int cf_blake3_squeeze(void *ctx, uint8_t *out, size_t out_len);
int cf_blake3_ctx_reset(void *ctx);
void cf_blake3_ctx_clear(void *ctx);

/* ------------------------------------------------------------------ */
/* CRYPTO_ALG_MAC: blake3-keyed                                       */
/* ------------------------------------------------------------------ */
int cf_blake3_keyed_generate(uint8_t *tag, size_t tag_len,
                             const uint8_t *key, size_t key_len,
                             const uint8_t *nonce, size_t nonce_len,
                             const uint8_t *msg, size_t msg_len);
int cf_blake3_keyed_verify(const uint8_t *tag, size_t tag_len,
                           const uint8_t *key, size_t key_len,
                           const uint8_t *nonce, size_t nonce_len,
                           const uint8_t *msg, size_t msg_len);
int cf_blake3_keyed_ctx_init(void *ctx, const uint8_t *key, size_t key_len,
                             const uint8_t *nonce, size_t nonce_len);
int cf_blake3_keyed_ctx_update(void *ctx, const uint8_t *in, size_t in_len);
int cf_blake3_keyed_ctx_generate(void *ctx, uint8_t *tag, size_t tag_len);
int cf_blake3_keyed_ctx_verify(void *ctx, const uint8_t *tag, size_t tag_len);
void cf_blake3_keyed_ctx_clear(void *ctx);

/* ------------------------------------------------------------------ */
/* CRYPTO_ALG_KDF: blake3-derive-key                                  */
/* ------------------------------------------------------------------ */
int cf_blake3_derive_key(uint8_t *out, size_t out_len,
                         const uint8_t *secret, size_t secret_len,
                         const uint8_t *salt, size_t salt_len,
                         const uint8_t *info, size_t info_len);

#endif /* CF_BLAKE3_H */
