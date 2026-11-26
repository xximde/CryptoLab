/* Public-API functional tests: registry lookup, descriptor validation,
 * KEM round-trips with implicit-rejection semantics, signature round-trips,
 * argument/overlap validation, output zeroization on failure.
 *
 * Runs in every build configuration (no test-RNG hooks needed). All three
 * algorithms of the fixed set are always registered.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "crypto.h"

static int fails;

#define CHECK(cond, tag)                                    \
    do {                                                    \
        printf("%s %s\n", (cond) ? "PASS" : "FAIL", tag);   \
        if (!(cond)) fails++;                               \
    } while (0)

#define ML1024_PK 1568
#define ML1024_SK 3168
#define ML1024_CT 1568
#define ML1024_SS 32
#define ML87_PK 2592
#define ML87_SK 4896
#define ML87_SIG 4627
#define SN_PK 2067
#define SN_SK 3059
#define SN_CT 1847
#define SN_SS 32

static uint8_t pk[ML1024_PK], sk[ML1024_SK], ct[ML1024_CT],
    ss1[ML1024_SS], ss2[ML1024_SS], ss3[ML1024_SS];
static uint8_t pk2[ML1024_PK], sk2[ML1024_SK], ct2[ML1024_CT];
static uint8_t dpk[ML87_PK], dsk[ML87_SK], dsig[ML87_SIG], dsig2[ML87_SIG],
    dpk2[ML87_PK], dsk2[ML87_SK], msg[1024];
/* Keep the test binary's stack flat: large buffers must live in .bss. */
static uint8_t sn_pk[SN_PK], sn_sk[SN_SK], sn_ct[SN_CT],
    sn_ss1[SN_SS], sn_ss2[SN_SS], sn_ss3[SN_SS], sn_ct2[SN_CT];
/* Adjacency-test arenas: buffers that touch but do not overlap must be
 * accepted (spans_overlap boundary behavior). */
static uint8_t ml_adj[ML1024_PK + ML1024_CT + ML1024_SS];
static uint8_t ml_adj_ks[ML1024_PK + ML1024_SK];
static uint8_t sn_adj[SN_PK + SN_CT + SN_SS];
static uint8_t sn_adj_ks[SN_PK + SN_SK];

static void registry_tests(void) {
    const crypto_algorithm *algs = NULL, *a;
    size_t count = 0, i;

    algs = crypto_get_algorithms(&count);
    CHECK(algs != NULL, "get_algorithms non-NULL");
    CHECK(count == 3, "registry count 3");
    CHECK(crypto_get_algorithms(NULL) != NULL, "get_algorithms NULL count");

    CHECK(crypto_get_alg("kem_ml1024") != NULL, "lookup kem_ml1024");
    CHECK(crypto_get_alg("sign_ml87") != NULL, "lookup sign_ml87");
    CHECK(crypto_get_alg("kem_sntrup1277") != NULL, "lookup kem_sntrup1277");
    CHECK(crypto_get_alg("kem_ml768") == NULL, "unknown algorithm");
    CHECK(crypto_get_alg("") == NULL, "empty name");
    CHECK(crypto_get_alg(NULL) == NULL, "NULL name");

    for (i = 0; i < count; i++) {
        a = &algs[i];
        CHECK(a->name != NULL && a->name[0] != '\0', "registry name non-empty");
        CHECK(a->type == CRYPTO_ALG_KEM || a->type == CRYPTO_ALG_SIGN,
              "registry type valid");
        CHECK(a->public_key_size > 0 && a->secret_key_size > 0,
              "registry key sizes nonzero");
        if (a->type == CRYPTO_ALG_KEM) {
            CHECK(a->kem.ciphertext_size > 0 && a->kem.shared_secret_size > 0 &&
                  a->kem.keygen && a->kem.encaps && a->kem.decaps,
                  "registry kem descriptor complete");
        } else {
            CHECK(a->sign.signature_size > 0 &&
                  a->sign.keygen && a->sign.sign && a->sign.verify,
                  "registry sign descriptor complete");
        }
        CHECK(crypto_get_alg(a->name) == a, "registry entry self-consistent");
    }
}

