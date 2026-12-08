/*
 * Foundation wrapper for Ascon-AEAD128 -- implementation (own code).
 *
 * Validation layer only: every check below happens before the kernel is
 * entered, and the kernel call is the single pass over the data. The wrapper
 * allocates nothing, keeps no state, calls no initialization function and has
 * no mutable global (D-0, D-7, D-10 and the runtime gates).
 *
 * The upstream entry points are declared by the imported crypto_aead.h, so
 * the prototypes cannot drift from the kernel. The build renames them into
 * the cf_ namespace with compile definitions (D-7 step b) and applies the
 * same definitions to this TU, which is why the code here can use the
 * upstream names unchanged.
 */
#include <limits.h>
#include <stddef.h>
#include <stdint.h>

#include "crypto.h"
#include "cf_util.h"
#include "cf_ascon.h"

/* Imported upstream parameter description and prototypes. */
#include "api.h"
#include "crypto_aead.h"

/*
 * Variant identity, checked at compile time rather than trusted from a
 * comment. CRYPTO_VERSION in the upstream api.h is "1.3.0" and
 * ASCON_AEAD_RATE 16 together select Ascon-AEAD128 as standardized in NIST
 * SP 800-232 (formerly Ascon-128a / Ascon-128PAEAD). The pre-standardization
 * contest Ascon-128 uses rate 8 with the 0x00000800806c0001 IV and would fail
 * these assertions the moment anybody pointed the build at it.
 */
_Static_assert(CRYPTO_KEYBYTES == CF_ASCON_AEAD128_KEY_SIZE,
               "ascon-aead128 key size drifted from the upstream api.h");
_Static_assert(CRYPTO_NPUBBYTES == CF_ASCON_AEAD128_NONCE_SIZE,
               "ascon-aead128 nonce size drifted from the upstream api.h");
_Static_assert(CRYPTO_ABYTES == CF_ASCON_AEAD128_TAG_SIZE,
               "ascon-aead128 tag size drifted from the upstream api.h");
_Static_assert(CRYPTO_NSECBYTES == 0,
               "ascon-aead128 must not require an nsec field");
_Static_assert(ASCON_AEAD_RATE == 16,
               "ascon-aead128 must be the SP 800-232 rate-16 (PAEAD) variant, "
               "not the rate-8 contest variant");

/*
 * The upstream lengths are unsigned long long. Converting a size_t length is
 * value-preserving only when size_t fits; on any implementation where it does
 * not, the wrapper must refuse instead of wrapping.
 */
#if SIZE_MAX > ULLONG_MAX
#error "size_t wider than unsigned long long: the Ascon upstream length type cannot carry it"
#endif

/* The upstream api.h names are deliberately kept out of the rest of this TU:
 * they are kernel-internal, and CryptoLab's own spelling is CF_ASCON_*. */
#undef CRYPTO_VERSION
#undef CRYPTO_KEYBYTES
#undef CRYPTO_NSECBYTES
#undef CRYPTO_NPUBBYTES
#undef CRYPTO_ABYTES
#undef CRYPTO_NOOVERLAP
#undef ASCON_AEAD_RATE
#undef ASCON_VARIANT

/*
 * Upstream return codes. crypto_aead_encrypt() only reports success, and
 * crypto_aead_decrypt() returns 0 when the recomputed tag equals the received
 * one and non-zero otherwise (including its own clen < tag size guard, which
 * the validation below already excludes). Anything else is a bug, not a
 * protocol outcome, and must not be presented as a verification result.
 */
#define CF_ASCON_UP_OK 0

