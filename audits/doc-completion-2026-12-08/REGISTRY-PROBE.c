/* Registry dump probe: prints every descriptor field of the live library as
 * JSON. Used to generate documentation inventory, not shipped. */
#include <crypto.h>
#include <stdio.h>
#include <string.h>

static const char *kind_name(crypto_algorithm_type t) {
    switch (t) {
    case CRYPTO_ALG_KEM:       return "kem";
    case CRYPTO_ALG_SIGN:      return "sign";
    case CRYPTO_ALG_HASH:      return "hash";
    case CRYPTO_ALG_XOF:       return "xof";
    case CRYPTO_ALG_MAC:       return "mac";
    case CRYPTO_ALG_KDF:       return "kdf";
    case CRYPTO_ALG_PBKDF:     return "pbkdf";
    case CRYPTO_ALG_CIPHER:    return "cipher";
    case CRYPTO_ALG_AEAD:      return "aead";
    case CRYPTO_ALG_FAST_HASH: return "fast_hash";
    case CRYPTO_ALG_CHECKSUM:  return "checksum";
    case CRYPTO_ALG_RNG:       return "rng";
    default:                   return "?";
    }
}

#define P_U64(k, v) printf(",\"" k "\":%llu", (unsigned long long)(v))
#define P_BOOL(k, v) printf(",\"" k "\":%s", ((v) ? "true" : "false"))

static void dump_ops(const void *fn) { P_BOOL("set", fn != NULL); }

