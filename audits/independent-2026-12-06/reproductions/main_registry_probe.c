#include <stdio.h>
#include <stddef.h>
#include <stdint.h>
#include "crypto.h"
int main(void) { size_t count=0; const crypto_algorithm *r=crypto_get_algorithms(&count);
printf("ABI sizeof=%zu align=%zu union_offset=%zu count=%zu\n",sizeof(crypto_algorithm),_Alignof(crypto_algorithm),offsetof(crypto_algorithm,kem),count);
for(size_t i=0;i<count;i++){ const crypto_algorithm *a=r+i; printf("%s\t%d\tpk=%zu\tsk=%zu",a->name,(int)a->type,a->public_key_size,a->secret_key_size); switch(a->type){
case CRYPTO_ALG_KEM:
printf("\tciphertext_size=%llu",(unsigned long long)a->kem.ciphertext_size);
printf("\tshared_secret_size=%llu",(unsigned long long)a->kem.shared_secret_size);
printf("\tkeygen=%d",a->kem.keygen!=NULL);
printf("\tencaps=%d",a->kem.encaps!=NULL);
printf("\tdecaps=%d",a->kem.decaps!=NULL);
break;
case CRYPTO_ALG_SIGN:
printf("\tsignature_size=%llu",(unsigned long long)a->sign.signature_size);
printf("\tkeygen=%d",a->sign.keygen!=NULL);
printf("\tsign=%d",a->sign.sign!=NULL);
printf("\tverify=%d",a->sign.verify!=NULL);
break;
case CRYPTO_ALG_HASH:
printf("\tdigest_size=%llu",(unsigned long long)a->hash.digest_size);
printf("\tmin_output_size=%llu",(unsigned long long)a->hash.min_output_size);
printf("\tmax_output_size=%llu",(unsigned long long)a->hash.max_output_size);
printf("\tblock_size=%llu",(unsigned long long)a->hash.block_size);
printf("\tcontext_size=%llu",(unsigned long long)a->hash.context_size);
printf("\tcontext_alignment=%llu",(unsigned long long)a->hash.context_alignment);
printf("\tcapabilities=%llu",(unsigned long long)a->hash.capabilities);
printf("\thash=%d",a->hash.hash!=NULL);
printf("\tctx_init=%d",a->hash.ctx_init!=NULL);
printf("\tctx_update=%d",a->hash.ctx_update!=NULL);
printf("\tctx_finalize=%d",a->hash.ctx_finalize!=NULL);
printf("\tctx_reset=%d",a->hash.ctx_reset!=NULL);
printf("\tctx_clear=%d",a->hash.ctx_clear!=NULL);
break;
case CRYPTO_ALG_XOF:
printf("\tcontext_size=%llu",(unsigned long long)a->xof.context_size);
printf("\tcontext_alignment=%llu",(unsigned long long)a->xof.context_alignment);
printf("\tcapabilities=%llu",(unsigned long long)a->xof.capabilities);
printf("\txof=%d",a->xof.xof!=NULL);
printf("\tctx_init=%d",a->xof.ctx_init!=NULL);
printf("\tctx_init_params=%d",a->xof.ctx_init_params!=NULL);
printf("\tabsorb=%d",a->xof.absorb!=NULL);
printf("\tfinalize=%d",a->xof.finalize!=NULL);
printf("\tsqueeze=%d",a->xof.squeeze!=NULL);
printf("\tctx_reset=%d",a->xof.ctx_reset!=NULL);
printf("\tctx_clear=%d",a->xof.ctx_clear!=NULL);
break;
case CRYPTO_ALG_MAC:
printf("\tkey_size=%llu",(unsigned long long)a->mac.key_size);
printf("\tmin_key_size=%llu",(unsigned long long)a->mac.min_key_size);
printf("\tmax_key_size=%llu",(unsigned long long)a->mac.max_key_size);
printf("\ttag_size=%llu",(unsigned long long)a->mac.tag_size);
printf("\tmin_tag_size=%llu",(unsigned long long)a->mac.min_tag_size);
printf("\tmax_tag_size=%llu",(unsigned long long)a->mac.max_tag_size);
printf("\tnonce_size=%llu",(unsigned long long)a->mac.nonce_size);
printf("\tcontext_size=%llu",(unsigned long long)a->mac.context_size);
printf("\tcontext_alignment=%llu",(unsigned long long)a->mac.context_alignment);
printf("\tcapabilities=%llu",(unsigned long long)a->mac.capabilities);
printf("\tgenerate=%d",a->mac.generate!=NULL);
printf("\tverify=%d",a->mac.verify!=NULL);
printf("\tgenerate_ext=%d",a->mac.generate_ext!=NULL);
printf("\tverify_ext=%d",a->mac.verify_ext!=NULL);
printf("\tctx_init=%d",a->mac.ctx_init!=NULL);
printf("\tctx_update=%d",a->mac.ctx_update!=NULL);
printf("\tctx_generate=%d",a->mac.ctx_generate!=NULL);
printf("\tctx_verify=%d",a->mac.ctx_verify!=NULL);
printf("\tctx_clear=%d",a->mac.ctx_clear!=NULL);
break;
case CRYPTO_ALG_KDF:
printf("\tmax_output_size=%llu",(unsigned long long)a->kdf.max_output_size);
printf("\tmin_secret_size=%llu",(unsigned long long)a->kdf.min_secret_size);
printf("\tmax_secret_size=%llu",(unsigned long long)a->kdf.max_secret_size);
printf("\tcapabilities=%llu",(unsigned long long)a->kdf.capabilities);
printf("\tderive=%d",a->kdf.derive!=NULL);
printf("\textract=%d",a->kdf.extract!=NULL);
printf("\texpand=%d",a->kdf.expand!=NULL);
break;
case CRYPTO_ALG_PBKDF:
printf("\tmin_output_size=%llu",(unsigned long long)a->pbkdf.min_output_size);
printf("\tmax_output_size=%llu",(unsigned long long)a->pbkdf.max_output_size);
printf("\tmin_salt_size=%llu",(unsigned long long)a->pbkdf.min_salt_size);
printf("\tmax_salt_size=%llu",(unsigned long long)a->pbkdf.max_salt_size);
printf("\tmin_password_size=%llu",(unsigned long long)a->pbkdf.min_password_size);
printf("\tmax_password_size=%llu",(unsigned long long)a->pbkdf.max_password_size);
printf("\tmin_memory_kib=%llu",(unsigned long long)a->pbkdf.min_memory_kib);
printf("\tmax_memory_kib=%llu",(unsigned long long)a->pbkdf.max_memory_kib);
printf("\tmin_iterations=%llu",(unsigned long long)a->pbkdf.min_iterations);
printf("\tmax_iterations=%llu",(unsigned long long)a->pbkdf.max_iterations);
printf("\tmin_lanes=%llu",(unsigned long long)a->pbkdf.min_lanes);
printf("\tmax_lanes=%llu",(unsigned long long)a->pbkdf.max_lanes);
printf("\tphc_string_capacity=%llu",(unsigned long long)a->pbkdf.phc_string_capacity);
printf("\tcapabilities=%llu",(unsigned long long)a->pbkdf.capabilities);
printf("\tderive=%d",a->pbkdf.derive!=NULL);
printf("\tencode=%d",a->pbkdf.encode!=NULL);
printf("\tverify_string=%d",a->pbkdf.verify_string!=NULL);
break;
case CRYPTO_ALG_CIPHER:
printf("\tkey_size=%llu",(unsigned long long)a->cipher.key_size);
printf("\tnonce_size=%llu",(unsigned long long)a->cipher.nonce_size);
printf("\tblock_size=%llu",(unsigned long long)a->cipher.block_size);
printf("\tmax_data_size=%llu",(unsigned long long)a->cipher.max_data_size);
printf("\tcontext_size=%llu",(unsigned long long)a->cipher.context_size);
printf("\tcontext_alignment=%llu",(unsigned long long)a->cipher.context_alignment);
printf("\tcapabilities=%llu",(unsigned long long)a->cipher.capabilities);
printf("\tblock_encrypt=%d",a->cipher.block_encrypt!=NULL);
printf("\tblock_decrypt=%d",a->cipher.block_decrypt!=NULL);
printf("\txor=%d",a->cipher.xor!=NULL);
printf("\tctx_init=%d",a->cipher.ctx_init!=NULL);
printf("\tctx_xor=%d",a->cipher.ctx_xor!=NULL);
printf("\tctx_clear=%d",a->cipher.ctx_clear!=NULL);
break;
case CRYPTO_ALG_AEAD:
printf("\tkey_size=%llu",(unsigned long long)a->aead.key_size);
printf("\tnonce_size=%llu",(unsigned long long)a->aead.nonce_size);
printf("\ttag_size=%llu",(unsigned long long)a->aead.tag_size);
printf("\tmin_tag_size=%llu",(unsigned long long)a->aead.min_tag_size);
printf("\tmax_tag_size=%llu",(unsigned long long)a->aead.max_tag_size);
printf("\tmax_plaintext_size=%llu",(unsigned long long)a->aead.max_plaintext_size);
printf("\tmax_ad_size=%llu",(unsigned long long)a->aead.max_ad_size);
printf("\tnonce_policy=%llu",(unsigned long long)a->aead.nonce_policy);
printf("\tcapabilities=%llu",(unsigned long long)a->aead.capabilities);
printf("\tencrypt_detached=%d",a->aead.encrypt_detached!=NULL);
printf("\tdecrypt_detached=%d",a->aead.decrypt_detached!=NULL);
printf("\tencrypt_combined=%d",a->aead.encrypt_combined!=NULL);
printf("\tdecrypt_combined=%d",a->aead.decrypt_combined!=NULL);
break;
case CRYPTO_ALG_FAST_HASH:
printf("\toutput_size=%llu",(unsigned long long)a->fast_hash.output_size);
printf("\tcontext_size=%llu",(unsigned long long)a->fast_hash.context_size);
printf("\tcontext_alignment=%llu",(unsigned long long)a->fast_hash.context_alignment);
printf("\tcapabilities=%llu",(unsigned long long)a->fast_hash.capabilities);
printf("\thash=%d",a->fast_hash.hash!=NULL);
printf("\thash_seeded=%d",a->fast_hash.hash_seeded!=NULL);
printf("\tctx_init=%d",a->fast_hash.ctx_init!=NULL);
printf("\tctx_init_seeded=%d",a->fast_hash.ctx_init_seeded!=NULL);
printf("\tctx_update=%d",a->fast_hash.ctx_update!=NULL);
printf("\tctx_finalize=%d",a->fast_hash.ctx_finalize!=NULL);
printf("\tctx_clear=%d",a->fast_hash.ctx_clear!=NULL);
break;
case CRYPTO_ALG_CHECKSUM:
printf("\toutput_size=%llu",(unsigned long long)a->checksum.output_size);
printf("\tcontext_size=%llu",(unsigned long long)a->checksum.context_size);
printf("\tcontext_alignment=%llu",(unsigned long long)a->checksum.context_alignment);
printf("\tcapabilities=%llu",(unsigned long long)a->checksum.capabilities);
printf("\tchecksum=%d",a->checksum.checksum!=NULL);
printf("\tctx_init=%d",a->checksum.ctx_init!=NULL);
printf("\tctx_update=%d",a->checksum.ctx_update!=NULL);
printf("\tctx_finalize=%d",a->checksum.ctx_finalize!=NULL);
printf("\tctx_clear=%d",a->checksum.ctx_clear!=NULL);
break;
case CRYPTO_ALG_RNG:
printf("\tmax_request_size=%llu",(unsigned long long)a->rng.max_request_size);
printf("\tcapabilities=%llu",(unsigned long long)a->rng.capabilities);
printf("\trandom=%d",a->rng.random!=NULL);
break;
default:return 2;} puts(""); if(crypto_get_alg(a->name)!=a)return 3;}
return (crypto_get_alg(NULL)!=NULL || crypto_get_alg("hqc")!=NULL || crypto_get_alg("slh-dsa-shake-256f")!=NULL); }
