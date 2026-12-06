/* Official KAT check, SLH-DSA-SHA2-256f, against the extracted kernel.
 *
 * Vectors are NIST CAVP FIPS 205 sample files for SLH-DSA-SHA2-256f, restricted
 * to the *internal* (context-free) signature interface, which is the interface
 * crypto_slh256f_* exposes. The kernel object is linked directly; no CryptoLab
 * wrapper is involved here, so a kernel regression cannot be hidden by the
 * adapter.
 *
 * The randomized vector carries its rho (addrnd) explicitly, exactly as CAVP
 * defines it, so every check in this file is a known-answer comparison and none
 * depends on the OS RNG. The one RNG-dependent case, slh_keygen(), is driven by
 * a staged byte source so its result is still a known answer. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "slh_dsa.h"
#include "expected_test_vectors.h"

#define SLH_PK 64u
#define SLH_SK 128u
#define SLH_SIG 49856u
/* the sigVer group contains one deliberately over-long signature */
#define SLH_SIG_MAX 49920u

static uint8_t pk[SLH_PK], sk[SLH_SK], sk2[SLH_SK], pk2[SLH_PK];
static uint8_t sig[SLH_SIG_MAX];
static uint8_t pk_bad[SLH_PK];

#define CHECK(cond, tag) \
    do { \
        int check_ok_ = !!(cond); \
        printf("%s %s\n", check_ok_ ? "PASS" : "FAIL", tag); \
        if (!check_ok_) fails++; \
    } while (0)

/* staged random bit string: hands out `bytes` in order, refuses to overrun */
static struct { const uint8_t *bytes; size_t left; } rbg_state;

static int rbg_staged(uint8_t *x, size_t xlen) {
    if (xlen > rbg_state.left) return -1;
    memcpy(x, rbg_state.bytes, xlen);
    rbg_state.bytes += xlen;
    rbg_state.left -= xlen;
    return 0;
}

static int rbg_fails(uint8_t *x, size_t xlen) {
    (void) x;
    (void) xlen;
    return -1;
}

