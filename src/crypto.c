/*
 * Immutable static registry and the two exported lookup functions.
 *
 * The registry is a const array with designated initializers: the PQ fixed
 * set (sntrup1277 uses the P2.1 approved RNG-error-propagation kernel patch,
 * see adapters/sntrup1277.c) and, under CRYPTO_FOUNDATION, the Foundation
 * algorithms of the approved registry tables. Lookup is a plain strcmp loop
 * over the array; no dynamic state exists anywhere in the library.
 */
#include <stddef.h>
#include <string.h>

#include "adapters.h"
#include "crypto.h"
#include "sizes.h"
#ifdef CRYPTO_FOUNDATION
#include "foundation/wrappers/aegis/cf_aegis.h"
#include "foundation/wrappers/argon2/cf_argon2.h"
#include "foundation/wrappers/ascon/cf_ascon.h"
#include "foundation/wrappers/bearssl/cf_bearssl.h"
#include "foundation/wrappers/blake2/cf_blake2.h"
#include "foundation/wrappers/blake3/cf_blake3.h"
#include "foundation/wrappers/crc/cf_crc.h"
#include "foundation/wrappers/hacl/cf_hacl.h"
#include "foundation/wrappers/libsodium/cf_libsodium.h"
#include "foundation/wrappers/rapidhash/cf_rapidhash.h"
#include "foundation/wrappers/rng/cf_rng.h"
#include "foundation/wrappers/siphash/cf_siphash.h"
#include "foundation/wrappers/xkcp/cf_xkcp.h"
#include "foundation/wrappers/xxhash/cf_xxhash.h"
#endif

#ifdef CRYPTO_FOUNDATION
/*
 * CRC parameters exactly as the catalogue records them (owner decisions RD-7,
 * RD-8). These are the *normal* polynomial forms, the initial register value
 * and the final xor, plus the published check value for "123456789" -- the
 * numbers a caller needs to confirm which catalogue variant a descriptor
 * implements. The implementation itself uses the reflected forms (0xEDB88320,
 * 0x82F63B78, 0xC96C5795D7870F42) through frozen tables; see
 * src/foundation/wrappers/crc/ and the CTest gate check_crc_tables.
 */
static const crypto_crc_params cf_crc32_params = {
    0x04C11DB7ull, 0xFFFFFFFFull, 0xFFFFFFFFull, 32u, 1u, 1u, 0xCBF43926ull,
};
static const crypto_crc_params cf_crc32c_params = {
    0x1EDC6F41ull, 0xFFFFFFFFull, 0xFFFFFFFFull, 32u, 1u, 1u, 0xE3069283ull,
};
static const crypto_crc_params cf_crc64_xz_params = {
    0x42F0E1EBA9EA3693ull, 0xFFFFFFFFFFFFFFFFull, 0xFFFFFFFFFFFFFFFFull, 64u,
    1u, 1u, 0x995DC9BBDF1939FAull,
};
#endif

