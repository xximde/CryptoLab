/*
 * cf_rapidhash.c -- Foundation wrapper for the imported rapidhash v3 header
 * (Nicoshev/rapidhash @ bc4b4baa48a15ff52ff4725e1ccdcda62815221c, owner
 * decision RD-9). Own code (src/foundation/wrappers is the strict class): no
 * allocation, no mutable global state, no mandatory initialization, strict
 * C17 with -pedantic-errors.
 *
 * The component is header-only, so the imported text is compiled inside this
 * translating unit. That is deliberate and it holds under the strict flags:
 * every upstream definition has internal linkage (RAPIDHASH_INLINE is
 * "static RAPIDHASH_ALWAYS_INLINE", RAPIDHASH_CONSTEXPR is "static const"),
 * so nothing but the two cf_rapidhash_* entry points below reaches the
 * symbol table, and the file was built clean with
 * -std=c17 -O2 -Wall -Wextra -pedantic-errors on GCC 16.2 and clang 23.1.5.
 * No RAPIDHASH_* macro is defined here or by the build: the header's own
 * mutual-exclusion guards install the default pair RAPIDHASH_FAST and
 * RAPIDHASH_COMPACT, which is the pinned configuration. Defining either one
 * on the command line instead would make the header redefine a macro the
 * compiler already defined, which is a diagnostic under both compilers.
 *
 * Class N (see the header comment): the input is public by contract and the
 * seed is a public parameter, so no secret ever enters a state and there is
 * no intermediate to scrub -- the value is produced in registers and written
 * straight to the caller's buffer.
 */
#include <stdint.h>

#include "cf_rapidhash.h"
#include "cf_util.h"
#include "crypto.h"

#include "rapidhash.h"

/* Fixed-output descriptor: too small is a buffer that cannot hold the digest,
 * too large is a request this algorithm does not define. Same split as the
 * xxHash wrappers, so a caller cannot mistake an oversized buffer for a
 * variable-output hash. */
static int cf_rapidhash_check_out(uint8_t *out, size_t out_len,
                                 const uint8_t *in, size_t in_len) {
    if (out == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(in, in_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    if (out_len == 0u) return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (out_len < CF_RAPIDHASH_OUT_SIZE) return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (out_len > CF_RAPIDHASH_OUT_SIZE) return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, CF_RAPIDHASH_OUT_SIZE, in, in_len))
        return CRYPTO_ERR_INVALID_ARG;
    return CRYPTO_OK;
}

int cf_rapidhash_hash(uint8_t *out, size_t out_len, const uint8_t *in,
                     size_t in_len) {
    int rc = cf_rapidhash_check_out(out, out_len, in, in_len);
    if (rc != CRYPTO_OK) return rc;
    cf_store64_le(out, rapidhash(in, in_len));
    return CRYPTO_OK;
}

int cf_rapidhash_hash_seeded(uint8_t *out, size_t out_len, const uint8_t *in,
                            size_t in_len, uint64_t seed) {
    int rc = cf_rapidhash_check_out(out, out_len, in, in_len);
    if (rc != CRYPTO_OK) return rc;
    cf_store64_le(out, rapidhash_withSeed(in, in_len, seed));
    return CRYPTO_OK;
}
