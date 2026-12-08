/*
 * Foundation wrapper for Ascon-AEAD128 (own code, allocation-free, C17).
 *
 * Upstream: ascon/ascon-c, crypto_aead/asconaead128/ref/ -- the portable
 * reference C implementation of the AEAD standardized in NIST SP 800-232
 * (Ascon-AEAD128, formerly Ascon-128a / Ascon-128PAEAD). See
 * src/foundation/upstream/ascon/FOUNDATION_MANIFEST.json for the pinned
 * revision, the license and the rejected variants.
 *
 * Shape of what can honestly be wrapped. Upstream exposes exactly two
 * functions, crypto_aead_encrypt() and crypto_aead_decrypt(), both one-shot
 * and both in the COMBINED representation: the reference decrypt reads its
 * expected tag from the 16 bytes that follow the ciphertext in the same
 * buffer, and the reference encrypt writes the tag to the 16 bytes that
 * follow the ciphertext it has just produced. Consequences:
 *
 *   - the combined forms map one-to-one onto the kernel and are provided;
 *   - the DETACHED forms are NOT provided (descriptor pointers are NULL and
 *     CRYPTO_CAP_DETACHED is not set). Producing or consuming ct and tag in
 *     two separate buffers would need either a temporary ct||tag image of the
 *     whole message -- which the wrapper may not allocate (D-0) and cannot
 *     borrow from a caller buffer whose capacity it does not know -- or an
 *     incremental ascon_initaead()/ascon_adata()/ascon_encrypt()/ascon_final()
 *     lifecycle that this reference variant does not export (it lives in the
 *     shared src/ tree, which is not importable under D-8 because its
 *     lendian.h/forceinline.h branch on _MSC_VER). Inventing the missing
 *     lifecycle in CryptoLab's own layer would mean re-writing the algorithm,
 *     which is precisely what a wrapper must not do. A caller that wants the
 *     detached form calls the combined one and copies the 16 tag bytes:
 *     encrypt_detached(ct, tag, ...) == encrypt_combined(ct, pt_len + 16) then
 *     memcpy(tag, ct + pt_len, 16); for decrypt the caller assembles a
 *     contiguous ct||tag buffer first.
 *   - no streaming: the kernel has no context object, so no CF_*_CTX_* macro,
 *     no ctx_* function and no CRYPTO_CAP_STREAMING/RESET/CLONE is offered.
 *
 * In-place operation (out == pt for encrypt, out == ct for decrypt) IS
 * supported and tested: the reference reads a whole rate block into locals
 * before it writes the corresponding output block, and in the decrypt
 * direction the trailing tag bytes are never part of the plaintext span, so
 * exact-pointer aliasing is safe. Partial overlap is rejected.
 *
 * A failed authentication never hands back plaintext: decrypt_combined
 * zeroizes the plaintext span of the output before returning
 * CRYPTO_ERR_VERIFY, whichever upstream path failed.
 */
#ifndef CF_ASCON_H
#define CF_ASCON_H

#include <stddef.h>
#include <stdint.h>

#include "crypto.h"

/* Sizes, cross-checked against the upstream api.h in cf_ascon.c so that an
 * upstream parameter drift fails the build instead of the test. */
#define CF_ASCON_AEAD128_KEY_SIZE 16u
#define CF_ASCON_AEAD128_NONCE_SIZE 16u
#define CF_ASCON_AEAD128_TAG_SIZE 16u
/* No algorithmic bound: Ascon-128PAEAD absorbs no length block, so the only
 * limit is what the length type can carry. Expressed as the largest size_t. */
#define CF_ASCON_AEAD128_MAX_DATA SIZE_MAX

/* Combined output is always plaintext plus tag; empty input still yields a
 * 16-byte tag, so a combined buffer is never empty. */
#define CF_ASCON_AEAD128_COMBINED_OVERHEAD CF_ASCON_AEAD128_TAG_SIZE

/*
 * Recommended descriptor capability word. ONESHOT and COMBINED because those
 * are the operations that exist; INPLACE because out == in is defined and
 * tested. Detached, streaming, reset, clone and variable-tag are not.
 */
#define CF_ASCON_AEAD128_CAPS                                          \
    (CRYPTO_CAP_ONESHOT | CRYPTO_CAP_COMBINED | CRYPTO_CAP_INPLACE)

/*
 * AEAD encrypt, combined form. Writes pt_len + 16 bytes to out: the
 * ciphertext followed by the 16-byte tag.
 *
 * out      : output buffer, out_len >= pt_len + 16, may equal pt (in-place)
 * pt       : plaintext, may be NULL only when pt_len == 0
 * nonce    : exactly CF_ASCON_AEAD128_NONCE_SIZE bytes, must not repeat
 *            under a key (CRYPTO_NONCE_UNIQUE_REQUIRED)
 * ad       : associated data, may be NULL only when ad_len == 0
 * key      : exactly CF_ASCON_AEAD128_KEY_SIZE bytes
 * written  : receives the number of bytes written; may be NULL, is set to 0
 *            on any failure, and must not overlap any other buffer of the
 *            call (then CRYPTO_ERR_INVALID_ARG, pointer untouched)
 *
 * Returns CRYPTO_OK, CRYPTO_ERR_INVALID_ARG (bad pointer/length contract),
 * or CRYPTO_ERR_OUTPUT_TOO_SMALL (out_len too short; nothing is written).
 * This operation cannot fail otherwise: the wrapper allocates nothing, so
 * CRYPTO_ERR_MEMORY is unreachable here.
 */
int cf_ascon_aead128_encrypt_combined(uint8_t *out, size_t out_len,
                                      size_t *written,
                                      const uint8_t *pt, size_t pt_len,
                                      const uint8_t *nonce, size_t nonce_len,
                                      const uint8_t *ad, size_t ad_len,
                                      const uint8_t *key, size_t key_len);

/*
 * AEAD decrypt, combined form. ct_len must include the trailing 16-byte tag;
 * the plaintext (ct_len - 16 bytes) is written to out.
 *
 * On tag mismatch the plaintext span of out is zeroized and
 * CRYPTO_ERR_VERIFY is returned; *written is set to 0. On
 * CRYPTO_ERR_INVALID_ARG (ct_len shorter than the tag, bad lengths, illegal
 * overlap, an aliased written counter) and on CRYPTO_ERR_OUTPUT_TOO_SMALL
 * nothing is written to out; *written is 0 unless the pointer was refused
 * as aliased, in which case it is untouched.
 * out may equal ct (in-place); a failed in-place decrypt destroys the input
 * ciphertext because the plaintext was written over it before the tag could
 * be checked.
 */
int cf_ascon_aead128_decrypt_combined(uint8_t *out, size_t out_len,
                                      size_t *written,
                                      const uint8_t *ct, size_t ct_len,
                                      const uint8_t *nonce, size_t nonce_len,
                                      const uint8_t *ad, size_t ad_len,
                                      const uint8_t *key, size_t key_len);

#endif /* CF_ASCON_H */
