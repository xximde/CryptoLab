/*
 * SLH-DSA-SHA2-256f adapter: thin validation layer over the audited kernel.
 *
 * The kernel (slhdsa-c @ dbfe42e6b0268ba31d568166550ee5bffa3be67d) is imported
 * byte-identically and is never edited; everything that is CryptoLab's own
 * decision lives here. The public sign/verify operations are the standard Pure
 * form of FIPS 205 (owner decision OQ-1): the kernel's slh_sign / slh_verify
 * with an empty context string, which applies the 0x00 domain separator of
 * Algorithm 2 before the message. There is no context parameter in the API, so
 * the context is always empty, and no internal-mode fallback exists: a
 * signature produced by the former slh_sign_internal path does not verify.
 * Signing is deterministic (addrnd == NULL, R derived from SK.prf as in the
 * audited campaign), so the sign operation still consumes no randomness. The
 * kernel needs the system RNG by pointer, so no renamed "randombytes" symbol
 * is formed for this algorithm.
 */
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "adapters.h"
#include "crypto.h"
#include "sizes.h"

#include "slh_dsa.h"

/* The kernel's own size functions are the authority for these numbers; the
 * static assertions in sizes.h pin them to FIPS 205, and test_kat_slhdsa
 * re-checks the descriptor against the official CAVP vector lengths. */
static const slh_param_t *const crypto_slh256f_prm = &slh_dsa_sha2_256f;

static int crypto_slh256f_rbg(uint8_t *out, size_t n) {
    return crypto_randombytes(out, n);
}

static int spans_overlap(const uint8_t *a, size_t alen, const uint8_t *b,
                         size_t blen) {
    /* Same uintptr_t form as the other adapters: pointer relational
     * comparison across unrelated objects is undefined (C17 6.5.8p5). */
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

int crypto_slh256f_keygen(uint8_t *pk, uint8_t *sk) {
    if (pk == NULL || sk == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (spans_overlap(pk, CRYPTO_SLH256F_PK, sk, CRYPTO_SLH256F_SK))
        return CRYPTO_ERR_INVALID_ARG;
    /* Failure is an RNG failure only: the kernel returns -1 when the RBG
     * reports an error, and zeroizes sk itself before returning. */
    if (slh_keygen(sk, pk, crypto_slh256f_rbg, crypto_slh256f_prm) != 0) {
        zero_all(pk, CRYPTO_SLH256F_PK);
        zero_all(sk, CRYPTO_SLH256F_SK);
        return CRYPTO_ERR_RANDOM;
    }
    return CRYPTO_OK;
}

int crypto_slh256f_sign(uint8_t *sig, const uint8_t *msg,
                        size_t msglen, const uint8_t *sk) {
    size_t written;
    if (sig == NULL || sk == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (msg == NULL && msglen != 0) return CRYPTO_ERR_INVALID_ARG;
    if (spans_overlap(sig, CRYPTO_SLH256F_SIG, msg, msglen))
        return CRYPTO_ERR_INVALID_ARG;
    if (spans_overlap(sig, CRYPTO_SLH256F_SIG, sk, CRYPTO_SLH256F_SK))
        return CRYPTO_ERR_INVALID_ARG;
    /* Pure FIPS 205 signing with an empty context (OQ-1): the kernel applies
     * the 0x00 domain separator and derives R from SK.prf (deterministic), so
     * the kernel returns the signature length and has no failure path on this
     * entry point; a mismatch is an internal invariant break, not an input
     * error. Unlike ML-DSA the kernel does not scrub on error, so the adapter
     * owns the zeroization of any partially written output. */
    written = slh_sign(sig, msg, msglen, NULL, 0, sk, NULL, crypto_slh256f_prm);
    if (written != CRYPTO_SLH256F_SIG) {
        zero_all(sig, CRYPTO_SLH256F_SIG);
        return CRYPTO_ERR_INTERNAL;
    }
    return CRYPTO_OK;
}

int crypto_slh256f_verify(const uint8_t *sig, const uint8_t *msg,
                          size_t msglen, const uint8_t *pk) {
    if (sig == NULL || pk == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (msg == NULL && msglen != 0) return CRYPTO_ERR_INVALID_ARG;
    /* 1 means the signature is valid; 0 covers both a bad signature and a
     * length mismatch, which the public contract reports as CRYPTO_ERR_VERIFY
     * because the caller cannot supply a wrong length through the API.
     * Verification is pure with an empty context, matching the sign side; a
     * former internal-mode signature is simply rejected, and there is no
     * automatic mode fallback (OQ-1). */
    return slh_verify(msg, msglen, sig, CRYPTO_SLH256F_SIG, NULL, 0, pk,
                      crypto_slh256f_prm) == 1
               ? CRYPTO_OK
               : CRYPTO_ERR_VERIFY;
}
