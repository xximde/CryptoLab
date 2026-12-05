/* Official KAT check, ML-DSA-87, against the EXTRACTED kernel
 * (notrandombytes stream: xi/rnd = first 32 bytes of a fresh stream).
 * The kernel object is linked directly; the RNG bridge forwards to the
 * notrandombytes stream. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "mldsa_native.h"
#include "expected_test_vectors.h"
#include "notrandombytes.h"

#define MD_PK MLDSA_PUBLICKEYBYTES(87)
#define MD_SK MLDSA_SECRETKEYBYTES(87)
#define MD_SIG MLDSA_BYTES(87)

int crypto_mldsa_randombytes(uint8_t *out, size_t n) {
    return randombytes(out, n);
}

static unsigned char pk[MD_PK], sk[MD_SK], sig[MD_SIG];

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

int main(void) {
    int fails = 0, rc;

    randombytes_reset();
    rc = mld_keypair(pk, sk);
    CHECK(rc == 0, "mldsa keypair rc");
    CHECK(memcmp(pk, test_vector_pk, MD_PK) == 0, "mldsa KAT pk");
    CHECK(memcmp(sk, test_vector_sk, MD_SK) == 0, "mldsa KAT sk");

    randombytes_reset();
    rc = mld_signature(sig, (const uint8_t *)TEST_VECTOR_MSG,
                       TEST_VECTOR_MSG_LEN, (const uint8_t *)TEST_VECTOR_CTX,
                       TEST_VECTOR_CTX_LEN, test_vector_sk);
    CHECK(rc == 0, "mldsa sign rc");
    CHECK(memcmp(sig, test_vector_sig, MD_SIG) == 0, "mldsa KAT sig");

    randombytes_reset();
    rc = mld_verify(test_vector_sig, (const uint8_t *)TEST_VECTOR_MSG,
                    TEST_VECTOR_MSG_LEN, (const uint8_t *)TEST_VECTOR_CTX,
                    TEST_VECTOR_CTX_LEN, test_vector_pk);
    CHECK(rc == 0, "mldsa verify KAT sig rc");

    randombytes_reset();
    rc = mld_signature_extmu(sig, test_vector_mu, test_vector_sk);
    CHECK(rc == 0, "mldsa sign_extmu rc");
    CHECK(memcmp(sig, test_vector_sig_extmu, MD_SIG) == 0,
          "mldsa KAT sig_extmu");

    randombytes_reset();
    rc = mld_signature_pre_hash_shake256(
        sig, (const uint8_t *)TEST_VECTOR_MSG, TEST_VECTOR_MSG_LEN,
        (const uint8_t *)TEST_VECTOR_CTX, TEST_VECTOR_CTX_LEN, test_vector_rnd,
        test_vector_sk);
    CHECK(rc == 0, "mldsa sign_prehash rc");
    CHECK(memcmp(sig, test_vector_sig_pre_hash_shake256, MD_SIG) == 0,
          "mldsa KAT sig_pre_hash");

    printf(fails ? "KAT_MLDSA_FAIL=%d\n" : "KAT_MLDSA_ALL_PASS\n", fails);
    return fails != 0;
}
