#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "crypto.h"

int main(void) {
    const char *names[] = {"aegis-256", "aes-128-gcm", "chacha20-poly1305", "xchacha20-poly1305"};
    uint8_t key[32], nonce[32], plain[64], expected[64], tag[32], shared[96], decoded[64];
    for (size_t i=0;i<sizeof key;i++) key[i]=(uint8_t)(i+1);
    for (size_t i=0;i<sizeof nonce;i++) nonce[i]=(uint8_t)(i+65);
    for (size_t i=0;i<sizeof plain;i++) plain[i]=(uint8_t)(i+129);
    for (size_t i=0;i<sizeof names/sizeof names[0];i++) {
        const crypto_algorithm *a=crypto_get_alg(names[i]);
        int baseline=a->aead.encrypt_detached(expected,tag,plain,sizeof plain,nonce,a->aead.nonce_size,NULL,0,key,a->aead.key_size);
        memset(shared,0xA5,sizeof shared);
        int overlap=a->aead.encrypt_detached(shared,shared,plain,sizeof plain,nonce,a->aead.nonce_size,NULL,0,key,a->aead.key_size);
        int decrypt=999;
        if(overlap==0) decrypt=a->aead.decrypt_detached(decoded,shared,sizeof plain,shared,a->aead.tag_size,nonce,a->aead.nonce_size,NULL,0,key,a->aead.key_size);
        printf("AEAD %s baseline=%d tag_equals_ct_rc=%d ciphertext_unchanged=%d decrypt=%d\n",names[i],baseline,overlap,memcmp(shared,expected,sizeof plain)==0,decrypt);
    }
    for(size_t i=0;i<3;i++) {
        const char *aes[]={"aes-128","aes-192","aes-256"};
        const crypto_algorithm *a=crypto_get_alg(aes[i]);
        uint8_t aliased[32];
        memcpy(aliased,key,sizeof key);
        int first=a->cipher.block_encrypt(expected,plain,key);
        int second=a->cipher.block_encrypt(aliased,plain,aliased);
        printf("AES %s separate=%d out_equals_key=%d same_ciphertext=%d\n",aes[i],first,second,memcmp(expected,aliased,16)==0);
    }
    for(size_t i=0;i<2;i++) {
        const char *blakes[]={"blake2b","blake2s"};
        const crypto_algorithm *a=crypto_get_alg(blakes[i]);
        _Alignas(64) uint8_t ctx[4096];
        int one=a->hash.hash(expected,16,plain,sizeof plain);
        int init=a->hash.ctx_init(ctx);
        int update=a->hash.ctx_update(ctx,plain,sizeof plain);
        int final=a->hash.ctx_finalize(ctx,decoded,16);
        printf("HASH %s cap_variable=%u one16=%d init=%d update=%d stream16=%d\n",blakes[i],(a->hash.capabilities&CRYPTO_CAP_VARIABLE)!=0,one,init,update,final);
        a->hash.ctx_clear(ctx);
    }
    const crypto_algorithm *b3=crypto_get_alg("blake3");
    _Alignas(64) uint8_t ctx[4096];
    uint8_t chunk[65536];
    int init=b3->xof.ctx_init(ctx), rc=0;
    size_t bytes=0;
    for(int i=0;i<17;i++) {rc=b3->xof.squeeze(ctx,chunk,sizeof chunk); if(rc!=0)break; bytes+=sizeof chunk;}
    printf("BLAKE3 init=%d squeezed=%zu next_squeeze=%d\n",init,bytes,rc);
    b3->xof.ctx_clear(ctx);
    return 0;
}
