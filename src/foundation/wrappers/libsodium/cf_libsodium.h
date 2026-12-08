/*
 * Foundation wrapper for the libsodium XChaCha closure (own code,
 * allocation-free, C17).
 *
 * Upstream: jedisct1/libsodium @ 77e1ce5d6dee871c49ef211222ba18ef0c486bda --
 * eight translation units (crypto_aead/xchacha20poly1305, crypto_stream/
 * {chacha20,chacha20/ref,xchacha20}, crypto_core/hchacha20, crypto_onetimeauth/
 * poly1305{,/donna}, crypto_verify) and their 22-header include closure. See
 * src/foundation/upstream/libsodium/FOUNDATION_MANIFEST.json for the pinned
 * revision, the ISC licence and the eight patches.
 *
 * Two registry identities come out of this one closure, which is why the file
 * carries two prefixes rather than one algorithm name:
 *
 *   xchacha20           cipher, one-shot keystream xor  -> crypto_stream_xchacha20_xor_ic
 *   xchacha20-poly1305  AEAD, four one-shot forms       -> crypto_aead_xchacha20poly1305_ietf_*
 *
 * The AEAD is the IETF/XChaCha20-Poly1305 construction of
 * draft-irtf-cfrg-xchacha: HChaCha20 derives a 32-byte subkey from the key and
 * the first 16 nonce bytes, the remaining 8 nonce bytes become the Chacha20
 * nonce with a zero 4-byte prefix, and the payload is XChaCha20 with the
 * internal counter extended into the IV (aead_xchacha20poly1305.c:133-145,
 * private/chacha20_ietf_ext.h). The original 24-byte npub is never passed to
 * the stream. That is what makes this distinct from the HACL* chacha20-poly1305
 * entry, which is the 12-byte-nonce RFC 8439 construction.
 *
 * There is no context object anywhere in the closure, so nothing streams: no
 * ctx_* function, no CRYPTO_CAP_STREAMING/RESET/CLONE. The one-shot xor()
 * takes the block counter directly, which is what the upstream _ic entry point
 * is.
 *
 * What the patches change about the shape, and nothing else:
 *   - CL-SODIUM-04/05 removed the dispatcher's writable function pointer, so
 *     the shipped code is the portable scalar path (chacha20_ref, donna32) by
 *     construction rather than by the accident of an uninitialised library
 *     (D-8 revised).
 *   - CL-SODIUM-06 turned the ten sodium_misuse() length guards into error
 *     returns. sodium_misuse() is noreturn and aborts; abort() is forbidden in
 *     a shipped object, and a stub that returned would have let the operation
 *     continue past a rejected length. The wrapper validates the same
 *     conditions first, so the guards are a second line of defence rather than
 *     the API's error path.
 *   - CL-SODIUM-07 removed the five *_keygen entry points, the only users of
 *     randombytes_buf. CryptoLab has the caller supply keys (D-13), and a
 *     void-returning keygen has no channel to report an OS-RNG failure, so
 *     wiring a substrate here would have traded a dead function for a silent
 *     weak key.
 *
 * In-place operation is supported and tested in both directions: chacha20_ref
 * generates each block into a local and XORs against the destination
 * (chacha20_ref.c:236 chacha20_encrypt_bytes(&ctx, c, c, clen) is the library's
 * own in-place call), donna buffers a partial block before consuming, and the
 * AEAD's combined form is exactly libsodium's own c / c + mlen layout, so
 * out == pt for encrypt and out == ct for decrypt are the shapes upstream
 * itself uses. Partial overlap is refused.
 *
 * Residual-state note: at the pinned commit, libsodium's crypto_stream_xchacha20
 * and crypto_stream_xchacha20_xor_ic leave the HChaCha20 subkey in a stack local
 * unwiped, while the AEAD wipes the same local twice (aead_xchacha20poly1305.c
 * :142 in encrypt_detached, :194 in decrypt_detached). CL-SODIUM-08 closes that
 * asymmetry on the stream side, so in the shipped tree both subkey locals are
 * wiped: stream_xchacha20.c:44 and :60. The patch writes zeroes where upstream
 * wrote nothing, so no output byte of any operation changes.
 */
#ifndef CF_LIBSODIUM_H
#define CF_LIBSODIUM_H

#include <stddef.h>
#include <stdint.h>

#include "crypto.h"

/* Sizes, cross-checked against the imported headers in cf_libsodium.c with
 * _Static_assert, so an upstream parameter drift fails the build. */
#define CF_LIBSODIUM_XCHACHA20_KEY_SIZE 32u
#define CF_LIBSODIUM_XCHACHA20_NONCE_SIZE 24u
/* The Chacha20 block the public counter counts. */
#define CF_LIBSODIUM_BLOCK 64u
/* Chacha20's block counter is 64 bits wide in this closure, so the stream bound
 * is 2^70 bytes: wider than size_t on every supported target. The wrapper
 * therefore bounds a call by the counter span instead of by a message length. */
