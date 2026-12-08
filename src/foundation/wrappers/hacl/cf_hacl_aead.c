/*
 * Foundation wrapper: HACL* Poly1305 and ChaCha20-Poly1305 (own code, group B).
 *
 * Scope: the MAC and AEAD surface declared in cf_hacl.h. The ChaCha20 cipher
 * itself is in cf_hacl_stream.c. There is no XChaCha20-Poly1305 here on purpose:
 * cf_hacl.h declares no extended-nonce entry point and the owner decision on
 * that variant is still open (the spec forbids taking the extended-nonce
 * construction from HACL*).
 *
 * Poly1305 is exposed one-shot only. The upstream streaming API
 * (Hacl_MAC_Poly1305_malloc / _copy / _update / _digest / _free) is malloc-based
 * and is never reached from this file -- the only entry point used is the
 * stack-only one-shot Hacl_MAC_Poly1305_mac, whose context is a local
 * uint64_t[25].
 *
 * Discipline: validate, then call the kernel. No pointer, length, overlap or
 * size bound is checked after a kernel call, nothing is written to an output
 * before the last check passed, and every exit path that could have touched a
 * secret region scrubs it. No allocation, no global or TLS state, no I/O, no
 * fail-stop.
 *
 * Fail-stop reachability, per kernel:
 *  - Hacl_MAC_Poly1305_mac: no KRML_CHECK_SIZE, no allocation, no KRML_HOST_EXIT
 *    in that code path (the patched malloc paths are the only ones that have
 *    them, and they are not called).
 *  - Hacl_AEAD_Chacha20Poly1305_encrypt/_decrypt: they use the same ChaCha20
 *    core plus a 64-byte stack buffer for the one-time key, and stack-only
 *    padded Poly1305. The only arithmetic that could misbehave is the 32-bit
 *    block counter: encryption runs the message from block 1, so the highest
 *    block index touched is 1 + floor(pt_len / 64) <= 67108865 for the largest
 *    length the wrapper accepts (UINT32_MAX), far below 2^32. The counter
 *    therefore cannot wrap, no keystream block is ever reused within a call,
 *    and no upstream size check can fire. That bound is the reason
 *    pt_len/ad_len are rejected above CF_HACL_MAX_LEN below rather than
 *    truncated to uint32_t.
 *
 * cf_hacl_namespace.h must precede cf_hacl_kernels.h: it renames the Hacl_*
 * declarations to the cf_Hacl_* link names the imported objects export (D-7).
 */
#include "cf_hacl.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "crypto.h"
#include "cf_util.h"
#include "cf_hacl_namespace.h"
#include "cf_hacl_kernels.h"

/* Cast a caller input pointer to the kernel's non-const spelling; the kernels
 * below never write through an input pointer of their own (the in-place AEAD
 * case is a caller alias, handled by the overlap rules). */
#define CF_IN(p) ((uint8_t *)(void *)(p))

#define CF_POLY_KEY_LEN  CF_HACL_POLY1305_KEY_LEN
#define CF_POLY_TAG_LEN  CF_HACL_POLY1305_TAG_LEN
#define CF_AEAD_KEY_LEN  CF_HACL_AEAD_KEY_LEN
#define CF_AEAD_NONCE_LEN CF_HACL_AEAD_NONCE_LEN
#define CF_AEAD_TAG_LEN  CF_HACL_AEAD_TAG_LEN
/* Highest ChaCha20 block index the AEAD kernel can reach for the longest
 * accepted message: 1 + ceil((UINT32_MAX - 1)/64) is 67108865, i.e. the
 * counter stays inside its 32-bit range by a factor of 64. */
#define CF_AEAD_MAX_BLOCK_INDEX ((uint64_t)1 + ((uint64_t)UINT32_MAX / (uint64_t)64) + (uint64_t)1)

_Static_assert(CF_AEAD_KEY_LEN == CF_POLY_KEY_LEN, "one-time key is the AEAD key width");
_Static_assert(CF_AEAD_MAX_BLOCK_INDEX < CF_HACL_CHACHA20_BLOCKS,
               "AEAD block counter cannot wrap");
