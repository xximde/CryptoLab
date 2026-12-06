/* RNG fault injection: under CRYPTO_TEST_RNG the test RNG can arm failures
 * (fail_next = the very next call, fail_after(k) = the k-th subsequent call)
 * and serve a constant-byte pattern stream. Every operation that consumes
 * randomness must report CRYPTO_ERR_RANDOM, must not leave key material
 * behind (zeroized outputs), and must recover cleanly on the next attempt.
 * Operations that consume no randomness (ML-KEM/ML-DSA verification and
 * decapsulation) must succeed even with an armed failure.
 *
 * The sntrup1277 section pins every reachable RNG call site (P2.1 approved
 * RNG-error-propagation kernel patch): keygen consumes exactly three calls
 * (Small_random inside the inv3 retry loop, Short_random, the final rho
 * fill), encaps exactly one (Short_random), decaps none. The retry-loop
 * call site is exercised on its second iteration with the pattern stream:
 * constant 0xAA words decode to the all-zero small polynomial g, which
 * crypto_core_inv3 always rejects (recip.c: out[p] = nonzero_mask(delta),
 * delta grows monotonically for an uninvertible input), so the loop is
 * provably on its second Small_random call when the armed fault fires.
 * A pattern stream must NEVER be used without an armed failure: an all-zero
 * g would retry forever.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "crypto.h"
#include "random.h"

static int fails;

/*
 * CHECK evaluates COND exactly once: the conditions carry side effects (an
 * RNG call consumes an injected fault), so a twice-expanded COND is wrong.
 */
#define CHECK(cond, tag) \
    do {\
        int check_ok_ = !!(cond);\
        printf("%s %s\n", check_ok_ ? "PASS" : "FAIL", tag);\
        if (!check_ok_) fails++;\
    } while (0)

#define ML1024_PK 1568
#define ML1024_SK 3168
#define ML1024_CT 1568
#define ML1024_SS 32
#define ML87_PK 2592
#define ML87_SK 4896
#define ML87_SIG 4627
#define SLH_PK 64
#define SLH_SK 128
#define SLH_SIG 49856
#define SN_PK 2067
#define SN_SK 3059
#define SN_CT 1847
#define SN_SS 32

static uint8_t pk[ML1024_PK], sk[ML1024_SK], ct[ML1024_CT], ss[ML1024_SS];
static uint8_t dpk[ML87_PK], dsk[ML87_SK], dsig[ML87_SIG], msg[256];
static uint8_t snpk[SN_PK], snsks[SN_SK], snct[SN_CT], snss[SN_SS];
static uint8_t spk[SLH_PK], ssk[SLH_SK], ssig[SLH_SIG], ssig2[SLH_SIG];

static int all_zero(const uint8_t *b, size_t n) {
    size_t i;
    for (i = 0; i < n; i++)
        if (b[i]) return 0;
    return 1;
}