static const crypto_algorithm crypto_registry[] = {
    {
        .name = "kem_ml1024",
        .type = CRYPTO_ALG_KEM,
        .public_key_size = CRYPTO_ML1024_PK,
        .secret_key_size = CRYPTO_ML1024_SK,
        .kem = {
            .ciphertext_size = CRYPTO_ML1024_CT,
            .shared_secret_size = CRYPTO_ML1024_SS,
            .keygen = crypto_mlkem1024_keygen,
            .encaps = crypto_mlkem1024_encaps,
            .decaps = crypto_mlkem1024_decaps,
        },
    },
    {
        .name = "sign_ml87",
        .type = CRYPTO_ALG_SIGN,
        .public_key_size = CRYPTO_ML87_PK,
        .secret_key_size = CRYPTO_ML87_SK,
        .sign = {
            .signature_size = CRYPTO_ML87_SIG,
            .keygen = crypto_mldsa87_keygen,
            .sign = crypto_mldsa87_sign,
            .verify = crypto_mldsa87_verify,
        },
    },
    {
        .name = "kem_sntrup1277",
        .type = CRYPTO_ALG_KEM,
        .public_key_size = CRYPTO_SNTRUP_PK,
        .secret_key_size = CRYPTO_SNTRUP_SK,
        .kem = {
            .ciphertext_size = CRYPTO_SNTRUP_CT,
            .shared_secret_size = CRYPTO_SNTRUP_SS,
            .keygen = crypto_sntrup1277_keygen,
            .encaps = crypto_sntrup1277_encaps,
            .decaps = crypto_sntrup1277_decaps,
        },
    },
    {
        /* Owner decision RD-10 of 2026-12-06: integrated, and the constant-time
         * audit stays conditional (audits/SLH-DSA-SHA2-256F-INTEGRATION-2026-12-06.md),
         * so this entry is INTEGRATED and not VERIFIED. */
        .name = "slh-dsa-sha2-256f",
        .type = CRYPTO_ALG_SIGN,
        .public_key_size = CRYPTO_SLH256F_PK,
        .secret_key_size = CRYPTO_SLH256F_SK,
        .sign = {
            .signature_size = CRYPTO_SLH256F_SIG,
            .keygen = crypto_slh256f_keygen,
            .sign = crypto_slh256f_sign,
            .verify = crypto_slh256f_verify,
        },
    },
#ifdef CRYPTO_FOUNDATION
    /*
     * Foundation registry entries. The system CSPRNG bridge is reused as
     * delivered: no new random source, no DRBG, no fallback. Group I.
     */
    {
        .name = "system-rng",
        .type = CRYPTO_ALG_RNG,
        .rng = {
            .max_request_size = CF_RNG_MAX_REQUEST,
            .capabilities = CRYPTO_CAP_ONESHOT,
            .random = cf_rng_system_random,
        },
    },
    {
        .name = "blake2b",
        .type = CRYPTO_ALG_HASH,
        .hash = {
            .digest_size = CF_BLAKE2B_OUT_MAX,
            .min_output_size = 1u,
            .max_output_size = CF_BLAKE2B_OUT_MAX,
            .block_size = CF_BLAKE2B_BLOCK,
            .context_size = CF_BLAKE2B_CTX_SIZE,
            .context_alignment = CF_BLAKE2B_CTX_ALIGN,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING |
                            CRYPTO_CAP_RESET,
            .hash = cf_blake2b_hash,
            .ctx_init = cf_blake2b_ctx_init,
            .ctx_update = cf_blake2b_ctx_update,
            .ctx_finalize = cf_blake2b_ctx_finalize,
            .ctx_reset = cf_blake2b_ctx_reset,
            .ctx_clear = cf_blake2b_ctx_clear,
        },
    },
    {
        .name = "blake2s",
        .type = CRYPTO_ALG_HASH,
        .hash = {
            .digest_size = CF_BLAKE2S_OUT_MAX,
            .min_output_size = 1u,
            .max_output_size = CF_BLAKE2S_OUT_MAX,
            .block_size = CF_BLAKE2S_BLOCK,
            .context_size = CF_BLAKE2S_CTX_SIZE,
            .context_alignment = CF_BLAKE2S_CTX_ALIGN,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING |
                            CRYPTO_CAP_RESET,
            .hash = cf_blake2s_hash,
            .ctx_init = cf_blake2s_ctx_init,
            .ctx_update = cf_blake2s_ctx_update,
            .ctx_finalize = cf_blake2s_ctx_finalize,
            .ctx_reset = cf_blake2s_ctx_reset,
            .ctx_clear = cf_blake2s_ctx_clear,
        },
    },
    {
        .name = "blake3",
        .type = CRYPTO_ALG_XOF,
        .xof = {
            .context_size = CF_BLAKE3_CTX_SIZE,
            .context_alignment = CF_BLAKE3_CTX_ALIGN,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING |
                            CRYPTO_CAP_RESET,
            .xof = cf_blake3_xof,
            .ctx_init = cf_blake3_ctx_init,
            .absorb = cf_blake3_absorb,
            .finalize = cf_blake3_finalize,
            .squeeze = cf_blake3_squeeze,
            .ctx_reset = cf_blake3_ctx_reset,
            .ctx_clear = cf_blake3_ctx_clear,
        },
    },
    {
        .name = "blake2b-keyed",
        .type = CRYPTO_ALG_MAC,
        .mac = {
            .key_size = CF_BLAKE2B_OUT_MAX,
            .min_key_size = 1u,
            .max_key_size = CF_BLAKE2B_OUT_MAX,
            .tag_size = CF_BLAKE2B_OUT_MAX,
            .min_tag_size = 1u,
            .max_tag_size = CF_BLAKE2B_OUT_MAX,
            .nonce_size = 0u,
            .context_size = CF_BLAKE2B_CTX_SIZE,
            .context_alignment = CF_BLAKE2B_CTX_ALIGN,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING |
                            CRYPTO_CAP_RESET,
            .generate = cf_blake2b_keyed_generate,
            .verify = cf_blake2b_keyed_verify,
            .ctx_init = cf_blake2b_keyed_ctx_init,
            .ctx_update = cf_blake2b_keyed_ctx_update,
            .ctx_generate = cf_blake2b_keyed_ctx_generate,
            .ctx_verify = cf_blake2b_keyed_ctx_verify,
            .ctx_clear = cf_blake2b_keyed_ctx_clear,
        },
    },
    {
        .name = "blake2s-keyed",
        .type = CRYPTO_ALG_MAC,
        .mac = {
            .key_size = CF_BLAKE2S_OUT_MAX,
            .min_key_size = 1u,
            .max_key_size = CF_BLAKE2S_OUT_MAX,
            .tag_size = CF_BLAKE2S_OUT_MAX,
            .min_tag_size = 1u,
            .max_tag_size = CF_BLAKE2S_OUT_MAX,
            .nonce_size = 0u,
            .context_size = CF_BLAKE2S_CTX_SIZE,
            .context_alignment = CF_BLAKE2S_CTX_ALIGN,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING |
                            CRYPTO_CAP_RESET,
            .generate = cf_blake2s_keyed_generate,
            .verify = cf_blake2s_keyed_verify,
            .ctx_init = cf_blake2s_keyed_ctx_init,
            .ctx_update = cf_blake2s_keyed_ctx_update,
            .ctx_generate = cf_blake2s_keyed_ctx_generate,
            .ctx_verify = cf_blake2s_keyed_ctx_verify,
            .ctx_clear = cf_blake2s_keyed_ctx_clear,
        },
    },
    {
        .name = "blake3-keyed",
        .type = CRYPTO_ALG_MAC,
        .mac = {
            .key_size = CF_BLAKE3_KEY_LEN,
            .min_key_size = CF_BLAKE3_KEY_LEN,
            .max_key_size = CF_BLAKE3_KEY_LEN,
            .tag_size = CF_BLAKE3_OUT_LEN,
            .min_tag_size = CF_BLAKE3_OUT_LEN,
            .max_tag_size = CF_BLAKE3_OUT_LEN,
            .nonce_size = 0u,
            .context_size = CF_BLAKE3_CTX_SIZE,
            .context_alignment = CF_BLAKE3_CTX_ALIGN,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING |
                            CRYPTO_CAP_RESET,
            .generate = cf_blake3_keyed_generate,
            .verify = cf_blake3_keyed_verify,
            .ctx_init = cf_blake3_keyed_ctx_init,
            .ctx_update = cf_blake3_keyed_ctx_update,
            .ctx_generate = cf_blake3_keyed_ctx_generate,
            .ctx_verify = cf_blake3_keyed_ctx_verify,
            .ctx_clear = cf_blake3_keyed_ctx_clear,
        },
    },
    {
        .name = "siphash-2-4",
        .type = CRYPTO_ALG_MAC,
        .mac = {
            .key_size = CF_SIPHASH_24_KEY_SIZE,
            .min_key_size = CF_SIPHASH_24_KEY_SIZE,
            .max_key_size = CF_SIPHASH_24_KEY_SIZE,
            .tag_size = CF_SIPHASH_24_TAG_SIZE,
            .min_tag_size = CF_SIPHASH_24_TAG_SIZE,
            .max_tag_size = CF_SIPHASH_24_TAG_SIZE,
            .nonce_size = 0u,
            .capabilities = CRYPTO_CAP_ONESHOT,
            .generate = cf_siphash24_generate,
            .verify = cf_siphash24_verify,
        },
    },
    {
        .name = "blake3-derive-key",
        .type = CRYPTO_ALG_KDF,
        .kdf = {
            .max_output_size = CF_BLAKE3_KDF_MAX_OUTPUT,
            .min_secret_size = 0u,
            .max_secret_size = SIZE_MAX,
            .capabilities = CRYPTO_CAP_ONESHOT,
            .derive = cf_blake3_derive_key,
        },
    },
    {
        .name = "ascon-aead128",
        .type = CRYPTO_ALG_AEAD,
        .aead = {
            .key_size = CF_ASCON_AEAD128_KEY_SIZE,
            .nonce_size = CF_ASCON_AEAD128_NONCE_SIZE,
            .tag_size = CF_ASCON_AEAD128_TAG_SIZE,
            .min_tag_size = CF_ASCON_AEAD128_TAG_SIZE,
            .max_tag_size = CF_ASCON_AEAD128_TAG_SIZE,
            .max_plaintext_size = CF_ASCON_AEAD128_MAX_DATA,
            .max_ad_size = CF_ASCON_AEAD128_MAX_DATA,
            .nonce_policy = CRYPTO_NONCE_UNIQUE_REQUIRED,
            .capabilities = CF_ASCON_AEAD128_CAPS,
            .encrypt_combined = cf_ascon_aead128_encrypt_combined,
            .decrypt_combined = cf_ascon_aead128_decrypt_combined,
        },
    },
    {
        .name = "aegis-256",
        .type = CRYPTO_ALG_AEAD,
        .aead = {
            .key_size = CF_AEGIS256_KEY_SIZE,
            .nonce_size = CF_AEGIS256_NONCE_SIZE,
            .tag_size = CF_AEGIS256_TAG_SIZE,
            .min_tag_size = CF_AEGIS256_TAG_SIZE_MIN,
            .max_tag_size = CF_AEGIS256_TAG_SIZE,
            .max_plaintext_size = CF_AEGIS256_MAX_DATA,
            .max_ad_size = CF_AEGIS256_MAX_DATA,
            .nonce_policy = CRYPTO_NONCE_UNIQUE_REQUIRED,
            .capabilities = CF_AEGIS256_CAPS,
            .encrypt_detached = cf_aegis256_encrypt_detached,
            .decrypt_detached = cf_aegis256_decrypt_detached,
            .encrypt_combined = cf_aegis256_encrypt_combined,
            .decrypt_combined = cf_aegis256_decrypt_combined,
        },
    },
    {
        .name = "argon2id",
        .type = CRYPTO_ALG_PBKDF,
        .pbkdf = {
            .min_output_size = CF_ARGON2ID_MIN_OUTPUT_SIZE,
            .max_output_size = CF_ARGON2ID_MAX_OUTPUT_SIZE,
            .min_salt_size = CF_ARGON2ID_MIN_SALT_SIZE,
            .max_salt_size = CF_ARGON2ID_MAX_SALT_SIZE,
            .min_password_size = CF_ARGON2ID_MIN_PASSWORD_SIZE,
            .max_password_size = CF_ARGON2ID_MAX_PASSWORD_SIZE,
            .min_memory_kib = CF_ARGON2ID_MIN_MEMORY_KIB,
            .max_memory_kib = CF_ARGON2ID_MAX_MEMORY_KIB,
            .min_iterations = CF_ARGON2ID_MIN_ITERATIONS,
            .max_iterations = CF_ARGON2ID_MAX_ITERATIONS,
            .min_lanes = CF_ARGON2ID_MIN_LANES,
            .max_lanes = CF_ARGON2ID_MAX_LANES,
            .phc_string_capacity = CF_ARGON2ID_PHC_CAPACITY,
            .capabilities = CRYPTO_CAP_ONESHOT |
                            CRYPTO_CAP_PHC,
            .derive = cf_argon2id_derive,
            .encode = cf_argon2id_encode,
            .verify_string = cf_argon2id_verify_string,
        },
    },
    {
        .name = "aes-128",
        .type = CRYPTO_ALG_CIPHER,
        .cipher = {
            .key_size = 16u,
            .nonce_size = 0u,
            .block_size = CF_BEARSSL_AES_BLOCK_SIZE,
            .max_data_size = 0u,
            .context_size = CF_BEARSSL_AES128_CTX_SIZE,
            .context_alignment = CF_BEARSSL_AES128_CTX_ALIGN,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_INPLACE,
            .block_encrypt = cf_bearssl_aes128_encrypt,
            .block_decrypt = cf_bearssl_aes128_decrypt,
        },
    },
    {
        .name = "aes-192",
        .type = CRYPTO_ALG_CIPHER,
        .cipher = {
            .key_size = 24u,
            .nonce_size = 0u,
            .block_size = CF_BEARSSL_AES_BLOCK_SIZE,
            .max_data_size = 0u,
            .context_size = CF_BEARSSL_AES192_CTX_SIZE,
            .context_alignment = CF_BEARSSL_AES192_CTX_ALIGN,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_INPLACE,
            .block_encrypt = cf_bearssl_aes192_encrypt,
            .block_decrypt = cf_bearssl_aes192_decrypt,
        },
    },
    {
        .name = "aes-256",
        .type = CRYPTO_ALG_CIPHER,
        .cipher = {
            .key_size = 32u,
            .nonce_size = 0u,
            .block_size = CF_BEARSSL_AES_BLOCK_SIZE,
            .max_data_size = 0u,
            .context_size = CF_BEARSSL_AES256_CTX_SIZE,
            .context_alignment = CF_BEARSSL_AES256_CTX_ALIGN,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_INPLACE,
            .block_encrypt = cf_bearssl_aes256_encrypt,
            .block_decrypt = cf_bearssl_aes256_decrypt,
        },
    },
    {
        .name = "aes-128-gcm",
        .type = CRYPTO_ALG_AEAD,
        .aead = {
            .key_size = 16u,
            .nonce_size = CF_BEARSSL_AES_GCM_NONCE_SIZE,
            .tag_size = CF_BEARSSL_AES_GCM_TAG_SIZE,
            .min_tag_size = CF_BEARSSL_AES_GCM_TAG_SIZE,
            .max_tag_size = CF_BEARSSL_AES_GCM_TAG_SIZE,
            .max_plaintext_size = CF_BEARSSL_AES_GCM_MAX_PT,
            .max_ad_size = CF_BEARSSL_AES_GCM_MAX_AD,
            .nonce_policy = CRYPTO_NONCE_UNIQUE_REQUIRED,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_DETACHED |
                            CRYPTO_CAP_COMBINED,
            .encrypt_detached = cf_bearssl_aes128_gcm_encrypt_detached,
            .decrypt_detached = cf_bearssl_aes128_gcm_decrypt_detached,
            .encrypt_combined = cf_bearssl_aes128_gcm_encrypt_combined,
            .decrypt_combined = cf_bearssl_aes128_gcm_decrypt_combined,
        },
    },
    {
        .name = "aes-192-gcm",
        .type = CRYPTO_ALG_AEAD,
        .aead = {
            .key_size = 24u,
            .nonce_size = CF_BEARSSL_AES_GCM_NONCE_SIZE,
            .tag_size = CF_BEARSSL_AES_GCM_TAG_SIZE,
            .min_tag_size = CF_BEARSSL_AES_GCM_TAG_SIZE,
            .max_tag_size = CF_BEARSSL_AES_GCM_TAG_SIZE,
            .max_plaintext_size = CF_BEARSSL_AES_GCM_MAX_PT,
            .max_ad_size = CF_BEARSSL_AES_GCM_MAX_AD,
            .nonce_policy = CRYPTO_NONCE_UNIQUE_REQUIRED,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_DETACHED |
                            CRYPTO_CAP_COMBINED,
            .encrypt_detached = cf_bearssl_aes192_gcm_encrypt_detached,
            .decrypt_detached = cf_bearssl_aes192_gcm_decrypt_detached,
            .encrypt_combined = cf_bearssl_aes192_gcm_encrypt_combined,
            .decrypt_combined = cf_bearssl_aes192_gcm_decrypt_combined,
        },
    },
    {
        .name = "aes-256-gcm",
        .type = CRYPTO_ALG_AEAD,
        .aead = {
            .key_size = 32u,
            .nonce_size = CF_BEARSSL_AES_GCM_NONCE_SIZE,
            .tag_size = CF_BEARSSL_AES_GCM_TAG_SIZE,
            .min_tag_size = CF_BEARSSL_AES_GCM_TAG_SIZE,
            .max_tag_size = CF_BEARSSL_AES_GCM_TAG_SIZE,
            .max_plaintext_size = CF_BEARSSL_AES_GCM_MAX_PT,
            .max_ad_size = CF_BEARSSL_AES_GCM_MAX_AD,
            .nonce_policy = CRYPTO_NONCE_UNIQUE_REQUIRED,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_DETACHED |
                            CRYPTO_CAP_COMBINED,
            .encrypt_detached = cf_bearssl_aes256_gcm_encrypt_detached,
            .decrypt_detached = cf_bearssl_aes256_gcm_decrypt_detached,
            .encrypt_combined = cf_bearssl_aes256_gcm_encrypt_combined,
            .decrypt_combined = cf_bearssl_aes256_gcm_decrypt_combined,
        },
    },
    /*
     * XKCP Keccak layer (owner decision D-6): the SP 800-185 family and the
     * Twelvers. SHA3/SHAKE themselves come from HACL*, so the two approved
     * Keccak sources stay isolated per algorithm rather than duplicated.
     * Every context is caller-owned (D-13) and the upstream sponge keeps no
     * state of its own.
     */
    {
        .name = "cshake128",
        .type = CRYPTO_ALG_XOF,
        .xof = {
            .context_size = CF_XKCP_CSHAKE_CTX_SIZE,
            .context_alignment = CF_XKCP_CSHAKE_CTX_ALIGN,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING |
                            CRYPTO_CAP_RESET |
                            CRYPTO_CAP_CUSTOM,
            .xof = cf_xkcp_cshake128,
            .ctx_init = cf_xkcp_cshake128_ctx_init,
            .ctx_init_params = cf_xkcp_cshake128_ctx_init_params,
            .absorb = cf_xkcp_cshake128_absorb,
            .finalize = cf_xkcp_cshake128_finalize,
            .squeeze = cf_xkcp_cshake128_squeeze,
            .ctx_reset = cf_xkcp_cshake128_ctx_reset,
            .ctx_clear = cf_xkcp_cshake128_ctx_clear,
        },
    },
    {
        .name = "cshake256",
        .type = CRYPTO_ALG_XOF,
        .xof = {
            .context_size = CF_XKCP_CSHAKE_CTX_SIZE,
            .context_alignment = CF_XKCP_CSHAKE_CTX_ALIGN,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING |
                            CRYPTO_CAP_RESET |
                            CRYPTO_CAP_CUSTOM,
            .xof = cf_xkcp_cshake256,
            .ctx_init = cf_xkcp_cshake256_ctx_init,
            .ctx_init_params = cf_xkcp_cshake256_ctx_init_params,
            .absorb = cf_xkcp_cshake256_absorb,
            .finalize = cf_xkcp_cshake256_finalize,
            .squeeze = cf_xkcp_cshake256_squeeze,
            .ctx_reset = cf_xkcp_cshake256_ctx_reset,
            .ctx_clear = cf_xkcp_cshake256_ctx_clear,
        },
    },
    {
        .name = "turboshake128",
        .type = CRYPTO_ALG_XOF,
        .xof = {
            .context_size = CF_XKCP_TURBOSHAKE_CTX_SIZE,
            .context_alignment = CF_XKCP_TURBOSHAKE_CTX_ALIGN,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING |
                            CRYPTO_CAP_RESET |
                            CRYPTO_CAP_CUSTOM,
            .xof = cf_xkcp_turboshake128,
            .ctx_init = cf_xkcp_turboshake128_ctx_init,
            .ctx_init_params = cf_xkcp_turboshake128_ctx_init_params,
            .absorb = cf_xkcp_turboshake128_absorb,
            .finalize = cf_xkcp_turboshake128_finalize,
            .squeeze = cf_xkcp_turboshake128_squeeze,
            .ctx_reset = cf_xkcp_turboshake128_ctx_reset,
            .ctx_clear = cf_xkcp_turboshake128_ctx_clear,
        },
    },
    {
        .name = "turboshake256",
        .type = CRYPTO_ALG_XOF,
        .xof = {
            .context_size = CF_XKCP_TURBOSHAKE_CTX_SIZE,
            .context_alignment = CF_XKCP_TURBOSHAKE_CTX_ALIGN,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING |
                            CRYPTO_CAP_RESET |
                            CRYPTO_CAP_CUSTOM,
            .xof = cf_xkcp_turboshake256,
            .ctx_init = cf_xkcp_turboshake256_ctx_init,
            .ctx_init_params = cf_xkcp_turboshake256_ctx_init_params,
            .absorb = cf_xkcp_turboshake256_absorb,
            .finalize = cf_xkcp_turboshake256_finalize,
            .squeeze = cf_xkcp_turboshake256_squeeze,
            .ctx_reset = cf_xkcp_turboshake256_ctx_reset,
            .ctx_clear = cf_xkcp_turboshake256_ctx_clear,
        },
    },
    {
        .name = "kt128",
        .type = CRYPTO_ALG_XOF,
        .xof = {
            .context_size = CF_XKCP_KT_CTX_SIZE,
            .context_alignment = CF_XKCP_KT_CTX_ALIGN,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING |
                            CRYPTO_CAP_RESET |
                            CRYPTO_CAP_CUSTOM,
            .xof = cf_xkcp_kt128,
            .ctx_init = cf_xkcp_kt128_ctx_init,
            .ctx_init_params = cf_xkcp_kt128_ctx_init_params,
            .absorb = cf_xkcp_kt128_absorb,
            .finalize = cf_xkcp_kt128_finalize,
            .squeeze = cf_xkcp_kt128_squeeze,
            .ctx_reset = cf_xkcp_kt128_ctx_reset,
            .ctx_clear = cf_xkcp_kt128_ctx_clear,
        },
    },
    {
        .name = "kt256",
        .type = CRYPTO_ALG_XOF,
        .xof = {
            .context_size = CF_XKCP_KT_CTX_SIZE,
            .context_alignment = CF_XKCP_KT_CTX_ALIGN,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING |
                            CRYPTO_CAP_RESET |
                            CRYPTO_CAP_CUSTOM,
            .xof = cf_xkcp_kt256,
            .ctx_init = cf_xkcp_kt256_ctx_init,
            .ctx_init_params = cf_xkcp_kt256_ctx_init_params,
            .absorb = cf_xkcp_kt256_absorb,
            .finalize = cf_xkcp_kt256_finalize,
            .squeeze = cf_xkcp_kt256_squeeze,
            .ctx_reset = cf_xkcp_kt256_ctx_reset,
            .ctx_clear = cf_xkcp_kt256_ctx_clear,
        },
    },
    {
        .name = "kmac128",
        .type = CRYPTO_ALG_MAC,
        .mac = {
            .key_size = CF_XKCP_KMAC_KEY_DEFAULT,
            .min_key_size = CF_XKCP_KMAC128_KEY_MIN,
            .max_key_size = CF_XKCP_MAX_BYTES,
            .tag_size = CF_XKCP_KMAC_TAG_DEFAULT,
            .min_tag_size = CF_XKCP_KMAC_TAG_MIN,
            .max_tag_size = CF_XKCP_MAX_BYTES,
            .nonce_size = 0u,
            .context_size = CF_XKCP_KMAC_CTX_SIZE,
            .context_alignment = CF_XKCP_KMAC_CTX_ALIGN,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING |
                            CRYPTO_CAP_CUSTOM,
            .generate = cf_xkcp_kmac128_generate,
            .verify = cf_xkcp_kmac128_verify,
            .generate_ext = cf_xkcp_kmac128_generate_ext,
            .verify_ext = cf_xkcp_kmac128_verify_ext,
            .ctx_init = cf_xkcp_kmac128_ctx_init,
            .ctx_update = cf_xkcp_kmac128_ctx_update,
            .ctx_generate = cf_xkcp_kmac128_ctx_generate,
            .ctx_verify = cf_xkcp_kmac128_ctx_verify,
            .ctx_clear = cf_xkcp_kmac128_ctx_clear,
        },
    },
    {
        .name = "kmac256",
        .type = CRYPTO_ALG_MAC,
        .mac = {
            .key_size = CF_XKCP_KMAC_KEY_DEFAULT,
            .min_key_size = CF_XKCP_KMAC256_KEY_MIN,
            .max_key_size = CF_XKCP_MAX_BYTES,
            .tag_size = CF_XKCP_KMAC_TAG_DEFAULT,
            .min_tag_size = CF_XKCP_KMAC_TAG_MIN,
            .max_tag_size = CF_XKCP_MAX_BYTES,
            .nonce_size = 0u,
            .context_size = CF_XKCP_KMAC_CTX_SIZE,
            .context_alignment = CF_XKCP_KMAC_CTX_ALIGN,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING |
                            CRYPTO_CAP_CUSTOM,
            .generate = cf_xkcp_kmac256_generate,
            .verify = cf_xkcp_kmac256_verify,
            .generate_ext = cf_xkcp_kmac256_generate_ext,
            .verify_ext = cf_xkcp_kmac256_verify_ext,
            .ctx_init = cf_xkcp_kmac256_ctx_init,
            .ctx_update = cf_xkcp_kmac256_ctx_update,
            .ctx_generate = cf_xkcp_kmac256_ctx_generate,
            .ctx_verify = cf_xkcp_kmac256_ctx_verify,
            .ctx_clear = cf_xkcp_kmac256_ctx_clear,
        },
    },
    /*
     * HACL* layer (owner decisions D-6, D-7): the SHA-2 and SHA-3 families,
     * SHAKE, HMAC, HKDF, ChaCha20, Poly1305 and ChaCha20-Poly1305. The digest,
     * block and rate constants below are the FIPS 180-4 and FIPS 202 values;
     * each wrapper checks them again against its own instance table, and the
     * Foundation suite fails if descriptor and wrapper ever disagree.
     */
    {
        .name = "sha224",
        .type = CRYPTO_ALG_HASH,
        .hash = {
            .digest_size = 28u,
            .min_output_size = 28u,
            .max_output_size = 28u,
            .block_size = 64u,
            .context_size = CF_HACL_SHA2_CTX_SIZE,
            .context_alignment = CF_HACL_SHA2_CTX_ALIGN,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING |
                            CRYPTO_CAP_RESET,
            .hash = cf_hacl_sha224_hash,
            .ctx_init = cf_hacl_sha224_ctx_init,
            .ctx_update = cf_hacl_sha224_ctx_update,
            .ctx_finalize = cf_hacl_sha224_ctx_finalize,
            .ctx_reset = cf_hacl_sha224_ctx_reset,
            .ctx_clear = cf_hacl_sha224_ctx_clear,
        },
    },
    {
        .name = "sha256",
        .type = CRYPTO_ALG_HASH,
        .hash = {
            .digest_size = 32u,
            .min_output_size = 32u,
            .max_output_size = 32u,
            .block_size = 64u,
            .context_size = CF_HACL_SHA2_CTX_SIZE,
            .context_alignment = CF_HACL_SHA2_CTX_ALIGN,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING |
                            CRYPTO_CAP_RESET,
            .hash = cf_hacl_sha256_hash,
            .ctx_init = cf_hacl_sha256_ctx_init,
            .ctx_update = cf_hacl_sha256_ctx_update,
            .ctx_finalize = cf_hacl_sha256_ctx_finalize,
            .ctx_reset = cf_hacl_sha256_ctx_reset,
            .ctx_clear = cf_hacl_sha256_ctx_clear,
        },
    },
    {
        .name = "sha384",
        .type = CRYPTO_ALG_HASH,
        .hash = {
            .digest_size = 48u,
            .min_output_size = 48u,
            .max_output_size = 48u,
            .block_size = 128u,
            .context_size = CF_HACL_SHA2_CTX_SIZE,
            .context_alignment = CF_HACL_SHA2_CTX_ALIGN,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING |
                            CRYPTO_CAP_RESET,
            .hash = cf_hacl_sha384_hash,
            .ctx_init = cf_hacl_sha384_ctx_init,
            .ctx_update = cf_hacl_sha384_ctx_update,
            .ctx_finalize = cf_hacl_sha384_ctx_finalize,
            .ctx_reset = cf_hacl_sha384_ctx_reset,
            .ctx_clear = cf_hacl_sha384_ctx_clear,
        },
    },
    {
        .name = "sha512",
        .type = CRYPTO_ALG_HASH,
        .hash = {
            .digest_size = 64u,
            .min_output_size = 64u,
            .max_output_size = 64u,
            .block_size = 128u,
            .context_size = CF_HACL_SHA2_CTX_SIZE,
            .context_alignment = CF_HACL_SHA2_CTX_ALIGN,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING |
                            CRYPTO_CAP_RESET,
            .hash = cf_hacl_sha512_hash,
            .ctx_init = cf_hacl_sha512_ctx_init,
            .ctx_update = cf_hacl_sha512_ctx_update,
            .ctx_finalize = cf_hacl_sha512_ctx_finalize,
            .ctx_reset = cf_hacl_sha512_ctx_reset,
            .ctx_clear = cf_hacl_sha512_ctx_clear,
        },
    },
    {
        .name = "sha3-224",
        .type = CRYPTO_ALG_HASH,
        .hash = {
            .digest_size = 28u,
            .min_output_size = 28u,
            .max_output_size = 28u,
            .block_size = 144u,
            .context_size = CF_HACL_KECCAK_CTX_SIZE,
            .context_alignment = CF_HACL_KECCAK_CTX_ALIGN,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING |
                            CRYPTO_CAP_RESET,
            .hash = cf_hacl_sha3_224_hash,
            .ctx_init = cf_hacl_sha3_224_ctx_init,
            .ctx_update = cf_hacl_sha3_224_ctx_update,
            .ctx_finalize = cf_hacl_sha3_224_ctx_finalize,
            .ctx_reset = cf_hacl_sha3_224_ctx_reset,
            .ctx_clear = cf_hacl_sha3_224_ctx_clear,
        },
    },
    {
        .name = "sha3-256",
        .type = CRYPTO_ALG_HASH,
        .hash = {
            .digest_size = 32u,
            .min_output_size = 32u,
            .max_output_size = 32u,
            .block_size = 136u,
            .context_size = CF_HACL_KECCAK_CTX_SIZE,
            .context_alignment = CF_HACL_KECCAK_CTX_ALIGN,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING |
                            CRYPTO_CAP_RESET,
            .hash = cf_hacl_sha3_256_hash,
            .ctx_init = cf_hacl_sha3_256_ctx_init,
            .ctx_update = cf_hacl_sha3_256_ctx_update,
            .ctx_finalize = cf_hacl_sha3_256_ctx_finalize,
            .ctx_reset = cf_hacl_sha3_256_ctx_reset,
            .ctx_clear = cf_hacl_sha3_256_ctx_clear,
        },
    },
    {
        .name = "sha3-384",
        .type = CRYPTO_ALG_HASH,
        .hash = {
            .digest_size = 48u,
            .min_output_size = 48u,
            .max_output_size = 48u,
            .block_size = 104u,
            .context_size = CF_HACL_KECCAK_CTX_SIZE,
            .context_alignment = CF_HACL_KECCAK_CTX_ALIGN,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING |
                            CRYPTO_CAP_RESET,
            .hash = cf_hacl_sha3_384_hash,
            .ctx_init = cf_hacl_sha3_384_ctx_init,
            .ctx_update = cf_hacl_sha3_384_ctx_update,
            .ctx_finalize = cf_hacl_sha3_384_ctx_finalize,
            .ctx_reset = cf_hacl_sha3_384_ctx_reset,
            .ctx_clear = cf_hacl_sha3_384_ctx_clear,
        },
    },
    {
        .name = "sha3-512",
        .type = CRYPTO_ALG_HASH,
        .hash = {
            .digest_size = 64u,
            .min_output_size = 64u,
            .max_output_size = 64u,
            .block_size = 72u,
            .context_size = CF_HACL_KECCAK_CTX_SIZE,
            .context_alignment = CF_HACL_KECCAK_CTX_ALIGN,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING |
                            CRYPTO_CAP_RESET,
            .hash = cf_hacl_sha3_512_hash,
            .ctx_init = cf_hacl_sha3_512_ctx_init,
            .ctx_update = cf_hacl_sha3_512_ctx_update,
            .ctx_finalize = cf_hacl_sha3_512_ctx_finalize,
            .ctx_reset = cf_hacl_sha3_512_ctx_reset,
            .ctx_clear = cf_hacl_sha3_512_ctx_clear,
        },
    },
    /*
     * SHAKE here is the plain Keccak XOF: no ctx_init_params, because the SP
     * 800-185 customization family is the cSHAKE entry of the XKCP layer.
     */
    {
        .name = "shake128",
        .type = CRYPTO_ALG_XOF,
        .xof = {
            .context_size = CF_HACL_KECCAK_CTX_SIZE,
            .context_alignment = CF_HACL_KECCAK_CTX_ALIGN,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING |
                            CRYPTO_CAP_RESET | CRYPTO_CAP_VARIABLE,
            .xof = cf_hacl_shake128_xof,
            .ctx_init = cf_hacl_shake128_ctx_init,
            .absorb = cf_hacl_shake128_absorb,
            .finalize = cf_hacl_shake128_finalize,
            .squeeze = cf_hacl_shake128_squeeze,
            .ctx_reset = cf_hacl_shake128_ctx_reset,
            .ctx_clear = cf_hacl_shake128_ctx_clear,
        },
    },
    {
        .name = "shake256",
        .type = CRYPTO_ALG_XOF,
        .xof = {
            .context_size = CF_HACL_KECCAK_CTX_SIZE,
            .context_alignment = CF_HACL_KECCAK_CTX_ALIGN,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING |
                            CRYPTO_CAP_RESET | CRYPTO_CAP_VARIABLE,
            .xof = cf_hacl_shake256_xof,
            .ctx_init = cf_hacl_shake256_ctx_init,
            .absorb = cf_hacl_shake256_absorb,
            .finalize = cf_hacl_shake256_finalize,
            .squeeze = cf_hacl_shake256_squeeze,
            .ctx_reset = cf_hacl_shake256_ctx_reset,
            .ctx_clear = cf_hacl_shake256_ctx_clear,
        },
    },
    /*
     * HMAC exposes the full tag only: the wrapper rejects a shorter tag_len
     * rather than silently truncating, so min and max tag are the digest size
     * and CRYPTO_CAP_VARIABLE stays clear. Any non-empty key is accepted,
     * including keys longer than the block (RFC 2104 hashing).
     */
    {
        .name = "hmac-sha256",
        .type = CRYPTO_ALG_MAC,
        .mac = {
            .key_size = 32u,
            .min_key_size = 1u,
            .max_key_size = CF_HACL_MAX_LEN,
            .tag_size = 32u,
            .min_tag_size = 32u,
            .max_tag_size = 32u,
            .nonce_size = 0u,
            .capabilities = CRYPTO_CAP_ONESHOT,
            .generate = cf_hacl_hmac_sha256_generate,
            .verify = cf_hacl_hmac_sha256_verify,
        },
    },
    {
        .name = "hmac-sha384",
        .type = CRYPTO_ALG_MAC,
        .mac = {
            .key_size = 48u,
            .min_key_size = 1u,
            .max_key_size = CF_HACL_MAX_LEN,
            .tag_size = 48u,
            .min_tag_size = 48u,
            .max_tag_size = 48u,
            .nonce_size = 0u,
            .capabilities = CRYPTO_CAP_ONESHOT,
            .generate = cf_hacl_hmac_sha384_generate,
            .verify = cf_hacl_hmac_sha384_verify,
        },
    },
    {
        .name = "hmac-sha512",
        .type = CRYPTO_ALG_MAC,
        .mac = {
            .key_size = 64u,
            .min_key_size = 1u,
            .max_key_size = CF_HACL_MAX_LEN,
            .tag_size = 64u,
            .min_tag_size = 64u,
            .max_tag_size = 64u,
            .nonce_size = 0u,
            .capabilities = CRYPTO_CAP_ONESHOT,
            .generate = cf_hacl_hmac_sha512_generate,
            .verify = cf_hacl_hmac_sha512_verify,
        },
    },
    {
        .name = "hmac-sha3-256",
        .type = CRYPTO_ALG_MAC,
        .mac = {
            .key_size = 32u,
            .min_key_size = 1u,
            .max_key_size = CF_HACL_MAX_LEN,
            .tag_size = 32u,
            .min_tag_size = 32u,
            .max_tag_size = 32u,
            .nonce_size = 0u,
            .capabilities = CRYPTO_CAP_ONESHOT,
            .generate = cf_hacl_hmac_sha3_256_generate,
            .verify = cf_hacl_hmac_sha3_256_verify,
        },
    },
    {
        .name = "hmac-sha3-384",
        .type = CRYPTO_ALG_MAC,
        .mac = {
            .key_size = 48u,
            .min_key_size = 1u,
            .max_key_size = CF_HACL_MAX_LEN,
            .tag_size = 48u,
            .min_tag_size = 48u,
            .max_tag_size = 48u,
            .nonce_size = 0u,
            .capabilities = CRYPTO_CAP_ONESHOT,
            .generate = cf_hacl_hmac_sha3_384_generate,
            .verify = cf_hacl_hmac_sha3_384_verify,
        },
    },
    {
        .name = "hmac-sha3-512",
        .type = CRYPTO_ALG_MAC,
        .mac = {
            .key_size = 64u,
            .min_key_size = 1u,
            .max_key_size = CF_HACL_MAX_LEN,
            .tag_size = 64u,
            .min_tag_size = 64u,
            .max_tag_size = 64u,
            .nonce_size = 0u,
            .capabilities = CRYPTO_CAP_ONESHOT,
            .generate = cf_hacl_hmac_sha3_512_generate,
            .verify = cf_hacl_hmac_sha3_512_verify,
        },
    },
    {
        .name = "poly1305",
        .type = CRYPTO_ALG_MAC,
        .mac = {
            .key_size = CF_HACL_POLY1305_KEY_LEN,
            .min_key_size = CF_HACL_POLY1305_KEY_LEN,
            .max_key_size = CF_HACL_POLY1305_KEY_LEN,
            .tag_size = CF_HACL_POLY1305_TAG_LEN,
            .min_tag_size = CF_HACL_POLY1305_TAG_LEN,
            .max_tag_size = CF_HACL_POLY1305_TAG_LEN,
            .nonce_size = 0u,
            .capabilities = CRYPTO_CAP_ONESHOT,
            .generate = cf_hacl_poly1305_generate,
            .verify = cf_hacl_poly1305_verify,
        },
    },
    {
        .name = "hkdf-sha256",
        .type = CRYPTO_ALG_KDF,
        .kdf = {
            .max_output_size = CF_HACL_KDF_MAX_OUTPUT(32u),
            .min_secret_size = 0u,
            .max_secret_size = CF_HACL_MAX_LEN,
            .capabilities = CRYPTO_CAP_ONESHOT,
            .derive = cf_hacl_hkdf_sha256_derive,
            .extract = cf_hacl_hkdf_sha256_extract,
            .expand = cf_hacl_hkdf_sha256_expand,
        },
    },
    {
        .name = "hkdf-sha384",
        .type = CRYPTO_ALG_KDF,
        .kdf = {
            .max_output_size = CF_HACL_KDF_MAX_OUTPUT(48u),
            .min_secret_size = 0u,
            .max_secret_size = CF_HACL_MAX_LEN,
            .capabilities = CRYPTO_CAP_ONESHOT,
            .derive = cf_hacl_hkdf_sha384_derive,
            .extract = cf_hacl_hkdf_sha384_extract,
            .expand = cf_hacl_hkdf_sha384_expand,
        },
    },
    {
        .name = "hkdf-sha512",
        .type = CRYPTO_ALG_KDF,
        .kdf = {
            .max_output_size = CF_HACL_KDF_MAX_OUTPUT(64u),
            .min_secret_size = 0u,
            .max_secret_size = CF_HACL_MAX_LEN,
            .capabilities = CRYPTO_CAP_ONESHOT,
            .derive = cf_hacl_hkdf_sha512_derive,
            .extract = cf_hacl_hkdf_sha512_extract,
            .expand = cf_hacl_hkdf_sha512_expand,
        },
    },
    {
        .name = "chacha20",
        .type = CRYPTO_ALG_CIPHER,
        .cipher = {
            .key_size = CF_HACL_CHACHA20_KEY_LEN,
            .nonce_size = CF_HACL_CHACHA20_NONCE_LEN,
            .block_size = 0u,
            /*
             * One call is bounded by the kernel's uint32_t counter; the whole
             * (key, nonce, counter) stream is 2^38 bytes and the wrapper
             * refuses any request that would carry the block counter past
             * 2^32, so no call can wrap the keystream.
             */
            .max_data_size = CF_HACL_MAX_LEN,
            .context_size = CF_HACL_CHACHA20_CTX_SIZE,
            .context_alignment = CF_HACL_CHACHA20_CTX_ALIGN,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING |
                            CRYPTO_CAP_INPLACE,
            .xor = cf_hacl_chacha20_xor,
            .ctx_init = cf_hacl_chacha20_ctx_init,
            .ctx_xor = cf_hacl_chacha20_ctx_xor,
            .ctx_clear = cf_hacl_chacha20_ctx_clear,
        },
    },
    {
        .name = "chacha20-poly1305",
        .type = CRYPTO_ALG_AEAD,
        .aead = {
            .key_size = CF_HACL_AEAD_KEY_LEN,
            .nonce_size = CF_HACL_AEAD_NONCE_LEN,
            .tag_size = CF_HACL_AEAD_TAG_LEN,
            .min_tag_size = CF_HACL_AEAD_TAG_LEN,
            .max_tag_size = CF_HACL_AEAD_TAG_LEN,
            .max_plaintext_size = CF_HACL_MAX_LEN,
            .max_ad_size = CF_HACL_MAX_LEN,
            .nonce_policy = CRYPTO_NONCE_UNIQUE_REQUIRED,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_DETACHED |
                            CRYPTO_CAP_COMBINED | CRYPTO_CAP_INPLACE,
            .encrypt_detached = cf_hacl_chacha20poly1305_encrypt_detached,
            .decrypt_detached = cf_hacl_chacha20poly1305_decrypt_detached,
            .encrypt_combined = cf_hacl_chacha20poly1305_encrypt_combined,
            .decrypt_combined = cf_hacl_chacha20poly1305_decrypt_combined,
        },
    },
    /*
     * libsodium XChaCha20 (owner decision RD-6, variant B). The 24-byte nonce
     * is the point of the construction: it removes the nonce-unicity burden that
     * the 12-byte ChaCha20 nonce imposes, at the cost of an HChaCha20 key
     * derivation per call. max_data_size is SIZE_MAX rather than a fixed cap
     * because the kernel's block counter is 64 bits wide here, so the stream is
     * 2^70 bytes -- wider than a size_t on every supported target. The bound is
     * therefore per call against the counter, not against the length: the
     * wrapper refuses any span counter + ceil(in_len / 64) that would wrap.
     */
    {
        .name = "xchacha20",
        .type = CRYPTO_ALG_CIPHER,
        .cipher = {
            .key_size = CF_LIBSODIUM_XCHACHA20_KEY_SIZE,
            .nonce_size = CF_LIBSODIUM_XCHACHA20_NONCE_SIZE,
            .block_size = 0u,
            .max_data_size = CF_LIBSODIUM_XCHACHA20_MAX_DATA,
            .context_size = 0u,
            .context_alignment = 0u,
            .capabilities = CF_LIBSODIUM_XCHACHA20_CAPS,
            .xor = cf_libsodium_xchacha20_xor,
        },
    },
    /*
     * libsodium XChaCha20-Poly1305 (RD-6). One tag length, so min_tag_size and
     * max_tag_size both equal tag_size: a shorter tag would be a truncation this
     * construction cannot express, and the wrapper rejects it as an argument
     * error rather than reporting it as an authentication failure.
     */
    {
        .name = "xchacha20-poly1305",
        .type = CRYPTO_ALG_AEAD,
        .aead = {
            .key_size = CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE,
            .nonce_size = CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE,
            .tag_size = CF_LIBSODIUM_XCHACHAPOLY_TAG_SIZE,
            .min_tag_size = CF_LIBSODIUM_XCHACHAPOLY_TAG_SIZE,
            .max_tag_size = CF_LIBSODIUM_XCHACHAPOLY_TAG_SIZE,
            .max_plaintext_size = CF_LIBSODIUM_XCHACHAPOLY_MAX_DATA,
            .max_ad_size = SIZE_MAX,
            .nonce_policy = CRYPTO_NONCE_UNIQUE_REQUIRED,
            .capabilities = CF_LIBSODIUM_XCHACHAPOLY_CAPS,
            .encrypt_detached = cf_libsodium_xchachapoly_encrypt_detached,
            .decrypt_detached = cf_libsodium_xchachapoly_decrypt_detached,
            .encrypt_combined = cf_libsodium_xchachapoly_encrypt_combined,
            .decrypt_combined = cf_libsodium_xchachapoly_decrypt_combined,
        },
    },
    /*
     * Non-cryptographic hashes (owner decision RD-2). Seeded variants take
     * the public uint64_t seed; XXH32 refuses anything above 32 bits rather
     * than truncating. These are distribution helpers: not collision
     * resistant, not integrity protection, not for secret inputs.
     */
    {
        .name = "xxh32",
        .type = CRYPTO_ALG_FAST_HASH,
        .fast_hash = {
            .output_size = CF_XXH32_OUT_SIZE,
            .context_size = CF_XXH32_CTX_SIZE,
            .context_alignment = CF_XXH32_CTX_ALIGN,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING |
                            CRYPTO_CAP_SEEDED,
            .hash = cf_xxh32_hash,
            .hash_seeded = cf_xxh32_hash_seeded,
            .ctx_init = cf_xxh32_ctx_init,
            .ctx_init_seeded = cf_xxh32_ctx_init_seeded,
            .ctx_update = cf_xxh32_ctx_update,
            .ctx_finalize = cf_xxh32_ctx_finalize,
            .ctx_clear = cf_xxh32_ctx_clear,
        },
    },
    {
        .name = "xxh64",
        .type = CRYPTO_ALG_FAST_HASH,
        .fast_hash = {
            .output_size = CF_XXH64_OUT_SIZE,
            .context_size = CF_XXH64_CTX_SIZE,
            .context_alignment = CF_XXH64_CTX_ALIGN,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING |
                            CRYPTO_CAP_SEEDED,
            .hash = cf_xxh64_hash,
            .hash_seeded = cf_xxh64_hash_seeded,
            .ctx_init = cf_xxh64_ctx_init,
            .ctx_init_seeded = cf_xxh64_ctx_init_seeded,
            .ctx_update = cf_xxh64_ctx_update,
            .ctx_finalize = cf_xxh64_ctx_finalize,
            .ctx_clear = cf_xxh64_ctx_clear,
        },
    },
    {
        .name = "xxh3-64",
        .type = CRYPTO_ALG_FAST_HASH,
        .fast_hash = {
            .output_size = CF_XXH3_64_OUT_SIZE,
            .context_size = CF_XXH3_CTX_SIZE,
            .context_alignment = CF_XXH3_CTX_ALIGN,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING |
                            CRYPTO_CAP_SEEDED,
            .hash = cf_xxh3_64_hash,
            .hash_seeded = cf_xxh3_64_hash_seeded,
            .ctx_init = cf_xxh3_64_ctx_init,
            .ctx_init_seeded = cf_xxh3_64_ctx_init_seeded,
            .ctx_update = cf_xxh3_64_ctx_update,
            .ctx_finalize = cf_xxh3_64_ctx_finalize,
            .ctx_clear = cf_xxh3_64_ctx_clear,
        },
    },
    {
        .name = "xxh3-128",
        .type = CRYPTO_ALG_FAST_HASH,
        .fast_hash = {
            .output_size = CF_XXH3_128_OUT_SIZE,
            .context_size = CF_XXH3_CTX_SIZE,
            .context_alignment = CF_XXH3_CTX_ALIGN,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING |
                            CRYPTO_CAP_SEEDED,
            .hash = cf_xxh3_128_hash,
            .hash_seeded = cf_xxh3_128_hash_seeded,
            .ctx_init = cf_xxh3_128_ctx_init,
            .ctx_init_seeded = cf_xxh3_128_ctx_init_seeded,
            .ctx_update = cf_xxh3_128_ctx_update,
            .ctx_finalize = cf_xxh3_128_ctx_finalize,
            .ctx_clear = cf_xxh3_128_ctx_clear,
        },
    },
    {
        /* RD-9: rapidhash v3 has no streaming interface upstream, so this
         * descriptor carries no context at all and every ctx_* pointer stays
         * NULL; test_crypto rejects the opposite combination. */
        .name = "rapidhash",
        .type = CRYPTO_ALG_FAST_HASH,
        .fast_hash = {
            .output_size = CF_RAPIDHASH_OUT_SIZE,
            .context_size = 0u,
            .context_alignment = 0u,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_SEEDED,
            .hash = cf_rapidhash_hash,
            .hash_seeded = cf_rapidhash_hash_seeded,
        },
    },
    /*
     * Checksums (owner decisions RD-7, RD-8). Error-detection codes, not MACs:
     * unkeyed, linear, and trivially forgeable by anyone who may write the
     * message. They protect against transmission and storage corruption only.
     * The state is the bare register value, so any update split reproduces the
     * one-shot result; see src/foundation/wrappers/crc/cf_crc.h.
     */
    {
        .name = "crc32",
        .type = CRYPTO_ALG_CHECKSUM,
        .checksum = {
            .output_size = CF_CRC32_OUT_SIZE,
            .context_size = CF_CRC32_CTX_SIZE,
            .context_alignment = CF_CRC32_CTX_ALIGN,
            .params = &cf_crc32_params,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING,
            .checksum = cf_crc32_checksum,
            .ctx_init = cf_crc32_ctx_init,
            .ctx_update = cf_crc32_ctx_update,
            .ctx_finalize = cf_crc32_ctx_finalize,
            .ctx_clear = cf_crc32_ctx_clear,
        },
    },
    {
        .name = "crc32c",
        .type = CRYPTO_ALG_CHECKSUM,
        .checksum = {
            .output_size = CF_CRC32C_OUT_SIZE,
            .context_size = CF_CRC32C_CTX_SIZE,
            .context_alignment = CF_CRC32C_CTX_ALIGN,
            .params = &cf_crc32c_params,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING,
            .checksum = cf_crc32c_checksum,
            .ctx_init = cf_crc32c_ctx_init,
            .ctx_update = cf_crc32c_ctx_update,
            .ctx_finalize = cf_crc32c_ctx_finalize,
            .ctx_clear = cf_crc32c_ctx_clear,
        },
    },
    {
        .name = "crc64-xz",
        .type = CRYPTO_ALG_CHECKSUM,
        .checksum = {
            .output_size = CF_CRC64_XZ_OUT_SIZE,
            .context_size = CF_CRC64_XZ_CTX_SIZE,
            .context_alignment = CF_CRC64_XZ_CTX_ALIGN,
            .params = &cf_crc64_xz_params,
            .capabilities = CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING,
            .checksum = cf_crc64_xz_checksum,
            .ctx_init = cf_crc64_xz_ctx_init,
            .ctx_update = cf_crc64_xz_ctx_update,
            .ctx_finalize = cf_crc64_xz_ctx_finalize,
            .ctx_clear = cf_crc64_xz_ctx_clear,
        },
    },
#endif
};

const crypto_algorithm *crypto_get_alg(const char *name) {
    size_t i;
    if (name == NULL) return NULL;
    for (i = 0; i < sizeof crypto_registry / sizeof crypto_registry[0]; i++) {
        if (strcmp(crypto_registry[i].name, name) == 0)
            return &crypto_registry[i];
    }
    return NULL;
}

const crypto_algorithm *crypto_get_algorithms(size_t *count) {
    if (count != NULL)
        *count = sizeof crypto_registry / sizeof crypto_registry[0];
    return crypto_registry;
}
