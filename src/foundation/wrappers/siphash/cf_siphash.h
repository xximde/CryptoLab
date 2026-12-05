/*
 * cf_siphash.h -- CryptoLab Foundation wrapper for the veorq SipHash
 * reference implementation (Group D). Own code: allocation-free, no
 * globals, strict C17.
 *
 * REGISTRY ID: siphash-2-4.  SECURITY POSITION: SipHash-2-4 is a keyed
 * hash for protecting hash tables against collision-flooding attacks with
 * secret-keyed inputs. It is explicitly NOT a general-purpose, high-strength
 * MAC for network protocols: it has no negotiated key length, a 64-bit tag,
 * and security arguments targeted at the hash-table threat model.
 *
 * One-shot only: the upstream API has no incremental interface and a
 * streaming context would have to buffer the whole message, so no ctx_*
 * entry points and no CRYPTO_CAP_STREAMING.
 */
#ifndef CF_SIPHASH_H
#define CF_SIPHASH_H

#include <stddef.h>
#include <stdint.h>

#define CF_SIPHASH_24_KEY_SIZE 16u
#define CF_SIPHASH_24_TAG_SIZE 8u

int cf_siphash24_generate(uint8_t *tag, size_t tag_len, const uint8_t *key,
                          size_t key_len, const uint8_t *nonce,
                          size_t nonce_len, const uint8_t *msg,
                          size_t msg_len);
int cf_siphash24_verify(const uint8_t *tag, size_t tag_len,
                        const uint8_t *key, size_t key_len,
                        const uint8_t *nonce, size_t nonce_len,
                        const uint8_t *msg, size_t msg_len);

#endif /* CF_SIPHASH_H */
