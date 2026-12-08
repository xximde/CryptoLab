/*
 * Foundation wrapper for the libsodium XChaCha closure -- implementation
 * (own code).
 *
 * Validation layer only: every check below happens before the kernel is
 * entered, and the kernel call is the single pass over the data. The wrapper
 * allocates nothing, keeps no state, calls no initialization function and has
 * no mutable global (D-0, D-7, D-10 and the runtime gates).
 *
 * The upstream entry points are declared by the imported
 * crypto_aead_xchacha20poly1305.h / crypto_stream_xchacha20.h, so the
 * prototypes cannot drift from the kernel. The build renames them into the cf_
 * namespace with cf_libsodium_namespace.h (D-7 step b) and this TU includes
 * that header too, which is why the code here can use the upstream spelling.
 */
#include <stddef.h>
#include <stdint.h>

#include "cf_libsodium_namespace.h"
#include "crypto.h"
#include "cf_util.h"
#include "cf_libsodium.h"

/* Imported upstream parameter descriptions and prototypes. */
#include "crypto_aead_xchacha20poly1305.h"
#include "crypto_core_hchacha20.h"
#include "crypto_onetimeauth_poly1305.h"
#include "crypto_stream_chacha20.h"
#include "crypto_stream_xchacha20.h"
#include "crypto_verify_16.h"

/*
 * Variant identity, checked at compile time rather than trusted from a
 * comment. Both registry identities come from one closure, and each constant
 * below is the value the imported headers define; a drift in either direction
 * fails the build instead of silently truncating a key, a nonce or a tag.
 */
_Static_assert(crypto_stream_xchacha20_KEYBYTES == CF_LIBSODIUM_XCHACHA20_KEY_SIZE,
               "xchacha20 key size drifted from the upstream header");
_Static_assert(crypto_stream_xchacha20_NONCEBYTES == CF_LIBSODIUM_XCHACHA20_NONCE_SIZE,
               "xchacha20 nonce size drifted from the upstream header");
_Static_assert(crypto_aead_xchacha20poly1305_ietf_KEYBYTES == CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE,
               "xchachapoly key size drifted from the upstream header");
_Static_assert(crypto_aead_xchacha20poly1305_ietf_NPUBBYTES == CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
               "xchachapoly nonce size drifted from the upstream header");
_Static_assert(crypto_aead_xchacha20poly1305_ietf_ABYTES == CF_LIBSODIUM_XCHACHAPOLY_TAG_SIZE,
               "xchachapoly tag size drifted from the upstream header");
/* NSECBYTES is 0, so the wrapper's NULL nsec argument is the whole secret-nonce
 * contract rather than an unimplemented feature. */
_Static_assert(crypto_aead_xchacha20poly1305_ietf_NSECBYTES == 0U,
               "this construction takes no secret nonce");
_Static_assert(crypto_core_hchacha20_OUTPUTBYTES == CF_LIBSODIUM_XCHACHA20_KEY_SIZE,
               "the HChaCha20 subkey must be a whole ChaCha20 key");
_Static_assert(crypto_core_hchacha20_INPUTBYTES + crypto_stream_chacha20_NONCEBYTES ==
                   CF_LIBSODIUM_XCHACHA20_NONCE_SIZE,
               "the 24-byte nonce must split into the HChaCha20 input plus the "
               "8-byte ChaCha20 nonce exactly as the closure assumes");
_Static_assert(crypto_onetimeauth_poly1305_BYTES == CF_LIBSODIUM_XCHACHAPOLY_TAG_SIZE,
               "the Poly1305 tag is the AEAD tag here");
_Static_assert(crypto_verify_16_BYTES == CF_LIBSODIUM_XCHACHAPOLY_TAG_SIZE,
               "the AEAD compares the tag with crypto_verify_16");
_Static_assert(CF_LIBSODIUM_BLOCK == 64U,
               "the public counter counts 64-byte ChaCha20 blocks; the span "
               "reasoning below depends on that");

/*
 * Upstream return codes. Every entry point used here returns 0 on success. The
 * decrypt side returns -1 for a tag mismatch; its other -1 source is the
 * clen < ABYTES guard inside crypto_aead_..._decrypt, which the validation
 * below already excludes. Any other value is a bug and must not be presented
 * as a verification result.
 */
#define CF_LIBSODIUM_UP_OK 0

/*
 * The substrate for the imported sodium_memzero() calls, which the namespace
 * header rewrites to cf_libsodium_memzero(). Defining it here -- in the own
 * class, next to every other wrapper -- is what keeps the closure free of
 * upstream's utils.c, with its allocator, its guard pages and its
 * mmap/VirtualAlloc paths. cf_scrub is a volatile-byte wipe, so the same
 * guarantee holds and the compiler cannot remove it.
 */
void
cf_libsodium_memzero(void *p, size_t n)
{
    cf_scrub(p, n);
}

/*
 * Number of ChaCha20 blocks a span covers, or UINT64_MAX when the span cannot
 * be represented. The callers refuse UINT64_MAX; nothing in this file computes
 * a counter bound from a length without going through here.
 */
