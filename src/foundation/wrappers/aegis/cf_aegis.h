/*
 * Foundation wrapper for AEGIS-256 (own code, allocation-free, C17).
 *
 * Upstream: aegis-aead/aegis-bitsliced @
 * 1ac46c4868b749d67221ef8bc76977705a333389 -- src/aegis256.c, src/aes-bs8.h,
 * src/common.c, src/common.h and the declaration headers under
 * src/include/. See
 * src/foundation/upstream/aegis/FOUNDATION_MANIFEST.json for the pinned
 * revision, the license, the one patch (CL-AEGIS-01) and the rejected
 * variants. AEGIS-256 is specified by RFC 10032; NIST SP 800-232 is Ascon.
 *
 * Shape of what can honestly be wrapped. Upstream exposes four one-shot
 * operations in both representations, so all of crypto_aead_ops maps onto it:
 *
 *   encrypt_detached -> aegis256_encrypt_detached
 *   decrypt_detached -> aegis256_decrypt_detached
 *   encrypt_combined -> aegis256_encrypt        (ct then tag in one buffer)
 *   decrypt_combined -> aegis256_decrypt
 *
 * There is no context object, so nothing streaming: no ctx_* function, no
 * CRYPTO_CAP_STREAMING/RESET/CLONE.
 *
 * The tag length is the one place where upstream is permissive and this
 * wrapper must not be. AEGIS-256 takes the tag length as an argument and
 * supports 128 and 256 bits (RFC 10032 section 4.2/4.3). Both lengths are
 * *different* values, not a truncation of one another: aegis256_mac()
 * (src/aegis256.c:384-399) XORs the six state rows into one block for
 * maclen 16 and writes two blocks for maclen 32. Three consequences:
 *
 *   - Encryption always produces the descriptor's tag_size, which is 32, the
 *     full-strength tag RFC 10032 recommends for this variant. The public
 *     encrypt_detached() signature has no tag-length argument
 *     (include/crypto.h:434-441), so a 128-bit tag cannot be produced through
 *     this algorithm identity without an API change, which was not requested;
 *     tag_size therefore names the produced length and min_tag_size/max_tag_size
 *     describe what decryption accepts.
 *   - Decryption accepts both 16 and 32 for decrypt_detached, because
 *     decrypt_detached does carry the length, so an incoming message from an
 *     implementation that used the shorter tag is verifiable. The accepted set
 *     is exactly {16, 32}: it is NOT every length in [min_tag_size,
 *     max_tag_size], and any other length is CRYPTO_ERR_INVALID_ARG. That is
 *     not caution for its own sake -- for maclen outside {16, 32}
 *     aegis256_mac() takes its `else` branch (src/aegis256.c:400-402), which
 *     writes an all-zero tag and still returns success, so a caller could
 *     receive a "valid" authentication tag consisting of zero bytes. The
 *     decrypt direction fails by itself (ret stays -1,
 *     src/aegis256.c:545-551), but the wrapper refuses the length on both
 *     sides rather than relying on that.
 *   - decrypt_combined takes the tag length from the descriptor, so the
 *     combined representation is 256-bit-tag only; a message with a 128-bit
 *     tag has to go through decrypt_detached.
 *
 * In-place operation (out == pt, out == ct) IS supported and tested:
 * aegis256_enc()/aegis256_dec() load a whole 16-byte rate block into locals
 * before storing the corresponding output block, and aegis256_declast()
 * copies the tail into a padded local first (src/aegis256.c:251-345), so
 * exact-pointer aliasing is safe. Partial overlap is rejected. In the decrypt
 * direction the trailing tag bytes lie outside the plaintext span, which is
 * what makes out == ct work for the combined form; a failed in-place decrypt
 * therefore destroys the received ciphertext, because the plaintext was
 * written over it before the tag could be checked.
 *
 * A failed authentication never hands back plaintext: upstream already
 * zeroes m on a verification failure (src/aegis256.c:552-554) and the wrapper
 * re-zeroes the same span on every path that leaves the kernel unsuccessfully,
 * including its own impossible-result guard.
 *
 * Residual-state limitation, inherited from upstream and unchanged by the
 * patch: the AesBlocks state, which holds key-derived material, lives in the
 * caller-visible stack frame of the kernel and is not wiped on return; the
 * upstream sources have no zeroization call for it. The wrapper scrubs what it
 * owns (its own locals, the output on failure) and nothing else.
 */
#ifndef CF_AEGIS_H
#define CF_AEGIS_H

#include <stddef.h>
#include <stdint.h>

#include "crypto.h"

/* Sizes, cross-checked against src/include/aegis256.h in cf_aegis.c with
 * _Static_assert, so an upstream parameter drift fails the build. */
