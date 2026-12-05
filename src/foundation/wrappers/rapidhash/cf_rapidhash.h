/*
 * cf_rapidhash.h -- CryptoLab Foundation wrapper for the imported rapidhash v3
 * header (Group H, owner decisions RD-9, D-8, D-13). Own code:
 * allocation-free, no global state, no mandatory initialization, strict C17.
 *
 * Surface (registry ID rapidhash): one-shot hashing and seeded one-shot
 * hashing. The output is 8 bytes written little-endian, which is the byte
 * order of the 64-bit value upstream returns; rapidhash has no other width
 * and no canonical form.
 *
 * There is no streaming API because the upstream revision has none:
 * rapidhash.h at bc4b4baa defines no state struct and no init/update/finalize
 * pair, so the descriptor carries CRYPTO_CAP_ONESHOT | CRYPTO_CAP_SEEDED,
 * publishes context_size 0 and leaves every ctx_* pointer NULL. A caller that
 * wants incremental hashing has to buffer the message; a fast hash is not the
 * right tool for an unbounded stream in the first place.
 *
 * SECURITY POSITION: class N, exactly as for the xxHash family (owner
 * decision RD-2, applied to rapidhash by RD-9). rapidhash is a
 * distribution-oriented hash: it is not collision resistant, is not keyed,
 * must not be used for integrity or as a MAC, and must not receive secret
 * inputs. The seed is a public parameter. The default secret triplet inside
 * the header is a fixed public constant, not a key, and the *_withSecret
 * entry points are not exposed.
 *
 * All functions return crypto_status values; see include/crypto.h.
 */
#ifndef CF_RAPIDHASH_H
#define CF_RAPIDHASH_H

#include <stddef.h>
#include <stdint.h>

#define CF_RAPIDHASH_OUT_SIZE 8u

int cf_rapidhash_hash(uint8_t *out, size_t out_len, const uint8_t *in,
                      size_t in_len);
int cf_rapidhash_hash_seeded(uint8_t *out, size_t out_len, const uint8_t *in,
                             size_t in_len, uint64_t seed);

#endif /* CF_RAPIDHASH_H */
