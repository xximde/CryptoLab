/*
 * cf_hacl_kdf.c -- CryptoLab Foundation wrapper for HACL* HKDF (Group B, hash
 * half). Own code: allocation-free, no global state, no fail-stop, strict C17.
 *
 * HKDF over SHA-2 only (RFC 5869): derive = Extract-then-Expand, plus the two
 * steps exposed separately, exactly as cf_hacl.h declares them. The upstream
 * entry points are Hacl_HKDF_extract_sha2_* (a thin HMAC(salt, ikm) call) and
 * Hacl_HKDF_expand_sha2_* (T(i) blocks on the stack).
 *
 * Contract, all enforced before the kernel runs:
 *   - out/prk must be non-NULL; an output buffer of length 0 is
 *     CRYPTO_ERR_OUTPUT_TOO_SMALL, a wrong-size one is too small (shorter) or
 *     an invalid argument (longer), matching the hash/MAC wrappers;
 *   - extract/expand take a PRK of exactly HashLen bytes, which is what
 *     include/crypto.h promises ("expand() consumes a prk produced by
 *     extract() of the same descriptor");
 *   - secret (IKM) may be empty: RFC 5869 puts no length requirement on IKM
 *     (section 2.2 lists it without a size constraint), and it is the HMAC
 *     input, not the HMAC key, so an empty one is well defined;
 *   - salt and info may be empty and may be passed as (NULL, 0);
 *   - out_len <= CF_HACL_KDF_MAX_OUTPUT(hash_len) == 255*HashLen (RFC 5869
 *     2.3), every length <= CF_HACL_MAX_LEN == UINT32_MAX (uint32_t kernel
 *     counters) and info_len <= CF_HACL_KDF_INFO_LIMIT;
 *   - no output span may overlap an input span.
 *
 * Bounds that keep the upstream arithmetic safe:
 *   (1) expand sizes a stack VLA as tlen + infolen + 1 with tlen == HashLen
 *       (<= 64). With infolen <= 4096 the array is at most 4161 bytes, so the
 *       frame stays far below the default 1 MiB stack, and the patched
 *       _KRML_CHECK_SIZE_PRAGMA predicate
 *       (tlen + infolen + 1 > SIZE_MAX) is unsatisfiable for those values --
 *       the guard's return-early path can never be taken, which matters
 *       because taking it would leave okm partially unwritten;
 *   (2) n = len / tlen with len <= 255*tlen gives n <= 255, so the loop
 *       counter byte (uint8_t)(i + 1) never wraps, the optional partial block
 *       uses (uint8_t)(n + 1) <= 255 (that branch only runs when n*tlen < len,
 *       i.e. n <= 254), and the products n*tlen, i*tlen stay <= len;
 *   (3) prklen and infolen are already bounded by the uint32_t conversion, so
 *       the HMAC calls inside expand (lengths prklen and tlen + infolen + 1)
 *       cannot overflow; see cf_hacl_mac.c for the HMAC-side argument;
 *   (4) an absent salt is handed to HMAC as key length 0 with a valid 1-byte
 *       pointer. The upstream pads a short key with zeros into the block-size
 *       buffer, so this is byte-identical to RFC 5869's "salt not provided =>
 *       HashLen zero octets" rule -- a zero-length key and a 0^HashLen key
 *       produce the same padded key block. No NULL dereference happens
 *       because the pointer is never NULL when the length is 0.
 *
 * The intermediate PRK is secret-bearing material: derive() keeps it in a
 * local buffer and scrubs it on every exit path, and expand() scrubs nothing
 * else because the chaining buffer lives in the upstream stack frame (this is
 * the "secret_scrubbing" note in FOUNDATION_MANIFEST.json).
 */
#include <stdint.h>
#include <string.h>

#include "cf_util.h"
#include "cf_hacl.h"
#include "crypto.h"

#include "cf_hacl_namespace.h"
#include "cf_hacl_kernels.h"

