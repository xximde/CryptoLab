/*
 * cf_xkcp.h -- CryptoLab Foundation wrapper for the imported XKCP portable C
 * (Group C). Own code: allocation-free, no mutable globals, no TLS, no
 * initialization function, strict C17.
 *
 * Surface (registry IDs xof_cshake128, xof_cshake256, xof_turboshake128,
 * xof_turboshake256, xof_kt128, xof_kt256, mac_kmac128, mac_kmac256):
 *   - SP 800-185 cSHAKE128/256 with the function-name N and the customization
 *     string S, i.e. also SHAKE128/256 (empty N and S is exactly SHAKE,
 *     SP 800-185 section 6.2);
 *   - KMAC128/256 as a MAC with constant-time verification and an arbitrary
 *     tag length;
 *   - TurboSHAKE128/256 (RFC 9861, Keccak-p[1600] with 12 rounds) and the
 *     KangarooTwelve family, KT128 and KT256 (RFC 9861 section 3; KT256 uses
 *     capacity 512 and 64-byte chaining values, it is not KT128 squeezed
 *     longer).
 *
 * Context memory belongs to the caller (owner decision D-13). A streaming
 * context is an opaque buffer of CF_XKCP_*_CTX_SIZE bytes aligned to
 * CF_XKCP_*_CTX_ALIGN; the wrapper never allocates it, never stores a pointer
 * to it and never keeps any state outside it. The upstream instance struct is
 * embedded in the context, not malloc'd. A context that was never initialised,
 * was cleared, was used after finalize or is double-finalised returns
 * CRYPTO_ERR_CONTEXT (detected through an in-band magic and a phase counter).
 * ctx_clear scrubs the whole declared context buffer with volatile stores.
 *
 * Parameter mapping for crypto_xof_ops.ctx_init_params(ctx, name, name_len,
 * suffix, suffix_len), all lengths in bytes:
 *   - cSHAKE:  name = N, suffix = S (either may be NULL/0);
 *   - TurboSHAKE: name must be NULL/0, suffix is the one-byte domain
 *     separation value D; NULL/0 selects D = CF_XKCP_TURBOSHAKE_DEFAULT_D
 *     (0x1F, the XOF application of RFC 9861 section 2). D must be in
 *     0x01..0x7F: 0 is the all-zero delimiter, and a high bit in D would
 *     merge with the first padding byte upstream absorbs separately.
 *   - KangarooTwelve: name must be NULL/0, suffix = the customization string C.
 * In every case an out-of-contract parameter set is rejected before the kernel
 * runs; nothing is half-initialised.
 *
 * Validation order follows the integration brief: pointer sanity, then sizes,
 * then overlap, then the kernel. On any error path an output buffer the wrapper
 * could have written is scrubbed, so no partial key material is left behind.
 *
 * Limits the wrapper enforces (see FOUNDATION_MANIFEST.json resource_limits):
 *   - every length must survive conversion to the upstream bit-oriented type
 *     without overflow, i.e. at most CF_XKCP_MAX_BYTES bytes;
 *   - a streaming KangarooTwelve customization is buffered in the context, so
 *     ctx_init_params accepts at most CF_XKCP_KT_CUSTOM_MAX bytes of C there.
 *     The one-shot path has no such cap.
 *   - ctx_reset() replays the parameters cached in the context. For cSHAKE the
 *     cache holds CF_XKCP_CSHAKE_PARAM_MAX bytes per string; a context created
 *     with longer N or S reports CRYPTO_ERR_UNSUPPORTED from ctx_reset() and
 *     must be re-created with ctx_init_params(). KMAC has no ctx_reset() at
 *     all: resetting would mean keeping the key in the context.
 *
 * All functions return crypto_status values; see include/crypto.h.
 */
#ifndef CF_XKCP_H
#define CF_XKCP_H

#include <stddef.h>
#include <stdint.h>

/* Largest byte length the upstream bit-oriented API can express (BitLength is
 * size_t and every conversion here is *8). */
#define CF_XKCP_MAX_BYTES ((size_t)(~(size_t)0u / 8u))

/* Context geometry, measured on the imported instances (KeccakP-1600 state is
 * 200 bytes, BitLength is size_t). cf_xkcp.c proves with _Static_assert that
 * the private context layout fits; the values carry a little headroom so a
 * 32-bit build (BitLength = uint32_t) also fits. */
