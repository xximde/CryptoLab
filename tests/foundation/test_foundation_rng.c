/*
 * Group I: the system CSPRNG as a registry entry.
 *
 * system-rng is the existing bridge in src/random.c, so this test is about the
 * public contract around it: the descriptor is complete, the limit declared in
 * max_request_size is really enforced, a filled buffer is not constant or
 * degenerate, and a failure of the underlying source is reported as
 * CRYPTO_ERR_RANDOM with the destination zeroed (the fault-injection part only
 * exists when the library is built with CRYPTO_TEST_RNG).
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "crypto.h"

#ifdef CRYPTO_TEST_RNG
#include "random.h"
#endif

static int fails;

/*
 * CHECK evaluates COND exactly once: the conditions carry side effects (an
 * RNG call consumes an injected fault), so a twice-expanded COND is wrong.
 */
#define CHECK(cond, tag) \
    do {\
        int check_ok_ = !!(cond);\
        printf("%s %s\n", check_ok_ ? "PASS" : "FAIL", tag);\
        if (!check_ok_) fails++;\
    } while (0)

#define BUF 256u

static uint8_t a[BUF], b[BUF];

static int distinct(const uint8_t *x, const uint8_t *y, size_t n)
{
    size_t i;
    for (i = 0; i < n; i++) {
        if (x[i] != y[i])
            return 1;
    }
    return 0;
}

static void descriptor_tests(void)
{
    const crypto_algorithm *alg = crypto_get_alg("system-rng");

    CHECK(alg != NULL, "system-rng registered");
    if (alg == NULL)
        return;
    CHECK(alg->type == CRYPTO_ALG_RNG, "type is RNG");
    CHECK(alg->public_key_size == 0 && alg->secret_key_size == 0,
          "no key material fields");
    CHECK(alg->rng.max_request_size == 0xFFFFFFFFu, "max_request_size");
    CHECK((alg->rng.capabilities & CRYPTO_CAP_ONESHOT) != 0,
          "oneshot capability");
    CHECK((alg->rng.capabilities &
           (CRYPTO_CAP_STREAMING | CRYPTO_CAP_DETACHED |
            CRYPTO_CAP_VARIABLE)) == 0,
          "no streaming or variable-output claim");
    CHECK(alg->rng.random != NULL, "random pointer present");
    CHECK(crypto_get_alg(alg->name) == alg, "self-consistent lookup");
}

static void fill_tests(void)
{
    const crypto_algorithm *alg = crypto_get_alg("system-rng");
    size_t i;

    if (alg == NULL || alg->rng.random == NULL) {
        CHECK(0, "rng callable");
        return;
    }
    memset(a, 0xA5, sizeof a);
    memset(b, 0x5A, sizeof b);
    CHECK(alg->rng.random(a, sizeof a) == CRYPTO_OK, "fill 256 ok");
    CHECK(alg->rng.random(b, sizeof b) == CRYPTO_OK, "fill 256 ok twice");
    CHECK(distinct(a, b, sizeof a), "two calls differ");
    for (i = 0; i < BUF; i++) {
        if (a[i] != 0)
            break;
    }
    CHECK(i < BUF, "output not all zero");

    /* Streaming semantics do not exist: a zero-length request is a no-op. */
    memset(a, 0x11, 8);
    CHECK(alg->rng.random(a, 0) == CRYPTO_OK, "zero length is ok");
    CHECK(a[0] == 0x11, "zero length writes nothing");
}

static void argument_tests(void)
{
    const crypto_algorithm *alg = crypto_get_alg("system-rng");

    if (alg == NULL || alg->rng.random == NULL) {
        CHECK(0, "rng callable");
        return;
    }
    CHECK(alg->rng.random(NULL, 0) == CRYPTO_OK, "NULL with zero length");
    CHECK(alg->rng.random(NULL, 16) == CRYPTO_ERR_INVALID_ARG,
          "NULL with length rejected");
    /*
     * The destination stays 8 bytes: the limit must be checked before the
     * source is touched, so this is a rejection, not an overflow.
     */
    memset(a, 0x77, sizeof a);
    CHECK(alg->rng.random(a, 0x100000000ull) == CRYPTO_ERR_INVALID_ARG,
          "over-limit request rejected");
    CHECK(a[0] == 0x77, "over-limit request writes nothing");
}

#ifdef CRYPTO_TEST_RNG
static void fault_tests(void)
{
    const crypto_algorithm *alg = crypto_get_alg("system-rng");

    if (alg == NULL || alg->rng.random == NULL) {
        CHECK(0, "rng callable");
        return;
    }
    memset(a, 0xC3, sizeof a);
    crypto_test_rng_fail_next();
    CHECK(alg->rng.random(a, sizeof a) == CRYPTO_ERR_RANDOM,
          "rng fault reported");
    {
        int i;
        for (i = 0; i < BUF; i++) {
            if (a[i] != 0)
                break;
        }
        CHECK(i == BUF, "failed output fully zeroed");
    }
    memset(a, 0xC3, sizeof a);
    crypto_test_rng_fail_next();
    CHECK(alg->rng.random(a, 64) == CRYPTO_ERR_RANDOM, "rng fault reported 64");
    {
        int i;
        for (i = 0; i < 64; i++) {
            if (a[i] != 0)
                break;
        }
        CHECK(i == 64, "failed output fully zeroed");
    }
    crypto_test_rng_clear_faults();
    CHECK(alg->rng.random(a, sizeof a) == CRYPTO_OK, "recovers after fault");
}
#endif

int main(void)
{
    descriptor_tests();
    fill_tests();
    argument_tests();
#ifdef CRYPTO_TEST_RNG
    fault_tests();
#endif
    printf(fails ? "TEST_FOUNDATION_RNG_FAIL=%d\n" : "TEST_FOUNDATION_RNG_OK\n",
           fails);
    return fails != 0;
}
