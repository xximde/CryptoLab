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
#include <string.h>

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

static int spans_overlap(const uint8_t *a, size_t alen, const uint8_t *b,
                         size_t blen) {
    /* Pointer relational comparison and pointer subtraction are formally
     * undefined in C for objects this comparison does not stay within
     * (C17 6.5.8p5, 6.5.6p7); compare integer addresses instead. The
     * uintptr_t difference of two valid object addresses cannot overflow.
     * A zero-length span never overlaps anything (this can occur for the
     * message input of sign()). */
    uintptr_t x, y;
    if (a == NULL || b == NULL) return 0;
    x = (uintptr_t) a;
    y = (uintptr_t) b;
    return x < y ? (y - x) < alen : (x - y) < blen;
}

static void zero_all(uint8_t *p, size_t n) {
    volatile uint8_t *v = (volatile uint8_t *)p;
    size_t i;
    for (i = 0; i < n; i++) v[i] = 0;
}

int crypto_mlkem1024_keygen(uint8_t *pk, uint8_t *sk) {
    crypto_status st;
    if (pk == NULL || sk == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (spans_overlap(pk, CRYPTO_ML1024_PK, sk, CRYPTO_ML1024_SK))
        return CRYPTO_ERR_INVALID_ARG;
    st = map_mlkem(mlkem_keypair(pk, sk));
    if (st != CRYPTO_OK) {
        zero_all(pk, CRYPTO_ML1024_PK);
        zero_all(sk, CRYPTO_ML1024_SK);
    }
    return st;
}

int crypto_mlkem1024_encaps(uint8_t *ct, uint8_t *ss,
                                      const uint8_t *pk) {
    crypto_status st;
    if (ct == NULL || ss == NULL || pk == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (spans_overlap(ct, CRYPTO_ML1024_CT, ss, CRYPTO_ML1024_SS) ||
        spans_overlap(ct, CRYPTO_ML1024_CT, pk, CRYPTO_ML1024_PK) ||
        spans_overlap(ss, CRYPTO_ML1024_SS, pk, CRYPTO_ML1024_PK))
        return CRYPTO_ERR_INVALID_ARG;
    st = map_mlkem(mlkem_enc(ct, ss, pk));
    if (st != CRYPTO_OK) {
        zero_all(ct, CRYPTO_ML1024_CT);
        zero_all(ss, CRYPTO_ML1024_SS);
    }
    return st;
}

int crypto_mlkem1024_decaps(uint8_t *ss, const uint8_t *ct,
                                      const uint8_t *sk) {
    crypto_status st;
    if (ss == NULL || ct == NULL || sk == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (spans_overlap(ss, CRYPTO_ML1024_SS, ct, CRYPTO_ML1024_CT) ||
        spans_overlap(ss, CRYPTO_ML1024_SS, sk, CRYPTO_ML1024_SK))
        return CRYPTO_ERR_INVALID_ARG;
    /* Deterministic implicit rejection lives inside the kernel: on any
     * decapsulation failure it outputs a pseudorandom secret and returns 0,
     * so this call never reveals ciphertext validity. */
    st = map_mlkem(mlkem_dec(ss, ct, sk));
    if (st != CRYPTO_OK) zero_all(ss, CRYPTO_ML1024_SS);
    return st;
}