#define CF_XKCP_CSHAKE_CTX_SIZE 448u
#define CF_XKCP_CSHAKE_CTX_ALIGN 8u
#define CF_XKCP_KMAC_CTX_SIZE 288u
#define CF_XKCP_KMAC_CTX_ALIGN 8u
#define CF_XKCP_TURBOSHAKE_CTX_SIZE 256u
#define CF_XKCP_TURBOSHAKE_CTX_ALIGN 8u
#define CF_XKCP_KT_CTX_SIZE 768u
#define CF_XKCP_KT_CTX_ALIGN 8u

/* The XOF application delimiter of TurboSHAKE (RFC 9861 section 2). */
#define CF_XKCP_TURBOSHAKE_DEFAULT_D 0x1Fu
/* Streaming KangarooTwelve customization buffer (one-shot is uncapped). */
#define CF_XKCP_KT_CUSTOM_MAX 256u
/* Per-string parameter cache used by cSHAKE ctx_reset(). */
#define CF_XKCP_CSHAKE_PARAM_MAX 64u

/* KMAC defaults, SP 800-185 sections 5.2/5.3 and 8.4. */
#define CF_XKCP_KMAC_TAG_DEFAULT 64u /* L = 512 bits            */
#define CF_XKCP_KMAC_TAG_MIN 8u      /* section 8.4.2 floor      */
#define CF_XKCP_KMAC_KEY_DEFAULT 32u
#define CF_XKCP_KMAC128_KEY_MIN 16u  /* section 8.4.1: key length */
#define CF_XKCP_KMAC256_KEY_MIN 32u  /*           >= strength      */

/* ------------------------------------------------------------------ */
/* CRYPTO_ALG_XOF: cshake128 / cshake256                               */
/* ------------------------------------------------------------------ */
/* One-shot with empty N and S; that is SHAKE128/SHAKE256 by SP 800-185 6.2. */
int cf_xkcp_cshake128(uint8_t *out, size_t out_len,
                      const uint8_t *in, size_t in_len);
int cf_xkcp_cshake256(uint8_t *out, size_t out_len,
                      const uint8_t *in, size_t in_len);
/* One-shot with the SP 800-185 strings; not part of the ops table. */
int cf_xkcp_cshake128_params(uint8_t *out, size_t out_len,
                             const uint8_t *in, size_t in_len,
                             const uint8_t *name, size_t name_len,
                             const uint8_t *suffix, size_t suffix_len);
int cf_xkcp_cshake256_params(uint8_t *out, size_t out_len,
                             const uint8_t *in, size_t in_len,
                             const uint8_t *name, size_t name_len,
                             const uint8_t *suffix, size_t suffix_len);

int cf_xkcp_cshake128_ctx_init(void *ctx);
int cf_xkcp_cshake128_ctx_init_params(void *ctx,
                                      const uint8_t *name, size_t name_len,
                                      const uint8_t *suffix, size_t suffix_len);
int cf_xkcp_cshake128_absorb(void *ctx, const uint8_t *in, size_t in_len);
int cf_xkcp_cshake128_finalize(void *ctx);
int cf_xkcp_cshake128_squeeze(void *ctx, uint8_t *out, size_t out_len);
int cf_xkcp_cshake128_ctx_reset(void *ctx);
void cf_xkcp_cshake128_ctx_clear(void *ctx);

int cf_xkcp_cshake256_ctx_init(void *ctx);
int cf_xkcp_cshake256_ctx_init_params(void *ctx,
                                      const uint8_t *name, size_t name_len,
                                      const uint8_t *suffix, size_t suffix_len);
int cf_xkcp_cshake256_absorb(void *ctx, const uint8_t *in, size_t in_len);
int cf_xkcp_cshake256_finalize(void *ctx);
int cf_xkcp_cshake256_squeeze(void *ctx, uint8_t *out, size_t out_len);
int cf_xkcp_cshake256_ctx_reset(void *ctx);
void cf_xkcp_cshake256_ctx_clear(void *ctx);

/* ------------------------------------------------------------------ */
/* CRYPTO_ALG_XOF: turboshake128 / turboshake256                       */
/* ------------------------------------------------------------------ */
/* One-shot with the XOF delimiter D = 0x1F. */
int cf_xkcp_turboshake128(uint8_t *out, size_t out_len,
                          const uint8_t *in, size_t in_len);
int cf_xkcp_turboshake256(uint8_t *out, size_t out_len,
                          const uint8_t *in, size_t in_len);
/* One-shot with an explicit domain separation byte: d must be 0x01..0x7F
 * (RFC 9861 2); anything else is CRYPTO_ERR_INVALID_ARG. */
