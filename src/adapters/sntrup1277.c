/*
 * sntrup1277 adapter.
 *
 * P2.1 approved kernel patch (RNG error propagation): the core consumes
 * randomness through `int randombytes(...)` and crypto_kem_keypair /
 * crypto_kem_enc return int (0 on success, -1 on RNG failure -- the only
 * failure source inside the fixed-parameter core). RNG failures now
 * propagate to CRYPTO_ERR_RANDOM; the core may leave partially written
 * pk/sk on failure, so this adapter zeroizes all output buffers before
 * reporting the error. The core performs no public-key validation: encaps
 * with a malformed pk still returns CRYPTO_OK with deterministic output
 * (upstream libntruprime semantics; callers must authenticate pk, see
 * README "Security limitations"). Decapsulation consumes no randomness and
 * never fails (deterministic implicit rejection inside the core).
 */
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "adapters.h"
#include "crypto.h"
#include "sizes.h"

/* Kernel-facing RNG bridge under the renamed symbol (see glue/randombytes.h).
 * int contract: 0 on success, nonzero on system-RNG failure. */
int crypto_sntrup_randombytes(unsigned char *out, unsigned long long n) {
    if (n > 0) return crypto_randombytes(out, (size_t)n);
    return 0;
}

static int spans_overlap(const uint8_t *a, size_t alen, const uint8_t *b,
                         size_t blen) {
    /* Pointer relational comparison and pointer subtraction are formally
     * undefined in C for objects this comparison does not stay within
     * (C17 6.5.8p5, 6.5.6p7); compare integer addresses instead. The
     * uintptr_t difference of two valid object addresses cannot overflow. */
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

int crypto_sntrup1277_keygen(uint8_t *pk, uint8_t *sk) {
    int rc;
    if (pk == NULL || sk == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (spans_overlap(pk, CRYPTO_SNTRUP_PK, sk, CRYPTO_SNTRUP_SK))
        return CRYPTO_ERR_INVALID_ARG;
    rc = crypto_kem_sntrup1277_ref_keypair(pk, sk);
    if (rc != 0) {
        zero_all(pk, CRYPTO_SNTRUP_PK);
        zero_all(sk, CRYPTO_SNTRUP_SK);
        return CRYPTO_ERR_RANDOM;
    }
    return CRYPTO_OK;
}

int crypto_sntrup1277_encaps(uint8_t *ct, uint8_t *ss,
                             const uint8_t *pk) {
    int rc;
    if (ct == NULL || ss == NULL || pk == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (spans_overlap(ct, CRYPTO_SNTRUP_CT, ss, CRYPTO_SNTRUP_SS) ||
        spans_overlap(ct, CRYPTO_SNTRUP_CT, pk, CRYPTO_SNTRUP_PK) ||
        spans_overlap(ss, CRYPTO_SNTRUP_SS, pk, CRYPTO_SNTRUP_PK))
        return CRYPTO_ERR_INVALID_ARG;
    rc = crypto_kem_sntrup1277_ref_enc(ct, ss, pk);
    if (rc != 0) {
        zero_all(ct, CRYPTO_SNTRUP_CT);
        zero_all(ss, CRYPTO_SNTRUP_SS);
        return CRYPTO_ERR_RANDOM;
    }
    return CRYPTO_OK;
}

int crypto_sntrup1277_decaps(uint8_t *ss, const uint8_t *ct,
                             const uint8_t *sk) {
    if (ss == NULL || ct == NULL || sk == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (spans_overlap(ss, CRYPTO_SNTRUP_SS, ct, CRYPTO_SNTRUP_CT) ||
        spans_overlap(ss, CRYPTO_SNTRUP_SS, sk, CRYPTO_SNTRUP_SK))
        return CRYPTO_ERR_INVALID_ARG;
    /* Deterministic; implicit rejection inside crypto_core_wforce/hash path. */
    crypto_kem_sntrup1277_ref_dec(ss, ct, sk);
    return CRYPTO_OK;
}
