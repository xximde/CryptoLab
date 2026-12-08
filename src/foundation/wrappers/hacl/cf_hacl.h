/*
 * Foundation wrapper: HACL* (own code, group B).
 *
 * Validation-then-kernel layer over the imported HACL* KaRaMeL C output
 * (src/foundation/upstream/hacl/, hacl-star @ f557259007db9933442dde10aa995c1b00bd3446).
 * One cf_ function per public descriptor operation. The wrappers never
 * allocate, never keep global state and never call into the kernel before
 * every argument has been validated.
 *
 * Return values are crypto_status codes (see include/crypto.h): CRYPTO_OK,
 * CRYPTO_ERR_INVALID_ARG, CRYPTO_ERR_CONTEXT, CRYPTO_ERR_OUTPUT_TOO_SMALL,
 * CRYPTO_ERR_VERIFY, CRYPTO_ERR_MEMORY, CRYPTO_ERR_INTERNAL. int is used in
 * the signatures to keep this header free of a public-header dependency,
 * matching the convention of the sibling Foundation wrappers. On every error
 * path the output buffers this operation would have written are zeroized
 * before the status is returned.
 *
 * Sources taken from HACL*: SHA-2 (224/256/384/512), SHA-3 (224/256/384/512),
 * HMAC, HKDF, ChaCha20, Poly1305, ChaCha20-Poly1305. Streaming contexts use
 * only the allocation-free HACL* primitives (the one-shot kernels plus the
 * internal *_init / *_update_nblocks / *_finish SHA-2 entry points and the
 * *_init_ / *_update_multi_sha3 / *_update_last_sha3 Keccak entry points);
 * the upstream malloc-based streaming APIs (Hacl_Streaming_*, *_malloc,
 * *_copy, *_digest, *_update, *_free) are deliberately never reached, which
 * is also why no upstream allocation or fail-stop path is reachable here.
 * HMAC, HKDF and Poly1305 therefore expose one-shot operations only.
 *
 * Link names: the imported objects are compiled with
 * '-include cf_hacl_namespace.h' (D-7 step b) and every wrapper translation
 * unit includes the same
 * header, so the Hacl_* entry points named below resolve to cf_Hacl_*.
 *
 * Length limits: the KaRaMeL kernels take uint32_t lengths. Any input, key,
 * salt, info or output longer than UINT32_MAX (CF_HACL_MAX_LEN) is rejected
 * with CRYPTO_ERR_INVALID_ARG before the kernel is entered, so no length
 * conversion can silently truncate. HKDF additionally caps the info string at
 * CF_HACL_KDF_INFO_LIMIT bytes because Hacl_HKDF_expand_* sizes a stack array
 * from it; the cap keeps that array off the edge of the default 1 MiB stack
 * and is enforced before the kernel call.
 *
 * Streaming contexts are caller-owned structs whose first field is an in-band
 * magic: a use-before-init, a clear-then-reuse or a context handed to the
 * wrong algorithm is reported as CRYPTO_ERR_CONTEXT, never as a kernel call
 * over uninitialized state. The structs contain no pointers, so a memcpy
 * clone of a live context is valid (CRYPTO_CAP_CLONE).
 *
 * Fail-stops: no path in this component can reach KRML_HOST_EXIT,
 * KRML_CHECK_SIZE or KRML_EABORT. Every site in the imported sources is
 * documented in FOUNDATION_MANIFEST.json / PATCHES and resolved to a return
 * value; the ones in the streaming malloc API are additionally unreachable
 * because this wrapper never calls it.
 */
#ifndef CF_HACL_H
#define CF_HACL_H

#include <stddef.h>
#include <stdint.h>

/* ------------------------------------------------------------------------ */
/* Limits surfaced through the descriptors                                   */
/* ------------------------------------------------------------------------ */

/* Largest length the KaRaMeL kernels accept (uint32_t byte counters). */
#define CF_HACL_MAX_LEN ((size_t)UINT32_MAX)

/* Upper bound for the HKDF info string (see the note above). */
#define CF_HACL_KDF_INFO_LIMIT ((size_t)4096)

/* RFC 5869 limit: at most 255 hash blocks of output material. */
#define CF_HACL_KDF_MAX_OUTPUT(hash_len) ((size_t)255 * (hash_len))

/* ChaCha20 block space: the kernel's counter is a uint32_t block index. */
#define CF_HACL_CHACHA20_BLOCKS ((uint64_t)1ULL << 32)

