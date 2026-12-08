#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "crypto.h"
#include "slh_dsa.h"

static uint8_t sk[128], pk[64], pub_sig[49856], pure_sig[49856], raw_sig[49856];
int main(void) {
    const crypto_algorithm *a = crypto_get_alg("slh-dsa-sha2-256f");
    uint8_t seed[96], msg[3] = {97,98,99}, prefixed[5] = {0,0,97,98,99};
    unsigned i;
    int own, external, cross, prepended;
    if (!a) return 2;
    for (i = 0; i < sizeof seed; i++) seed[i] = (uint8_t)i;
    if (slh_keygen_internal(sk, pk, seed, seed+32, seed+64, &slh_dsa_sha2_256f)) return 3;
    if (a->sign.sign(pub_sig, msg, sizeof msg, sk)) return 4;
    if (slh_sign_internal(raw_sig, msg, sizeof msg, sk, NULL, &slh_dsa_sha2_256f) != sizeof raw_sig) return 5;
    if (slh_sign(pure_sig, msg, sizeof msg, NULL, 0, sk, NULL, &slh_dsa_sha2_256f) != sizeof pure_sig) return 6;
    own = a->sign.verify(pub_sig, msg, sizeof msg, pk);
    external = slh_verify(msg, sizeof msg, pure_sig, sizeof pure_sig, NULL, 0, pk, &slh_dsa_sha2_256f);
    cross = slh_verify(msg, sizeof msg, pub_sig, sizeof pub_sig, NULL, 0, pk, &slh_dsa_sha2_256f);
    prepended = a->sign.verify(pure_sig, prefixed, sizeof prefixed, pk);
    printf("public_equals_internal=%d public_equals_pure_empty_context=%d\n", memcmp(pub_sig,raw_sig,sizeof raw_sig)==0, memcmp(pub_sig,pure_sig,sizeof pure_sig)==0);
    printf("public_self_verify=%d pure_self_verify=%d pure_verify_public_signature=%d public_verify_pure_signature=%d\n", own, external, cross, a->sign.verify(pure_sig,msg,sizeof msg,pk));
    printf("public_verify_pure_signature_on_prefixed_message=%d\n", prepended);
    return !(memcmp(pub_sig,raw_sig,sizeof raw_sig)==0 && memcmp(pub_sig,pure_sig,sizeof pure_sig)!=0 && own==0 && external==1 && cross==0 && prepended==0);
}