_Static_assert(sizeof(cf_hacl_chacha20_ctx) == 64u, "shared context layout with cf_hacl_stream.c");

/* ------------------------------------------------------------------------ */
/* Shared helpers                                                            */
/* ------------------------------------------------------------------------ */

/* An output buffer whose length is not the descriptor's: shorter is a capacity
 * problem, longer is a caller mistake. Both are refusals raised before the
 * kernel runs, so neither writes anything to the caller's buffer. */
static int cf_check_output(const uint8_t *out, size_t out_len, size_t want)
{
    if (out == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (out_len == want)
        return CRYPTO_OK;
    return out_len < want ? CRYPTO_ERR_OUTPUT_TOO_SMALL : CRYPTO_ERR_INVALID_ARG;
}

/* The kernels take a pointer even for an empty span. A NULL/0 argument is
 * valid at this API, so it is normalised to a local 1-byte object the callee
 * never reads (its length is 0) instead of handing NULL to upstream code that
 * feeds it to memcpy. */
static uint8_t *cf_span(const uint8_t *p, size_t len, uint8_t *dummy)
{
    return (p == NULL && len == 0) ? dummy : CF_IN(p);
}

/* ------------------------------------------------------------------------ */
/* Poly1305 (one-shot only)                                                  */
/* ------------------------------------------------------------------------ */

static int cf_poly1305_generate(uint8_t *tag, size_t tag_len,
                                const uint8_t *key, size_t key_len,
                                const uint8_t *nonce, size_t nonce_len,
                                const uint8_t *msg, size_t msg_len)
{
    uint8_t dummy[1];
    uint32_t m32;
    int rc;

    /* The 32-byte key already is r || s, i.e. the nonce is folded into it by
     * the RFC 8439 construction, so this MAC has no nonce: the pair must be
     * NULL/0 (same rule as the HMAC entries). */
    if (nonce_len != 0u || nonce != NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (key == NULL || key_len != CF_POLY_KEY_LEN)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(msg, msg_len) != 0 || msg_len > CF_HACL_MAX_LEN)
        return CRYPTO_ERR_INVALID_ARG;
    /* The r clamp, the padded final block and the little-endian 16-byte
     * encoding are all inside the kernel; there is exactly one tag size. */
    rc = cf_check_output(tag, tag_len, CF_POLY_TAG_LEN);
    if (rc != CRYPTO_OK)
        return rc;
    if (cf_size_to_u32(msg_len, &m32) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    Hacl_MAC_Poly1305_mac(tag, cf_span(msg, msg_len, dummy), m32, CF_IN(key));
    return CRYPTO_OK;
}

static int cf_poly1305_verify(const uint8_t *tag, size_t tag_len,
                              const uint8_t *key, size_t key_len,
                              const uint8_t *nonce, size_t nonce_len,
                              const uint8_t *msg, size_t msg_len)
{
    uint8_t expected[CF_POLY_TAG_LEN];
    uint32_t equal;
    int rc;

    if (tag == NULL || tag_len != CF_POLY_TAG_LEN)
        return CRYPTO_ERR_INVALID_ARG;
    rc = cf_poly1305_generate(expected, CF_POLY_TAG_LEN, key, key_len, nonce,
                              nonce_len, msg, msg_len);
    if (rc != CRYPTO_OK)
        return rc;
    /* Constant-time comparison over the full tag; cf_ct_eq is the shared
     * helper, so no second timing-safe compare is introduced here. */
    equal = cf_ct_eq(expected, tag, CF_POLY_TAG_LEN);
    cf_scrub(expected, sizeof expected);
    return equal != 0u ? CRYPTO_OK : CRYPTO_ERR_VERIFY;
}

int cf_hacl_poly1305_generate(uint8_t *tag, size_t tag_len,
                              const uint8_t *key, size_t key_len,
                              const uint8_t *nonce, size_t nonce_len,
                              const uint8_t *msg, size_t msg_len)
{
    return cf_poly1305_generate(tag, tag_len, key, key_len, nonce, nonce_len,
                                msg, msg_len);
}

int cf_hacl_poly1305_verify(const uint8_t *tag, size_t tag_len,
                            const uint8_t *key, size_t key_len,
                            const uint8_t *nonce, size_t nonce_len,
                            const uint8_t *msg, size_t msg_len)
{
    return cf_poly1305_verify(tag, tag_len, key, key_len, nonce, nonce_len,
                              msg, msg_len);
}

/* ------------------------------------------------------------------------ */
/* ChaCha20-Poly1305                                                         */
/* ------------------------------------------------------------------------ */

/* Key/nonce/message/ad validation plus the uint32_t conversions the two
 * kernels want. The length caps are the block-space argument quoted at the top
 * of this file: at most UINT32_MAX bytes per span, converted without
 * truncation, so the kernel's counters stay in range. */
static int cf_aead_validate(const uint8_t *key, size_t key_len,
                           const uint8_t *nonce, size_t nonce_len,
                           const uint8_t *in, size_t in_len,
                           const uint8_t *ad, size_t ad_len,
                           uint32_t *in32, uint32_t *ad32)
{
    if (key == NULL || key_len != CF_AEAD_KEY_LEN)
        return CRYPTO_ERR_INVALID_ARG;
    if (nonce == NULL || nonce_len != CF_AEAD_NONCE_LEN)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(in, in_len) != 0 || in_len > CF_HACL_MAX_LEN)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(ad, ad_len) != 0 || ad_len > CF_HACL_MAX_LEN)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_size_to_u32(in_len, in32) != 0 || cf_size_to_u32(ad_len, ad32) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    return CRYPTO_OK;
}