int cf_ascon_aead128_encrypt_combined(uint8_t *out, size_t out_len,
                                      size_t *written,
                                      const uint8_t *pt, size_t pt_len,
                                      const uint8_t *nonce, size_t nonce_len,
                                      const uint8_t *ad, size_t ad_len,
                                      const uint8_t *key, size_t key_len) {
    uint64_t total;
    unsigned long long produced;
    int rc;

    /* OQ-2: the counter is optional; an aliased counter is refused before
     * anything is written through it, so the zero a failed call stores can
     * never land inside a buffer this operation reads or writes. */
    if (written != NULL) {
        if (cf_spans_overlap(written, sizeof *written, out, out_len) != 0 ||
            cf_spans_overlap(written, sizeof *written, pt, pt_len) != 0 ||
            cf_spans_overlap(written, sizeof *written, nonce, nonce_len) != 0 ||
            cf_spans_overlap(written, sizeof *written, ad, ad_len) != 0 ||
            cf_spans_overlap(written, sizeof *written, key, key_len) != 0)
            return CRYPTO_ERR_INVALID_ARG;
        *written = 0;
    }

    /* 1. pointer sanity: outputs and secret inputs are mandatory, the two
     *    optional spans may be NULL only with zero length. */
    if (out == NULL || key == NULL || nonce == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(pt, pt_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(ad, ad_len) != 0) return CRYPTO_ERR_INVALID_ARG;

    /* 2. sizes. Ascon-AEAD128 has no variable tag and no variable key, so a
     *    length mismatch is an argument error, never a truncation. */
    if (key_len != CF_ASCON_AEAD128_KEY_SIZE) return CRYPTO_ERR_INVALID_ARG;
    if (nonce_len != CF_ASCON_AEAD128_NONCE_SIZE) return CRYPTO_ERR_INVALID_ARG;
    if (cf_add_overflow_u64((uint64_t)pt_len,
                            (uint64_t)CF_ASCON_AEAD128_TAG_SIZE,
                            &total) != 0 ||
        total > (uint64_t)SIZE_MAX) return CRYPTO_ERR_INVALID_ARG;
    /* the bound above is inert on a 64-bit size_t; it is what keeps the casts
     * below from wrapping the total into a small length on a 32-bit one. */
    if (out_len < (size_t)total) return CRYPTO_ERR_OUTPUT_TOO_SMALL;

    /* 3. overlap. out == pt is the documented in-place case; anything else
     *    that shares bytes with the output is refused before the kernel can
     *    read a byte it is about to overwrite. */
    if (out != pt && cf_spans_overlap(out, (size_t)total, pt, pt_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, (size_t)total, ad, ad_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, (size_t)total, nonce, nonce_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, (size_t)total, key, key_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;

    /* 4. kernel. One pass: ciphertext first, tag immediately after it. */
    produced = 0;
    rc = crypto_aead_encrypt(out, &produced, pt, (unsigned long long)pt_len,
                             ad, (unsigned long long)ad_len, NULL, nonce, key);
    if (rc != CF_ASCON_UP_OK || produced != (unsigned long long)total) {
        /* Unreachable for this upstream, but an output buffer must never keep
         * partial material after a failure. */
        cf_scrub(out, out_len);
        return CRYPTO_ERR_INTERNAL;
    }
    if (written != NULL) *written = (size_t)produced;
    return CRYPTO_OK;
}

int cf_ascon_aead128_decrypt_combined(uint8_t *out, size_t out_len,
                                      size_t *written,
                                      const uint8_t *ct, size_t ct_len,
                                      const uint8_t *nonce, size_t nonce_len,
                                      const uint8_t *ad, size_t ad_len,
                                      const uint8_t *key, size_t key_len) {
    uint64_t plain;
    unsigned long long produced;
    int rc;

    /* OQ-2: see the encrypt_combined note; the counter is optional and is
     * never written through before its aliasing has been checked. */
    if (written != NULL) {
        if (cf_spans_overlap(written, sizeof *written, out, out_len) != 0 ||
            cf_spans_overlap(written, sizeof *written, ct, ct_len) != 0 ||
            cf_spans_overlap(written, sizeof *written, nonce, nonce_len) != 0 ||
            cf_spans_overlap(written, sizeof *written, ad, ad_len) != 0 ||
            cf_spans_overlap(written, sizeof *written, key, key_len) != 0)
            return CRYPTO_ERR_INVALID_ARG;
        *written = 0;
    }

    /* 1. pointer sanity */
    if (out == NULL || ct == NULL || key == NULL || nonce == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(ad, ad_len) != 0) return CRYPTO_ERR_INVALID_ARG;

    /* 2. sizes. A combined buffer has to be able to contain a tag at all;
     *    that is a structural argument error, not an authentication result. */
    if (ct_len < CF_ASCON_AEAD128_TAG_SIZE) return CRYPTO_ERR_INVALID_ARG;
    plain = (uint64_t)ct_len - (uint64_t)CF_ASCON_AEAD128_TAG_SIZE;
    if (key_len != CF_ASCON_AEAD128_KEY_SIZE) return CRYPTO_ERR_INVALID_ARG;
    if (nonce_len != CF_ASCON_AEAD128_NONCE_SIZE) return CRYPTO_ERR_INVALID_ARG;
    if (out_len < (size_t)plain) return CRYPTO_ERR_OUTPUT_TOO_SMALL;

    /* 3. overlap: out == ct is the in-place case (the kernel loads a full
     *    rate block into locals before storing it, and the trailing tag is
     *    outside the plaintext span), partial overlap is refused. */
    if (out != ct && cf_spans_overlap(out, (size_t)plain, ct, ct_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, (size_t)plain, ad, ad_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, (size_t)plain, nonce, nonce_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, (size_t)plain, key, key_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;

    /* 4. kernel: decrypts, then folds the recomputed tag against the received
     *    one in constant time over all 16 bytes (no early exit in the
     *    upstream loop). */
    produced = 0;
    rc = crypto_aead_decrypt(out, &produced, NULL, ct,
                             (unsigned long long)ct_len, ad,
                             (unsigned long long)ad_len, nonce, key);
    if (rc != CF_ASCON_UP_OK) {
        /* Authentication failed. The plaintext must not survive this call in
         * any form, whether the kernel wrote it before checking or not. */
        cf_scrub(out, (size_t)plain);
        return CRYPTO_ERR_VERIFY;
    }
    if (produced != plain) {
        cf_scrub(out, (size_t)plain);
        return CRYPTO_ERR_INTERNAL;
    }
    if (written != NULL) *written = (size_t)produced;
    return CRYPTO_OK;
}
