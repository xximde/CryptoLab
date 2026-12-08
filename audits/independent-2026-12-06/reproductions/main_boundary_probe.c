#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "crypto.h"

static unsigned checks, failures;
static void check(int yes,const char *id,const char *what,size_t n){checks++;if(!yes){failures++;printf("FAIL %s %s n=%zu\n",id,what,n);}}
static void record(const char *id,size_t n,const uint8_t *out,size_t len){printf("VALUE %s %zu ",id,n);for(size_t i=0;i<len;i++)printf("%02x",out[i]);puts("");}
static int zeros(const uint8_t *p,size_t n){for(size_t i=0;i<n;i++)if(p[i])return 0;return 1;}
int main(void){
    size_t count=0;
    const crypto_algorithm *all=crypto_get_algorithms(&count);
    const size_t sizes[]={0,1,15,16,17,31,32,33,55,56,63,64,65,71,72,103,104,111,112,127,128,129,135,136,143,144,167,168,169,255,256,1023,1024,1025,8191,8192,8193};
    uint8_t msg[8257], key[64], nonce[32], first[9000], second[9000], tag[64], decoded[8257];
    _Alignas(64) uint8_t ctx[4096];
    for(size_t i=0;i<sizeof msg;i++)msg[i]=(uint8_t)(i*29+7);
    for(size_t i=0;i<sizeof key;i++)key[i]=(uint8_t)(i+1);
    for(size_t i=0;i<sizeof nonce;i++)nonce[i]=(uint8_t)(i+65);
    for(size_t ai=0;ai<count;ai++){
        const crypto_algorithm *a=all+ai;
        for(size_t ni=0;ni<sizeof sizes/sizeof sizes[0];ni++){
            size_t n=sizes[ni], outlen=0;
            int rc=0, st=0;
            const uint8_t *input=n?msg:NULL;
            memset(first,0xA5,sizeof first);memset(second,0xA5,sizeof second);
            if(a->type==CRYPTO_ALG_HASH){
                outlen=a->hash.digest_size;
                rc=a->hash.hash(first,outlen,input,n);
                st=a->hash.ctx_init(ctx);
                for(size_t at=0;at<n;){size_t k=n-at<37?n-at:37;st|=a->hash.ctx_update(ctx,msg+at,k);at+=k;}
                st|=a->hash.ctx_finalize(ctx,second,outlen);
                check(rc==0&&st==0&&!memcmp(first,second,outlen),a->name,"hash_chunked",n);
                check(a->hash.ctx_update(ctx,msg,1)==CRYPTO_ERR_CONTEXT,a->name,"hash_update_after_final",n);
                check(a->hash.ctx_reset(ctx)==0,a->name,"hash_reset",n);
                a->hash.ctx_clear(ctx);
                check(zeros(ctx,a->hash.context_size),a->name,"hash_clear",n);
                record(a->name,n,first,outlen);
            }else if(a->type==CRYPTO_ALG_XOF){
                outlen=337;
                rc=a->xof.xof(first,outlen,input,n);
                st=a->xof.ctx_init(ctx);
                for(size_t at=0;at<n;){size_t k=n-at<37?n-at:37;st|=a->xof.absorb(ctx,msg+at,k);at+=k;}
                st|=a->xof.squeeze(ctx,second,13);st|=a->xof.squeeze(ctx,second+13,155);st|=a->xof.squeeze(ctx,second+168,169);
                check(rc==0&&st==0&&!memcmp(first,second,outlen),a->name,"xof_split",n);
                check(a->xof.absorb(ctx,msg,1)==CRYPTO_ERR_CONTEXT,a->name,"xof_absorb_after_squeeze",n);
                check(a->xof.ctx_reset(ctx)==0,a->name,"xof_reset",n);
                a->xof.ctx_clear(ctx);
                check(zeros(ctx,a->xof.context_size),a->name,"xof_clear",n);
                record(a->name,n,first,outlen);
            }else if(a->type==CRYPTO_ALG_MAC){
                outlen=a->mac.tag_size;
                rc=a->mac.generate(first,outlen,key,a->mac.key_size,NULL,0,input,n);
                check(rc==0&&a->mac.verify(first,outlen,key,a->mac.key_size,NULL,0,input,n)==0,a->name,"mac_verify",n);
                first[outlen-1]^=1;
                check(a->mac.verify(first,outlen,key,a->mac.key_size,NULL,0,input,n)==CRYPTO_ERR_VERIFY,a->name,"mac_tamper",n);
                first[outlen-1]^=1;
                if(a->mac.ctx_init){
                    st=a->mac.ctx_init(ctx,key,a->mac.key_size,NULL,0);
                    for(size_t at=0;at<n;){size_t k=n-at<37?n-at:37;st|=a->mac.ctx_update(ctx,msg+at,k);at+=k;}
                    st|=a->mac.ctx_generate(ctx,second,outlen);
                    check(st==0&&!memcmp(first,second,outlen),a->name,"mac_chunked",n);
                    a->mac.ctx_clear(ctx);
                    check(zeros(ctx,a->mac.context_size),a->name,"mac_clear",n);
                }
                record(a->name,n,first,outlen);
            }else if(a->type==CRYPTO_ALG_FAST_HASH){
                outlen=a->fast_hash.output_size;
                rc=a->fast_hash.hash(first,outlen,input,n);
                check(rc==0,a->name,"fast_hash",n);
                if(a->fast_hash.ctx_init){
                    st=a->fast_hash.ctx_init(ctx);
                    for(size_t at=0;at<n;){size_t k=n-at<37?n-at:37;st|=a->fast_hash.ctx_update(ctx,msg+at,k);at+=k;}
                    st|=a->fast_hash.ctx_finalize(ctx,second,outlen);
                    check(st==0&&!memcmp(first,second,outlen),a->name,"fast_chunked",n);
                    a->fast_hash.ctx_clear(ctx);
                    check(zeros(ctx,a->fast_hash.context_size),a->name,"fast_clear",n);
                }
            }else if(a->type==CRYPTO_ALG_CHECKSUM){
                outlen=a->checksum.output_size;
                rc=a->checksum.checksum(first,outlen,input,n);
                st=a->checksum.ctx_init(ctx);
                for(size_t at=0;at<n;){size_t k=n-at<37?n-at:37;st|=a->checksum.ctx_update(ctx,msg+at,k);at+=k;}
                st|=a->checksum.ctx_finalize(ctx,second,outlen);
                check(rc==0&&st==0&&!memcmp(first,second,outlen),a->name,"crc_chunked",n);
                a->checksum.ctx_clear(ctx);
                check(zeros(ctx,a->checksum.context_size),a->name,"crc_clear",n);
                record(a->name,n,first,outlen);
            }else if(a->type==CRYPTO_ALG_AEAD){
                size_t written=0, got=0;
                rc=a->aead.encrypt_combined(first,sizeof first,&written,input,n,nonce,a->aead.nonce_size,msg,17,key,a->aead.key_size);
                st=a->aead.decrypt_combined(decoded,sizeof decoded,&got,first,written,nonce,a->aead.nonce_size,msg,17,key,a->aead.key_size);
                check(rc==0&&st==0&&got==n&&written==n+a->aead.tag_size&&!memcmp(decoded,msg,n),a->name,"aead_combined",n);
                record(a->name,n,first,written);
                first[written-1]^=1;memset(decoded,0xA5,sizeof decoded);
                st=a->aead.decrypt_combined(decoded,sizeof decoded,&got,first,written,nonce,a->aead.nonce_size,msg,17,key,a->aead.key_size);
                check(st==CRYPTO_ERR_VERIFY&&zeros(decoded,n)&&decoded[n]==0xA5,a->name,"aead_bad_tag_zero",n);
                if(a->aead.encrypt_detached){
                    rc=a->aead.encrypt_detached(second,tag,input,n,nonce,a->aead.nonce_size,msg,17,key,a->aead.key_size);
                    st=a->aead.decrypt_detached(decoded,second,n,tag,a->aead.tag_size,nonce,a->aead.nonce_size,msg,17,key,a->aead.key_size);
                    check(rc==0&&st==0&&!memcmp(decoded,msg,n),a->name,"aead_detached",n);
                }
                if(a->aead.capabilities&CRYPTO_CAP_INPLACE){
                    memcpy(second,msg,n);written=0;
                    rc=a->aead.encrypt_combined(second,sizeof second,&written,second,n,nonce,a->aead.nonce_size,msg,17,key,a->aead.key_size);
                    st=a->aead.decrypt_combined(second,sizeof second,&got,second,written,nonce,a->aead.nonce_size,msg,17,key,a->aead.key_size);
                    check(rc==0&&st==0&&got==n&&!memcmp(second,msg,n),a->name,"aead_inplace",n);
                }
            }else if(a->type==CRYPTO_ALG_CIPHER&&a->cipher.xor){
                rc=a->cipher.xor(first,input,n,key,nonce,1);
                st=a->cipher.xor(second,first,n,key,nonce,1);
                check(rc==0&&st==0&&!memcmp(second,msg,n),a->name,"stream_roundtrip",n);
                record(a->name,n,first,n);
                if(a->cipher.ctx_init){
                    st=a->cipher.ctx_init(ctx,key,nonce,1);
                    for(size_t at=0;at<n;){size_t k=n-at<37?n-at:37;st|=a->cipher.ctx_xor(ctx,second+at,msg+at,k);at+=k;}
                    check(st==0&&!memcmp(first,second,n),a->name,"stream_chunked",n);
                    a->cipher.ctx_clear(ctx);
                    check(zeros(ctx,a->cipher.context_size),a->name,"stream_clear",n);
                }
            }
        }
    }
    printf("SUMMARY checks=%u failures=%u\n",checks,failures);
    return failures?1:0;
}
