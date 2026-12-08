/* API-level KAT for the Pure FIPS 205 path of SLH-DSA-SHA2-256f (OQ-1).
 *
 * The public crypto sign/verify operations are standard Pure with an empty
 * context since owner decision OQ-1. The independent oracle here is NIST's
 * CAVP external/pure sample vectors (pure_test_vectors.h): the deterministic
 * signature embedded there was produced by NIST's reference implementation,
 * so the comparison cannot be self-referential. The negative
 * cross-verification uses the official NIST *internal*-interface vectors
 * (expected_test_vectors.h, the same file the pre-OQ-1 KAT was built from):
 * an internal-mode signature of the same message, verified with the pk of the
 * same key, must be rejected by the pure public verifier -- the adapter has
 * no mode-fallback path to silently rescue it.
 *
 * Randomized signing has no public surface: the current contract takes no
 * randomness input on sign (deterministic R from SK.prf), so the randomized
 * vector is exercised at kernel level in test_kat_slhdsa.c. The RNG-failure
 * contract (keygen reports CRYPTO_ERR_RANDOM, sign consumes no randomness)
 * is exercised in test_rng_fail.c against the test-RNG archive.
 *
 * This suite links the production library and touches no test-RNG hooks. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "crypto.h"
#include "expected_test_vectors.h"
#include "pure_test_vectors.h"

#define SLH_PK 64u
#define SLH_SK 128u
#define SLH_SIG 49856u

static uint8_t sig_a[SLH_SIG], sig_b[SLH_SIG];
static uint8_t pk[SLH_PK], pk_bad[SLH_PK];
static uint8_t msg_mut[8192];

static int fails;

#define CHECK(cond, tag) \
    do {\
        int check_ok_ = !!(cond);\
        printf("%s %s\n", check_ok_ ? "PASS" : "FAIL", tag);\
        if (!check_ok_) fails++;\
    } while (0)

int main(void) {
    const crypto_algorithm *a = crypto_get_alg("slh-dsa-sha2-256f");
    const crypto_sign_ops *s;
    size_t mlen;
    unsigned j;

    CHECK(a != NULL, "registry: slh-dsa-sha2-256f present");
    if (a == NULL) return 1;
    s = &a->sign;
    CHECK(a->public_key_size == SLH_PK && a->secret_key_size == SLH_SK &&
          s->signature_size == SLH_SIG, "descriptor sizes unchanged (ABI)");
    mlen = slh_pure_sign_det_msg_len[0];

    /* --- external-interface KAT: NIST pure deterministic vector --- */
    CHECK(s->sign(sig_a, slh_pure_sign_det_msg[0], mlen,
                  slh_pure_sign_det_sk[0]) == CRYPTO_OK,
          "pure KAT sign (NIST vector)");
    CHECK(memcmp(sig_a, slh_pure_sign_det_sig[0], SLH_SIG) == 0,
          "pure KAT signature equals NIST reference");
    memcpy(pk, slh_pure_sign_det_sk[0] + 64, SLH_PK);
    CHECK(s->verify(slh_pure_sign_det_sig[0], slh_pure_sign_det_msg[0], mlen,
                    pk) == CRYPTO_OK,
          "pure KAT verify of the NIST signature");
    CHECK(s->sign(sig_b, slh_pure_sign_det_msg[0], mlen,
                  slh_pure_sign_det_sk[0]) == CRYPTO_OK &&
          memcmp(sig_a, sig_b, SLH_SIG) == 0,
          "pure signing deterministic");

    /* --- empty message --- */
    CHECK(s->sign(sig_a, NULL, 0, slh_pure_sign_det_sk[0]) == CRYPTO_OK,
          "pure sign empty message (NULL)");
    CHECK(s->verify(sig_a, NULL, 0, pk) == CRYPTO_OK,
          "pure verify empty message");
    CHECK(s->sign(sig_b, pk, 0, slh_pure_sign_det_sk[0]) == CRYPTO_OK &&
          memcmp(sig_a, sig_b, SLH_SIG) == 0,
          "pure sign empty message form-independent");

    /* --- short message, then verify-time mutations --- */
    {
        uint8_t one[1] = {0x5A};
        CHECK(s->sign(sig_a, one, 1, slh_pure_sign_det_sk[0]) == CRYPTO_OK,
              "pure sign 1-byte message");
        CHECK(s->verify(sig_a, one, 1, pk) == CRYPTO_OK,
              "pure verify 1-byte message");
        one[0] ^= 1u;
        CHECK(s->verify(sig_a, one, 1, pk) == CRYPTO_ERR_VERIFY,
              "pure verify modified 1-byte message rejected");
    }

    /* --- corrupted signature --- */
    memcpy(sig_a, slh_pure_sign_det_sig[0], SLH_SIG);
    sig_a[0] ^= 1u;
    CHECK(s->verify(sig_a, slh_pure_sign_det_msg[0], mlen, pk)
              == CRYPTO_ERR_VERIFY, "pure verify corrupted sig head rejected");
    memcpy(sig_a, slh_pure_sign_det_sig[0], SLH_SIG);
    sig_a[SLH_SIG - 1] ^= 0x80u;
    CHECK(s->verify(sig_a, slh_pure_sign_det_msg[0], mlen, pk)
              == CRYPTO_ERR_VERIFY, "pure verify corrupted sig tail rejected");
    CHECK(s->verify(sig_a, slh_pure_sign_det_msg[0], mlen - 1, pk)
              == CRYPTO_ERR_VERIFY,
          "pure verify modified message rejected");

    /* --- corrupted public key --- */
    memcpy(pk_bad, pk, SLH_PK);
    pk_bad[0] ^= 0x80u;
    CHECK(s->verify(slh_pure_sign_det_sig[0], slh_pure_sign_det_msg[0], mlen,
                    pk_bad) == CRYPTO_ERR_VERIFY,
          "pure verify corrupted public key rejected");
    CHECK(s->verify(slh_pure_sign_det_sig[0], slh_pure_sign_det_msg[0], mlen,
                    slh_kat_sign_det_sk[0] + 64) == CRYPTO_ERR_VERIFY,
          "pure verify under a different NIST key rejected");
    memcpy(msg_mut, slh_pure_sign_det_msg[0], mlen);
    msg_mut[0] ^= 1u;
    CHECK(s->verify(slh_pure_sign_det_sig[0], msg_mut, mlen, pk)
              == CRYPTO_ERR_VERIFY,
          "pure verify modified long message rejected");
    CHECK(s->verify(slh_pure_sign_det_sig[0], slh_pure_sign_det_msg[0], mlen,
                    pk) == CRYPTO_OK,
          "pure verify still accepts the untouched NIST signature");

    /* --- negative cross-verification: official NIST internal-mode
     * signatures must not verify through the pure public API. Same key
     * (pk derived from the vector's own sk), same message -- the only
     * difference is the signature interface. No fallback exists, so none
     * of these can be silently rescued by an internal re-verification. */
    for (j = 0; j < SLH_KAT_SIGN_DET_COUNT; j++) {
        char tag[96];
        const uint8_t *int_pk = slh_kat_sign_det_sk[j] + 64;
        snprintf(tag, sizeof tag,
                 "cross: NIST internal sig tc%u rejected by pure API",
                 slh_kat_sign_det_tc[j]);
        CHECK(s->verify(slh_kat_sign_det_sig[j], slh_kat_sign_det_msg[j],
                        slh_kat_sign_det_msg_len[j], int_pk)
                  == CRYPTO_ERR_VERIFY, tag);
    }

    printf(fails ? "TEST_SLH_PURE_FAIL=%d\n" : "TEST_SLH_PURE_ALL_PASS\n",
           fails);
    return fails != 0;
}
