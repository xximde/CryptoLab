/*
 * ML-DSA-87 adapter: thin validation layer over the verified kernel.
 *
 * PureType3 context: mld_signature/mld_verify are called with ctx == NULL
 * and ctxlen == 0, which the kernel treats as the officially valid empty
 * context. The kernel zeroizes the signature on any signing error; the
 * adapter repeats the zeroization as a defense in depth. Signing is
 * randomized via the 32-byte rnd input (hedged with the message inside the
 * kernel); verification failures surface as CRYPTO_ERR_VERIFY.
 */
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "adapters.h"
#include "crypto.h"
#include "sizes.h"

int crypto_mldsa_randombytes(uint8_t *out, size_t n) {
    return crypto_randombytes(out, n);
}

static crypto_status map_mldsa(int rc, int verify_context) {
    /* MLD_ERR_RNG_FAIL (-3) -> CRYPTO_ERR_RANDOM; MLD_ERR_INVALID_SIGNATURE
     * (-6) becomes CRYPTO_ERR_VERIFY only when raised by verification (the
     * same code from signing would be an internal invariant); MLD_ERR_INVALID_ARG
     * (-9) -> CRYPTO_ERR_INVALID_ARG; the rest stay internal. */
    if (rc == 0) return CRYPTO_OK;
    if (rc == -3) return CRYPTO_ERR_RANDOM;
    if (rc == -9) return CRYPTO_ERR_INVALID_ARG;
    if (rc == -6 && verify_context) return CRYPTO_ERR_VERIFY;
    return CRYPTO_ERR_INTERNAL;
}

static int spans_overlap(const uint8_t *a, size_t alen, const uint8_t *b,
                         size_t blen) {
    /* Pointer relational comparison and pointer subtraction are formally
     * undefined in C for objects this comparison does not stay within
     * (C17 6.5.8p5, 6.5.6p7); compare integer addresses instead. The
     * uintptr_t difference of two valid object addresses cannot overflow.
     * A zero-length span never overlaps anything (msg == NULL && msglen == 0
     * is the documented empty-message form). */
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

int crypto_mldsa87_keygen(uint8_t *pk, uint8_t *sk) {
    crypto_status st;
    if (pk == NULL || sk == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (spans_overlap(pk, CRYPTO_ML87_PK, sk, CRYPTO_ML87_SK))
        return CRYPTO_ERR_INVALID_ARG;
    st = map_mldsa(mld_keypair(pk, sk), 0);
    if (st != CRYPTO_OK) {
        zero_all(pk, CRYPTO_ML87_PK);
        zero_all(sk, CRYPTO_ML87_SK);
    }
    return st;
}

int crypto_mldsa87_sign(uint8_t *sig, const uint8_t *msg,
                                  size_t msglen, const uint8_t *sk) {
    crypto_status st;
    if (sig == NULL || sk == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (msg == NULL && msglen != 0) return CRYPTO_ERR_INVALID_ARG;
    if (spans_overlap(sig, CRYPTO_ML87_SIG, msg, msglen))
        return CRYPTO_ERR_INVALID_ARG;
    if (spans_overlap(sig, CRYPTO_ML87_SIG, sk, CRYPTO_ML87_SK))
        return CRYPTO_ERR_INVALID_ARG;
    /* msg == NULL && msglen == 0 is the documented empty-message form. The
     * kernel never dereferences the message pointer when mlen == 0, so the
     * NULL passes straight through. */
    st = map_mldsa(mld_signature(sig, msg, msglen, NULL, 0, sk), 0);
    if (st != CRYPTO_OK) zero_all(sig, CRYPTO_ML87_SIG);
    return st;
}

int crypto_mldsa87_verify(const uint8_t *sig, const uint8_t *msg,
                                    size_t msglen, const uint8_t *pk) {
    if (sig == NULL || pk == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (msg == NULL && msglen != 0) return CRYPTO_ERR_INVALID_ARG;
    return map_mldsa(mld_verify(sig, msg, msglen, NULL, 0, pk), 1);
}
