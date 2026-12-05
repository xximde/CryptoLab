/*
 * cf_hacl_kernels.h -- the HACL* entry points the wrapper calls.
 *
 * Why this is a hand-written declaration list instead of the imported
 * headers: every header shipped with the KaRaMeL output pulls in
 * krml/internal/types.h, and that file spells 'unsigned __int128' to define
 * FStar_UInt128_uint128. Own code is compiled with CMAKE_C_EXTENSIONS OFF
 * plus -pedantic-errors, where that spelling is a hard error, so including
 * the upstream headers from a wrapper translation unit would make the
 * strict-class build fail for a type the wrapper never uses. The subset
 * declared here contains no 128-bit parameter at all -- the SHA-384/512
 * *_update_last entry points, which are the only ones that take one, are
 * deliberately not used (the wrapper pads those itself) -- so the wrapper is
 * independent of that typedef.
 *
 * The list is ABI-checked, not trusted: .scratch/hacl/abi_check.c compiles a
 * translation unit that includes both this header and the real upstream
 * headers. Any drift in a parameter type or count is a compile error there.
 *
 * Names are the upstream spellings; cf_hacl_namespace.h (D-7 step b) prefixes
 * them with cf_ in both the wrapper and the imported objects, so the link
 * never exposes a Hacl_* symbol.
 */
#ifndef CF_HACL_KERNELS_H
#define CF_HACL_KERNELS_H

#include <stdint.h>

/*
 * Spec_Hash_Definitions_hash_alg is 'typedef uint8_t' in the imported
 * Hacl_Streaming_Types.h; the tag values below are the macros of the same
 * file. Spelled as uint8_t here so this header needs no upstream include.
 */
#define CF_HACL_ALG_SHA3_256 ((uint8_t)8)
#define CF_HACL_ALG_SHA3_224 ((uint8_t)9)
#define CF_HACL_ALG_SHA3_384 ((uint8_t)10)
#define CF_HACL_ALG_SHA3_512 ((uint8_t)11)

/* ---- SHA-2, one-shot (Hacl_Hash_SHA2.h) -------------------------------- */
void Hacl_Hash_SHA2_hash_224(uint8_t *output, uint8_t *input,
                             uint32_t input_len);
void Hacl_Hash_SHA2_hash_256(uint8_t *output, uint8_t *input,
                             uint32_t input_len);
void Hacl_Hash_SHA2_hash_384(uint8_t *output, uint8_t *input,
                             uint32_t input_len);
void Hacl_Hash_SHA2_hash_512(uint8_t *output, uint8_t *input,
                             uint32_t input_len);

/* ---- SHA-2, allocation-free streaming (internal/Hacl_Hash_SHA2.h) -------
 * *_update_nblocks takes a BYTE length and processes len / block_len whole
 * blocks from it; the caller must not hand it a partial trailing block. */
void Hacl_Hash_SHA2_sha224_init(uint32_t *hash);
void Hacl_Hash_SHA2_sha224_update_nblocks(uint32_t len, uint8_t *b,
                                          uint32_t *st);
void Hacl_Hash_SHA2_sha224_finish(uint32_t *st, uint8_t *h);
void Hacl_Hash_SHA2_sha256_init(uint32_t *hash);
void Hacl_Hash_SHA2_sha256_update_nblocks(uint32_t len, uint8_t *b,
                                          uint32_t *st);
void Hacl_Hash_SHA2_sha256_finish(uint32_t *st, uint8_t *h);
void Hacl_Hash_SHA2_sha384_init(uint64_t *hash);
void Hacl_Hash_SHA2_sha384_update_nblocks(uint32_t len, uint8_t *b,
                                          uint64_t *st);
void Hacl_Hash_SHA2_sha384_finish(uint64_t *st, uint8_t *h);
void Hacl_Hash_SHA2_sha512_init(uint64_t *hash);
void Hacl_Hash_SHA2_sha512_update_nblocks(uint32_t len, uint8_t *b,
                                          uint64_t *st);
void Hacl_Hash_SHA2_sha512_finish(uint64_t *st, uint8_t *h);

/* ---- SHA-3 (Hacl_Hash_SHA3.h, internal/Hacl_Hash_SHA3.h) ----------------
 * update_multi takes a BLOCK count, update_last absorbs the trailing
 * input_len bytes (0 <= input_len <= block_len) with the domain suffix and
 * the 0x80 bit, and permutes; for the fixed-output variants the digest is
 * then the little-endian serialization of the state, because the squeeze
 * loop in the upstream digest runs output_len / rate times and hash_len is
 * below the rate. All three take the raw state pointer, so the streaming
 * contexts stay allocation-free even though the upstream streaming API
 * (Hacl_Hash_SHA3_state_malloc and friends) does not. */
void Hacl_Hash_SHA3_sha3_224(uint8_t *output, uint8_t *input,
                             uint32_t input_len);
void Hacl_Hash_SHA3_sha3_256(uint8_t *output, uint8_t *input,
                             uint32_t input_len);
void Hacl_Hash_SHA3_sha3_384(uint8_t *output, uint8_t *input,
                             uint32_t input_len);
void Hacl_Hash_SHA3_sha3_512(uint8_t *output, uint8_t *input,
                             uint32_t input_len);
void Hacl_Hash_SHA3_init_(uint8_t a, uint64_t *s);
void Hacl_Hash_SHA3_update_multi_sha3(uint8_t a, uint64_t *s, uint8_t *blocks,
                                      uint32_t n_blocks);
