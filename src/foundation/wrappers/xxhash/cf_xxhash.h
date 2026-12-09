/*
 * cf_xxh.h -- CryptoLab Foundation wrapper for the imported xxHash v0.8.4
 * scalar backend (Group H, owner decisions RD-2, D-7, D-8). Own code:
 * allocation-free, no global state, strict C17.
 *
 * Surface (registry IDs xxh32, xxh64, xxh3-64, xxh3-128): one-shot hashing,
 * seeded one-shot hashing and a streaming lifecycle over caller-owned
 * memory. All four descriptors publish a fixed output size (4, 8, 8, 16
 * bytes) written little-endian; for xxh3-128 that means the low 64 bits of
 * the XXH128 value first, then the high 64 bits, which is NOT the byte order
 * of upstream's XXH128_canonicalFromHash (big-endian).
 *
 * SECURITY POSITION: xxHash family functions are distribution-oriented
 * hashes. They are not collision resistant, are not keyed, must not be used
 * for integrity, and must not be trusted with secret inputs (a seed is a
 * public parameter, not a key). Their inputs are public by contract, so they
 * sit outside the constant-time rules -- see the class-N justification in
 * README.md and the Foundation grouping review of 2026-12-05 (internal working record).
 *
 * Seed widths: the API carries a uint64_t seed for every variant. XXH32's
 * own seed is 32 bits (PRIME32-based avalanche), so a seeded XXH32 call whose
 * seed exceeds 0xFFFFFFFF returns CRYPTO_ERR_INVALID_ARG rather than being
 * silently truncated. XXH64, XXH3-64 and XXH3-128 accept the full 64 bits.
 *
 * Upstream entry points that allocate (XXH*_createState / _freeState), that
 * take a caller-supplied secret (XXH3_*_withSecret*, XXH3_generateSecret*)
 * and the x86 runtime-dispatch unit are deliberately not exposed: the first
 * pair conflicts with the caller-owned-buffer contract (D-13) and the
 * secret/keysurface is not part of the approved registry (RD-2).
 *
 * Contexts are opaque byte buffers of CF_XXH*_CTX_SIZE bytes with alignment
 * CF_XXH*_CTX_ALIGN (xxh3 needs 64 because upstream's accumulator buffer
 * carries that alignment attribute). Use-before-init and double-finalize
 * return CRYPTO_ERR_CONTEXT, detected through an in-band magic and a
 * finalized flag.
 *
 * All functions return crypto_status values; see include/crypto.h.
 */
#ifndef CF_XXH_H
#define CF_XXH_H

#include <stddef.h>
#include <stdint.h>

#define CF_XXH32_OUT_SIZE 4u
#define CF_XXH64_OUT_SIZE 8u
#define CF_XXH3_64_OUT_SIZE 8u
#define CF_XXH3_128_OUT_SIZE 16u

/* Measured against the imported headers with -DXXH_VECTOR=XXH_SCALAR; each
 * one is re-checked by a _Static_assert in cf_xxh.c, so a change of upstream
 * revision or of the active configuration fails the build instead of
 * overflowing a caller context. */
#define CF_XXH32_CTX_SIZE 56u
#define CF_XXH32_CTX_ALIGN 4u
#define CF_XXH64_CTX_SIZE 96u
#define CF_XXH64_CTX_ALIGN 8u
#define CF_XXH3_CTX_SIZE 640u
#define CF_XXH3_CTX_ALIGN 64u

/* ------------------------------------------------------------------ */
/* xxh32                                                               */
/* ------------------------------------------------------------------ */
int cf_xxh32_hash(uint8_t *out, size_t out_len, const uint8_t *in,
                  size_t in_len);
int cf_xxh32_hash_seeded(uint8_t *out, size_t out_len, const uint8_t *in,
                         size_t in_len, uint64_t seed);
int cf_xxh32_ctx_init(void *ctx);
int cf_xxh32_ctx_init_seeded(void *ctx, uint64_t seed);
int cf_xxh32_ctx_update(void *ctx, const uint8_t *in, size_t in_len);
int cf_xxh32_ctx_finalize(void *ctx, uint8_t *out, size_t out_len);
void cf_xxh32_ctx_clear(void *ctx);

/* ------------------------------------------------------------------ */
/* xxh64                                                               */
/* ------------------------------------------------------------------ */
int cf_xxh64_hash(uint8_t *out, size_t out_len, const uint8_t *in,
                  size_t in_len);
int cf_xxh64_hash_seeded(uint8_t *out, size_t out_len, const uint8_t *in,
                         size_t in_len, uint64_t seed);
int cf_xxh64_ctx_init(void *ctx);
int cf_xxh64_ctx_init_seeded(void *ctx, uint64_t seed);
int cf_xxh64_ctx_update(void *ctx, const uint8_t *in, size_t in_len);
int cf_xxh64_ctx_finalize(void *ctx, uint8_t *out, size_t out_len);
void cf_xxh64_ctx_clear(void *ctx);

/* ------------------------------------------------------------------ */
/* xxh3-64                                                             */
/* ------------------------------------------------------------------ */
int cf_xxh3_64_hash(uint8_t *out, size_t out_len, const uint8_t *in,
                    size_t in_len);
int cf_xxh3_64_hash_seeded(uint8_t *out, size_t out_len, const uint8_t *in,
                           size_t in_len, uint64_t seed);
int cf_xxh3_64_ctx_init(void *ctx);
int cf_xxh3_64_ctx_init_seeded(void *ctx, uint64_t seed);
int cf_xxh3_64_ctx_update(void *ctx, const uint8_t *in, size_t in_len);
int cf_xxh3_64_ctx_finalize(void *ctx, uint8_t *out, size_t out_len);
void cf_xxh3_64_ctx_clear(void *ctx);

/* ------------------------------------------------------------------ */
/* xxh3-128                                                            */
/* ------------------------------------------------------------------ */
int cf_xxh3_128_hash(uint8_t *out, size_t out_len, const uint8_t *in,
                     size_t in_len);
int cf_xxh3_128_hash_seeded(uint8_t *out, size_t out_len, const uint8_t *in,
                            size_t in_len, uint64_t seed);
int cf_xxh3_128_ctx_init(void *ctx);
int cf_xxh3_128_ctx_init_seeded(void *ctx, uint64_t seed);
int cf_xxh3_128_ctx_update(void *ctx, const uint8_t *in, size_t in_len);
int cf_xxh3_128_ctx_finalize(void *ctx, uint8_t *out, size_t out_len);
void cf_xxh3_128_ctx_clear(void *ctx);

#endif /* CF_XXH_H */