int main(void) {
    size_t count = 0;
    const crypto_algorithm *list = crypto_get_algorithms(&count);
    printf("[");
    for (size_t i = 0; i < count; ++i) {
        const crypto_algorithm *a = &list[i];
        if (i) printf(",");
        printf("{\"idx\":%zu,\"name\":\"%s\",\"kind\":\"%s\"", i, a->name, kind_name(a->type));
        P_U64("pk", a->public_key_size);
        P_U64("sk", a->secret_key_size);
        switch (a->type) {
        case CRYPTO_ALG_KEM:
            P_U64("ct", a->kem.ciphertext_size);
            P_U64("ss", a->kem.shared_secret_size);
            P_BOOL("keygen", a->kem.keygen);
            P_BOOL("encaps", a->kem.encaps);
            P_BOOL("decaps", a->kem.decaps);
            break;
        case CRYPTO_ALG_SIGN:
            P_U64("sig", a->sign.signature_size);
            P_BOOL("keygen", a->sign.keygen);
            P_BOOL("sign", a->sign.sign);
            P_BOOL("verify", a->sign.verify);
            break;
        case CRYPTO_ALG_HASH:
            P_U64("digest", a->hash.digest_size);
            P_U64("min_out", a->hash.min_output_size);
            P_U64("max_out", a->hash.max_output_size);
            P_U64("block", a->hash.block_size);
            P_U64("ctx", a->hash.context_size);
            P_U64("align", a->hash.context_alignment);
            P_U64("caps", a->hash.capabilities);
            P_BOOL("hash", a->hash.hash);
            P_BOOL("ctx_init", a->hash.ctx_init);
            P_BOOL("ctx_update", a->hash.ctx_update);
            P_BOOL("ctx_finalize", a->hash.ctx_finalize);
            P_BOOL("ctx_reset", a->hash.ctx_reset);
            P_BOOL("ctx_clear", a->hash.ctx_clear);
            break;
        case CRYPTO_ALG_XOF:
            P_U64("ctx", a->xof.context_size);
            P_U64("align", a->xof.context_alignment);
            P_U64("caps", a->xof.capabilities);
            P_BOOL("xof", a->xof.xof);
            P_BOOL("ctx_init", a->xof.ctx_init);
            P_BOOL("ctx_init_params", a->xof.ctx_init_params);
            P_BOOL("absorb", a->xof.absorb);
            P_BOOL("finalize", a->xof.finalize);
            P_BOOL("squeeze", a->xof.squeeze);
            P_BOOL("ctx_reset", a->xof.ctx_reset);
            P_BOOL("ctx_clear", a->xof.ctx_clear);
            break;
        case CRYPTO_ALG_MAC:
            P_U64("key", a->mac.key_size);
            P_U64("min_key", a->mac.min_key_size);
            P_U64("max_key", a->mac.max_key_size);
            P_U64("tag", a->mac.tag_size);
            P_U64("min_tag", a->mac.min_tag_size);
            P_U64("max_tag", a->mac.max_tag_size);
            P_U64("nonce", a->mac.nonce_size);
            P_U64("ctx", a->mac.context_size);
            P_U64("align", a->mac.context_alignment);
            P_U64("caps", a->mac.capabilities);
            P_BOOL("generate", a->mac.generate);
            P_BOOL("verify", a->mac.verify);
            P_BOOL("generate_ext", a->mac.generate_ext);
            P_BOOL("verify_ext", a->mac.verify_ext);
            P_BOOL("ctx_init", a->mac.ctx_init);
            P_BOOL("ctx_update", a->mac.ctx_update);
            P_BOOL("ctx_generate", a->mac.ctx_generate);
            P_BOOL("ctx_verify", a->mac.ctx_verify);
            P_BOOL("ctx_clear", a->mac.ctx_clear);
            break;
        case CRYPTO_ALG_KDF:
            P_U64("max_out", a->kdf.max_output_size);
            P_U64("min_secret", a->kdf.min_secret_size);
            P_U64("max_secret", a->kdf.max_secret_size);
            P_U64("caps", a->kdf.capabilities);
            P_BOOL("derive", a->kdf.derive);
            P_BOOL("extract", a->kdf.extract);
            P_BOOL("expand", a->kdf.expand);
            break;
        case CRYPTO_ALG_PBKDF:
            P_U64("min_out", a->pbkdf.min_output_size);
            P_U64("max_out", a->pbkdf.max_output_size);
            P_U64("min_salt", a->pbkdf.min_salt_size);
            P_U64("max_salt", a->pbkdf.max_salt_size);
            P_U64("min_pwd", a->pbkdf.min_password_size);
            P_U64("max_pwd", a->pbkdf.max_password_size);
            P_U64("min_mem_kib", a->pbkdf.min_memory_kib);
            P_U64("max_mem_kib", a->pbkdf.max_memory_kib);
            P_U64("min_iter", a->pbkdf.min_iterations);
            P_U64("max_iter", a->pbkdf.max_iterations);
            P_U64("min_lanes", a->pbkdf.min_lanes);
            P_U64("max_lanes", a->pbkdf.max_lanes);
            P_U64("phc_cap", a->pbkdf.phc_string_capacity);
            P_U64("caps", a->pbkdf.capabilities);
            P_BOOL("derive", a->pbkdf.derive);
            P_BOOL("encode", a->pbkdf.encode);
            P_BOOL("verify_string", a->pbkdf.verify_string);
            break;
        case CRYPTO_ALG_CIPHER:
            P_U64("key", a->cipher.key_size);
            P_U64("nonce", a->cipher.nonce_size);
            P_U64("block", a->cipher.block_size);
            P_U64("max_data", a->cipher.max_data_size);
            P_U64("ctx", a->cipher.context_size);
            P_U64("align", a->cipher.context_alignment);
            P_U64("caps", a->cipher.capabilities);
            P_BOOL("block_encrypt", a->cipher.block_encrypt);
            P_BOOL("block_decrypt", a->cipher.block_decrypt);
            P_BOOL("xor", a->cipher.xor);
            P_BOOL("ctx_init", a->cipher.ctx_init);
            P_BOOL("ctx_xor", a->cipher.ctx_xor);
            P_BOOL("ctx_clear", a->cipher.ctx_clear);
            break;
        case CRYPTO_ALG_AEAD:
            P_U64("key", a->aead.key_size);
            P_U64("nonce", a->aead.nonce_size);
            P_U64("tag", a->aead.tag_size);
            P_U64("min_tag", a->aead.min_tag_size);
            P_U64("max_tag", a->aead.max_tag_size);
            P_U64("max_pt", a->aead.max_plaintext_size);
            P_U64("max_ad", a->aead.max_ad_size);
            P_U64("nonce_policy", a->aead.nonce_policy);
            P_U64("caps", a->aead.capabilities);
            P_BOOL("encrypt_detached", a->aead.encrypt_detached);
            P_BOOL("decrypt_detached", a->aead.decrypt_detached);
            P_BOOL("encrypt_combined", a->aead.encrypt_combined);
            P_BOOL("decrypt_combined", a->aead.decrypt_combined);
            break;
        case CRYPTO_ALG_FAST_HASH:
            P_U64("out", a->fast_hash.output_size);
            P_U64("ctx", a->fast_hash.context_size);
            P_U64("align", a->fast_hash.context_alignment);
            P_U64("caps", a->fast_hash.capabilities);
            P_BOOL("hash", a->fast_hash.hash);
            P_BOOL("hash_seeded", a->fast_hash.hash_seeded);
            P_BOOL("ctx_init", a->fast_hash.ctx_init);
            P_BOOL("ctx_init_seeded", a->fast_hash.ctx_init_seeded);
            P_BOOL("ctx_update", a->fast_hash.ctx_update);
            P_BOOL("ctx_finalize", a->fast_hash.ctx_finalize);
            P_BOOL("ctx_clear", a->fast_hash.ctx_clear);
            break;
        case CRYPTO_ALG_CHECKSUM:
            P_U64("out", a->checksum.output_size);
            P_U64("ctx", a->checksum.context_size);
            P_U64("align", a->checksum.context_alignment);
            P_U64("caps", a->checksum.capabilities);
            if (a->checksum.params) {
                P_U64("poly", a->checksum.params->polynomial);
                P_U64("init", a->checksum.params->init_value);
                P_U64("xorout", a->checksum.params->xor_value);
                P_U64("width", a->checksum.params->width_bits);
                P_U64("refin", a->checksum.params->refin);
                P_U64("refout", a->checksum.params->refout);
                P_U64("check", a->checksum.params->check_value);
            }
            P_BOOL("checksum", a->checksum.checksum);
            P_BOOL("ctx_init", a->checksum.ctx_init);
            P_BOOL("ctx_update", a->checksum.ctx_update);
            P_BOOL("ctx_finalize", a->checksum.ctx_finalize);
            P_BOOL("ctx_clear", a->checksum.ctx_clear);
            break;
        case CRYPTO_ALG_RNG:
            P_U64("max_request", a->rng.max_request_size);
            P_U64("caps", a->rng.capabilities);
            P_BOOL("random", a->rng.random);
            break;
        default: break;
        }
        printf("}");
    }
    printf("]\n");
    (void)dump_ops; (void)strlen;
    return 0;
}
