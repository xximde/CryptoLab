/*
 * Immutable static registry and the two exported lookup functions.
 *
 * The registry is a const array with designated initializers covering all
 * three algorithms of the fixed set (sntrup1277 uses the P2.1 approved
 * RNG-error-propagation kernel patch, see adapters/sntrup1277.c). Lookup is
 * a plain strcmp loop over the array; no dynamic state exists anywhere in
 * the library.
 */
#include <stddef.h>
#include <string.h>

#include "adapters.h"
#include "crypto.h"
#include "sizes.h"

static const crypto_algorithm crypto_registry[] = {
    {
        .name = "kem_ml1024",
        .type = CRYPTO_ALG_KEM,
        .public_key_size = CRYPTO_ML1024_PK,
        .secret_key_size = CRYPTO_ML1024_SK,
        .kem = {
            .ciphertext_size = CRYPTO_ML1024_CT,
            .shared_secret_size = CRYPTO_ML1024_SS,
            .keygen = crypto_mlkem1024_keygen,
            .encaps = crypto_mlkem1024_encaps,
            .decaps = crypto_mlkem1024_decaps,
        },
    },
    {
        .name = "sign_ml87",
        .type = CRYPTO_ALG_SIGN,
        .public_key_size = CRYPTO_ML87_PK,
        .secret_key_size = CRYPTO_ML87_SK,
        .sign = {
            .signature_size = CRYPTO_ML87_SIG,
            .keygen = crypto_mldsa87_keygen,
            .sign = crypto_mldsa87_sign,
            .verify = crypto_mldsa87_verify,
        },
    },
    {
        .name = "kem_sntrup1277",
        .type = CRYPTO_ALG_KEM,
        .public_key_size = CRYPTO_SNTRUP_PK,
        .secret_key_size = CRYPTO_SNTRUP_SK,
        .kem = {
            .ciphertext_size = CRYPTO_SNTRUP_CT,
            .shared_secret_size = CRYPTO_SNTRUP_SS,
            .keygen = crypto_sntrup1277_keygen,
            .encaps = crypto_sntrup1277_encaps,
            .decaps = crypto_sntrup1277_decaps,
        },
    },
};

const crypto_algorithm *crypto_get_alg(const char *name) {
    size_t i;
    if (name == NULL) return NULL;
    for (i = 0; i < sizeof crypto_registry / sizeof crypto_registry[0]; i++) {
        if (strcmp(crypto_registry[i].name, name) == 0)
            return &crypto_registry[i];
    }
    return NULL;
}

const crypto_algorithm *crypto_get_algorithms(size_t *count) {
    if (count != NULL)
        *count = sizeof crypto_registry / sizeof crypto_registry[0];
    return crypto_registry;
}
