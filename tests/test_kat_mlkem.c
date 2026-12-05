/* Official KAT check, ML-KEM-1024, against the EXTRACTED kernel (derand API),
 * plus the official NIST ACVP v1.1.0.43 subset (25 kg + 25 enc + 10 dec).
 * The kernel object is linked directly; the RNG bridge is a stub because the
 * randomized APIs are never called here. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "mlkem_native.h"
#include "expected_test_vectors.h"
#include "acvp_vectors.h"

#define MK_PK MLKEM_PUBLICKEYBYTES(1024)
#define MK_SK MLKEM_SECRETKEYBYTES(1024)
#define MK_CT MLKEM_CIPHERTEXTBYTES(1024)
#define MK_SS MLKEM_BYTES

static unsigned char pk[MK_PK], sk[MK_SK], ct[MK_CT], ss[MK_SS];
static unsigned char coins64[2 * MLKEM_SYMBYTES];

/* derand-only KAT: randomized APIs are never called; stub satisfies the
 * kernel's external reference. */
int crypto_mlkem_randombytes(uint8_t *out, size_t n) {
    (void)out;
    (void)n;
    return -1;
}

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
    int fails = 0, rc, i;

    memcpy(coins64, test_vector_d, 32);
    memcpy(coins64 + 32, test_vector_z, 32);
    rc = mlkem_keypair_derand(pk, sk, coins64);
    CHECK(rc == 0, "mlkem keypair_derand rc");
    CHECK(memcmp(pk, test_vector_pk, MK_PK) == 0, "mlkem KAT pk");
    CHECK(memcmp(sk, test_vector_sk, MK_SK) == 0, "mlkem KAT sk");
    rc = mlkem_enc_derand(ct, ss, test_vector_pk, test_vector_m);
    CHECK(rc == 0, "mlkem enc_derand rc");
    CHECK(memcmp(ct, test_vector_ct, MK_CT) == 0, "mlkem KAT ct");
    CHECK(memcmp(ss, test_vector_ss, MK_SS) == 0, "mlkem KAT ss");

    /* ACVP keygen: d||z -> (ek, dk) */
    for (i = 51; i <= 75; i++) {
        const unsigned char *d, *z, *ek, *dk;
        char tag[64];
        switch (i) {
#define KG_CASE(n)                                   \
    case n:                                          \
        d = kg##n##_d; z = kg##n##_z;                \
        ek = kg##n##_ek; dk = kg##n##_dk;            \
        break
            KG_CASE(51); KG_CASE(52); KG_CASE(53); KG_CASE(54);
            KG_CASE(55); KG_CASE(56); KG_CASE(57); KG_CASE(58);
            KG_CASE(59); KG_CASE(60); KG_CASE(61); KG_CASE(62);
            KG_CASE(63); KG_CASE(64); KG_CASE(65); KG_CASE(66);
            KG_CASE(67); KG_CASE(68); KG_CASE(69); KG_CASE(70);
            KG_CASE(71); KG_CASE(72); KG_CASE(73); KG_CASE(74);
            KG_CASE(75);
#undef KG_CASE
            default:
                continue;
        }
        memcpy(coins64, d, 32);
        memcpy(coins64 + 32, z, 32);
        rc = mlkem_keypair_derand(pk, sk, coins64);
        sprintf(tag, "acvp kg%d rc", i);
        CHECK(rc == 0, tag);
        sprintf(tag, "acvp kg%d ek", i);
        CHECK(memcmp(pk, ek, MK_PK) == 0, tag);
        sprintf(tag, "acvp kg%d dk", i);
        CHECK(memcmp(sk, dk, MK_SK) == 0, tag);
    }

    /* ACVP encapsulation: (ek, m) -> (c, k) */
    for (i = 0; i < 25; i++) {
        const unsigned char *ek, *m, *c, *k;
        char tag[64];
        switch (i) {
#define EN_CASE(n)                                   \
    case n:                                          \
        ek = en##n##_ek; m = en##n##_m;              \
        c = en##n##_c; k = en##n##_k;                \
        break
            EN_CASE(0); EN_CASE(1); EN_CASE(2); EN_CASE(3); EN_CASE(4);
            EN_CASE(5); EN_CASE(6); EN_CASE(7); EN_CASE(8); EN_CASE(9);
            EN_CASE(10); EN_CASE(11); EN_CASE(12); EN_CASE(13); EN_CASE(14);
            EN_CASE(15); EN_CASE(16); EN_CASE(17); EN_CASE(18); EN_CASE(19);
            EN_CASE(20); EN_CASE(21); EN_CASE(22); EN_CASE(23); EN_CASE(24);
#undef EN_CASE
            default:
                continue;
        }
        rc = mlkem_enc_derand(ct, ss, ek, m);
        sprintf(tag, "acvp en%d rc", i);
        CHECK(rc == 0, tag);
        sprintf(tag, "acvp en%d c", i);
        CHECK(memcmp(ct, c, MK_CT) == 0, tag);
        sprintf(tag, "acvp en%d k", i);
        CHECK(memcmp(ss, k, MK_SS) == 0, tag);
    }

    /* ACVP decapsulation: (dk, c) -> k */
    for (i = 0; i < 10; i++) {
        const unsigned char *dk, *c, *k;
        char tag[64];
        switch (i) {
#define DE_CASE(n)                                   \
    case n:                                          \
        dk = de##n##_dk; c = de##n##_c; k = de##n##_k; \
        break
            DE_CASE(0); DE_CASE(1); DE_CASE(2); DE_CASE(3); DE_CASE(4);
            DE_CASE(5); DE_CASE(6); DE_CASE(7); DE_CASE(8); DE_CASE(9);
#undef DE_CASE
            default:
                continue;
        }
        rc = mlkem_dec(ss, c, dk);
        sprintf(tag, "acvp de%d rc", i);
        CHECK(rc == 0, tag);
        sprintf(tag, "acvp de%d k", i);
        CHECK(memcmp(ss, k, MK_SS) == 0, tag);
    }

    printf(fails ? "KAT_MLKEM_FAIL=%d\n" : "KAT_MLKEM_ALL_PASS\n", fails);
    return fails != 0;
}