/* ------------------------------------------------------------------------ */
/* Primitive sizes published for the registry descriptors                     */
/* ------------------------------------------------------------------------ */

#define CF_HACL_CHACHA20_KEY_LEN ((size_t)32)
#define CF_HACL_CHACHA20_NONCE_LEN ((size_t)12)
/* Total keystream of one (key, nonce, counter) triple: 2^32 blocks. */
#define CF_HACL_CHACHA20_MAX_BYTES ((uint64_t)CF_HACL_CHACHA20_BLOCKS * 64u)

#define CF_HACL_POLY1305_KEY_LEN ((size_t)32)
#define CF_HACL_POLY1305_TAG_LEN ((size_t)16)

#define CF_HACL_AEAD_KEY_LEN ((size_t)32)
#define CF_HACL_AEAD_NONCE_LEN ((size_t)12)
#define CF_HACL_AEAD_TAG_LEN ((size_t)16)

/* ------------------------------------------------------------------------ */
/* Contexts (caller-owned memory; the layout is private but the sizes are a  */
/* public contract through the macros below).                                */
/* ------------------------------------------------------------------------ */

#define CF_HACL_SHA2_MAGIC ((uint32_t)0x32485363u) /* 'c''S''H''2' */
#define CF_HACL_SHA3_MAGIC ((uint32_t)0x33485363u) /* 'c''S''H''3' */
#define CF_HACL_CC20_MAGIC ((uint32_t)0x30434863u) /* 'c''H''C''0' */

/* SHA-2 streaming context. h64 spans the 32-bit (224/256) and 64-bit
 * (384/512) state words through the union; only the view matching the
 * algorithm is ever read or written. buf holds fewer than block bytes.
 * kind records which instance initialised the context, so passing a
 * sha256 context to sha512 (or reusing a cleared one) is a context error. */
typedef struct {
    uint32_t magic;      /* CF_HACL_SHA2_MAGIC once initialised             */
    uint8_t kind;        /* instance tag, private to cf_hacl_hash.c         */
    uint8_t finalized;   /* 1 after ctx_finalize                            */
    uint16_t pad_;
    uint64_t total;      /* bytes absorbed, including the bytes in buf      */
    union {
        uint32_t h32[8];
        uint64_t h64[8];
    } st;
    uint8_t buf[128];    /* partial block buffer (block sizes 64 and 128)   */
    uint32_t buflen;
} cf_hacl_sha2_ctx;

/* Keccak streaming context, shared by the fixed-output SHA-3 family and the
 * SHAKE XOFs. st is the raw 1600-bit state in the upstream lane order, which
 * is why no malloc-based upstream streaming handle is ever needed. buf holds
 * fewer than rate bytes while absorbing; after the input is committed it
 * doubles as the staging buffer for the output block being squeezed, and
 * sqoff counts the bytes of that block already handed out. */
typedef struct {
    uint32_t magic;      /* CF_HACL_SHA3_MAGIC once initialised             */
    uint8_t kind;        /* instance tag, private to cf_hacl_keccak.c       */
    uint8_t finalized;   /* 1 after the padding has been absorbed           */
    uint16_t pad_;
    uint64_t total;      /* bytes absorbed                                  */
    uint64_t st[25];     /* Keccak state (little-endian serialization)      */
    uint8_t buf[168];    /* rate: 144/136/104/72 (SHA-3), 168/136 (SHAKE)   */
    uint32_t buflen;
    uint32_t sqoff;      /* bytes of the current squeeze block consumed      */
} cf_hacl_keccak_ctx;

/* ChaCha20 stream context. The key and nonce live in caller memory for the
 * whole lifetime of the context and are scrubbed by ctx_clear; the wrapper
 * derives the block index from the number of blocks consumed, so no
 * keystream buffer is needed (a partial block always ends a call). */
typedef struct {
    uint32_t magic;      /* CF_HACL_CC20_MAGIC once initialised             */
    uint64_t blocks;     /* keystream blocks consumed so far                */
    uint8_t key[32];
    uint8_t nonce[12];
    uint8_t pad_[4];
} cf_hacl_chacha20_ctx;