int cf_xkcp_turboshake128_d(uint8_t *out, size_t out_len,
                            const uint8_t *in, size_t in_len, uint8_t d);
int cf_xkcp_turboshake256_d(uint8_t *out, size_t out_len,
                            const uint8_t *in, size_t in_len, uint8_t d);

int cf_xkcp_turboshake128_ctx_init(void *ctx);
int cf_xkcp_turboshake128_ctx_init_params(void *ctx,
                                          const uint8_t *name, size_t name_len,
                                          const uint8_t *suffix,
                                          size_t suffix_len);
int cf_xkcp_turboshake128_absorb(void *ctx, const uint8_t *in, size_t in_len);
int cf_xkcp_turboshake128_finalize(void *ctx);
int cf_xkcp_turboshake128_squeeze(void *ctx, uint8_t *out, size_t out_len);
int cf_xkcp_turboshake128_ctx_reset(void *ctx);
void cf_xkcp_turboshake128_ctx_clear(void *ctx);

int cf_xkcp_turboshake256_ctx_init(void *ctx);
int cf_xkcp_turboshake256_ctx_init_params(void *ctx,
                                          const uint8_t *name, size_t name_len,
                                          const uint8_t *suffix,
                                          size_t suffix_len);
int cf_xkcp_turboshake256_absorb(void *ctx, const uint8_t *in, size_t in_len);
int cf_xkcp_turboshake256_finalize(void *ctx);
int cf_xkcp_turboshake256_squeeze(void *ctx, uint8_t *out, size_t out_len);
int cf_xkcp_turboshake256_ctx_reset(void *ctx);
void cf_xkcp_turboshake256_ctx_clear(void *ctx);

/* ------------------------------------------------------------------ */
/* CRYPTO_ALG_XOF: kt128 / kt256 (KangarooTwelve)                      */
/* ------------------------------------------------------------------ */
/* One-shot with the empty customization string. */
int cf_xkcp_kt128(uint8_t *out, size_t out_len,
                  const uint8_t *in, size_t in_len);
int cf_xkcp_kt256(uint8_t *out, size_t out_len,
                  const uint8_t *in, size_t in_len);
/* One-shot with a customization string of any length (C, RFC 9861 3.1). */
int cf_xkcp_kt128_params(uint8_t *out, size_t out_len,
                         const uint8_t *in, size_t in_len,
                         const uint8_t *suffix, size_t suffix_len);
int cf_xkcp_kt256_params(uint8_t *out, size_t out_len,
                         const uint8_t *in, size_t in_len,
                         const uint8_t *suffix, size_t suffix_len);

int cf_xkcp_kt128_ctx_init(void *ctx);
int cf_xkcp_kt128_ctx_init_params(void *ctx,
                                  const uint8_t *name, size_t name_len,
                                  const uint8_t *suffix, size_t suffix_len);
int cf_xkcp_kt128_absorb(void *ctx, const uint8_t *in, size_t in_len);
int cf_xkcp_kt128_finalize(void *ctx);
int cf_xkcp_kt128_squeeze(void *ctx, uint8_t *out, size_t out_len);
int cf_xkcp_kt128_ctx_reset(void *ctx);
void cf_xkcp_kt128_ctx_clear(void *ctx);

int cf_xkcp_kt256_ctx_init(void *ctx);
int cf_xkcp_kt256_ctx_init_params(void *ctx,
                                  const uint8_t *name, size_t name_len,
                                  const uint8_t *suffix, size_t suffix_len);
int cf_xkcp_kt256_absorb(void *ctx, const uint8_t *in, size_t in_len);
int cf_xkcp_kt256_finalize(void *ctx);
int cf_xkcp_kt256_squeeze(void *ctx, uint8_t *out, size_t out_len);
int cf_xkcp_kt256_ctx_reset(void *ctx);
void cf_xkcp_kt256_ctx_clear(void *ctx);

/* ------------------------------------------------------------------ */
/* CRYPTO_ALG_MAC: kmac128 / kmac256                                   */
/* Key: KEY_MIN..CF_XKCP_MAX_BYTES (default 32). Tag: 8..max (64).     */
/* Nonceless: nonce must be NULL/0. generate_ext()/verify_ext() take   */
/* the SP 800-185 strings: name must be NULL/0 or "KMAC" (any other    */
/* function name is not KMAC), suffix is the customization string S.   */
/* ------------------------------------------------------------------ */
int cf_xkcp_kmac128_generate(uint8_t *tag, size_t tag_len,
                             const uint8_t *key, size_t key_len,
                             const uint8_t *nonce, size_t nonce_len,
                             const uint8_t *msg, size_t msg_len);