int main(void) {
    int fails = 0;
    unsigned i;
    const slh_param_t *prm = &slh_dsa_sha2_256f;

    /* --- the kernel describes the FIPS 205 parameter set we integrated --- */
    CHECK(slh_pk_sz(prm) == SLH_PK, "slh_pk_sz == 64");
    CHECK(slh_sk_sz(prm) == SLH_SK, "slh_sk_sz == 128");
    CHECK(slh_sig_sz(prm) == SLH_SIG, "slh_sig_sz == 49856");
    CHECK(strcmp(slh_alg_id(prm), "SLH-DSA-SHA2-256f") == 0, "slh_alg_id");

    /* --- keyGen: internal (seeded) and the public RBG path --- */
    for (i = 0; i < SLH_KAT_KEYGEN_COUNT; i++) {
        char tag[64];
        uint8_t seed[96];
        memcpy(seed, slh_kat_keygen_skseed[i], 32);
        memcpy(seed + 32, slh_kat_keygen_skprf[i], 32);
        memcpy(seed + 64, slh_kat_keygen_pkseed[i], 32);
        snprintf(tag, sizeof tag, "keygen tc%u sk", slh_kat_keygen_tc[i]);
        CHECK(slh_keygen_internal(sk, pk, seed, seed + 32, seed + 64, prm) == 0
              && memcmp(sk, slh_kat_keygen_sk[i], SLH_SK) == 0, tag);
        snprintf(tag, sizeof tag, "keygen tc%u pk", slh_kat_keygen_tc[i]);
        CHECK(memcmp(pk, slh_kat_keygen_pk[i], SLH_PK) == 0, tag);

        /* slh_keygen() draws SK.seed||SK.prf||PK.seed in one RBG call, so the
         * same staged bytes must yield the identical key pair. */
        rbg_state.bytes = seed;
        rbg_state.left = sizeof seed;
        snprintf(tag, sizeof tag, "keygen tc%u via rbg", slh_kat_keygen_tc[i]);
        CHECK(slh_keygen(sk2, pk2, rbg_staged, prm) == 0
              && memcmp(sk2, slh_kat_keygen_sk[i], SLH_SK) == 0
              && memcmp(pk2, slh_kat_keygen_pk[i], SLH_PK) == 0, tag);
    }

    /* --- sigGen, deterministic (addrnd == NULL) --- */
    for (i = 0; i < SLH_KAT_SIGN_DET_COUNT; i++) {
        char tag[64];
        snprintf(tag, sizeof tag, "sign-det tc%u", slh_kat_sign_det_tc[i]);
        memset(sig, 0, sizeof sig);
        CHECK(slh_sign_internal(sig, slh_kat_sign_det_msg[i],
                                slh_kat_sign_det_msg_len[i],
                                slh_kat_sign_det_sk[i], NULL, prm) == SLH_SIG
              && memcmp(sig, slh_kat_sign_det_sig[i], SLH_SIG) == 0, tag);
    }

    /* --- sigGen, randomized with the vector's rho --- */
    for (i = 0; i < SLH_KAT_SIGN_RND_COUNT; i++) {
        char tag[64];
        snprintf(tag, sizeof tag, "sign-rnd tc%u", slh_kat_sign_rnd_tc[i]);
        CHECK(slh_sign_internal(sig, slh_kat_sign_rnd_msg[i],
                                slh_kat_sign_rnd_msg_len[i],
                                slh_kat_sign_rnd_sk[i],
                                slh_kat_sign_rnd_addrnd[i], prm) == SLH_SIG
              && memcmp(sig, slh_kat_sign_rnd_sig[i], SLH_SIG) == 0, tag);
    }

    /* --- sigVer: one accepted, wrong lengths, a tampered signature --- */
    for (i = 0; i < SLH_KAT_VERIFY_COUNT; i++) {
        char tag[64];
        size_t msglen = slh_kat_verify_msg_len[i];
        size_t siglen = slh_kat_verify_sig_len[i];
        snprintf(tag, sizeof tag, "verify tc%u expect %d",
                 slh_kat_verify_tc[i], slh_kat_verify_pass[i]);
        CHECK(slh_verify_internal(slh_kat_verify_msg[i], msglen,
                                  slh_kat_verify_sig[i], siglen,
                                  slh_kat_verify_pk[i], prm)
                  == slh_kat_verify_pass[i],
              tag);
    }

    /* --- self-consistency around the vectors, incl. the empty message --- */
    {
        static const uint8_t empty[1] = {0};
        static const uint8_t zeros[SLH_SK] = {0};
        uint8_t seed[96];
        size_t written;
        CHECK(slh_keygen(sk, pk, rbg_fails, prm) == -1
              && memcmp(sk, zeros, SLH_SK) == 0, "keygen rbg failure zeroizes");

        memcpy(seed, slh_kat_keygen_skseed[0], 32);
        memcpy(seed + 32, slh_kat_keygen_skprf[0], 32);
        memcpy(seed + 64, slh_kat_keygen_pkseed[0], 32);
        CHECK(slh_keygen_internal(sk, pk, seed, seed + 32, seed + 64, prm) == 0,
              "self-consistency key generated");
        written = slh_sign_internal(sig, empty, 0, sk, NULL, prm);
        CHECK(written == SLH_SIG, "sign of an empty message");
        CHECK(slh_verify_internal(empty, 0, sig, SLH_SIG, pk, prm) == 1,
              "verify of an empty message");

        /* flipping any byte of a valid signature must be rejected */
        sig[0] ^= 1u;
        CHECK(slh_verify_internal(empty, 0, sig, SLH_SIG, pk, prm) == 0,
              "tampered first byte rejected");
        sig[0] ^= 1u;
        CHECK(slh_verify_internal(empty, 0, sig, SLH_SIG - 1, pk, prm) == 0,
              "short signature rejected");
        /* a different key must not verify this signature */
        memcpy(pk_bad, pk, SLH_PK);
        pk_bad[0] ^= 0x80u;
        CHECK(slh_verify_internal(empty, 0, sig, SLH_SIG, pk_bad, prm) == 0,
              "wrong public key rejected");
        CHECK(slh_verify_internal(empty, 0, sig, SLH_SIG, pk, prm) == 1,
              "round-trip with the untouched key");
    }

    printf(fails ? "KAT_SLHDSA_FAIL=%d\n" : "KAT_SLHDSA_ALL_PASS\n", fails);
    return fails != 0;
}