#define CF_HACL_SHA2_CTX_SIZE ((size_t)sizeof(cf_hacl_sha2_ctx))
#define CF_HACL_SHA2_CTX_ALIGN ((size_t)_Alignof(cf_hacl_sha2_ctx))
#define CF_HACL_KECCAK_CTX_SIZE ((size_t)sizeof(cf_hacl_keccak_ctx))
#define CF_HACL_KECCAK_CTX_ALIGN ((size_t)_Alignof(cf_hacl_keccak_ctx))
#define CF_HACL_CHACHA20_CTX_SIZE ((size_t)sizeof(cf_hacl_chacha20_ctx))
#define CF_HACL_CHACHA20_CTX_ALIGN ((size_t)_Alignof(cf_hacl_chacha20_ctx))

/* ------------------------------------------------------------------------ */
/* SHA-2 one-shot and streaming                                              */
/* ------------------------------------------------------------------------ */

int cf_hacl_sha224_hash(uint8_t *out, size_t out_len,
                        const uint8_t *in, size_t in_len);
int cf_hacl_sha256_hash(uint8_t *out, size_t out_len,
                        const uint8_t *in, size_t in_len);
int cf_hacl_sha384_hash(uint8_t *out, size_t out_len,
                        const uint8_t *in, size_t in_len);
int cf_hacl_sha512_hash(uint8_t *out, size_t out_len,
                        const uint8_t *in, size_t in_len);

int cf_hacl_sha224_ctx_init(void *ctx);
int cf_hacl_sha224_ctx_update(void *ctx, const uint8_t *in, size_t in_len);
int cf_hacl_sha224_ctx_finalize(void *ctx, uint8_t *out, size_t out_len);
int cf_hacl_sha224_ctx_reset(void *ctx);
void cf_hacl_sha224_ctx_clear(void *ctx);
int cf_hacl_sha256_ctx_init(void *ctx);
int cf_hacl_sha256_ctx_update(void *ctx, const uint8_t *in, size_t in_len);
int cf_hacl_sha256_ctx_finalize(void *ctx, uint8_t *out, size_t out_len);
int cf_hacl_sha256_ctx_reset(void *ctx);
void cf_hacl_sha256_ctx_clear(void *ctx);
int cf_hacl_sha384_ctx_init(void *ctx);
int cf_hacl_sha384_ctx_update(void *ctx, const uint8_t *in, size_t in_len);
int cf_hacl_sha384_ctx_finalize(void *ctx, uint8_t *out, size_t out_len);
int cf_hacl_sha384_ctx_reset(void *ctx);
void cf_hacl_sha384_ctx_clear(void *ctx);
int cf_hacl_sha512_ctx_init(void *ctx);
int cf_hacl_sha512_ctx_update(void *ctx, const uint8_t *in, size_t in_len);
int cf_hacl_sha512_ctx_finalize(void *ctx, uint8_t *out, size_t out_len);
int cf_hacl_sha512_ctx_reset(void *ctx);
void cf_hacl_sha512_ctx_clear(void *ctx);

/* ------------------------------------------------------------------------ */
/* SHA-3: one-shot (cf_hacl_hash.c) and streaming (cf_hacl_keccak.c)          */
/* ------------------------------------------------------------------------ */

int cf_hacl_sha3_224_hash(uint8_t *out, size_t out_len,
                          const uint8_t *in, size_t in_len);
int cf_hacl_sha3_256_hash(uint8_t *out, size_t out_len,
                          const uint8_t *in, size_t in_len);
int cf_hacl_sha3_384_hash(uint8_t *out, size_t out_len,
                          const uint8_t *in, size_t in_len);
int cf_hacl_sha3_512_hash(uint8_t *out, size_t out_len,
                          const uint8_t *in, size_t in_len);

