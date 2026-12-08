/*
 * cf_blake2.h -- CryptoLab Foundation wrapper for the imported BLAKE2
 * reference implementation (Group D). Own code: allocation-free, no global
 * state, strict C17.
 *
 * Surface (registry IDs blake2b, blake2s, blake2b-keyed, blake2s-keyed):
 *   - unkeyed variable-output hashing (1..64 bytes for BLAKE2b, 1..32 for
 *     BLAKE2s) with a streaming lifecycle over caller-owned memory;
 *   - keyed hashing presented as a MAC with constant-time verification.
 *
 * Streaming contexts are opaque byte buffers of CF_BLAKE2*_CTX_SIZE bytes
 * with alignment CF_BLAKE2*_CTX_ALIGN; the wrapper never allocates them and
 * never keeps a pointer to them. Use-before-init and double-finalize return
 * CRYPTO_ERR_CONTEXT (detected through an in-band magic and a finalized
 * flag). Because BLAKE2 mixes the digest length into the IV, a shorter
 * digest must be requested at ctx init time (cf_blake2*_ctx_init_len, or
 * cf_blake2*_ctx_init_ex with the OUTPUT_SIZE parameter the registry table
 * carries at AT_INIT); the plain ctx_init is that call with no values and
 * ctx_finalize then requires out_len to equal it. One-shot calls accept any
 * length in [1, max]. The keyed MAC has no parameterised init: its key is an
 * argument of ctx_init, which ctx_init_ex cannot take.
 *
 * The keyed MAC treats the key as a secret: the wrapper drives the upstream
 * through a context it owns on its own stack and scrubs that context (and
 * every temporary holding tag material) on every exit path.
 *
 * All functions return crypto_status values; see include/crypto.h.
 */
#ifndef CF_BLAKE2_H
#define CF_BLAKE2_H

#include <stddef.h>
#include <stdint.h>

#include "crypto.h"

#define CF_BLAKE2B_OUT_MAX 64u   /* BLAKE2B_OUTBYTES  */
#define CF_BLAKE2S_OUT_MAX 32u   /* BLAKE2S_OUTBYTES  */
#define CF_BLAKE2B_BLOCK 128u    /* BLAKE2B_BLOCKBYTES */
#define CF_BLAKE2S_BLOCK 64u     /* BLAKE2S_BLOCKBYTES */

/* Context buffer requirements for the streaming entry points below. */
#define CF_BLAKE2B_CTX_SIZE 288u
#define CF_BLAKE2B_CTX_ALIGN 8u
#define CF_BLAKE2S_CTX_SIZE 160u
#define CF_BLAKE2S_CTX_ALIGN 8u

/* ------------------------------------------------------------------ */
/* CRYPTO_ALG_HASH: blake2b                                            */
/* ------------------------------------------------------------------ */
int cf_blake2b_hash(uint8_t *out, size_t out_len,
                    const uint8_t *in, size_t in_len);
int cf_blake2b_ctx_init(void *ctx);
/* Streaming with a digest shorter than 64 bytes; 1 <= out_len <= 64. */
int cf_blake2b_ctx_init_len(void *ctx, size_t out_len);
int cf_blake2b_ctx_init_ex(void *ctx, const crypto_param_value *vals,
                           size_t count);
int cf_blake2b_ctx_update(void *ctx, const uint8_t *in, size_t in_len);
int cf_blake2b_ctx_finalize(void *ctx, uint8_t *out, size_t out_len);
int cf_blake2b_ctx_reset(void *ctx);
void cf_blake2b_ctx_clear(void *ctx);

/* ------------------------------------------------------------------ */
/* CRYPTO_ALG_HASH: blake2s                                            */
/* ------------------------------------------------------------------ */
int cf_blake2s_hash(uint8_t *out, size_t out_len,
                    const uint8_t *in, size_t in_len);
int cf_blake2s_ctx_init(void *ctx);
int cf_blake2s_ctx_init_len(void *ctx, size_t out_len);
int cf_blake2s_ctx_init_ex(void *ctx, const crypto_param_value *vals,
                           size_t count);
int cf_blake2s_ctx_update(void *ctx, const uint8_t *in, size_t in_len);
int cf_blake2s_ctx_finalize(void *ctx, uint8_t *out, size_t out_len);
int cf_blake2s_ctx_reset(void *ctx);
void cf_blake2s_ctx_clear(void *ctx);

/* ------------------------------------------------------------------ */
/* CRYPTO_ALG_MAC: blake2b-keyed (nonceless; name/suffix unused)       */
/* Key: 1..64 bytes (key_size default 64). Tag: 1..64 bytes.           */
/* ------------------------------------------------------------------ */
int cf_blake2b_keyed_generate(uint8_t *tag, size_t tag_len,
                              const uint8_t *key, size_t key_len,
                              const uint8_t *nonce, size_t nonce_len,
                              const uint8_t *msg, size_t msg_len);
int cf_blake2b_keyed_verify(const uint8_t *tag, size_t tag_len,
                            const uint8_t *key, size_t key_len,
                            const uint8_t *nonce, size_t nonce_len,
                            const uint8_t *msg, size_t msg_len);
/* Streaming keyed context: the tag length is fixed at init to the
 * descriptor default (64); nonce must be NULL/0. */
int cf_blake2b_keyed_ctx_init(void *ctx, const uint8_t *key, size_t key_len,
                              const uint8_t *nonce, size_t nonce_len);
int cf_blake2b_keyed_ctx_update(void *ctx, const uint8_t *in, size_t in_len);
int cf_blake2b_keyed_ctx_generate(void *ctx, uint8_t *tag, size_t tag_len);
int cf_blake2b_keyed_ctx_verify(void *ctx, const uint8_t *tag, size_t tag_len);
void cf_blake2b_keyed_ctx_clear(void *ctx);

/* ------------------------------------------------------------------ */
/* CRYPTO_ALG_MAC: blake2s-keyed -- key 1..32, tag 1..32               */
/* ------------------------------------------------------------------ */
int cf_blake2s_keyed_generate(uint8_t *tag, size_t tag_len,
                              const uint8_t *key, size_t key_len,
                              const uint8_t *nonce, size_t nonce_len,
                              const uint8_t *msg, size_t msg_len);
int cf_blake2s_keyed_verify(const uint8_t *tag, size_t tag_len,
                            const uint8_t *key, size_t key_len,
                            const uint8_t *nonce, size_t nonce_len,
                            const uint8_t *msg, size_t msg_len);
int cf_blake2s_keyed_ctx_init(void *ctx, const uint8_t *key, size_t key_len,
                              const uint8_t *nonce, size_t nonce_len);
int cf_blake2s_keyed_ctx_update(void *ctx, const uint8_t *in, size_t in_len);
int cf_blake2s_keyed_ctx_generate(void *ctx, uint8_t *tag, size_t tag_len);
int cf_blake2s_keyed_ctx_verify(void *ctx, const uint8_t *tag, size_t tag_len);
void cf_blake2s_keyed_ctx_clear(void *ctx);

#endif /* CF_BLAKE2_H */