static uint64_t
cf_block_span(size_t len)
{
    uint64_t rounded;

    if (cf_add_overflow_u64((uint64_t) len, CF_LIBSODIUM_BLOCK - 1u, &rounded) != 0)
        return UINT64_MAX;
    return rounded / CF_LIBSODIUM_BLOCK;
}

int cf_libsodium_xchacha20_xor(uint8_t *out, const uint8_t *in, size_t in_len,
                               const uint8_t *key, const uint8_t *nonce,
                               uint64_t counter) {
    uint64_t blocks;

    if (out == NULL || key == NULL || nonce == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(in, in_len) != 0) return CRYPTO_ERR_INVALID_ARG;

    /*
     * The block counter of this closure is 64 bits wide: stream_ref_xor_ic
     * (chacha20_ref.c:261-284) hands an 8-byte little-endian ic to
     * chacha_ivsetup (:63-66), which stores it into words 12 and 13, and
     * chacha20_encrypt_bytes carries word 12 into word 13 (:182-186). The AEAD's
     * inner call is the same width by a different route: ic is 32 bits there,
     * but chacha_ietf_ivsetup (:72-75) puts the zeroed first four npub2 bytes in
     * word 13, so the carry still has 64 bits to run through. So the (key, nonce)
     * stream is 2^70 bytes -- wider than any addressable buffer. What still has
     * to be refused is a single call whose span wraps that counter, because the
     * kernel would restart the keystream rather than report anything.
     */
    blocks = cf_block_span(in_len);
    if (blocks == UINT64_MAX) return CRYPTO_ERR_INVALID_ARG;
    if (blocks > UINT64_MAX - counter) return CRYPTO_ERR_INVALID_ARG;

    /* out == in is the documented in-place case; partial overlap is not. */
    if (out != in && cf_spans_overlap(out, in_len, in, in_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, in_len, key, CF_LIBSODIUM_XCHACHA20_KEY_SIZE) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, in_len, nonce, CF_LIBSODIUM_XCHACHA20_NONCE_SIZE) != 0)
        return CRYPTO_ERR_INVALID_ARG;

    if (crypto_stream_xchacha20_xor_ic(out, in, in_len, nonce, counter,
                                       key) != CF_LIBSODIUM_UP_OK) {
        cf_scrub(out, in_len);
        return CRYPTO_ERR_INTERNAL;
    }
    return CRYPTO_OK;
}

