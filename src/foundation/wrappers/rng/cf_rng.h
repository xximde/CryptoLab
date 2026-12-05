/*
 * system-rng descriptor helper (own code).
 *
 * The operating-system CSPRNG bridge in src/random.c is the implementation;
 * this file only adapts its internal contract to the public one: the request
 * size limit is checked here so the descriptor's max_request_size is
 * authoritative on every platform, and the internal -1 becomes
 * CRYPTO_ERR_RANDOM. No state, no allocation, no fallback source.
 */
#ifndef CF_RNG_H
#define CF_RNG_H

#include <stddef.h>
#include <stdint.h>

/*
 * Largest single request the bridge is allowed to serve. The Windows path
 * already rejects anything above 32 bits (BCRYPT_USE_SYSTEM_PREFERRED_RNG
 * takes a ULONG length); enforcing the same bound here keeps the descriptor
 * identical on Linux, where the fill loop would otherwise accept more.
 */
#define CF_RNG_MAX_REQUEST 0xFFFFFFFFu

int cf_rng_system_random(uint8_t *out, size_t out_len);

#endif /* CF_RNG_H */