/* Instance tags (private): the three SHA-2 hash sizes HKDF is built on. */
#define CF_KDF_SHA256 0u
#define CF_KDF_SHA384 1u
#define CF_KDF_SHA512 2u

#define CF_HACL_RW(p) ((uint8_t *)(uintptr_t)(const void *)(p))

static size_t cf_kdf_hashlen(unsigned k) {
    switch (k) {
    case CF_KDF_SHA256:
        return (size_t)32u;
    case CF_KDF_SHA384:
        return (size_t)48u;
    default:
        return (size_t)64u;
    }
}

static void cf_hkdf_extract_kernel(unsigned k, uint8_t *prk, uint8_t *salt,
                                   uint32_t saltlen, uint8_t *ikm,
                                   uint32_t ikmlen) {
    switch (k) {
    case CF_KDF_SHA256:
        Hacl_HKDF_extract_sha2_256(prk, salt, saltlen, ikm, ikmlen);
        break;
    case CF_KDF_SHA384:
        Hacl_HKDF_extract_sha2_384(prk, salt, saltlen, ikm, ikmlen);
        break;
    default:
        Hacl_HKDF_extract_sha2_512(prk, salt, saltlen, ikm, ikmlen);
        break;
    }
}

static void cf_hkdf_expand_kernel(unsigned k, uint8_t *okm, uint8_t *prk,
                                  uint32_t prklen, uint8_t *info,
                                  uint32_t infolen, uint32_t len) {
    switch (k) {
    case CF_KDF_SHA256:
        Hacl_HKDF_expand_sha2_256(okm, prk, prklen, info, infolen, len);
        break;
    case CF_KDF_SHA384:
        Hacl_HKDF_expand_sha2_384(okm, prk, prklen, info, infolen, len);
        break;
    default:
        Hacl_HKDF_expand_sha2_512(okm, prk, prklen, info, infolen, len);
        break;
    }
}

/* ------------------------------------------------------------------ */
/* validation                                                          */
/* ------------------------------------------------------------------ */

/*
 * One check shared by the three operations. `what` selects the shape:
 *   0 = derive: out_len free up to 255*hashlen, secret >= 1, info allowed
 *   1 = extract: out_len == hashlen (the PRK), secret >= 1, no info
 *   2 = expand:  out_len up to 255*hashlen, "secret" is the PRK == hashlen,
 *                info allowed
 * The lengths that the kernels consume as uint32_t are returned converted.
 */
static int cf_hkdf_validate(unsigned k, int what, size_t out_len,
                            size_t secret_len, size_t salt_len,
                            const uint8_t *info, size_t info_len,
                            uint32_t *olen32, uint32_t *slen32,
                            uint32_t *saltlen32, uint32_t *ilen32) {
    size_t hashlen = cf_kdf_hashlen(k);
    size_t outmax = CF_HACL_KDF_MAX_OUTPUT(hashlen);

    if (out_len == 0u) return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (what == 1) {
        if (out_len != hashlen)
            return out_len < hashlen ? CRYPTO_ERR_OUTPUT_TOO_SMALL
                                     : CRYPTO_ERR_INVALID_ARG;
    } else if (out_len > outmax) {
        /* Over-long request: the buffer is big enough, the derivation is not
         * defined by RFC 5869. Distinguished from a short buffer on purpose:
         * nothing about the caller's memory is wrong here. */
        return CRYPTO_ERR_INVALID_ARG;
    }
    if (what == 2) {
        /* The PRK is an input here, so a wrong length is an argument error in
         * both directions: CRYPTO_ERR_OUTPUT_TOO_SMALL is reserved for a
         * caller-provided output buffer (include/crypto.h, status codes). */
        if (secret_len != hashlen) return CRYPTO_ERR_INVALID_ARG;
    } else if (secret_len > CF_HACL_MAX_LEN) {
        /* No lower bound: RFC 5869 places none on IKM and the empty string is
         * a legal HMAC message, so an empty IKM derives HMAC(salt, ""). */
        return CRYPTO_ERR_INVALID_ARG;
    }
    if (salt_len > CF_HACL_MAX_LEN) return CRYPTO_ERR_INVALID_ARG;
    if (what != 1) {
        if (cf_check_input(info, info_len) != 0) return CRYPTO_ERR_INVALID_ARG;
        if (info_len > CF_HACL_KDF_INFO_LIMIT) return CRYPTO_ERR_INVALID_ARG;
        if (cf_size_to_u32(info_len, ilen32) != 0)
            return CRYPTO_ERR_INVALID_ARG;
    }
    if (cf_size_to_u32(out_len, olen32) != 0) return CRYPTO_ERR_INVALID_ARG;
    if (cf_size_to_u32(secret_len, slen32) != 0) return CRYPTO_ERR_INVALID_ARG;
    if (cf_size_to_u32(salt_len, saltlen32) != 0) return CRYPTO_ERR_INVALID_ARG;
    return CRYPTO_OK;
}

