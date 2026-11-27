/*
 * Internal system random source. Not part of the public API.
 *
 * crypto_randombytes fills the buffer from the operating system CSPRNG:
 *   - Windows: BCryptGenRandom(BCRYPT_USE_SYSTEM_PREFERRED_RNG)
 *   - Linux:   getrandom(2) syscall, looping over EINTR and partial fills
 *
 * No DRBG is implemented; no weak fallback exists. Argument validation
 * (n == 0, out == NULL) happens before any RNG work, including test-mode
 * dispatch. On any system-level failure the function returns -1 and the
 * whole output buffer is scrubbed to zero with volatile byte stores
 * (optimizer-proof; both the Windows and the Linux path), so a caller
 * never observes partially filled system RNG output. It never calls
 * abort()/exit() and uses no global or thread-local state.
 *
 * CRYPTO_TEST_RNG (test builds only):
 *   - crypto_test_rng_fail_next() makes exactly one subsequent call fail
 *     (for RNG-fault-injection tests).
 *   - crypto_test_rng_fail_after(k) makes the k-th subsequent call fail
 *     (k >= 1); used to reach RNG call sites that are not the first call of
 *     an operation (e.g. repeated calls inside kernel loops).
 *   - crypto_test_rng_clear_faults() disarms any pending/armed failure.
 *   - crypto_test_rng_count() reports how many calls were served since the
 *     last crypto_test_rng_set_seed()/crypto_test_rng_set_pattern()/
 *     crypto_test_rng_system() switch, so tests can pin the exact number of
 *     RNG calls consumed by an operation.
 *   - crypto_test_rng_set_seed() switches to the deterministic P1
 *     differential test stream (not a production RNG; used to reproduce
 *     reference digests). crypto_test_rng_system() switches back to the
 *     system source.
 *   - crypto_test_rng_set_pattern(b) switches to a constant-byte stream
 *     (not a production RNG; used to drive kernel retry loops with crafted
 *     randomness).
 */
#ifndef CRYPTO_RANDOM_H
#define CRYPTO_RANDOM_H

#include <stddef.h>
#include <stdint.h>

int crypto_randombytes(uint8_t *out, size_t n);

#ifdef CRYPTO_TEST_RNG
void crypto_test_rng_fail_next(void);
void crypto_test_rng_fail_after(unsigned long long k);
void crypto_test_rng_clear_faults(void);
unsigned long long crypto_test_rng_count(void);
void crypto_test_rng_set_seed(uint64_t seed);
void crypto_test_rng_set_pattern(uint8_t byte);
void crypto_test_rng_system(void);
#endif

#endif /* CRYPTO_RANDOM_H */