int cf_libsodium_xchachapoly_encrypt_detached(
    uint8_t *ct, uint8_t *tag, const uint8_t *pt, size_t pt_len,
    const uint8_t *nonce, size_t nonce_len, const uint8_t *ad, size_t ad_len,
    const uint8_t *key, size_t key_len) {
    if (ct == NULL || tag == NULL || key == NULL || nonce == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(pt, pt_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(ad, ad_len) != 0) return CRYPTO_ERR_INVALID_ARG;

    if (key_len != CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE) return CRYPTO_ERR_INVALID_ARG;
    if (nonce_len != CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE) return CRYPTO_ERR_INVALID_ARG;

    /* The tag buffer is never allowed to share bytes with an input: it is
     * written before the kernel is done reading them. */
    if (ct != pt && cf_spans_overlap(ct, pt_len, pt, pt_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    /* The ciphertext is the one output the tag step does not read, so the
     * direction is reversed here: _encrypt_detached consumes c into the
     * Poly1305 state (aead_xchacha20poly1305.c:48-51) and only then writes mac
     * (:59), so an overlapping tag buffer lands on top of the ciphertext the
     * caller asked for. The bytes are correct when the write happens and wrong
     * afterwards, which is silent corruption rather than an error the kernel
     * can report; the combined form exists for callers that want one buffer. */
    if (cf_spans_overlap(tag, CF_LIBSODIUM_XCHACHAPOLY_TAG_SIZE, ct, pt_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(ct, pt_len, ad, ad_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(ct, pt_len, nonce, nonce_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(ct, pt_len, key, key_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(tag, CF_LIBSODIUM_XCHACHAPOLY_TAG_SIZE, pt, pt_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(tag, CF_LIBSODIUM_XCHACHAPOLY_TAG_SIZE, ad, ad_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(tag, CF_LIBSODIUM_XCHACHAPOLY_TAG_SIZE, nonce, nonce_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(tag, CF_LIBSODIUM_XCHACHAPOLY_TAG_SIZE, key, key_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;

    if (crypto_aead_xchacha20poly1305_ietf_encrypt_detached(
            ct, tag, NULL, pt, pt_len, ad, ad_len, NULL, nonce,
            key) != CF_LIBSODIUM_UP_OK) {
        cf_scrub(ct, pt_len);
        cf_scrub(tag, CF_LIBSODIUM_XCHACHAPOLY_TAG_SIZE);
        return CRYPTO_ERR_INTERNAL;
    }
    return CRYPTO_OK;
}

int cf_libsodium_xchachapoly_decrypt_detached(
    uint8_t *pt, const uint8_t *ct, size_t ct_len, const uint8_t *tag,
    size_t tag_len, const uint8_t *nonce, size_t nonce_len, const uint8_t *ad,
    size_t ad_len, const uint8_t *key, size_t key_len) {
    if (pt == NULL || ct == NULL || tag == NULL || key == NULL || nonce == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(ad, ad_len) != 0) return CRYPTO_ERR_INVALID_ARG;

    if (key_len != CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE) return CRYPTO_ERR_INVALID_ARG;
    if (nonce_len != CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE) return CRYPTO_ERR_INVALID_ARG;
    /* One tag length exists in this construction; a shorter value would be a
     * truncation the kernel cannot tell apart from a mismatch, and a longer one
     * would be read past the caller's buffer. */
    if (tag_len != CF_LIBSODIUM_XCHACHAPOLY_TAG_SIZE) return CRYPTO_ERR_INVALID_ARG;

    /* pt == ct is the in-place case: the kernel verifies from a separate
     * computed_mac buffer before it touches m. */
    if (pt != ct && cf_spans_overlap(pt, ct_len, ct, ct_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(pt, ct_len, tag, tag_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(pt, ct_len, ad, ad_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(pt, ct_len, nonce, nonce_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(pt, ct_len, key, key_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;

    if (crypto_aead_xchacha20poly1305_ietf_decrypt_detached(
            pt, NULL, ct, ct_len, tag, ad, ad_len, nonce,
            key) != CF_LIBSODIUM_UP_OK) {
        /* Authentication failed. The plaintext must not survive this call in
         * any form, whether the kernel wrote it before checking or not. */
        cf_scrub(pt, ct_len);
        return CRYPTO_ERR_VERIFY;
    }
    return CRYPTO_OK;
}

int cf_libsodium_xchachapoly_encrypt_combined(
    uint8_t *out, size_t out_len, size_t *written, const uint8_t *pt,
    size_t pt_len, const uint8_t *nonce, size_t nonce_len, const uint8_t *ad,
    size_t ad_len, const uint8_t *key, size_t key_len) {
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

    if (key_len != CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE) return CRYPTO_ERR_INVALID_ARG;
    if (nonce_len != CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE) return CRYPTO_ERR_INVALID_ARG;
    if (cf_add_overflow_u64((uint64_t) pt_len,
                            (uint64_t) CF_LIBSODIUM_XCHACHAPOLY_COMBINED_OVERHEAD,
                            &total) != 0 ||
        total > (uint64_t) SIZE_MAX) return CRYPTO_ERR_INVALID_ARG;
    /* the bound above is inert on a 64-bit size_t; it is what keeps the casts
     * below from wrapping the total into a small length on a 32-bit one. */
    if (out_len < (size_t) total) return CRYPTO_ERR_OUTPUT_TOO_SMALL;

    if (out != pt && cf_spans_overlap(out, (size_t) total, pt, pt_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, (size_t) total, ad, ad_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, (size_t) total, nonce, nonce_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, (size_t) total, key, key_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;

    /* one pass: ciphertext first, the 16-byte tag immediately after it, which
     * is exactly the c / c + mlen layout the upstream combined form uses. */
    rc = crypto_aead_xchacha20poly1305_ietf_encrypt(out, NULL, pt, pt_len, ad,
                                                   ad_len, NULL, nonce, key);
    if (rc != CF_LIBSODIUM_UP_OK) {
        cf_scrub(out, out_len);
        return CRYPTO_ERR_INTERNAL;
    }
    if (written != NULL) *written = (size_t) total;
    return CRYPTO_OK;
}

int cf_libsodium_xchachapoly_decrypt_combined(
    uint8_t *out, size_t out_len, size_t *written, const uint8_t *ct,
    size_t ct_len, const uint8_t *nonce, size_t nonce_len, const uint8_t *ad,
    size_t ad_len, const uint8_t *key, size_t key_len) {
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
     * structural argument error, not an authentication result. Upstream folds
     * the same condition into a -1 that is indistinguishable from a tag
     * mismatch, so it has to be decided here. */
    if (ct_len < CF_LIBSODIUM_XCHACHAPOLY_TAG_SIZE) return CRYPTO_ERR_INVALID_ARG;
    plain = (uint64_t) ct_len - (uint64_t) CF_LIBSODIUM_XCHACHAPOLY_TAG_SIZE;
    if (key_len != CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE) return CRYPTO_ERR_INVALID_ARG;
    if (nonce_len != CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE) return CRYPTO_ERR_INVALID_ARG;
    if (out_len < (size_t) plain) return CRYPTO_ERR_OUTPUT_TOO_SMALL;

    if (out != ct && cf_spans_overlap(out, (size_t) plain, ct, ct_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, (size_t) plain, ad, ad_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, (size_t) plain, nonce, nonce_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, (size_t) plain, key, key_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;

    /* the kernel reads the tag from the last 16 bytes of the same buffer. */
    rc = crypto_aead_xchacha20poly1305_ietf_decrypt(out, NULL, NULL, ct, ct_len,
                                                   ad, ad_len, nonce, key);
    if (rc != CF_LIBSODIUM_UP_OK) {
        cf_scrub(out, (size_t) plain);
        return CRYPTO_ERR_VERIFY;
    }
    if (written != NULL) *written = (size_t) plain;
    return CRYPTO_OK;
}
