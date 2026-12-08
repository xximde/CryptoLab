#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "crypto.h"
static int refuse;
static unsigned attempts;
void *__real_malloc(size_t);
void *__wrap_malloc(size_t n){if(refuse){attempts++;return NULL;}return __real_malloc(n);}
int main(void){
    const crypto_algorithm *a=crypto_get_alg("argon2id");
    uint8_t out[64],password[8]={1,2,3,4,5,6,7,8},salt[16]={0};
    memset(out,0xA5,sizeof out);
    refuse=1;
    int rc=a->pbkdf.derive(out,32,password,sizeof password,salt,sizeof salt,1,32,1);
    refuse=0;
    unsigned changed=0,zero=0,tail=0;
    for(size_t i=0;i<32;i++){changed+=out[i]!=0xA5;zero+=out[i]==0;}
    for(size_t i=32;i<sizeof out;i++)tail+=out[i]!=0xA5;
    printf("argon2id injected_oom rc=%d malloc_attempts=%u changed=%u zero=%u tail_changed=%u\n",rc,attempts,changed,zero,tail);
    int recovery=a->pbkdf.derive(out,32,password,sizeof password,salt,sizeof salt,1,32,1);
    printf("argon2id recovery rc=%d\n",recovery);
    return !(rc==CRYPTO_ERR_MEMORY&&attempts>0&&recovery==0&&tail==0);
}