static void mlkem_tests(void) {
    const crypto_algorithm *a = crypto_get_alg("kem_ml1024");
    const crypto_kem_ops *k;
    int rc, t;

    CHECK(a != NULL, "ml1024 present");
    if (a == NULL) return;
    k = &a->kem;
    CHECK(a->public_key_size == ML1024_PK, "ml1024 pk size");
    CHECK(a->secret_key_size == ML1024_SK, "ml1024 sk size");
    CHECK(k->ciphertext_size == ML1024_CT, "ml1024 ct size");
    CHECK(k->shared_secret_size == ML1024_SS, "ml1024 ss size");

    rc = k->keygen(pk, sk);
    CHECK(rc == CRYPTO_OK, "ml1024 keygen");
    rc = k->keygen(pk2, sk2);
    CHECK(rc == CRYPTO_OK, "ml1024 keygen second");
    CHECK(memcmp(pk, pk2, ML1024_PK) != 0, "ml1024 keygen independent");

    rc = k->encaps(ct, ss1, pk);
    CHECK(rc == CRYPTO_OK, "ml1024 encaps");
    rc = k->decaps(ss2, ct, sk);
    CHECK(rc == CRYPTO_OK, "ml1024 decaps");
    CHECK(memcmp(ss1, ss2, ML1024_SS) == 0, "ml1024 round-trip");
    rc = k->decaps(ss3, ct, sk);
    CHECK(rc == CRYPTO_OK, "ml1024 decaps repeat");
    CHECK(memcmp(ss1, ss3, ML1024_SS) == 0, "ml1024 decaps deterministic");

    ct[0] ^= 1;
    rc = k->decaps(ss2, ct, sk);
    CHECK(rc == CRYPTO_OK, "ml1024 tampered decaps: no validity oracle");
    CHECK(memcmp(ss1, ss2, ML1024_SS) != 0, "ml1024 tampered ss differs");
    rc = k->decaps(ss3, ct, sk);
    CHECK(rc == CRYPTO_OK, "ml1024 tampered decaps repeat");
    CHECK(memcmp(ss2, ss3, ML1024_SS) == 0,
          "ml1024 implicit rejection deterministic");
    ct[0] ^= 1;

    /* Arbitrarily corrupted ciphertexts: always CRYPTO_OK, never a verify
     * failure; rejected secrets are pseudorandom. */
    for (t = 0; t < 8; t++) {
        memset(ct2, (int)(0xA0 + t), sizeof ct2);
        rc = k->decaps(ss2, ct2, sk);
        CHECK(rc == CRYPTO_OK, "ml1024 random ct decaps OK");
        CHECK(memcmp(ss1, ss2, ML1024_SS) != 0, "ml1024 random ct ss differs");
    }

    /* Malformed public key (coefficient encodings out of range): kernel
     * rejects it; encaps must fail without leaving key material behind. */
    memcpy(pk2, pk, ML1024_PK);
    memset(pk2, 0xFF, 16);
    memset(ss1, 0x77, ML1024_SS);
    memset(ct2, 0x77, ML1024_CT);
    rc = k->encaps(ct2, ss1, pk2);
    CHECK(rc == CRYPTO_ERR_INTERNAL, "ml1024 malformed pk rejected");
    {
        int i;
        int zeroed = 1;
        for (i = 0; i < ML1024_CT; i++)
            if (ct2[i]) { zeroed = 0; break; }
        for (i = 0; i < ML1024_SS; i++)
            if (ss1[i]) { zeroed = 0; break; }
        CHECK(zeroed, "ml1024 failed encaps zeroizes outputs");
    }

    CHECK(k->keygen(NULL, sk) == CRYPTO_ERR_INVALID_ARG, "ml1024 keygen NULL pk");
    CHECK(k->keygen(pk, NULL) == CRYPTO_ERR_INVALID_ARG, "ml1024 keygen NULL sk");
    CHECK(k->encaps(NULL, ss1, pk) == CRYPTO_ERR_INVALID_ARG, "ml1024 encaps NULL ct");
    CHECK(k->encaps(ct, NULL, pk) == CRYPTO_ERR_INVALID_ARG, "ml1024 encaps NULL ss");
    CHECK(k->encaps(ct, ss1, NULL) == CRYPTO_ERR_INVALID_ARG, "ml1024 encaps NULL pk");
    CHECK(k->decaps(NULL, ct, sk) == CRYPTO_ERR_INVALID_ARG, "ml1024 decaps NULL ss");
    CHECK(k->decaps(ss1, NULL, sk) == CRYPTO_ERR_INVALID_ARG, "ml1024 decaps NULL ct");
    CHECK(k->decaps(ss1, ct, NULL) == CRYPTO_ERR_INVALID_ARG, "ml1024 decaps NULL sk");

    CHECK(k->keygen(pk, pk) == CRYPTO_ERR_INVALID_ARG, "ml1024 keygen overlap");
    CHECK(k->encaps(ct, ct, pk) == CRYPTO_ERR_INVALID_ARG, "ml1024 encaps ct/ss overlap");
    CHECK(k->encaps(ct, ct + 4, pk) == CRYPTO_ERR_INVALID_ARG,
          "ml1024 encaps partial overlap");
    CHECK(k->decaps(ss1, ss1, sk) == CRYPTO_ERR_INVALID_ARG,
          "ml1024 decaps ss/ct overlap");
    /* crypto.h: encaps ct/ss must not overlap pk either; decaps ss must not
     * overlap sk. */
    CHECK(k->encaps(ct, ss1, ct) == CRYPTO_ERR_INVALID_ARG,
          "ml1024 encaps pk overlaps ct");
    CHECK(k->encaps(ct, ss1, (const uint8_t *)ss1) == CRYPTO_ERR_INVALID_ARG,
          "ml1024 encaps pk overlaps ss");
    CHECK(k->decaps(ss1, ct, ss1) == CRYPTO_ERR_INVALID_ARG,
          "ml1024 decaps sk overlaps ss");
    /* Adjacent, non-overlapping buffers are legal (boundary of the span
     * check; the operations run for real on the adjacent layout). */
    CHECK(k->keygen(ml_adj_ks, ml_adj_ks + ML1024_PK) == CRYPTO_OK,
          "ml1024 keygen adjacent pk/sk");
    CHECK(k->encaps(ml_adj + ML1024_PK, ml_adj + ML1024_PK + ML1024_CT,
                    ml_adj_ks) == CRYPTO_OK,
          "ml1024 encaps adjacent ct/ss vs pk");
    CHECK(k->decaps(ml_adj + ML1024_PK + ML1024_CT, ml_adj + ML1024_PK,
                    ml_adj_ks + ML1024_PK) == CRYPTO_OK,
          "ml1024 decaps adjacent ss vs ct");
    CHECK(k->decaps(ss1, ct, sk) == CRYPTO_OK, "ml1024 works after arg rejects");
}