int cf_xkcp_kmac128_verify(const uint8_t *tag, size_t tag_len,
                           const uint8_t *key, size_t key_len,
                           const uint8_t *nonce, size_t nonce_len,
                           const uint8_t *msg, size_t msg_len);
int cf_xkcp_kmac128_generate_ext(uint8_t *tag, size_t tag_len,
                                 const uint8_t *key, size_t key_len,
                                 const uint8_t *nonce, size_t nonce_len,
                                 const uint8_t *name, size_t name_len,
                                 const uint8_t *suffix, size_t suffix_len,
                                 const uint8_t *msg, size_t msg_len);
int cf_xkcp_kmac128_verify_ext(const uint8_t *tag, size_t tag_len,
                               const uint8_t *key, size_t key_len,
                               const uint8_t *nonce, size_t nonce_len,
                               const uint8_t *name, size_t name_len,
                               const uint8_t *suffix, size_t suffix_len,
                               const uint8_t *msg, size_t msg_len);
/* Streaming: the key is absorbed at ctx_init, the customization string is the
 * empty one (crypto_mac_ops.ctx_init carries no name/suffix slot), and the tag
 * length is chosen at ctx_generate, where right_encode(L) is committed. */
int cf_xkcp_kmac128_ctx_init(void *ctx, const uint8_t *key, size_t key_len,
                             const uint8_t *nonce, size_t nonce_len);
int cf_xkcp_kmac128_ctx_update(void *ctx, const uint8_t *in, size_t in_len);
int cf_xkcp_kmac128_ctx_generate(void *ctx, uint8_t *tag, size_t tag_len);
int cf_xkcp_kmac128_ctx_verify(void *ctx, const uint8_t *tag, size_t tag_len);
void cf_xkcp_kmac128_ctx_clear(void *ctx);

int cf_xkcp_kmac256_generate(uint8_t *tag, size_t tag_len,
                             const uint8_t *key, size_t key_len,
                             const uint8_t *nonce, size_t nonce_len,
                             const uint8_t *msg, size_t msg_len);
int cf_xkcp_kmac256_verify(const uint8_t *tag, size_t tag_len,
                           const uint8_t *key, size_t key_len,
                           const uint8_t *nonce, size_t nonce_len,
                           const uint8_t *msg, size_t msg_len);
int cf_xkcp_kmac256_generate_ext(uint8_t *tag, size_t tag_len,
                                 const uint8_t *key, size_t key_len,
                                 const uint8_t *nonce, size_t nonce_len,
                                 const uint8_t *name, size_t name_len,
                                 const uint8_t *suffix, size_t suffix_len,
                                 const uint8_t *msg, size_t msg_len);
int cf_xkcp_kmac256_verify_ext(const uint8_t *tag, size_t tag_len,
                               const uint8_t *key, size_t key_len,
                               const uint8_t *nonce, size_t nonce_len,
                               const uint8_t *name, size_t name_len,
                               const uint8_t *suffix, size_t suffix_len,
                               const uint8_t *msg, size_t msg_len);
int cf_xkcp_kmac256_ctx_init(void *ctx, const uint8_t *key, size_t key_len,
                             const uint8_t *nonce, size_t nonce_len);
int cf_xkcp_kmac256_ctx_update(void *ctx, const uint8_t *in, size_t in_len);
int cf_xkcp_kmac256_ctx_generate(void *ctx, uint8_t *tag, size_t tag_len);
int cf_xkcp_kmac256_ctx_verify(void *ctx, const uint8_t *tag, size_t tag_len);
void cf_xkcp_kmac256_ctx_clear(void *ctx);

/* ------------------------------------------------------------------ */
/* The imported permutation, for tests and for future internal use.    */
/* Not a registry entry: the state is the upstream byte-oriented       */
/* KeccakP-1600 state, 200 bytes, and this is the 12-round TurboSHAKE  */
/* permutation (Keccak-p[1600,12]). No descriptor points here.         */
/* ------------------------------------------------------------------ */
void cf_xkcp_keccakp1600_permute_12rounds(uint8_t state[200]);
void cf_xkcp_keccakp1600_permute_24rounds(uint8_t state[200]);

#endif /* CF_XKCP_H */
