/*
 * cf_hacl_mac.c -- CryptoLab Foundation wrapper for HACL* HMAC (Group B,
 * hash half). Own code: allocation-free, no global state, no fail-stop,
 * strict C17.
 *
 * One-shot generate/verify only, as cf_hacl.h states: the upstream
 * Hacl_HMAC_compute_* entry points are closed-form (fixed stack buffers, no
 * state object, no allocator), whereas the streaming HMAC in HACL* lives in
 * the malloc-based Hacl_Streaming_* API that this component must never reach.
 *
 * Instances covered: HMAC-SHA-224/256/384/512 and HMAC-SHA3-256/384/512.
 *
 *   NOTE for the integrator: cf_hacl.h declares the SHA-256/384/512 and
 *   SHA3-256/384/512 HMAC entry points but not cf_hacl_hmac_sha224_*,
 *   although the brief's scope and RFC 4231 (which carries SHA-224 vectors)
 *   include it and the upstream kernel exports
 *   Hacl_HMAC_compute_sha2_224. The two definitions below are therefore
 *   provided without a declaration in this component's header; please add
 *
 *     int cf_hacl_hmac_sha224_generate(uint8_t *tag, size_t tag_len,
 *                                      const uint8_t *key, size_t key_len,
 *                                      const uint8_t *nonce, size_t nonce_len,
 *                                      const uint8_t *msg, size_t msg_len);
 *     int cf_hacl_hmac_sha224_verify(const uint8_t *tag, size_t tag_len,
 *                                     const uint8_t *key, size_t key_len,
 *                                     const uint8_t *nonce, size_t nonce_len,
 *                                     const uint8_t *msg, size_t msg_len);
 *
 *   to cf_hacl.h (or say so, and they can be dropped without touching the
 *   rest of this file).
 *
 * Contract, all of it enforced before the kernel runs:
 *   - the (nonce, nonce_len) pair must be (NULL, 0): HMAC is nonceless;
 *   - tag_len must equal the algorithm's tag size (the kernel writes exactly
 *     that many bytes). A shorter buffer is CRYPTO_ERR_OUTPUT_TOO_SMALL, a
 *     longer one CRYPTO_ERR_INVALID_ARG -- truncated tags are not part of
 *     this surface (crypto_mac_ops.min_tag_size == max_tag_size == tag_size),
 *     which is also why RFC 4231 test case 5 is checked at full length here;
 *   - key_len in [1, UINT32_MAX]: RFC 2104 has no defined key of length 0,
 *     and the upstream pads a short key with zeros instead of rejecting it,
 *     so an empty key is refused rather than silently accepted. (HKDF-Extract
 *     with an absent salt is a different case: see cf_hacl_kdf.c.);
 *   - msg_len at most UINT32_MAX (uint32_t kernel length).
 *
 * Bounds that keep the upstream arithmetic safe:
 *   (1) key_len <= UINT32_MAX: the kernel either memcpys key_len bytes into a
 *       fixed block buffer (key_len <= block) or hashes the key with the
 *       one-shot hash kernel, whose own limit is the same uint32_t bound;
 *   (2) msg_len <= UINT32_MAX: the inner absorb uses
 *       n_blocks * block <= msg_len and update_last with msg_len % block, so
 *       no internal uint32_t product can wrap. For the SHA-3 instances the
 *       kernel multiplies block_len(a) * n_blocks back out of that same
 *       quotient, which stays <= msg_len;
 *   (3) no KRML_CHECK_SIZE / KRML_HOST_EXIT site exists in Hacl_HMAC.c and
 *       the streaming malloc API is not referenced, so no fail-stop and no
 *       allocation is reachable from this file.
 *
 * Verification is constant time in the tag: the expected tag is computed into
 * wrapper stack memory and compared with cf_ct_eq(), which reads both spans
 * fully without a data-dependent branch; the buffer is scrubbed on every exit
 * path. The wrapper keeps no copy of the key -- the padded key block lives in
 * the upstream stack frame -- so the only material it can scrub is its own
 * tag buffer (matching the manifest's "secret_scrubbing" note).
 */
