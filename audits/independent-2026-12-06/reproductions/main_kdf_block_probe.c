#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "crypto.h"

static unsigned checks, failures;
static void ck(int yes,const char *id,const char *what){checks++;if(!yes){failures++;printf("FAIL %s %s\n",id,what);}}
static void record(const char *id,unsigned testcase,const uint8_t *out,size_t len){printf("VALUE %s %u ",id,testcase);for(size_t i=0;i<len;i++)printf("%02x",out[i]);puts("");}
int main(void){
    uint8_t key[64],salt[256],msg[257],out[17000],second[17000],prk[64],decoded[16];
    char phc[512];
    size_t count=0;
    const crypto_algorithm *all=crypto_get_algorithms(&count);
    for(size_t i=0;i<sizeof key;i++)key[i]=(uint8_t)(i+1);
    for(size_t i=0;i<sizeof salt;i++)salt[i]=(uint8_t)(i+65);
    for(size_t i=0;i<sizeof msg;i++)msg[i]=(uint8_t)(i*29+7);
    for(size_t ai=0;ai<count;ai++){
        const crypto_algorithm *a=all+ai;
        if(a->type==CRYPTO_ALG_CIPHER && a->cipher.block_encrypt){
            for(unsigned j=0;j<17;j++){
                int rc=a->cipher.block_encrypt(out,msg+j,key);
                int dc=a->cipher.block_decrypt(decoded,out,key);
                ck(rc==0&&dc==0&&!memcmp(decoded,msg+j,16),a->name,"aes-roundtrip");
                record(a->name,j,out,16);
                memcpy(second,msg+j,16);
                rc=a->cipher.block_encrypt(second,second,key);
                ck(rc==0&&!memcmp(second,out,16),a->name,"aes-inplace");
                ck(a->cipher.block_encrypt(second+1,second,key)==CRYPTO_ERR_INVALID_ARG,a->name,"aes-partial-overlap");
            }
        }else if(a->type==CRYPTO_ALG_KDF && a->kdf.extract){
            size_t h=a->kdf.max_output_size/255;
            size_t lengths[]={1,h-1,h,h+1,2*h+1,a->kdf.max_output_size};
            for(unsigned j=0;j<6;j++){
                size_t n=lengths[j], secretlen=j?33:0, saltlen=j?17:0, infolen=j?19:0;
                int rc=a->kdf.derive(out,n,secretlen?msg:NULL,secretlen,saltlen?salt:NULL,saltlen,infolen?msg+64:NULL,infolen);
                int st=a->kdf.extract(prk,h,secretlen?msg:NULL,secretlen,saltlen?salt:NULL,saltlen);
                st|=a->kdf.expand(second,n,prk,h,infolen?msg+64:NULL,infolen);
                ck(rc==0&&st==0&&!memcmp(out,second,n),a->name,"hkdf-split");
                record(a->name,j,out,n);
            }
            ck(a->kdf.derive(out,a->kdf.max_output_size+1,msg,33,salt,17,msg+64,19)==CRYPTO_ERR_INVALID_ARG,a->name,"hkdf-over-limit");
            ck(a->kdf.derive(out,1,msg,33,salt,17,NULL,1)==CRYPTO_ERR_INVALID_ARG,a->name,"hkdf-null-info");
            ck(a->kdf.expand(out,1,prk,h-1,msg,1)==CRYPTO_ERR_INVALID_ARG,a->name,"hkdf-short-prk");
        }else if(a->type==CRYPTO_ALG_PBKDF){
            const unsigned memories[]={8,32,64,1024}, lanes[]={1,2,4,2}, iterations[]={1,2,3,2};
            for(unsigned j=0;j<4;j++){
                size_t plen=j?33:0, written=0;
                int rc=a->pbkdf.derive(out,32,plen?msg:NULL,plen,salt,16,iterations[j],memories[j],lanes[j]);
                ck(rc==0,a->name,"argon-derive");
                record(a->name,j,out,32);
                rc=a->pbkdf.encode(phc,sizeof phc,&written,plen?msg:NULL,plen,salt,16,iterations[j],memories[j],lanes[j]);
                ck(rc==0&&written==strlen(phc),a->name,"argon-encode");
                ck(a->pbkdf.verify_string(phc,plen?msg:NULL,plen,memories[j],iterations[j],lanes[j])==0,a->name,"argon-verify");
                printf("PHC %s %u %s\n",a->name,j,phc);
                ck(a->pbkdf.verify_string(phc,msg+1,33,memories[j],iterations[j],lanes[j])==CRYPTO_ERR_VERIFY,a->name,"argon-bad-password");
                ck(a->pbkdf.verify_string(phc,plen?msg:NULL,plen,memories[j]-1,iterations[j],lanes[j])==CRYPTO_ERR_INVALID_ARG,a->name,"argon-cost-cap");
            }
            ck(a->pbkdf.derive(out,32,msg,33,salt,16,1,8,2)==CRYPTO_ERR_INVALID_ARG,a->name,"argon-memory-lanes");
            ck(a->pbkdf.verify_string("$argon2id$v=19$m=999999999,t=1,p=1$AA$AA",msg,33,1024,4,4)!=0,a->name,"argon-untrusted-high-cost");
        }
    }
    printf("SUMMARY checks=%u failures=%u\n",checks,failures);
    return failures?1:0;
}
