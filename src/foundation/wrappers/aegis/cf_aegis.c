/*
 * Foundation wrapper for AEGIS-256 -- implementation (own code).
 *
 * Validation layer only: every check below happens before the kernel is
 * entered, and the kernel call is the single pass over the data. The wrapper
 * allocates nothing, keeps no state, calls no initialization function and has
 * no mutable global (D-0, D-7, D-10 and the runtime gates).
 *
 * The upstream entry points are declared by the imported aegis256.h, so the
 * prototypes cannot drift from the kernel. The build renames them into the cf_
 * namespace with cf_aegis_namespace.h (D-7 step b) and this TU includes that
 * header too, which is why the code here can use the upstream spelling.
 */
#include <stddef.h>
#include <stdint.h>

#include "cf_aegis_namespace.h"
#include "crypto.h"
#include "cf_util.h"
#include "cf_aegis.h"

/* Imported upstream parameter descriptions and prototypes. */
#include "include/aegis256.h"

/*
 * Variant identity, checked at compile time rather than trusted from a
 * comment. The three other AEGIS variants that the imported headers declare
 * (aegis128l, aegis128x2, aegis256x2) have different key and nonce sizes and
 * would fail these assertions the moment anybody pointed the build at them;
 * only aegis256 is defined here.
 */
_Static_assert(aegis256_KEYBYTES == CF_AEGIS256_KEY_SIZE,
               "aegis256 key size drifted from the upstream aegis256.h");
_Static_assert(aegis256_NPUBBYTES == CF_AEGIS256_NONCE_SIZE,
               "aegis256 nonce size drifted from the upstream aegis256.h");
_Static_assert(aegis256_ABYTES_MAX == CF_AEGIS256_TAG_SIZE,
               "aegis256 maximum tag size drifted from the upstream aegis256.h");
_Static_assert(aegis256_ABYTES_MIN == CF_AEGIS256_TAG_SIZE_MIN,
               "aegis256 minimum tag size drifted from the upstream aegis256.h");
_Static_assert(CF_AEGIS256_TAG_SIZE_MIN < CF_AEGIS256_TAG_SIZE,
               "the produced tag must be the longer of the two accepted lengths");
_Static_assert(CF_AEGIS256_RATE == 16u,
               "aegis256 works on 16-byte rate blocks; the overlap reasoning "
               "depends on that");

/*
 * Upstream return codes. The entry points return 0 on success; the decrypt
 * side returns -1 both for a tag mismatch and for its own clen < maclen guard,
 * which the validation below already excludes. Any other value, or a short
 * combined output, is a bug and must not be presented as a verification
 * result.
 */
#define CF_AEGIS_UP_OK 0

/* The two tag lengths the kernel implements (src/aegis256.c:384-402,
 * :545-551). A 20-byte tag, for instance, is silently zeroed by the kernel on
 * the encrypt side, so this set is closed by construction, not by preference. */
static int
cf_aegis_tag_len_ok(size_t tag_len)
{
    return tag_len == CF_AEGIS256_TAG_SIZE_MIN || tag_len == CF_AEGIS256_TAG_SIZE;
}