#define CF_LIBSODIUM_XCHACHA20_MAX_DATA SIZE_MAX

#define CF_LIBSODIUM_XCHACHA20_CAPS \
    (CRYPTO_CAP_ONESHOT | CRYPTO_CAP_INPLACE)

/* XChaCha20-Poly1305: 24-byte nonce, 32-byte key, and a single 16-byte tag.
 * There is no shorter or longer tag in this construction, so min_tag_size and
 * max_tag_size equal tag_size and the accepted set is not a range at all. */
#define CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE 32u
#define CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE 24u
#define CF_LIBSODIUM_XCHACHAPOLY_TAG_SIZE 16u
/* Upstream: SODIUM_SIZE_MAX - ABYTES, i.e. one size_t minus the tag. */
#define CF_LIBSODIUM_XCHACHAPOLY_MAX_DATA (SIZE_MAX - CF_LIBSODIUM_XCHACHAPOLY_TAG_SIZE)
#define CF_LIBSODIUM_XCHACHAPOLY_COMBINED_OVERHEAD CF_LIBSODIUM_XCHACHAPOLY_TAG_SIZE

#define CF_LIBSODIUM_XCHACHAPOLY_CAPS                                       \
    (CRYPTO_CAP_ONESHOT | CRYPTO_CAP_DETACHED | CRYPTO_CAP_COMBINED |       \
     CRYPTO_CAP_INPLACE)

/*
 * XChaCha20 keystream xor. counter is a 64-bit Chacha20 block index, counted
 * from the start of the (key, nonce) stream, so counter = 0 is the plain
 * crypto_stream_xchacha20() and counter > 0 is the _ic form.
 *
 * Returns CRYPTO_OK, or CRYPTO_ERR_INVALID_ARG for a bad pointer or length
 * contract, an illegal overlap, or a span counter + ceil(in_len / 64) that
 * would wrap the block counter. Nothing can fail to allocate (D-0), so
 * CRYPTO_ERR_MEMORY is unreachable.
 */
int cf_libsodium_xchacha20_xor(uint8_t *out, const uint8_t *in, size_t in_len,
                               const uint8_t *key, const uint8_t *nonce,
                               uint64_t counter);

/*
 * AEAD encrypt, detached form: exactly the 16-byte tag, always. The tag buffer
 * may not overlap the plaintext, the associated data, the nonce, the key or the
 * ciphertext it is returned beside: the kernel writes the tag last, so an
 * overlapping tag would land on the ciphertext the caller asked for.
 */
int cf_libsodium_xchachapoly_encrypt_detached(
    uint8_t *ct, uint8_t *tag, const uint8_t *pt, size_t pt_len,
    const uint8_t *nonce, size_t nonce_len, const uint8_t *ad, size_t ad_len,
    const uint8_t *key, size_t key_len);

/*
 * AEAD decrypt, detached form. tag_len must be CF_LIBSODIUM_XCHACHAPOLY_TAG_SIZE;
 * any other length is CRYPTO_ERR_INVALID_ARG and nothing is written, because
 * this construction defines one tag length and a shorter value would be a
 * truncation the kernel cannot distinguish from a mismatch.
 *
 * On tag mismatch the plaintext span of pt is zeroized (the kernel does it, and
 * the wrapper repeats it on any unsuccessful return) and CRYPTO_ERR_VERIFY is
 * returned. pt may equal ct; the received ciphertext is then already gone.
 */
int cf_libsodium_xchachapoly_decrypt_detached(
    uint8_t *pt, const uint8_t *ct, size_t ct_len, const uint8_t *tag,
    size_t tag_len, const uint8_t *nonce, size_t nonce_len, const uint8_t *ad,
    size_t ad_len, const uint8_t *key, size_t key_len);

/* AEAD encrypt, combined form: pt_len ciphertext bytes then the 16-byte tag.
 * *written receives the total length; it may be NULL, is set to 0 on any
 * failure, and must not overlap any other buffer of the call (then
 * CRYPTO_ERR_INVALID_ARG, pointer untouched). */
int cf_libsodium_xchachapoly_encrypt_combined(
    uint8_t *out, size_t out_len, size_t *written, const uint8_t *pt,
    size_t pt_len, const uint8_t *nonce, size_t nonce_len, const uint8_t *ad,
    size_t ad_len, const uint8_t *key, size_t key_len);

/*
 * AEAD decrypt, combined form. ct_len must be at least the tag; a buffer that
 * cannot contain one is an argument error, not an authentication result.
 * *written receives the plaintext length; it may be NULL, is set to 0 on any
 * failure, and must not overlap any other buffer of the call (then
 * CRYPTO_ERR_INVALID_ARG, pointer untouched).
 */
int cf_libsodium_xchachapoly_decrypt_combined(
    uint8_t *out, size_t out_len, size_t *written, const uint8_t *ct,
    size_t ct_len, const uint8_t *nonce, size_t nonce_len, const uint8_t *ad,
    size_t ad_len, const uint8_t *key, size_t key_len);

#endif /* CF_LIBSODIUM_H */
