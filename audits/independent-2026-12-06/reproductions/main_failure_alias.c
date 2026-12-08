#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "crypto.h"

static int filled(const uint8_t *p, size_t n, uint8_t v) {
    for (size_t i=0;i<n;i++) if(p[i]!=v) return 0;
    return 1;
}
int main(void) {
    uint8_t key[32], nonce[32], pt[64], ad[64], out[128], base[128], tag[32], bt[32], recovered[64];
    _Alignas(64) uint8_t ctx[4096];
    for(size_t i=0;i<32;i++){key[i]=(uint8_t)(i+1);nonce[i]=(uint8_t)(i+65);}
    for(size_t i=0;i<64;i++){pt[i]=(uint8_t)(i+129);ad[i]=(uint8_t)(i+33);}
    const crypto_algorithm *a=crypto_get_alg("sha256");
    if(a==NULL) a=crypto_get_alg("sha-256");
    if(a==NULL) return 10;
    memset(out,0xA5,sizeof out);
    int rc=a->hash.hash(out,1,pt,64);
    printf("small SHA256 oneshot rc=%d preserved=%d\n",rc,filled(out,sizeof out,0xA5));
    int init=a->hash.ctx_init(ctx), upd=a->hash.ctx_update(ctx,pt,64);
    memset(out,0xA5,sizeof out);
    rc=a->hash.ctx_finalize(ctx,out,1);
    printf("small SHA256 stream init=%d update=%d rc=%d preserved=%d beyond_capacity_preserved=%d\n",init,upd,rc,filled(out,1,0xA5),filled(out+1,sizeof out-1,0xA5));
    a->hash.ctx_clear(ctx);
    const char *names[]={"aegis-256","aes-128-gcm","chacha20-poly1305","xchacha20-poly1305","ascon-aead128"};
    for(size_t i=0;i<sizeof names/sizeof names[0];i++) {
        a=crypto_get_alg(names[i]);
        if(a==NULL){printf("missing %s\n",names[i]);continue;}
        size_t written=777;
        memset(out,0xA5,sizeof out);
        rc=a->aead.encrypt_combined(out,1,&written,pt,64,nonce,a->aead.nonce_size,ad,64,key,a->aead.key_size);
        printf("small %s rc=%d preserved=%d beyond_capacity_preserved=%d written=%zu\n",names[i],rc,filled(out,1,0xA5),filled(out+1,sizeof out-1,0xA5),written);
    }
    a=crypto_get_alg("argon2id");
    size_t written=777;
    memset(out,0xA5,sizeof out);
    rc=a->pbkdf.encode((char *)out,1,&written,pt,8,ad,8,1,8,1);
    printf("small argon2id encode rc=%d preserved=%d beyond_capacity_preserved=%d written=%zu\n",rc,filled(out,1,0xA5),filled(out+1,sizeof out-1,0xA5),written);
    a=crypto_get_alg("chacha20-poly1305");
    int baseline=a->aead.encrypt_detached(base,bt,pt,64,nonce,12,ad,64,key,32);
    for(int what=0;what<3;what++) {
        uint8_t k[32],n[32],associated[64];
        memcpy(k,key,32);memcpy(n,nonce,32);memcpy(associated,ad,64);
        memset(out,0,sizeof out);
        if(what==0)memcpy(out,ad,64);
        if(what==1)memcpy(out,key,32);
        if(what==2)memcpy(out,nonce,12);
        rc=a->aead.encrypt_detached(out,tag,pt,64,what==2?out:n,12,what==0?out:associated,64,what==1?out:k,32);
        int dec=a->aead.decrypt_detached(recovered,out,64,tag,16,nonce,12,ad,64,key,32);
        printf("alias chacha20-poly1305 %s baseline=%d rc=%d ct_same=%d tag_same=%d decrypt_original_inputs=%d\n",what==0?"ct_ad":what==1?"ct_key":"ct_nonce",baseline,rc,memcmp(out,base,64)==0,memcmp(tag,bt,16)==0,dec);
    }
    return 0;
}