int cf_hacl_sha3_224_ctx_init(void *ctx);
int cf_hacl_sha3_224_ctx_update(void *ctx, const uint8_t *in, size_t in_len);
int cf_hacl_sha3_224_ctx_finalize(void *ctx, uint8_t *out, size_t out_len);
int cf_hacl_sha3_224_ctx_reset(void *ctx);
void cf_hacl_sha3_224_ctx_clear(void *ctx);
int cf_hacl_sha3_256_ctx_init(void *ctx);
int cf_hacl_sha3_256_ctx_update(void *ctx, const uint8_t *in, size_t in_len);
int cf_hacl_sha3_256_ctx_finalize(void *ctx, uint8_t *out, size_t out_len);
int cf_hacl_sha3_256_ctx_reset(void *ctx);
void cf_hacl_sha3_256_ctx_clear(void *ctx);
int cf_hacl_sha3_384_ctx_init(void *ctx);
int cf_hacl_sha3_384_ctx_update(void *ctx, const uint8_t *in, size_t in_len);
int cf_hacl_sha3_384_ctx_finalize(void *ctx, uint8_t *out, size_t out_len);
int cf_hacl_sha3_384_ctx_reset(void *ctx);
void cf_hacl_sha3_384_ctx_clear(void *ctx);
int cf_hacl_sha3_512_ctx_init(void *ctx);
int cf_hacl_sha3_512_ctx_update(void *ctx, const uint8_t *in, size_t in_len);
int cf_hacl_sha3_512_ctx_finalize(void *ctx, uint8_t *out, size_t out_len);
int cf_hacl_sha3_512_ctx_reset(void *ctx);
void cf_hacl_sha3_512_ctx_clear(void *ctx);

/* ------------------------------------------------------------------------ */
/* SHAKE128/256 XOF (cf_hacl_keccak.c)                                       */
/*                                                                            */
/* No name/suffix pair: cSHAKE and the rest of SP 800-185 come from XKCP, so  */
/* these are the plain Keccak XOFs and their ctx_init_params stays NULL.      */
/* squeeze may run arbitrarily long and may cross block boundaries in any     */
/* pattern; finalize is optional (the first squeeze commits if it was skipped)*/
/* and is idempotent. Lengths are capped at CF_HACL_MAX_LEN per call because  */
/* the kernels count in uint32_t.                                             */
/* ------------------------------------------------------------------------ */

int cf_hacl_shake128_xof(uint8_t *out, size_t out_len,
                         const uint8_t *in, size_t in_len);
int cf_hacl_shake128_ctx_init(void *ctx);
int cf_hacl_shake128_absorb(void *ctx, const uint8_t *in, size_t in_len);
int cf_hacl_shake128_finalize(void *ctx);
int cf_hacl_shake128_squeeze(void *ctx, uint8_t *out, size_t out_len);
int cf_hacl_shake128_ctx_reset(void *ctx);
void cf_hacl_shake128_ctx_clear(void *ctx);
int cf_hacl_shake256_xof(uint8_t *out, size_t out_len,
                         const uint8_t *in, size_t in_len);
int cf_hacl_shake256_ctx_init(void *ctx);
int cf_hacl_shake256_absorb(void *ctx, const uint8_t *in, size_t in_len);
int cf_hacl_shake256_finalize(void *ctx);
int cf_hacl_shake256_squeeze(void *ctx, uint8_t *out, size_t out_len);
int cf_hacl_shake256_ctx_reset(void *ctx);
void cf_hacl_shake256_ctx_clear(void *ctx);

/* ------------------------------------------------------------------------ */
/* HMAC (one-shot; upstream streaming HMAC allocates and is not used)        */
/*                                                                           */
/* tag_len must equal the tag size, key_len must be in                       */
/* [1, UINT32_MAX] (RFC 2104 rejects an empty key) and msg_len at most       */
/* UINT32_MAX. The nonce pair must be NULL/0. Verify is constant time.       */
/* ------------------------------------------------------------------------ */

/* SHA-224 is the one HMAC instance with no registry id (the approved MAC table
 * lists hmac-sha256/384/512); the kernel supports it, so the entry point is
 * implemented and covered by the suite rather than left unreachable. */
int cf_hacl_hmac_sha224_generate(uint8_t *tag, size_t tag_len,
                                 const uint8_t *key, size_t key_len,
                                 const uint8_t *nonce, size_t nonce_len,
                                 const uint8_t *msg, size_t msg_len);
int cf_hacl_hmac_sha224_verify(const uint8_t *tag, size_t tag_len,
                               const uint8_t *key, size_t key_len,
                               const uint8_t *nonce, size_t nonce_len,
                               const uint8_t *msg, size_t msg_len);
int cf_hacl_hmac_sha256_generate(uint8_t *tag, size_t tag_len,
                                 const uint8_t *key, size_t key_len,
                                 const uint8_t *nonce, size_t nonce_len,
                                 const uint8_t *msg, size_t msg_len);
int cf_hacl_hmac_sha256_verify(const uint8_t *tag, size_t tag_len,
                               const uint8_t *key, size_t key_len,
                               const uint8_t *nonce, size_t nonce_len,
                               const uint8_t *msg, size_t msg_len);