#include <stdint.h>
#include <string.h>

#include "cf_util.h"
#include "cf_hacl.h"
#include "crypto.h"

#include "cf_hacl_namespace.h"
#include "cf_hacl_kernels.h"

/* Instance tags (private): the four SHA-2 and three SHA-3 HMACs. */
#define CF_HMAC_SHA224 0u
#define CF_HMAC_SHA256 1u
#define CF_HMAC_SHA384 2u
#define CF_HMAC_SHA512 3u
#define CF_HMAC_SHA3_256 4u
#define CF_HMAC_SHA3_384 5u
#define CF_HMAC_SHA3_512 6u

/* Longest tag this file can hold on the stack (SHA-512). */
#define CF_HMAC_TAG_MAX 64u

#define CF_HACL_RW(p) ((uint8_t *)(uintptr_t)(const void *)(p))

/* Tag length == the underlying hash's digest length, for every instance. */
static size_t cf_hmac_taglen(unsigned k) {
    switch (k) {
    case CF_HMAC_SHA224:
        return (size_t)28u;
    case CF_HMAC_SHA256:
    case CF_HMAC_SHA3_256:
        return (size_t)32u;
    case CF_HMAC_SHA384:
    case CF_HMAC_SHA3_384:
        return (size_t)48u;
    default:
        return (size_t)64u;
    }
}

_Static_assert(CF_HMAC_TAG_MAX >= 64u, "HMAC tag scratch too short");

static void cf_hmac_kernel(unsigned k, uint8_t *dst, uint8_t *key,
                           uint32_t key_len, uint8_t *data,
                           uint32_t data_len) {
    switch (k) {
    case CF_HMAC_SHA224:
        Hacl_HMAC_compute_sha2_224(dst, key, key_len, data, data_len);
        break;
    case CF_HMAC_SHA256:
        Hacl_HMAC_compute_sha2_256(dst, key, key_len, data, data_len);
        break;
    case CF_HMAC_SHA384:
        Hacl_HMAC_compute_sha2_384(dst, key, key_len, data, data_len);
        break;
    case CF_HMAC_SHA512:
        Hacl_HMAC_compute_sha2_512(dst, key, key_len, data, data_len);
        break;
    case CF_HMAC_SHA3_256:
        Hacl_HMAC_compute_sha3_256(dst, key, key_len, data, data_len);
        break;
    case CF_HMAC_SHA3_384:
        Hacl_HMAC_compute_sha3_384(dst, key, key_len, data, data_len);
        break;
    default:
        Hacl_HMAC_compute_sha3_512(dst, key, key_len, data, data_len);
        break;
    }
}

/*
 * Shared argument validation. Everything is decided here so that generate
 * and verify cannot diverge in what they accept.
 */
