#if defined(__linux__)
/* POSIX extensions (syscall(), ssize_t) are hidden by glibc under strict
 * -std=c17 (__STRICT_ANSI__); request them explicitly. Must precede every
 * libc include, including those pulled in by random.h. */
#define _DEFAULT_SOURCE 1
#endif

#include "random.h"

#include <string.h>

/* Optimizer-proof zeroization: volatile byte stores are observable side
 * effects (C17 5.1.2.3) and cannot be elided even when the buffer is
 * provably dead afterwards, unlike memset(). Used on every system-RNG
 * failure so the whole output buffer is always scrubbed. Confirmed to
 * survive -O2/-O3 by disassembling the optimized object. */
static void crypto_rng_scrub(uint8_t *out, size_t n)
{
    size_t i;
    for (i = 0; i < n; i++)
    {
        ((volatile uint8_t *) out)[i] = 0;
    }
}

#ifdef CRYPTO_TEST_RNG
/*
 * Test-only state (never compiled into the production library).
 * fail_pending: RNG-fault injection for one call.
 * fail_after:   RNG-fault injection for the k-th subsequent call (0 = off).
 * rng_calls:    calls served since the last mode switch (test observability).
 * test_mode/test_state: deterministic stream for the P1 differential test.
 * test_pattern_mode/test_pattern_byte: constant-byte stream for retry loops.
 */
static int crypto_rng_fail_pending;
static unsigned long long crypto_rng_fail_after;
static unsigned long long crypto_rng_calls;
static int crypto_rng_test_mode;
static uint64_t crypto_rng_test_state;
static int crypto_rng_pattern_mode;
static uint8_t crypto_rng_pattern_byte;

void crypto_test_rng_fail_next(void)
{
    crypto_rng_fail_pending = 1;
}

void crypto_test_rng_fail_after(unsigned long long k)
{
    crypto_rng_fail_after = k;
}

void crypto_test_rng_clear_faults(void)
{
    crypto_rng_fail_pending = 0;
    crypto_rng_fail_after = 0;
}

unsigned long long crypto_test_rng_count(void)
{
    return crypto_rng_calls;
}

void crypto_test_rng_set_seed(uint64_t seed)
{
    crypto_rng_test_state = seed;
    crypto_rng_test_mode = 1;
    crypto_rng_pattern_mode = 0;
    crypto_rng_calls = 0;
}

void crypto_test_rng_set_pattern(uint8_t byte)
{
    crypto_rng_pattern_byte = byte;
    crypto_rng_pattern_mode = 1;
    crypto_rng_test_mode = 0;
    crypto_rng_calls = 0;
}

void crypto_test_rng_system(void)
{
    crypto_rng_test_mode = 0;
    crypto_rng_pattern_mode = 0;
    crypto_rng_calls = 0;
}

/* One-shot fault arbitration shared by every test mode. Returns nonzero
 * when this call must fail; clears whichever injection fired. */
static int crypto_rng_take_fault(void)
{
    if (crypto_rng_fail_pending)
    {
        crypto_rng_fail_pending = 0;
        return 1;
    }
    if (crypto_rng_fail_after != 0)
    {
        if (crypto_rng_fail_after == 1)
        {
            crypto_rng_fail_after = 0;
            return 1;
        }
        crypto_rng_fail_after--;
    }
    return 0;
}

static int crypto_randombytes_test(uint8_t *out, size_t n)
{
    size_t i;
    crypto_rng_calls++;
    if (crypto_rng_take_fault())
    {
        /*
         * The injected fault must be indistinguishable from a real system
         * failure at the API boundary, and that boundary promises a zeroed
         * destination (include/crypto.h, CRYPTO_ERR_RANDOM). Without this
         * scrub the fault path would be the only failure route that leaves
         * caller memory untouched, so the zeroization tests would describe
         * the test stand instead of the library.
         */
        crypto_rng_scrub(out, n);
        return -1;
    }
    if (crypto_rng_pattern_mode)
    {
        memset(out, crypto_rng_pattern_byte, n);
        return 0;
    }
    /* Byte-for-byte reproduction of the P1 differential-test stream:
     * state advances once per output byte. */
    for (i = 0; i < n; i++)
    {
        crypto_rng_test_state += 0x9E3779B97F4A7C15ULL;
        crypto_rng_test_state ^= crypto_rng_test_state >> 29;
        crypto_rng_test_state *= 0xBF58476D1CE4E5B9ULL;
        crypto_rng_test_state ^= crypto_rng_test_state >> 32;
        out[i] = (uint8_t) (crypto_rng_test_state >> 13);
    }
    return 0;
}
#endif

#ifdef _WIN32

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>

int crypto_randombytes(uint8_t *out, size_t n)
{
    NTSTATUS st;

    if (n == 0)
    {
        return 0;
    }
    if (out == NULL || n > 0xFFFFFFFFull)
    {
        return -1;
    }
#ifdef CRYPTO_TEST_RNG
    if (crypto_rng_test_mode || crypto_rng_pattern_mode ||
        crypto_rng_fail_pending || crypto_rng_fail_after)
    {
        return crypto_randombytes_test(out, n);
    }
#endif
    st = BCryptGenRandom(NULL, out, (ULONG) n, BCRYPT_USE_SYSTEM_PREFERRED_RNG);
    if (!BCRYPT_SUCCESS(st))
    {
        /* On failure the whole output buffer is scrubbed (F-14, P5.1):
         * the caller never observes partially filled system RNG output.
         * crypto_rng_scrub uses volatile stores and cannot be optimized
         * away. */
        crypto_rng_scrub(out, n);
        return -1;
    }
    return 0;
}

#elif defined(__linux__)

#include <errno.h>
#include <sys/syscall.h>
#include <unistd.h>

#if !defined(SYS_getrandom)
#error "getrandom (Linux >= 3.17) is required; no weak fallback is permitted"
#endif

int crypto_randombytes(uint8_t *out, size_t n)
{
    size_t filled = 0;

    if (n == 0)
    {
        return 0;
    }
    if (out == NULL)
    {
        return -1;
    }
#ifdef CRYPTO_TEST_RNG
    if (crypto_rng_test_mode || crypto_rng_pattern_mode ||
        crypto_rng_fail_pending || crypto_rng_fail_after)
    {
        return crypto_randombytes_test(out, n);
    }
#endif
    while (filled < n)
    {
        size_t want = n - filled;
        ssize_t r;
        /* Older kernels cap a single getrandom() call at 32 MiB - 1. */
        if (want > (16u << 20))
        {
            want = 16u << 20;
        }
        r = syscall(SYS_getrandom, out + filled, want, 0);
        if (r < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }
            /* On failure the whole output buffer is scrubbed (F-14, P5.1),
             * not just the prefix actually filled by getrandom(); volatile
             * stores cannot be optimized away. */
            crypto_rng_scrub(out, n);
            return -1;
        }
        if (r <= 0)
        {
            /* On failure the whole output buffer is scrubbed (F-14, P5.1),
             * not just the prefix actually filled by getrandom(). */
            crypto_rng_scrub(out, n);
            return -1;
        }
        filled += (size_t) r;
    }
    return 0;
}

#else
#error "unsupported platform: only Windows (BCryptGenRandom) and Linux (getrandom)"
#endif