static void mldsa_tests(void) {
    const crypto_algorithm *a = crypto_get_alg("sign_ml87");
    const crypto_sign_ops *s;
    static const size_t lens[] = {0, 1, 2, 7, 64, 255, 1000, 1024};
    int rc, i, j, t;

    CHECK(a != NULL, "ml87 present");
    if (a == NULL) return;
    s = &a->sign;
    CHECK(a->public_key_size == ML87_PK, "ml87 pk size");
    CHECK(a->secret_key_size == ML87_SK, "ml87 sk size");
    CHECK(s->signature_size == ML87_SIG, "ml87 sig size");

    rc = s->keygen(dpk, dsk);
    CHECK(rc == CRYPTO_OK, "ml87 keygen");
    rc = s->keygen(dpk2, dsk2);
    CHECK(rc == CRYPTO_OK, "ml87 keygen second");
    CHECK(memcmp(dpk, dpk2, ML87_PK) != 0, "ml87 keygen independent");

    /* Empty message: msg == NULL with msglen == 0 is the documented form. */
    rc = s->sign(dsig, NULL, 0, dsk);
    CHECK(rc == CRYPTO_OK, "ml87 sign empty msg NULL");
    rc = s->verify(dsig, NULL, 0, dpk);
    CHECK(rc == CRYPTO_OK, "ml87 verify empty msg NULL");
    rc = s->sign(dsig2, msg, 0, dsk);
    CHECK(rc == CRYPTO_OK, "ml87 sign empty msg pointer");
    rc = s->verify(dsig2, msg, 0, dpk);
    CHECK(rc == CRYPTO_OK, "ml87 verify empty msg pointer");
    /* Cross-verify each signature with the other message form: signatures
     * are randomized, so byte equality is not expected here. */
    CHECK(s->verify(dsig, msg, 0, dpk) == CRYPTO_OK,
          "ml87 cross-verify NULL-form sig with pointer form");
    CHECK(s->verify(dsig2, NULL, 0, dpk) == CRYPTO_OK,
          "ml87 cross-verify pointer-form sig with NULL form");

    /* Non-empty message round-trip and tampering. */
    memset(msg, 0x5A, 100);
    rc = s->sign(dsig, msg, 100, dsk);
    CHECK(rc == CRYPTO_OK, "ml87 sign");
    rc = s->verify(dsig, msg, 100, dpk);
    CHECK(rc == CRYPTO_OK, "ml87 verify");
    dsig[0] ^= 1;
    CHECK(s->verify(dsig, msg, 100, dpk) == CRYPTO_ERR_VERIFY,
          "ml87 corrupted sig rejected");
    dsig[0] ^= 1;
    dsig[ML87_SIG - 1] ^= 0x80;
    CHECK(s->verify(dsig, msg, 100, dpk) == CRYPTO_ERR_VERIFY,
          "ml87 corrupted sig tail rejected");
    dsig[ML87_SIG - 1] ^= 0x80;
    CHECK(s->verify(dsig, msg, 101, dpk) == CRYPTO_ERR_VERIFY,
          "ml87 wrong msg length rejected");
    msg[0] ^= 1;
    CHECK(s->verify(dsig, msg, 100, dpk) == CRYPTO_ERR_VERIFY,
          "ml87 corrupted msg rejected");
    msg[0] ^= 1;
    CHECK(s->verify(dsig, msg, 100, dpk2) == CRYPTO_ERR_VERIFY,
          "ml87 wrong pk rejected");

    /* All-zero signature: deterministic verification failure. */
    memset(dsig2, 0, ML87_SIG);
    CHECK(s->verify(dsig2, msg, 100, dpk) == CRYPTO_ERR_VERIFY,
          "ml87 zero sig rejected");

    /* NULL / overlap argument validation. */
    CHECK(s->sign(NULL, msg, 100, dsk) == CRYPTO_ERR_INVALID_ARG, "ml87 sign NULL sig");
    CHECK(s->sign(dsig, NULL, 100, dsk) == CRYPTO_ERR_INVALID_ARG, "ml87 sign NULL msg");
    CHECK(s->sign(dsig, msg, 100, NULL) == CRYPTO_ERR_INVALID_ARG, "ml87 sign NULL sk");
    CHECK(s->verify(NULL, msg, 100, dpk) == CRYPTO_ERR_INVALID_ARG, "ml87 verify NULL sig");
    CHECK(s->verify(dsig, NULL, 100, dpk) == CRYPTO_ERR_INVALID_ARG, "ml87 verify NULL msg");
    CHECK(s->verify(dsig, msg, 100, NULL) == CRYPTO_ERR_INVALID_ARG, "ml87 verify NULL pk");
    CHECK(s->sign(dsig, dsig, 100, dsk) == CRYPTO_ERR_INVALID_ARG,
          "ml87 sign sig/msg overlap");
    CHECK(s->sign(dsig, msg, 100, dsk) == CRYPTO_OK, "ml87 works after arg rejects");

    /* Failed signing (cannot be triggered without RNG faults) is covered in
     * test_rng_fail; zeroization on success path is structural. */

    /* Many messages: sign+verify with different lengths and sk/pk pairs. */
    for (i = 0; i < (int)(sizeof lens / sizeof lens[0]); i++) {
        for (j = 0; j < (int)lens[i] && j < 1024; j++)
            msg[j] = (uint8_t)(i * 31 + j * 7 + 3);
        rc = s->sign(dsig, msg, lens[i], i % 2 ? dsk2 : dsk);
        CHECK(rc == CRYPTO_OK, "ml87 multi sign");
        rc = s->verify(dsig, msg, lens[i], i % 2 ? dpk2 : dpk);
        CHECK(rc == CRYPTO_OK, "ml87 multi verify");
        for (t = 0; t < 4; t++) {
            dsig[(i * 7 + t * 997) % ML87_SIG] ^= 1;
            CHECK(s->verify(dsig, msg, lens[i], i % 2 ? dpk2 : dpk) ==
                    CRYPTO_ERR_VERIFY, "ml87 multi tampered verify");
            dsig[(i * 7 + t * 997) % ML87_SIG] ^= 1;
        }
    }
}

