#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "crypto.h"
#include "random.h"

int main(void)
{
    const crypto_algorithm *a = crypto_get_alg("system-rng");
    uint8_t first[32], second[32];
    int r1, r2;
    if (a == NULL) return 2;
    crypto_test_rng_set_seed(123);
    r1 = a->rng.random(first, sizeof first);
    crypto_test_rng_set_seed(123);
    r2 = a->rng.random(second, sizeof second);
    printf("test_rng_with_tests_off first_rc=%d second_rc=%d deterministic_equal=%d\n", r1, r2, memcmp(first, second, sizeof first) == 0);
    crypto_test_rng_system();
    return r1 != 0 || r2 != 0 || memcmp(first, second, sizeof first) != 0;
}