#define CF_AEGIS256_KEY_SIZE 32u
#define CF_AEGIS256_NONCE_SIZE 32u
/* Produced tag: the full 256-bit tag of RFC 10032. */
#define CF_AEGIS256_TAG_SIZE 32u
/* Accepted tag lengths for decryption: 128 or 256 bits, and nothing between. */
#define CF_AEGIS256_TAG_SIZE_MIN 16u
#define CF_AEGIS256_TAG_SIZE_MAX 32u
/* Rate of the permutation: everything else about the message is unbounded,
 * the length type is the only real cap (src/aegis256.c works rate block by
 * rate block and encodes the lengths into the finalization block). */
#define CF_AEGIS256_RATE 16u
#define CF_AEGIS256_MAX_DATA SIZE_MAX

/* Combined output is plaintext plus the produced tag; an empty message still
 * yields a 32-byte tag, so a combined buffer is never empty. */
#define CF_AEGIS256_COMBINED_OVERHEAD CF_AEGIS256_TAG_SIZE

/*
 * Recommended descriptor capability word. All four one-shot forms exist in
 * the kernel and exact-pointer in-place is defined and tested. Streaming,
 * reset and clone are not: there is no context object to stream.
 */
#define CF_AEGIS256_CAPS                                                    \
    (CRYPTO_CAP_ONESHOT | CRYPTO_CAP_DETACHED | CRYPTO_CAP_COMBINED |       \
     CRYPTO_CAP_INPLACE)

/*
 * AEAD encrypt, detached form. Always writes a CF_AEGIS256_TAG_SIZE-byte tag;
 * the 128-bit tag is a decryption-only capability because the encrypt
 * signature carries no tag length.
 *
 * Returns CRYPTO_OK, CRYPTO_ERR_INVALID_ARG (bad pointer or length contract:
 * key/nonce size, a NULL span with non-zero length, illegal overlap) or
 * CRYPTO_ERR_OUTPUT_TOO_SMALL. Nothing can fail to allocate here (D-0), so
 * CRYPTO_ERR_MEMORY is unreachable.
 */
int cf_aegis256_encrypt_detached(uint8_t *ct, uint8_t *tag,
                                 const uint8_t *pt, size_t pt_len,
                                 const uint8_t *nonce, size_t nonce_len,
                                 const uint8_t *ad, size_t ad_len,
                                 const uint8_t *key, size_t key_len);

/*
 * AEAD decrypt, detached form. tag_len must be 16 or 32 bytes; anything else
 * is CRYPTO_ERR_INVALID_ARG and nothing is written.
 *
 * On tag mismatch the plaintext span of pt_out is zeroized and
 * CRYPTO_ERR_VERIFY is returned. pt_out may equal ct (in-place); the received
 * ciphertext is then already overwritten when the tag fails.
 */
int cf_aegis256_decrypt_detached(uint8_t *pt_out, const uint8_t *ct,
                                 size_t ct_len, const uint8_t *tag,
                                 size_t tag_len, const uint8_t *nonce,
                                 size_t nonce_len, const uint8_t *ad,
                                 size_t ad_len, const uint8_t *key,
                                 size_t key_len);

/*
 * AEAD encrypt, combined form. Writes pt_len + CF_AEGIS256_TAG_SIZE bytes:
 * ciphertext then tag. *written receives the length; it may be NULL. It is
 * set to 0 on any failure and must not overlap any other buffer of the call
 * (then CRYPTO_ERR_INVALID_ARG, pointer untouched).
 */
int cf_aegis256_encrypt_combined(uint8_t *out, size_t out_len, size_t *written,
                                 const uint8_t *pt, size_t pt_len,
                                 const uint8_t *nonce, size_t nonce_len,
                                 const uint8_t *ad, size_t ad_len,
                                 const uint8_t *key, size_t key_len);

/*
 * AEAD decrypt, combined form. ct_len must be at least the 32-byte tag; the
 * plaintext (ct_len - 32 bytes) is written to out. A buffer that cannot
 * contain a tag is an argument error, not an authentication result.
 * *written receives the plaintext length; it may be NULL, is set to 0 on any
 * failure, and must not overlap any other buffer of the call (then
 * CRYPTO_ERR_INVALID_ARG, pointer untouched).
 */
int cf_aegis256_decrypt_combined(uint8_t *out, size_t out_len, size_t *written,
                                 const uint8_t *ct, size_t ct_len,
                                 const uint8_t *nonce, size_t nonce_len,
                                 const uint8_t *ad, size_t ad_len,
                                 const uint8_t *key, size_t key_len);

#endif /* CF_AEGIS_H */