int cf_hacl_hmac_sha384_generate(uint8_t *tag, size_t tag_len,
                                 const uint8_t *key, size_t key_len,
                                 const uint8_t *nonce, size_t nonce_len,
                                 const uint8_t *msg, size_t msg_len);
int cf_hacl_hmac_sha384_verify(const uint8_t *tag, size_t tag_len,
                               const uint8_t *key, size_t key_len,
                               const uint8_t *nonce, size_t nonce_len,
                               const uint8_t *msg, size_t msg_len);
int cf_hacl_hmac_sha512_generate(uint8_t *tag, size_t tag_len,
                                 const uint8_t *key, size_t key_len,
                                 const uint8_t *nonce, size_t nonce_len,
                                 const uint8_t *msg, size_t msg_len);
int cf_hacl_hmac_sha512_verify(const uint8_t *tag, size_t tag_len,
                               const uint8_t *key, size_t key_len,
                               const uint8_t *nonce, size_t nonce_len,
                               const uint8_t *msg, size_t msg_len);
int cf_hacl_hmac_sha3_256_generate(uint8_t *tag, size_t tag_len,
                                   const uint8_t *key, size_t key_len,
                                   const uint8_t *nonce, size_t nonce_len,
                                   const uint8_t *msg, size_t msg_len);
int cf_hacl_hmac_sha3_256_verify(const uint8_t *tag, size_t tag_len,
                                 const uint8_t *key, size_t key_len,
                                 const uint8_t *nonce, size_t nonce_len,
                                 const uint8_t *msg, size_t msg_len);
int cf_hacl_hmac_sha3_384_generate(uint8_t *tag, size_t tag_len,
                                   const uint8_t *key, size_t key_len,
                                   const uint8_t *nonce, size_t nonce_len,
                                   const uint8_t *msg, size_t msg_len);
int cf_hacl_hmac_sha3_384_verify(const uint8_t *tag, size_t tag_len,
                                 const uint8_t *key, size_t key_len,
                                 const uint8_t *nonce, size_t nonce_len,
                                 const uint8_t *msg, size_t msg_len);
int cf_hacl_hmac_sha3_512_generate(uint8_t *tag, size_t tag_len,
                                   const uint8_t *key, size_t key_len,
                                   const uint8_t *nonce, size_t nonce_len,
                                   const uint8_t *msg, size_t msg_len);
int cf_hacl_hmac_sha3_512_verify(const uint8_t *tag, size_t tag_len,
                                 const uint8_t *key, size_t key_len,
                                 const uint8_t *nonce, size_t nonce_len,
                                 const uint8_t *msg, size_t msg_len);

/* ------------------------------------------------------------------------ */
/* Poly1305 MAC (one-time authenticator; streaming is malloc-based upstream) */
/*                                                                           */
/* key is the 32-byte one-time key (r || s) as produced by the RFC 8439      */
/* construction; the (key) pair must never be reused for a second message.   */
/* The nonce pair must be NULL/0: the nonce is already folded into the key.  */
/* ------------------------------------------------------------------------ */

int cf_hacl_poly1305_generate(uint8_t *tag, size_t tag_len,
                              const uint8_t *key, size_t key_len,
                              const uint8_t *nonce, size_t nonce_len,
                              const uint8_t *msg, size_t msg_len);
int cf_hacl_poly1305_verify(const uint8_t *tag, size_t tag_len,
                            const uint8_t *key, size_t key_len,
                            const uint8_t *nonce, size_t nonce_len,
                            const uint8_t *msg, size_t msg_len);

/* ------------------------------------------------------------------------ */
/* HKDF over SHA-2 (RFC 5869)                                                */
/* ------------------------------------------------------------------------ */

int cf_hacl_hkdf_sha256_derive(uint8_t *out, size_t out_len,
                               const uint8_t *secret, size_t secret_len,
                               const uint8_t *salt, size_t salt_len,
                               const uint8_t *info, size_t info_len);
int cf_hacl_hkdf_sha256_extract(uint8_t *prk, size_t prk_len,
                                const uint8_t *secret, size_t secret_len,
                                const uint8_t *salt, size_t salt_len);
int cf_hacl_hkdf_sha256_expand(uint8_t *out, size_t out_len,
                               const uint8_t *prk, size_t prk_len,
                               const uint8_t *info, size_t info_len);
