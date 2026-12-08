#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "slh_dsa.h"
int crypto_slh256f_sign(uint8_t *, const uint8_t *, size_t, const uint8_t *);
int crypto_slh256f_verify(const uint8_t *, const uint8_t *, size_t, const uint8_t *);
int crypto_randombytes(uint8_t *p, size_t n) { (void)p; (void)n; return -1; }
int main(void) {
    uint8_t seed[96], sk[128], pk[64];
    uint8_t a[49856], b[49856];
    const uint8_t msg[] = {0x41,0x42,0x43};
    const uint8_t framed[] = {0,0,0x41,0x42,0x43};
    const slh_param_t *p = &slh_dsa_sha2_256f;
    for (size_t i=0;i<sizeof seed;i++) seed[i]=(uint8_t)i;
    if (slh_keygen_internal(sk,pk,seed,seed+32,seed+64,p)) return 2;
    int rc=crypto_slh256f_sign(a,msg,sizeof msg,sk);
    size_t n=slh_sign(b,msg,sizeof msg,NULL,0,sk,NULL,p);
    int own=crypto_slh256f_verify(a,msg,sizeof msg,pk);
    int pure=slh_verify(msg,sizeof msg,a,sizeof a,NULL,0,pk,p);
    int external=crypto_slh256f_verify(b,msg,sizeof msg,pk);
    int differ=memcmp(a,b,sizeof a)!=0;
    int prefixed=crypto_slh256f_sign(a,framed,sizeof framed,sk);
    int same=memcmp(a,b,sizeof a)==0;
    printf("adapter_rc=%d adapter_verify=%d pure_verify_adapter=%d adapter_verify_pure=%d pure_size=%zu raw_differs=%d framed_rc=%d framed_equals_pure=%d\n",rc,own,pure,external,n,differ,prefixed,same);
    return !(rc==0 && own==0 && pure==0 && external!=0 && n==49856 && differ && prefixed==0 && same);
}