static void sntrup_tests(void) {
    const crypto_algorithm *a = crypto_get_alg("kem_sntrup1277");
    const crypto_kem_ops *k;
    int rc, t;

    CHECK(a != NULL, "sntrup present");
    if (a == NULL) return;
    k = &a->kem;
    CHECK(a->public_key_size == SN_PK, "sntrup pk size");
    CHECK(a->secret_key_size == SN_SK, "sntrup sk size");
    CHECK(k->ciphertext_size == SN_CT, "sntrup ct size");
    CHECK(k->shared_secret_size == SN_SS, "sntrup ss size");

    rc = k->keygen(sn_pk, sn_sk);
    CHECK(rc == CRYPTO_OK, "sntrup keygen");
    rc = k->encaps(sn_ct, sn_ss1, sn_pk);
    CHECK(rc == CRYPTO_OK, "sntrup encaps");
    rc = k->decaps(sn_ss2, sn_ct, sn_sk);
    CHECK(rc == CRYPTO_OK, "sntrup decaps");
    CHECK(memcmp(sn_ss1, sn_ss2, SN_SS) == 0, "sntrup round-trip");

    sn_ct[0] ^= 1;
    rc = k->decaps(sn_ss2, sn_ct, sn_sk);
    CHECK(rc == CRYPTO_OK, "sntrup tampered decaps: no validity oracle");
    CHECK(memcmp(sn_ss1, sn_ss2, SN_SS) != 0, "sntrup tampered ss differs");
    rc = k->decaps(sn_ss3, sn_ct, sn_sk);
    CHECK(rc == CRYPTO_OK, "sntrup tampered decaps repeat");
    CHECK(memcmp(sn_ss2, sn_ss3, SN_SS) == 0, "sntrup implicit rejection deterministic");
    sn_ct[0] ^= 1;

    for (t = 0; t < 4; t++) {
        memset(sn_ct2, (int)(0x30 + t), sizeof sn_ct2);
        rc = k->decaps(sn_ss2, sn_ct2, sn_sk);
        CHECK(rc == CRYPTO_OK, "sntrup random ct decaps OK");
        CHECK(memcmp(sn_ss1, sn_ss2, SN_SS) != 0, "sntrup random ct ss differs");
    }

    CHECK(k->keygen(NULL, sn_sk) == CRYPTO_ERR_INVALID_ARG, "sntrup keygen NULL pk");
    CHECK(k->keygen(sn_pk, NULL) == CRYPTO_ERR_INVALID_ARG, "sntrup keygen NULL sk");
    CHECK(k->encaps(NULL, sn_ss1, sn_pk) == CRYPTO_ERR_INVALID_ARG, "sntrup encaps NULL ct");
    CHECK(k->encaps(sn_ct, NULL, sn_pk) == CRYPTO_ERR_INVALID_ARG, "sntrup encaps NULL ss");
    CHECK(k->encaps(sn_ct, sn_ss1, NULL) == CRYPTO_ERR_INVALID_ARG, "sntrup encaps NULL pk");
    CHECK(k->decaps(NULL, sn_ct, sn_sk) == CRYPTO_ERR_INVALID_ARG, "sntrup decaps NULL ss");
    CHECK(k->decaps(sn_ss1, NULL, sn_sk) == CRYPTO_ERR_INVALID_ARG, "sntrup decaps NULL ct");
    CHECK(k->decaps(sn_ss1, sn_ct, NULL) == CRYPTO_ERR_INVALID_ARG, "sntrup decaps NULL sk");
    CHECK(k->keygen(sn_pk, sn_pk) == CRYPTO_ERR_INVALID_ARG, "sntrup keygen overlap");
    /* crypto.h: encaps ct/ss must not overlap pk either; decaps ss must not
     * overlap sk. */
    CHECK(k->encaps(sn_ct, sn_ss1, sn_ct) == CRYPTO_ERR_INVALID_ARG,
          "sntrup encaps pk overlaps ct");
    CHECK(k->encaps(sn_ct, sn_ss1, (const uint8_t *)sn_ss1) ==
            CRYPTO_ERR_INVALID_ARG, "sntrup encaps pk overlaps ss");
    CHECK(k->decaps(sn_ss1, sn_ct, sn_ss1) == CRYPTO_ERR_INVALID_ARG,
          "sntrup decaps sk overlaps ss");
    /* Adjacent, non-overlapping buffers are legal. */
    CHECK(k->keygen(sn_adj_ks, sn_adj_ks + SN_PK) == CRYPTO_OK,
          "sntrup keygen adjacent pk/sk");
    CHECK(k->encaps(sn_adj + SN_PK, sn_adj + SN_PK + SN_CT, sn_adj_ks) ==
            CRYPTO_OK, "sntrup encaps adjacent ct/ss vs pk");
    CHECK(k->decaps(sn_adj + SN_PK + SN_CT, sn_adj + SN_PK,
                    sn_adj_ks + SN_PK) == CRYPTO_OK,
          "sntrup decaps adjacent ss vs ct");
    CHECK(k->decaps(sn_ss1, sn_ct, sn_sk) == CRYPTO_OK,
          "sntrup works after arg rejects");
}

int main(void) {
    registry_tests();
    mlkem_tests();
    mldsa_tests();
    sntrup_tests();
    printf(fails ? "TEST_CRYPTO_FAIL=%d\n" : "TEST_CRYPTO_ALL_PASS\n", fails);
    return fails != 0;
}
