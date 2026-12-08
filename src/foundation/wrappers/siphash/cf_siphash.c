/*
 * cf_siphash.c -- CryptoLab Foundation wrapper for the imported SipHash
 * reference implementation (Group D). Own code: allocation-free, no
 * globals, strict C17. See cf_siphash.h for the security position of the
 * siphash-2-4 registry entry.
 */
#include <stdint.h>

#include "cf_siphash_namespace.h"
#include "siphash.h"

#include "cf_util.h"
#include "cf_siphash.h"
#include "crypto.h"

static int cf_siphash24_args(const uint8_t *out_or_tag, size_t tag_len,
                             const uint8_t *key, size_t key_len,
                             const uint8_t *nonce, size_t nonce_len,
                             const uint8_t *msg, size_t msg_len) {
    if (out_or_tag == NULL || key == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (nonce != NULL || nonce_len != 0u) return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(msg, msg_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    if (tag_len == 0u) return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (tag_len != (size_t)CF_SIPHASH_24_TAG_SIZE)
        return tag_len < (size_t)CF_SIPHASH_24_TAG_SIZE
                   ? CRYPTO_ERR_OUTPUT_TOO_SMALL
                   : CRYPTO_ERR_INVALID_ARG;
    if (key_len != (size_t)CF_SIPHASH_24_KEY_SIZE)
        return CRYPTO_ERR_INVALID_ARG;
    return CRYPTO_OK;
}

int cf_siphash24_generate(uint8_t *tag, size_t tag_len, const uint8_t *key,
                          size_t key_len, const uint8_t *nonce,
                          size_t nonce_len, const uint8_t *msg,
                          size_t msg_len) {
    int rc = cf_siphash24_args(tag, tag_len, key, key_len, nonce, nonce_len,
                               msg, msg_len);
    if (rc != CRYPTO_OK) return rc;
    if (cf_spans_overlap(tag, tag_len, msg, msg_len) ||
        cf_spans_overlap(tag, tag_len, key, key_len))
        return CRYPTO_ERR_INVALID_ARG;
    /* Upstream returns 0 for outlen 8/16; anything else is a hard -1. The
     * size was validated above, so the call cannot fail here. The upstream
     * keeps key-derived state only in its own (non-scrubbed) stack frame;
     * documented limitation, see FOUNDATION_MANIFEST.json. */
    if (siphash(msg, msg_len, key, tag, (size_t)CF_SIPHASH_24_TAG_SIZE) != 0) {
        cf_scrub(tag, tag_len);
        return CRYPTO_ERR_INTERNAL;
    }
    return CRYPTO_OK;
}

int cf_siphash24_verify(const uint8_t *tag, size_t tag_len,
                        const uint8_t *key, size_t key_len,
                        const uint8_t *nonce, size_t nonce_len,
                        const uint8_t *msg, size_t msg_len) {
    uint8_t expect[CF_SIPHASH_24_TAG_SIZE];
    uint32_t eq;
    int rc;
    if (tag == NULL || key == NULL) return CRYPTO_ERR_INVALID_ARG;
    /* verify() is read-only on all arguments; validate sizes without the
     * output-overlap rule. */
    if (nonce != NULL || nonce_len != 0u) return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(msg, msg_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    if (tag_len == 0u) return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (tag_len != (size_t)CF_SIPHASH_24_TAG_SIZE)
        return CRYPTO_ERR_INVALID_ARG;
    if (key_len != (size_t)CF_SIPHASH_24_KEY_SIZE)
        return CRYPTO_ERR_INVALID_ARG;
    cf_scrub(expect, sizeof expect);
    rc = cf_siphash24_args(expect, tag_len, key, key_len, NULL, 0u, msg,
                           msg_len);
    if (rc != CRYPTO_OK) return rc;
    if (siphash(msg, msg_len, key, expect,
                (size_t)CF_SIPHASH_24_TAG_SIZE) != 0) {
        cf_scrub(expect, sizeof expect);
        return CRYPTO_ERR_INTERNAL;
    }
    eq = cf_ct_eq(expect, tag, tag_len); /* constant time in the tag */
    cf_scrub(expect, sizeof expect);
    return eq == 1u ? CRYPTO_OK : CRYPTO_ERR_VERIFY;
}