static int cf_hmac_validate(unsigned k, size_t tag_len, const uint8_t *key,
                            size_t key_len, const uint8_t *nonce,
                            size_t nonce_len, const uint8_t *msg,
                            size_t msg_len, uint32_t *klen32,
                            uint32_t *mlen32) {
    size_t taglen = cf_hmac_taglen(k);

    if (key == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(msg, msg_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    /* HMAC has no nonce; accept only the documented empty pair. */
    if (nonce != NULL || nonce_len != 0u) return CRYPTO_ERR_INVALID_ARG;
    if (tag_len == 0u) return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (tag_len != taglen)
        return tag_len < taglen ? CRYPTO_ERR_OUTPUT_TOO_SMALL
                                : CRYPTO_ERR_INVALID_ARG;
    if (key_len < 1u || key_len > CF_HACL_MAX_LEN)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_size_to_u32(key_len, klen32) != 0) return CRYPTO_ERR_INVALID_ARG;
    if (cf_size_to_u32(msg_len, mlen32) != 0) return CRYPTO_ERR_INVALID_ARG;
    return CRYPTO_OK;
}

static int cf_hmac_generate(unsigned k, uint8_t *tag, size_t tag_len,
                            const uint8_t *key, size_t key_len,
                            const uint8_t *nonce, size_t nonce_len,
                            const uint8_t *msg, size_t msg_len) {
    uint8_t nz = 0u;
    uint32_t klen, mlen;
    int rc;

    if (tag == NULL) return CRYPTO_ERR_INVALID_ARG;
    rc = cf_hmac_validate(k, tag_len, key, key_len, nonce, nonce_len, msg,
                          msg_len, &klen, &mlen);
    if (rc != CRYPTO_OK) return rc;
    if (cf_spans_overlap(tag, tag_len, key, key_len) ||
        cf_spans_overlap(tag, tag_len, msg, msg_len))
        return CRYPTO_ERR_INVALID_ARG;
    /* An empty message is handed over as a valid 1-byte pointer: the kernel
     * memcpys msg_len == 0 from it, which must not be a NULL read. */
    cf_hmac_kernel(k, tag, CF_HACL_RW(key), klen,
                   msg != NULL ? CF_HACL_RW(msg) : &nz, mlen);
    return CRYPTO_OK;
}

static int cf_hmac_verify(unsigned k, const uint8_t *tag, size_t tag_len,
                          const uint8_t *key, size_t key_len,
                          const uint8_t *nonce, size_t nonce_len,
                          const uint8_t *msg, size_t msg_len) {
    uint8_t expect[CF_HMAC_TAG_MAX];
    uint8_t nz = 0u;
    uint32_t eq, klen, mlen;
    int rc;

    if (tag == NULL) return CRYPTO_ERR_INVALID_ARG;
    rc = cf_hmac_validate(k, tag_len, key, key_len, nonce, nonce_len, msg,
                          msg_len, &klen, &mlen);
    if (rc != CRYPTO_OK) return rc;
    /* verify() writes nothing of the caller's: the comparison operand stays
     * in this frame, so no overlap rule applies to it. */
    cf_scrub(expect, sizeof expect);
    cf_hmac_kernel(k, expect, CF_HACL_RW(key), klen,
                   msg != NULL ? CF_HACL_RW(msg) : &nz, mlen);
    eq = cf_ct_eq(expect, tag, tag_len);
    cf_scrub(expect, sizeof expect);
    return eq == 1u ? CRYPTO_OK : CRYPTO_ERR_VERIFY;
}

/* ------------------------------------------------------------------ */
/* public entry points (signatures match crypto_mac_ops)               */
/* ------------------------------------------------------------------ */

int cf_hacl_hmac_sha224_generate(uint8_t *tag, size_t tag_len,
                                 const uint8_t *key, size_t key_len,
                                 const uint8_t *nonce, size_t nonce_len,
                                 const uint8_t *msg, size_t msg_len) {
    return cf_hmac_generate(CF_HMAC_SHA224, tag, tag_len, key, key_len, nonce,
                            nonce_len, msg, msg_len);
}
int cf_hacl_hmac_sha224_verify(const uint8_t *tag, size_t tag_len,
                               const uint8_t *key, size_t key_len,
                               const uint8_t *nonce, size_t nonce_len,
                               const uint8_t *msg, size_t msg_len) {
    return cf_hmac_verify(CF_HMAC_SHA224, tag, tag_len, key, key_len, nonce,
                          nonce_len, msg, msg_len);
}

int cf_hacl_hmac_sha256_generate(uint8_t *tag, size_t tag_len,
                                 const uint8_t *key, size_t key_len,
                                 const uint8_t *nonce, size_t nonce_len,
                                 const uint8_t *msg, size_t msg_len) {
    return cf_hmac_generate(CF_HMAC_SHA256, tag, tag_len, key, key_len, nonce,
                            nonce_len, msg, msg_len);
}
int cf_hacl_hmac_sha256_verify(const uint8_t *tag, size_t tag_len,
                               const uint8_t *key, size_t key_len,
                               const uint8_t *nonce, size_t nonce_len,
                               const uint8_t *msg, size_t msg_len) {
    return cf_hmac_verify(CF_HMAC_SHA256, tag, tag_len, key, key_len, nonce,
                          nonce_len, msg, msg_len);
}

int cf_hacl_hmac_sha384_generate(uint8_t *tag, size_t tag_len,
                                 const uint8_t *key, size_t key_len,
                                 const uint8_t *nonce, size_t nonce_len,
                                 const uint8_t *msg, size_t msg_len) {
    return cf_hmac_generate(CF_HMAC_SHA384, tag, tag_len, key, key_len, nonce,
                            nonce_len, msg, msg_len);
}
int cf_hacl_hmac_sha384_verify(const uint8_t *tag, size_t tag_len,
                               const uint8_t *key, size_t key_len,
                               const uint8_t *nonce, size_t nonce_len,
                               const uint8_t *msg, size_t msg_len) {
    return cf_hmac_verify(CF_HMAC_SHA384, tag, tag_len, key, key_len, nonce,
                          nonce_len, msg, msg_len);
}

int cf_hacl_hmac_sha512_generate(uint8_t *tag, size_t tag_len,
                                 const uint8_t *key, size_t key_len,
                                 const uint8_t *nonce, size_t nonce_len,
                                 const uint8_t *msg, size_t msg_len) {
    return cf_hmac_generate(CF_HMAC_SHA512, tag, tag_len, key, key_len, nonce,
                            nonce_len, msg, msg_len);
}
int cf_hacl_hmac_sha512_verify(const uint8_t *tag, size_t tag_len,
                               const uint8_t *key, size_t key_len,
                               const uint8_t *nonce, size_t nonce_len,
                               const uint8_t *msg, size_t msg_len) {
    return cf_hmac_verify(CF_HMAC_SHA512, tag, tag_len, key, key_len, nonce,
                          nonce_len, msg, msg_len);
}

int cf_hacl_hmac_sha3_256_generate(uint8_t *tag, size_t tag_len,
                                   const uint8_t *key, size_t key_len,
                                   const uint8_t *nonce, size_t nonce_len,
                                   const uint8_t *msg, size_t msg_len) {
    return cf_hmac_generate(CF_HMAC_SHA3_256, tag, tag_len, key, key_len,
                            nonce, nonce_len, msg, msg_len);
}
int cf_hacl_hmac_sha3_256_verify(const uint8_t *tag, size_t tag_len,
                                 const uint8_t *key, size_t key_len,
                                 const uint8_t *nonce, size_t nonce_len,
                                 const uint8_t *msg, size_t msg_len) {
    return cf_hmac_verify(CF_HMAC_SHA3_256, tag, tag_len, key, key_len, nonce,
                          nonce_len, msg, msg_len);
}

int cf_hacl_hmac_sha3_384_generate(uint8_t *tag, size_t tag_len,
                                   const uint8_t *key, size_t key_len,
                                   const uint8_t *nonce, size_t nonce_len,
                                   const uint8_t *msg, size_t msg_len) {
    return cf_hmac_generate(CF_HMAC_SHA3_384, tag, tag_len, key, key_len,
                            nonce, nonce_len, msg, msg_len);
}
int cf_hacl_hmac_sha3_384_verify(const uint8_t *tag, size_t tag_len,
                                 const uint8_t *key, size_t key_len,
                                 const uint8_t *nonce, size_t nonce_len,
                                 const uint8_t *msg, size_t msg_len) {
    return cf_hmac_verify(CF_HMAC_SHA3_384, tag, tag_len, key, key_len, nonce,
                          nonce_len, msg, msg_len);
}

int cf_hacl_hmac_sha3_512_generate(uint8_t *tag, size_t tag_len,
                                   const uint8_t *key, size_t key_len,
                                   const uint8_t *nonce, size_t nonce_len,
                                   const uint8_t *msg, size_t msg_len) {
    return cf_hmac_generate(CF_HMAC_SHA3_512, tag, tag_len, key, key_len,
                            nonce, nonce_len, msg, msg_len);
}
int cf_hacl_hmac_sha3_512_verify(const uint8_t *tag, size_t tag_len,
                                 const uint8_t *key, size_t key_len,
                                 const uint8_t *nonce, size_t nonce_len,
                                 const uint8_t *msg, size_t msg_len) {
    return cf_hmac_verify(CF_HMAC_SHA3_512, tag, tag_len, key, key_len, nonce,
                          nonce_len, msg, msg_len);
}