int cf_hacl_hkdf_sha384_derive(uint8_t *out, size_t out_len,
                               const uint8_t *secret, size_t secret_len,
                               const uint8_t *salt, size_t salt_len,
                               const uint8_t *info, size_t info_len);
int cf_hacl_hkdf_sha384_extract(uint8_t *prk, size_t prk_len,
                                const uint8_t *secret, size_t secret_len,
                                const uint8_t *salt, size_t salt_len);
int cf_hacl_hkdf_sha384_expand(uint8_t *out, size_t out_len,
                               const uint8_t *prk, size_t prk_len,
                               const uint8_t *info, size_t info_len);
int cf_hacl_hkdf_sha512_derive(uint8_t *out, size_t out_len,
                               const uint8_t *secret, size_t secret_len,
                               const uint8_t *salt, size_t salt_len,
                               const uint8_t *info, size_t info_len);
int cf_hacl_hkdf_sha512_extract(uint8_t *prk, size_t prk_len,
                                const uint8_t *secret, size_t secret_len,
                                const uint8_t *salt, size_t salt_len);
int cf_hacl_hkdf_sha512_expand(uint8_t *out, size_t out_len,
                               const uint8_t *prk, size_t prk_len,
                               const uint8_t *info, size_t info_len);

/* ------------------------------------------------------------------------ */
/* ChaCha20 stream cipher                                                    */
/*                                                                           */
/* counter is a 32-bit block index (0 .. 2^32-1). A single call processes    */
/* at most UINT32_MAX bytes and the whole stream, one-shot or through the    */
/* context, must stay inside the block space: counter + ceil(len/64) <= 2^32  */
/* is checked before the kernel runs. out == in is allowed.                  */
/* ------------------------------------------------------------------------ */

int cf_hacl_chacha20_xor(uint8_t *out, const uint8_t *in, size_t in_len,
                         const uint8_t *key, const uint8_t *nonce,
                         uint64_t counter);
int cf_hacl_chacha20_ctx_init(void *ctx, const uint8_t *key,
                              const uint8_t *nonce, uint64_t counter);
int cf_hacl_chacha20_ctx_xor(void *ctx, uint8_t *out, const uint8_t *in,
                             size_t in_len);
void cf_hacl_chacha20_ctx_clear(void *ctx);

/* ------------------------------------------------------------------------ */
/* ChaCha20-Poly1305 AEAD                                                    */
/*                                                                           */
/* decrypt verifies the tag before any plaintext is produced (the upstream   */
/* kernel leaves the output untouched when the tag is wrong) and the wrapper */
/* zeroizes the plaintext region as well, so a failed authentication never   */
/* hands back usable bytes. Partially overlapping buffers are rejected;      */
/* out == in is allowed (CRYPTO_CAP_INPLACE). Combined form: tag after the   */
/* ciphertext. The combined operations take a size_t *written length counter */
/* that may be NULL, receives the payload length on success and 0 on any     */
/* failure, and must not overlap any other buffer of the call (then          */
/* CRYPTO_ERR_INVALID_ARG, pointer untouched).                               */
/* ------------------------------------------------------------------------ */

int cf_hacl_chacha20poly1305_encrypt_detached(
    uint8_t *ct, uint8_t *tag, const uint8_t *pt, size_t pt_len,
    const uint8_t *nonce, size_t nonce_len, const uint8_t *ad, size_t ad_len,
    const uint8_t *key, size_t key_len);
int cf_hacl_chacha20poly1305_decrypt_detached(
    uint8_t *pt, const uint8_t *ct, size_t ct_len, const uint8_t *tag,
    size_t tag_len, const uint8_t *nonce, size_t nonce_len,
    const uint8_t *ad, size_t ad_len, const uint8_t *key, size_t key_len);
int cf_hacl_chacha20poly1305_encrypt_combined(
    uint8_t *out, size_t out_len, size_t *written, const uint8_t *pt,
    size_t pt_len, const uint8_t *nonce, size_t nonce_len, const uint8_t *ad,
    size_t ad_len, const uint8_t *key, size_t key_len);
int cf_hacl_chacha20poly1305_decrypt_combined(
    uint8_t *out, size_t out_len, size_t *written, const uint8_t *ct,
    size_t ct_len, const uint8_t *nonce, size_t nonce_len, const uint8_t *ad,
    size_t ad_len, const uint8_t *key, size_t key_len);

#endif /* CF_HACL_H */