void Hacl_Hash_SHA3_update_last_sha3(uint8_t a, uint64_t *s, uint8_t *input,
                                     uint32_t input_len);
/* SHAKE one-shot: the whole sponge lives on the kernel stack and exactly
 * output_len bytes are written, so this is the allocation-free spelling of
 * the XOF. The incremental variants exist only for SHAKE128 in this
 * extraction, which is why the XOF entry points stay one-shot (streaming
 * extendable output is XKCP's, D-6). */
void Hacl_Hash_SHA3_shake128(uint8_t *output, uint32_t output_len,
                             uint8_t *input, uint32_t input_len);
void Hacl_Hash_SHA3_shake256(uint8_t *output, uint32_t output_len,
                             uint8_t *input, uint32_t input_len);

/* ---- HMAC (Hacl_HMAC.h) -------------------------------------------------
 * void return, fixed stack buffers inside, no length guard: any key length
 * is accepted and hashed if longer than the block. */
void Hacl_HMAC_compute_sha2_224(uint8_t *dst, uint8_t *key, uint32_t key_len,
                                uint8_t *data, uint32_t data_len);
void Hacl_HMAC_compute_sha2_256(uint8_t *dst, uint8_t *key, uint32_t key_len,
                                uint8_t *data, uint32_t data_len);
void Hacl_HMAC_compute_sha2_384(uint8_t *dst, uint8_t *key, uint32_t key_len,
                                uint8_t *data, uint32_t data_len);
void Hacl_HMAC_compute_sha2_512(uint8_t *dst, uint8_t *key, uint32_t key_len,
                                uint8_t *data, uint32_t data_len);
void Hacl_HMAC_compute_sha3_224(uint8_t *dst, uint8_t *key, uint32_t key_len,
                                uint8_t *data, uint32_t data_len);
void Hacl_HMAC_compute_sha3_256(uint8_t *dst, uint8_t *key, uint32_t key_len,
                                uint8_t *data, uint32_t data_len);
void Hacl_HMAC_compute_sha3_384(uint8_t *dst, uint8_t *key, uint32_t key_len,
                                uint8_t *data, uint32_t data_len);
void Hacl_HMAC_compute_sha3_512(uint8_t *dst, uint8_t *key, uint32_t key_len,
                                uint8_t *data, uint32_t data_len);

/* ---- HKDF over SHA-2 (Hacl_HKDF.h) -------------------------------------
 * extract is HMAC(salt, ikm); expand builds T(i) blocks and uses a stack
 * array of prklen + infolen + 1 bytes, which is why info_len is capped by
 * the wrapper before the call (CF_HACL_KDF_INFO_LIMIT). */
void Hacl_HKDF_extract_sha2_256(uint8_t *prk, uint8_t *salt, uint32_t saltlen,
                                uint8_t *ikm, uint32_t ikmlen);
void Hacl_HKDF_expand_sha2_256(uint8_t *okm, uint8_t *prk, uint32_t prklen,
                               uint8_t *info, uint32_t infolen, uint32_t len);
void Hacl_HKDF_extract_sha2_384(uint8_t *prk, uint8_t *salt, uint32_t saltlen,
                                uint8_t *ikm, uint32_t ikmlen);
void Hacl_HKDF_expand_sha2_384(uint8_t *okm, uint8_t *prk, uint32_t prklen,
                               uint8_t *info, uint32_t infolen, uint32_t len);
void Hacl_HKDF_extract_sha2_512(uint8_t *prk, uint8_t *salt, uint32_t saltlen,
                                uint8_t *ikm, uint32_t ikmlen);
void Hacl_HKDF_expand_sha2_512(uint8_t *okm, uint8_t *prk, uint32_t prklen,
                               uint8_t *info, uint32_t infolen, uint32_t len);

/* ---- Poly1305 (Hacl_MAC_Poly1305.h) ------------------------------------
 * key is the 32-byte one-time key (r || s); the clamp happens inside. */
void Hacl_MAC_Poly1305_mac(uint8_t *output, uint8_t *input,
                           uint32_t input_len, uint8_t *key);

/* ---- ChaCha20 (Hacl_Chacha20.h) ----------------------------------------
 * ctr is a 32-bit BLOCK index; the kernel counts blocks up from it, so a
 * resume must pass the index of the next unused block. */
void Hacl_Chacha20_chacha20_encrypt(uint32_t len, uint8_t *out, uint8_t *text,
                                    uint8_t *key, uint8_t *n, uint32_t ctr);

/* ---- ChaCha20-Poly1305 AEAD (Hacl_AEAD_Chacha20Poly1305.h) -------------
 * decrypt authenticates before it decrypts and leaves output untouched on
 * tag mismatch; 0 is success, 1 is authentication failure. */
void Hacl_AEAD_Chacha20Poly1305_encrypt(uint8_t *output, uint8_t *tag,
                                        uint8_t *input, uint32_t input_len,
                                        uint8_t *data, uint32_t data_len,
                                        uint8_t *key, uint8_t *nonce);
uint32_t Hacl_AEAD_Chacha20Poly1305_decrypt(uint8_t *output, uint8_t *input,
                                            uint32_t input_len,
                                            uint8_t *data, uint32_t data_len,
                                            uint8_t *key, uint8_t *nonce,
                                            uint8_t *tag);

#endif /* CF_HACL_KERNELS_H */