int main(void) {
    const crypto_algorithm *mk = crypto_get_alg("kem_ml1024");
    const crypto_algorithm *md = crypto_get_alg("sign_ml87");
    const crypto_algorithm *sn = crypto_get_alg("kem_sntrup1277");
    const crypto_algorithm *sh = crypto_get_alg("slh-dsa-sha2-256f");
    const crypto_kem_ops *k;
    const crypto_sign_ops *s;
    int rc;
    int site;

    CHECK(mk != NULL && md != NULL && sn != NULL && sh != NULL,
          "registry: four algorithms");
    if (mk == NULL || md == NULL || sn == NULL || sh == NULL) return 1;
    k = &mk->kem;
    s = &md->sign;

    /* ---- ML-KEM-1024 ---- */
    /* Poison every output before a faulted call: an assertion on a buffer
     * that was never written would pass even if nothing were zeroized. */
    memset(pk, 0xFF, sizeof pk);
    memset(sk, 0xFF, sizeof sk);
    crypto_test_rng_fail_next();
    rc = k->keygen(pk, sk);
    CHECK(rc == CRYPTO_ERR_RANDOM, "ml1024 keygen RNG failure");
    CHECK(all_zero(pk, ML1024_PK) && all_zero(sk, ML1024_SK),
          "ml1024 failed keygen zeroizes");

    rc = k->keygen(pk, sk);
    CHECK(rc == CRYPTO_OK, "ml1024 keygen recovers");
    memset(ct, 0xFF, sizeof ct);
    memset(ss, 0xFF, sizeof ss);
    crypto_test_rng_fail_next();
    rc = k->encaps(ct, ss, pk);
    CHECK(rc == CRYPTO_ERR_RANDOM, "ml1024 encaps RNG failure");
    CHECK(all_zero(ct, ML1024_CT) && all_zero(ss, ML1024_SS),
          "ml1024 failed encaps zeroizes");
    rc = k->encaps(ct, ss, pk);
    CHECK(rc == CRYPTO_OK, "ml1024 encaps recovers");

    /* Decapsulation consumes no randomness: armed failure does not fire. */
    crypto_test_rng_fail_next();
    rc = k->decaps(ss, ct, sk);
    CHECK(rc == CRYPTO_OK, "ml1024 decaps needs no RNG");

    /* ---- ML-DSA-87 ---- */
    memset(dpk, 0xFF, sizeof dpk);
    memset(dsk, 0xFF, sizeof dsk);
    crypto_test_rng_fail_next();
    rc = s->keygen(dpk, dsk);
    CHECK(rc == CRYPTO_ERR_RANDOM, "ml87 keygen RNG failure");
    CHECK(all_zero(dpk, ML87_PK) && all_zero(dsk, ML87_SK),
          "ml87 failed keygen zeroizes");
    rc = s->keygen(dpk, dsk);
    CHECK(rc == CRYPTO_OK, "ml87 keygen recovers");

    memset(msg, 0x33, 128);
    memset(dsig, 0xFF, sizeof dsig);
    crypto_test_rng_fail_next();
    rc = s->sign(dsig, msg, 128, dsk);
    CHECK(rc == CRYPTO_ERR_RANDOM, "ml87 sign RNG failure");
    CHECK(all_zero(dsig, ML87_SIG), "ml87 failed sign zeroizes sig");
    rc = s->sign(dsig, msg, 128, dsk);
    CHECK(rc == CRYPTO_OK, "ml87 sign recovers");
    rc = s->verify(dsig, msg, 128, dpk);
    CHECK(rc == CRYPTO_OK, "ml87 verify valid after recovery");

    /* Verification consumes no randomness. */
    crypto_test_rng_fail_next();
    CHECK(s->verify(dsig, msg, 128, dpk) == CRYPTO_OK, "ml87 verify needs no RNG");
    dsig[0] ^= 1;
    CHECK(s->verify(dsig, msg, 128, dpk) == CRYPTO_ERR_VERIFY,
          "ml87 verify tampered with armed RNG");
    dsig[0] ^= 1;
    crypto_test_rng_clear_faults();

    /* ---- sntrup1277: RNG call-site enumeration (honest stream) ---- */
    crypto_test_rng_set_seed(0x51D7C0FFEEULL);
    rc = sn->kem.keygen(snpk, snsks);
    CHECK(rc == CRYPTO_OK, "sntrup keygen succeeds");
    CHECK(crypto_test_rng_count() == 3,
          "sntrup keygen consumes exactly 3 RNG calls");

    crypto_test_rng_set_seed(0x51D7C0FFEEULL);
    rc = sn->kem.encaps(snct, snss, snpk);
    CHECK(rc == CRYPTO_OK, "sntrup encaps succeeds");
    CHECK(crypto_test_rng_count() == 1,
          "sntrup encaps consumes exactly 1 RNG call");

    crypto_test_rng_set_seed(0x51D7C0FFEEULL);
    rc = sn->kem.decaps(snss, snct, snsks);
    CHECK(rc == CRYPTO_OK, "sntrup decaps succeeds");
    CHECK(crypto_test_rng_count() == 0,
          "sntrup decaps consumes no RNG call");

    /* Failure injected at every reachable keygen call site. */
    for (site = 1; site <= 3; site++) {
        char tag[96];
        memset(snpk, 0xFF, sizeof snpk);
        memset(snsks, 0xFF, sizeof snsks);
        crypto_test_rng_set_seed(0xB100DF00DULL);
        crypto_test_rng_fail_after((unsigned long long) site);
        rc = sn->kem.keygen(snpk, snsks);
        sprintf(tag, "sntrup keygen RNG failure at call site %d", site);
        CHECK(rc == CRYPTO_ERR_RANDOM, tag);
        sprintf(tag, "sntrup failed keygen (site %d) zeroizes pk+sk", site);
        CHECK(all_zero(snpk, SN_PK) && all_zero(snsks, SN_SK), tag);
        rc = sn->kem.keygen(snpk, snsks);
        sprintf(tag, "sntrup keygen recovers after site-%d failure", site);
        CHECK(rc == CRYPTO_OK, tag);
    }

    crypto_test_rng_set_seed(0xB100DF00DULL);
    memset(snct, 0xFF, sizeof snct);
    memset(snss, 0xFF, sizeof snss);
    crypto_test_rng_fail_next();
    rc = sn->kem.encaps(snct, snss, snpk);
    CHECK(rc == CRYPTO_ERR_RANDOM, "sntrup encaps RNG failure (Short_random)");
    CHECK(all_zero(snct, SN_CT) && all_zero(snss, SN_SS),
          "sntrup failed encaps zeroizes ct+ss");
    rc = sn->kem.encaps(snct, snss, snpk);
    CHECK(rc == CRYPTO_OK, "sntrup encaps recovers");
    rc = sn->kem.decaps(snss, snct, snsks);
    CHECK(rc == CRYPTO_OK, "sntrup roundtrip after RNG-failure recovery");

    /* Retry loop: 0xAA words -> all-zero g -> inv3 rejects -> the loop's
     * Small_random call site is hit again; the fault armed for the 2nd call
     * therefore fires INSIDE the loop (second iteration). */
    crypto_test_rng_set_pattern(0xAA);
    memset(snpk, 0xFF, sizeof snpk);
    memset(snsks, 0xFF, sizeof snsks);
    crypto_test_rng_fail_after(2);
    rc = sn->kem.keygen(snpk, snsks);
    CHECK(rc == CRYPTO_ERR_RANDOM,
          "sntrup keygen RNG failure inside retry loop (iteration 2)");
    CHECK(crypto_test_rng_count() == 2,
          "retry-loop failure stops at the 2nd RNG call");
    CHECK(all_zero(snpk, SN_PK) && all_zero(snsks, SN_SK),
          "retry-loop failure zeroizes pk+sk");

    /* ---- SLH-DSA-SHA2-256f: one RBG call, no randomness in sign/verify ---- *
     * The kernel draws SK.seed||SK.prf||PK.seed in a single rbg() call
     * (slh_dsa.c: rbg(sk, 3 * n)) and zeroizes sk itself on failure; the adapter
     * additionally clears pk. Signing is deterministic (addrnd == NULL), so an
     * armed fault must not disturb an already-generated key pair. */
    {
        const crypto_sign_ops *s2 = &sh->sign;
        memset(spk, 0xFF, sizeof spk);
        memset(ssk, 0xFF, sizeof ssk);
        crypto_test_rng_clear_faults();
        crypto_test_rng_set_seed(0x51D7C0DEULL);
        rc = s2->keygen(spk, ssk);
        CHECK(rc == CRYPTO_OK, "slh256f keygen succeeds");
        CHECK(crypto_test_rng_count() == 1,
              "slh256f keygen consumes exactly 1 RNG call");

        memset(spk, 0xFF, sizeof spk);
        memset(ssk, 0xFF, sizeof ssk);
        crypto_test_rng_fail_next();
        rc = s2->keygen(spk, ssk);
        CHECK(rc == CRYPTO_ERR_RANDOM, "slh256f keygen RNG failure");
        CHECK(all_zero(spk, SLH_PK) && all_zero(ssk, SLH_SK),
              "slh256f failed keygen zeroizes pk+sk");
        rc = s2->keygen(spk, ssk);
        CHECK(rc == CRYPTO_OK, "slh256f keygen recovers");

        /* crypto_test_rng_count() is cumulative since the last mode switch, so
         * each call-site assertion is armed from its own reset, exactly as the
         * sntrup section above does. Without the reset the keygen calls in this
         * block would be charged to sign and verify. */
        memset(msg, 0x77, 128);
        crypto_test_rng_set_seed(0x51D7C0DEULL);
        rc = s2->sign(ssig, msg, 128, ssk);
        CHECK(rc == CRYPTO_OK, "slh256f sign succeeds");
        CHECK(crypto_test_rng_count() == 0,
              "slh256f sign consumes no RNG call");
        crypto_test_rng_fail_next();
        rc = s2->sign(ssig2, msg, 128, ssk);
        CHECK(rc == CRYPTO_OK, "slh256f sign unaffected by armed RNG failure");
        CHECK(memcmp(ssig, ssig2, SLH_SIG) == 0, "slh256f sign deterministic");
        crypto_test_rng_set_seed(0x51D7C0DEULL);
        rc = s2->verify(ssig, msg, 128, spk);
        CHECK(rc == CRYPTO_OK, "slh256f verify succeeds");
        CHECK(crypto_test_rng_count() == 0,
              "slh256f verify consumes no RNG call");
        crypto_test_rng_fail_next();
        CHECK(s2->verify(ssig, msg, 128, spk) == CRYPTO_OK,
              "slh256f verify unaffected by armed RNG failure");
        crypto_test_rng_clear_faults();
    }

    printf(fails ? "TEST_RNG_FAIL=%d\n" : "TEST_RNG_FAIL_ALL_PASS\n", fails);
    return fails != 0;
}