int cf_aegis256_encrypt_detached(uint8_t *ct, uint8_t *tag,
                                 const uint8_t *pt, size_t pt_len,
                                 const uint8_t *nonce, size_t nonce_len,
                                 const uint8_t *ad, size_t ad_len,
                                 const uint8_t *key, size_t key_len) {
    if (ct == NULL || tag == NULL || key == NULL || nonce == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(pt, pt_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(ad, ad_len) != 0) return CRYPTO_ERR_INVALID_ARG;

    /* sizes: fixed key and nonce, and the produced tag is always 32 bytes. */
    if (key_len != CF_AEGIS256_KEY_SIZE) return CRYPTO_ERR_INVALID_ARG;
    if (nonce_len != CF_AEGIS256_NONCE_SIZE) return CRYPTO_ERR_INVALID_ARG;

    /* overlap: ct == pt is the documented in-place case; the tag buffer is
     * never allowed to share bytes with anything, because writing it would
     * corrupt an input the kernel has not consumed yet. */
    if (ct != pt && cf_spans_overlap(ct, pt_len, pt, pt_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(ct, pt_len, ad, ad_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(ct, pt_len, nonce, nonce_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(ct, pt_len, key, key_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(tag, CF_AEGIS256_TAG_SIZE, pt, pt_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(tag, CF_AEGIS256_TAG_SIZE, ad, ad_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(tag, CF_AEGIS256_TAG_SIZE, nonce, nonce_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(tag, CF_AEGIS256_TAG_SIZE, key, key_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    /* The second output: ct is where the tag pair has to be checked against,
     * not just the inputs. With ct == tag the kernel writes the ciphertext and
     * the tag over the same bytes, so the call would report success on a
     * signature of a message the caller never passed. */
    if (cf_spans_overlap(tag, CF_AEGIS256_TAG_SIZE, ct, pt_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;

    if (aegis256_encrypt_detached(ct, tag, CF_AEGIS256_TAG_SIZE, pt, pt_len,
                                  ad, ad_len, nonce, key) != CF_AEGIS_UP_OK) {
        cf_scrub(ct, pt_len);
        cf_scrub(tag, CF_AEGIS256_TAG_SIZE);
        return CRYPTO_ERR_INTERNAL;
    }
    return CRYPTO_OK;
}

int cf_aegis256_decrypt_detached(uint8_t *pt_out, const uint8_t *ct,
                                 size_t ct_len, const uint8_t *tag,
                                 size_t tag_len, const uint8_t *nonce,
                                 size_t nonce_len, const uint8_t *ad,
                                 size_t ad_len, const uint8_t *key,
                                 size_t key_len) {
    if (pt_out == NULL || ct == NULL || tag == NULL || key == NULL ||
        nonce == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(ad, ad_len) != 0) return CRYPTO_ERR_INVALID_ARG;

    if (key_len != CF_AEGIS256_KEY_SIZE) return CRYPTO_ERR_INVALID_ARG;
    if (nonce_len != CF_AEGIS256_NONCE_SIZE) return CRYPTO_ERR_INVALID_ARG;
    /* closed set, not a range: see cf_aegis_tag_len_ok. */
    if (cf_aegis_tag_len_ok(tag_len) == 0) return CRYPTO_ERR_INVALID_ARG;

    /* overlap: pt_out == ct is the in-place case (the kernel consumes a rate
     * block before it writes the corresponding output block, and the received
     * tag is a separate buffer here). */
    if (pt_out != ct && cf_spans_overlap(pt_out, ct_len, ct, ct_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(pt_out, ct_len, tag, tag_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(pt_out, ct_len, ad, ad_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(pt_out, ct_len, nonce, nonce_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(pt_out, ct_len, key, key_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;

    if (aegis256_decrypt_detached(pt_out, ct, ct_len, tag, tag_len, ad, ad_len,
                                  nonce, key) != CF_AEGIS_UP_OK) {
        /* Authentication failed. The plaintext must not survive this call in
         * any form, whether the kernel wrote it before checking or not. */
        cf_scrub(pt_out, ct_len);
        return CRYPTO_ERR_VERIFY;
    }
    return CRYPTO_OK;
}

int cf_aegis256_encrypt_combined(uint8_t *out, size_t out_len, size_t *written,
                                 const uint8_t *pt, size_t pt_len,
                                 const uint8_t *nonce, size_t nonce_len,
                                 const uint8_t *ad, size_t ad_len,
                                 const uint8_t *key, size_t key_len) {
    uint64_t total;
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

    if (out == NULL || key == NULL || nonce == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(pt, pt_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(ad, ad_len) != 0) return CRYPTO_ERR_INVALID_ARG;

    if (key_len != CF_AEGIS256_KEY_SIZE) return CRYPTO_ERR_INVALID_ARG;
    if (nonce_len != CF_AEGIS256_NONCE_SIZE) return CRYPTO_ERR_INVALID_ARG;
    if (cf_add_overflow_u64((uint64_t)pt_len,
                            (uint64_t)CF_AEGIS256_TAG_SIZE,
                            &total) != 0 ||
        total > (uint64_t)SIZE_MAX) return CRYPTO_ERR_INVALID_ARG;
    /* the bound above is inert on a 64-bit size_t; it is what keeps the casts
     * below from wrapping the total into a small length on a 32-bit one. */
    if (out_len < (size_t)total) return CRYPTO_ERR_OUTPUT_TOO_SMALL;

    if (out != pt && cf_spans_overlap(out, (size_t)total, pt, pt_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, (size_t)total, ad, ad_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, (size_t)total, nonce, nonce_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, (size_t)total, key, key_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;

    /* one pass: ciphertext first, the 32-byte tag immediately after it. */
    rc = aegis256_encrypt(out, CF_AEGIS256_TAG_SIZE, pt, pt_len, ad, ad_len,
                          nonce, key);
    if (rc != CF_AEGIS_UP_OK) {
        cf_scrub(out, out_len);
        return CRYPTO_ERR_INTERNAL;
    }
    if (written != NULL) *written = (size_t)total;
    return CRYPTO_OK;
}

int cf_aegis256_decrypt_combined(uint8_t *out, size_t out_len, size_t *written,
                                 const uint8_t *ct, size_t ct_len,
                                 const uint8_t *nonce, size_t nonce_len,
                                 const uint8_t *ad, size_t ad_len,
                                 const uint8_t *key, size_t key_len) {
    uint64_t plain;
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

    if (out == NULL || ct == NULL || key == NULL || nonce == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(ad, ad_len) != 0) return CRYPTO_ERR_INVALID_ARG;

    /* A combined buffer has to be able to contain the tag at all; that is a
     * structural argument error, not an authentication result. */
    if (ct_len < CF_AEGIS256_TAG_SIZE) return CRYPTO_ERR_INVALID_ARG;
    plain = (uint64_t)ct_len - (uint64_t)CF_AEGIS256_TAG_SIZE;
    if (key_len != CF_AEGIS256_KEY_SIZE) return CRYPTO_ERR_INVALID_ARG;
    if (nonce_len != CF_AEGIS256_NONCE_SIZE) return CRYPTO_ERR_INVALID_ARG;
    if (out_len < (size_t)plain) return CRYPTO_ERR_OUTPUT_TOO_SMALL;

    if (out != ct && cf_spans_overlap(out, (size_t)plain, ct, ct_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, (size_t)plain, ad, ad_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, (size_t)plain, nonce, nonce_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, (size_t)plain, key, key_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;

    /* the kernel reads the tag from the last 32 bytes of the same buffer. */
    rc = aegis256_decrypt(out, ct, ct_len, CF_AEGIS256_TAG_SIZE, ad, ad_len,
                          nonce, key);
    if (rc != CF_AEGIS_UP_OK) {
        cf_scrub(out, (size_t)plain);
        return CRYPTO_ERR_VERIFY;
    }
    if (written != NULL) *written = (size_t)plain;
    return CRYPTO_OK;
}