/* ------------------------------------------------------------------ */
/* public entry points (signatures match crypto_kdf_ops)               */
/* ------------------------------------------------------------------ */

static int cf_hkdf_derive(unsigned k, uint8_t *out, size_t out_len,
                          const uint8_t *secret, size_t secret_len,
                          const uint8_t *salt, size_t salt_len,
                          const uint8_t *info, size_t info_len) {
    uint8_t prk[64];
    uint8_t nz = 0u;
    uint32_t olen, slen, saltlen, ilen;
    int rc;

    if (out == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(secret, secret_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(salt, salt_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    rc = cf_hkdf_validate(k, 0, out_len, secret_len, salt_len, info, info_len,
                          &olen, &slen, &saltlen, &ilen);
    if (rc != CRYPTO_OK) return rc;
    if (cf_spans_overlap(out, out_len, secret, secret_len) ||
        cf_spans_overlap(out, out_len, salt, salt_len) ||
        cf_spans_overlap(out, out_len, info, info_len))
        return CRYPTO_ERR_INVALID_ARG;

    cf_scrub(prk, sizeof prk);
    /* Bound (4): a NULL/empty salt or info is read through a valid 1-byte
     * pointer; the kernels memcpy(..., 0) from it, so nothing is read. */
    cf_hkdf_extract_kernel(k, prk, salt != NULL ? CF_HACL_RW(salt) : &nz,
                           saltlen, secret != NULL ? CF_HACL_RW(secret) : &nz,
                           slen);
    cf_hkdf_expand_kernel(k, out, prk, (uint32_t)cf_kdf_hashlen(k),
                          info != NULL ? CF_HACL_RW(info) : &nz, ilen, olen);
    cf_scrub(prk, sizeof prk);
    return CRYPTO_OK;
}

static int cf_hkdf_extract(unsigned k, uint8_t *prk, size_t prk_len,
                           const uint8_t *secret, size_t secret_len,
                           const uint8_t *salt, size_t salt_len) {
    uint8_t zero = 0u;
    uint32_t olen, slen, saltlen, ilen;
    int rc;

    if (prk == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(secret, secret_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(salt, salt_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    rc = cf_hkdf_validate(k, 1, prk_len, secret_len, salt_len, NULL, 0u, &olen,
                          &slen, &saltlen, &ilen);
    if (rc != CRYPTO_OK) return rc;
    if (cf_spans_overlap(prk, prk_len, secret, secret_len) ||
        cf_spans_overlap(prk, prk_len, salt, salt_len))
        return CRYPTO_ERR_INVALID_ARG;
    cf_hkdf_extract_kernel(k, prk, salt != NULL ? CF_HACL_RW(salt) : &zero,
                           saltlen, secret != NULL ? CF_HACL_RW(secret) : &zero,
                           slen);
    return CRYPTO_OK;
}

static int cf_hkdf_expand(unsigned k, uint8_t *out, size_t out_len,
                          const uint8_t *prk, size_t prk_len,
                          const uint8_t *info, size_t info_len) {
    uint8_t nz = 0u;
    uint32_t olen, slen, saltlen, ilen;
    int rc;

    if (out == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(prk, prk_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    rc = cf_hkdf_validate(k, 2, out_len, prk_len, 0u, info, info_len, &olen,
                          &slen, &saltlen, &ilen);
    if (rc != CRYPTO_OK) return rc;
    if (cf_spans_overlap(out, out_len, prk, prk_len) ||
        cf_spans_overlap(out, out_len, info, info_len))
        return CRYPTO_ERR_INVALID_ARG;
    /* saltlen is unused by expand; it stays 0 and is never read. */
    (void)saltlen;
    cf_hkdf_expand_kernel(k, out, CF_HACL_RW(prk), slen,
                          info != NULL ? CF_HACL_RW(info) : &nz, ilen, olen);
    return CRYPTO_OK;
}

int cf_hacl_hkdf_sha256_derive(uint8_t *out, size_t out_len,
                               const uint8_t *secret, size_t secret_len,
                               const uint8_t *salt, size_t salt_len,
                               const uint8_t *info, size_t info_len) {
    return cf_hkdf_derive(CF_KDF_SHA256, out, out_len, secret, secret_len,
                          salt, salt_len, info, info_len);
}
int cf_hacl_hkdf_sha256_extract(uint8_t *prk, size_t prk_len,
                                const uint8_t *secret, size_t secret_len,
                                const uint8_t *salt, size_t salt_len) {
    return cf_hkdf_extract(CF_KDF_SHA256, prk, prk_len, secret, secret_len,
                           salt, salt_len);
}
int cf_hacl_hkdf_sha256_expand(uint8_t *out, size_t out_len,
                               const uint8_t *prk, size_t prk_len,
                               const uint8_t *info, size_t info_len) {
    return cf_hkdf_expand(CF_KDF_SHA256, out, out_len, prk, prk_len, info,
                          info_len);
}

int cf_hacl_hkdf_sha384_derive(uint8_t *out, size_t out_len,
                               const uint8_t *secret, size_t secret_len,
                               const uint8_t *salt, size_t salt_len,
                               const uint8_t *info, size_t info_len) {
    return cf_hkdf_derive(CF_KDF_SHA384, out, out_len, secret, secret_len,
                          salt, salt_len, info, info_len);
}
int cf_hacl_hkdf_sha384_extract(uint8_t *prk, size_t prk_len,
                                const uint8_t *secret, size_t secret_len,
                                const uint8_t *salt, size_t salt_len) {
    return cf_hkdf_extract(CF_KDF_SHA384, prk, prk_len, secret, secret_len,
                           salt, salt_len);
}
int cf_hacl_hkdf_sha384_expand(uint8_t *out, size_t out_len,
                               const uint8_t *prk, size_t prk_len,
                               const uint8_t *info, size_t info_len) {
    return cf_hkdf_expand(CF_KDF_SHA384, out, out_len, prk, prk_len, info,
                          info_len);
}

int cf_hacl_hkdf_sha512_derive(uint8_t *out, size_t out_len,
                               const uint8_t *secret, size_t secret_len,
                               const uint8_t *salt, size_t salt_len,
                               const uint8_t *info, size_t info_len) {
    return cf_hkdf_derive(CF_KDF_SHA512, out, out_len, secret, secret_len,
                          salt, salt_len, info, info_len);
}
int cf_hacl_hkdf_sha512_extract(uint8_t *prk, size_t prk_len,
                                const uint8_t *secret, size_t secret_len,
                                const uint8_t *salt, size_t salt_len) {
    return cf_hkdf_extract(CF_KDF_SHA512, prk, prk_len, secret, secret_len,
                           salt, salt_len);
}
int cf_hacl_hkdf_sha512_expand(uint8_t *out, size_t out_len,
                               const uint8_t *prk, size_t prk_len,
                               const uint8_t *info, size_t info_len) {
    return cf_hkdf_expand(CF_KDF_SHA512, out, out_len, prk, prk_len, info,
                          info_len);
}
