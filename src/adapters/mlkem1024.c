/*
 * ML-KEM-1024 adapter: thin validation layer over the verified kernel.
 *
 * The kernel checks its own RNG failures (MLK_ERR_RNG_FAIL) and runs a
 * pairwise consistency check during keygen. ML-KEM decapsulation is
 * deterministic and performs implicit rejection internally: a corrupted
 * ciphertext never yields CRYPTO_ERR_VERIFY, only a pseudorandom shared
 * secret indistinguishable from a real one.
 */
#include <stddef.h>
#include <stdint.h>

#include "adapter_util.h"
#include "adapters.h"
#include "crypto.h"
#include "sizes.h"

int crypto_mlkem_randombytes(uint8_t *out, size_t n) {
    return crypto_randombytes(out, n);
}

static crypto_status map_mlkem(int rc) {
    /* MLK_ERR_RNG_FAIL (-3) is the only expected recoverable kernel error;
     * everything else (invalid key material, PCT failure, internal) maps to
     * CRYPTO_ERR_INTERNAL so the public status never leaks kernel specifics. */
    return rc == 0 ? CRYPTO_OK
                   : (rc == -3 ? CRYPTO_ERR_RANDOM : CRYPTO_ERR_INTERNAL);
}

int crypto_mlkem1024_keygen(uint8_t *pk, uint8_t *sk) {
    crypto_status st;
    if (pk == NULL || sk == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (ad_spans_overlap(pk, CRYPTO_ML1024_PK, sk, CRYPTO_ML1024_SK))
        return CRYPTO_ERR_INVALID_ARG;
    st = map_mlkem(mlkem_keypair(pk, sk));
    if (st != CRYPTO_OK) {
        ad_zero_all(pk, CRYPTO_ML1024_PK);
        ad_zero_all(sk, CRYPTO_ML1024_SK);
    }
    return st;
}

int crypto_mlkem1024_encaps(uint8_t *ct, uint8_t *ss,
                                      const uint8_t *pk) {
    crypto_status st;
    if (ct == NULL || ss == NULL || pk == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (ad_spans_overlap(ct, CRYPTO_ML1024_CT, ss, CRYPTO_ML1024_SS) ||
        ad_spans_overlap(ct, CRYPTO_ML1024_CT, pk, CRYPTO_ML1024_PK) ||
        ad_spans_overlap(ss, CRYPTO_ML1024_SS, pk, CRYPTO_ML1024_PK))
        return CRYPTO_ERR_INVALID_ARG;
    st = map_mlkem(mlkem_enc(ct, ss, pk));
    if (st != CRYPTO_OK) {
        ad_zero_all(ct, CRYPTO_ML1024_CT);
        ad_zero_all(ss, CRYPTO_ML1024_SS);
    }
    return st;
}

int crypto_mlkem1024_decaps(uint8_t *ss, const uint8_t *ct,
                                      const uint8_t *sk) {
    crypto_status st;
    if (ss == NULL || ct == NULL || sk == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (ad_spans_overlap(ss, CRYPTO_ML1024_SS, ct, CRYPTO_ML1024_CT) ||
        ad_spans_overlap(ss, CRYPTO_ML1024_SS, sk, CRYPTO_ML1024_SK))
        return CRYPTO_ERR_INVALID_ARG;
    /* Deterministic implicit rejection lives inside the kernel: on any
     * decapsulation failure it outputs a pseudorandom secret and returns 0,
     * so this call never reveals ciphertext validity. */
    st = map_mlkem(mlkem_dec(ss, ct, sk));
    if (st != CRYPTO_OK) ad_zero_all(ss, CRYPTO_ML1024_SS);
    return st;
}
