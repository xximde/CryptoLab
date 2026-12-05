/*
 * system-rng adapter (own code). See cf_rng.h.
 */
#include <stddef.h>
#include <stdint.h>

#include "crypto.h"
#include "random.h"
#include "cf_rng.h"

int cf_rng_system_random(uint8_t *out, size_t out_len)
{
    if (out_len == 0)
        return CRYPTO_OK;
    if (out == NULL || out_len > (size_t)CF_RNG_MAX_REQUEST)
        return CRYPTO_ERR_INVALID_ARG;
    /*
     * crypto_randombytes scrubs the whole destination with volatile stores
     * before reporting a system failure, so no partial output escapes.
     */
    if (crypto_randombytes(out, out_len) != 0)
        return CRYPTO_ERR_RANDOM;
    return CRYPTO_OK;
}