/* A span this operation writes must not share a byte with a span it only reads,
 * because the kernel consumes the inputs around the write, not only before it:
 * Hacl_AEAD_Chacha20Poly1305.c:573-577 encrypts with ChaCha20 into the output,
 * then rebuilds the Poly1305 one-time key from key and nonce and authenticates
 * the AD, so an output that overlaps them is altered before its last read. The
 * ciphertext would then match the original inputs while the tag matches the
 * overwritten ones, and decrypting with the intact inputs returns VERIFY -- a
 * silently mis-signed message rather than an error. */
static int cf_aead_disjoint_from_inputs(const uint8_t *out, size_t out_len,
                                        const uint8_t *ad, size_t ad_len,
                                        const uint8_t *key, size_t key_len,
                                        const uint8_t *nonce, size_t nonce_len)
{
    if (cf_spans_overlap(out, out_len, ad, ad_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, out_len, key, key_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, out_len, nonce, nonce_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    return CRYPTO_OK;
}

/* The spans a kernel writes must not partially overlap the spans it reads.
 * out == in is the documented in-place case (CRYPTO_CAP_INPLACE): the encrypt
 * path writes ciphertext over plaintext at the same offsets after reading each
 * block, and the decrypt path authenticates the whole ciphertext before it
 * touches the output, so both are safe. The tag span is separate in the
 * detached form, in both directions, and is therefore held out of every other
 * span too -- including the key, nonce and AD, for which there is no access
 * order that would make sharing bytes defined. */
static int cf_aead_overlap_ok(const uint8_t *out, size_t out_len,
                              const uint8_t *in, size_t in_len,
                              const uint8_t *tag, size_t tag_len,
                              const uint8_t *ad, size_t ad_len,
                              const uint8_t *key, size_t key_len,
                              const uint8_t *nonce, size_t nonce_len)
{
    if (out != in && cf_spans_overlap(out, out_len, in, in_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(tag, tag_len, out, out_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(tag, tag_len, in, in_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_aead_disjoint_from_inputs(out, out_len, ad, ad_len, key, key_len,
                                     nonce, nonce_len) != CRYPTO_OK)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_aead_disjoint_from_inputs(tag, tag_len, ad, ad_len, key, key_len,
                                     nonce, nonce_len) != CRYPTO_OK)
        return CRYPTO_ERR_INVALID_ARG;
    return CRYPTO_OK;
}

int cf_hacl_chacha20poly1305_encrypt_detached(
    uint8_t *ct, uint8_t *tag, const uint8_t *pt, size_t pt_len,
    const uint8_t *nonce, size_t nonce_len, const uint8_t *ad, size_t ad_len,
    const uint8_t *key, size_t key_len)
{
    uint8_t dummy[1];
    uint32_t p32, a32;
    int rc;

    if (tag == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (pt_len != 0 && ct == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    /* The length bound is the uint32_t argument the kernel takes, checked
     * here rather than only inside cf_aead_validate() so that every caller of
     * the u32 conversion in this function sees the same limit. */
    if (pt_len > CF_HACL_MAX_LEN)
        return CRYPTO_ERR_INVALID_ARG;
    rc = cf_aead_validate(key, key_len, nonce, nonce_len, pt, pt_len, ad,
                          ad_len, &p32, &a32);
    if (rc != CRYPTO_OK)
        return rc;
    if (cf_aead_overlap_ok(ct, pt_len, pt, pt_len, tag, CF_AEAD_TAG_LEN, ad,
                           ad_len, key, key_len, nonce, nonce_len) != CRYPTO_OK)
        /* An alias rejection must not write: the colliding span is one the
         * caller passed as an input, so zeroizing the output here would
         * destroy the very bytes the check exists to protect. */
        return CRYPTO_ERR_INVALID_ARG;
    Hacl_AEAD_Chacha20Poly1305_encrypt(ct, tag, cf_span(pt, pt_len, dummy), p32,
                                       cf_span(ad, ad_len, dummy), a32,
                                       CF_IN(key), CF_IN(nonce));
    return CRYPTO_OK;
}

int cf_hacl_chacha20poly1305_decrypt_detached(
    uint8_t *pt, const uint8_t *ct, size_t ct_len, const uint8_t *tag,
    size_t tag_len, const uint8_t *nonce, size_t nonce_len,
    const uint8_t *ad, size_t ad_len, const uint8_t *key, size_t key_len)
{
    uint8_t dummy[1];
    uint32_t c32, a32;
    int rc;

    if (tag == NULL || tag_len != CF_AEAD_TAG_LEN)
        return CRYPTO_ERR_INVALID_ARG;
    if (ct_len != 0 && pt == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    /* As in the encrypt direction: this is the kernel's uint32_t length bound. */
    if (ct_len > CF_HACL_MAX_LEN)
        return CRYPTO_ERR_INVALID_ARG;
    rc = cf_aead_validate(key, key_len, nonce, nonce_len, ct, ct_len, ad,
                          ad_len, &c32, &a32);
    if (rc != CRYPTO_OK)
        return rc;
    if (cf_aead_overlap_ok(pt, ct_len, ct, ct_len, tag, CF_AEAD_TAG_LEN, ad,
                           ad_len, key, key_len, nonce, nonce_len) != CRYPTO_OK)
        return CRYPTO_ERR_INVALID_ARG;
    /* An empty ciphertext still has to be authenticated, so the kernel runs
     * for ct_len == 0 as well: it writes nothing and only checks the tag.
     * The kernel authenticates before it decrypts, so on failure the output
     * never held plaintext; it is scrubbed here anyway so a failed check can
     * not leave caller bytes that look authenticated. */
    if (Hacl_AEAD_Chacha20Poly1305_decrypt(pt, cf_span(ct, ct_len, dummy), c32,
                                           cf_span(ad, ad_len, dummy), a32,
                                           CF_IN(key), CF_IN(nonce),
                                           CF_IN(tag)) != 0u) {
        cf_scrub(pt, ct_len);
        return CRYPTO_ERR_VERIFY;
    }
    return CRYPTO_OK;
}

int cf_hacl_chacha20poly1305_encrypt_combined(
    uint8_t *out, size_t out_len, size_t *written, const uint8_t *pt,
    size_t pt_len, const uint8_t *nonce, size_t nonce_len, const uint8_t *ad,
    size_t ad_len, const uint8_t *key, size_t key_len)
{
    uint8_t dummy[1];
    uint32_t p32, a32;
    uint64_t need64;
    size_t need;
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

    if (out == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_add_overflow_u64((uint64_t)pt_len, (uint64_t)CF_AEAD_TAG_LEN,
                            &need64) != 0 || need64 > (uint64_t)SIZE_MAX)
        return CRYPTO_ERR_INVALID_ARG;
    need = (size_t)need64;
    rc = cf_aead_validate(key, key_len, nonce, nonce_len, pt, pt_len, ad,
                          ad_len, &p32, &a32);
    if (rc != CRYPTO_OK)
        return rc;
    if (out_len < need)
        return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    /* out == pt is the in-place expansion case: the ciphertext lands at the
     * same offsets as the plaintext and the tag goes just past the input
     * span, which the kernel has already consumed when it writes it. */
    if (out != pt && cf_spans_overlap(out, need, pt, pt_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out + pt_len, CF_AEAD_TAG_LEN, pt, pt_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_aead_disjoint_from_inputs(out, need, ad, ad_len, key, key_len,
                                     nonce, nonce_len) != CRYPTO_OK)
        return CRYPTO_ERR_INVALID_ARG;
    Hacl_AEAD_Chacha20Poly1305_encrypt(out, out + pt_len,
                                       cf_span(pt, pt_len, dummy), p32,
                                       cf_span(ad, ad_len, dummy), a32,
                                       CF_IN(key), CF_IN(nonce));
    if (written != NULL)
        *written = need;
    return CRYPTO_OK;
}

int cf_hacl_chacha20poly1305_decrypt_combined(
    uint8_t *out, size_t out_len, size_t *written, const uint8_t *ct,
    size_t ct_len, const uint8_t *nonce, size_t nonce_len, const uint8_t *ad,
    size_t ad_len, const uint8_t *key, size_t key_len)
{
    uint8_t dummy[1];
    uint32_t c32, a32;
    size_t pt_len;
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

    if (out == NULL || ct == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    /* Anything shorter than the tag cannot be a combined ciphertext: this is
     * an argument error, not a verification failure, and it is reported before
     * any key material is touched. */
    if (ct_len < CF_AEAD_TAG_LEN)
        return CRYPTO_ERR_INVALID_ARG;
    pt_len = ct_len - CF_AEAD_TAG_LEN;
    rc = cf_aead_validate(key, key_len, nonce, nonce_len, ct, pt_len, ad,
                          ad_len, &c32, &a32);
    if (rc != CRYPTO_OK)
        return rc;
    if (out_len < pt_len)
        return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (out != ct && cf_spans_overlap(out, pt_len, ct, ct_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_aead_disjoint_from_inputs(out, pt_len, ad, ad_len, key, key_len,
                                     nonce, nonce_len) != CRYPTO_OK)
        return CRYPTO_ERR_INVALID_ARG;
    /* The tag is the last CF_AEAD_TAG_LEN bytes of the input span; the kernel
     * reads it before it writes any plaintext, so the in-place form is safe.
     * On a failed check the output is scrubbed so no unauthenticated bytes
     * survive. */
    if (Hacl_AEAD_Chacha20Poly1305_decrypt(out, cf_span(ct, pt_len, dummy), c32,
                                           cf_span(ad, ad_len, dummy), a32,
                                           CF_IN(key), CF_IN(nonce),
                                           CF_IN(ct + pt_len)) != 0u) {
        cf_scrub(out, out_len < pt_len ? out_len : pt_len);
        return CRYPTO_ERR_VERIFY;
    }
    if (written != NULL)
        *written = pt_len;
    return CRYPTO_OK;
}
