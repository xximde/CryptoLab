/*
 * crypto -- thin production wrapper over audited cryptographic kernels.
 *
 * The library is a general-purpose minimalist cryptographic library. It
 * integrates three post-quantum kernels plus the Foundation layer (hashes,
 * XOFs, MACs, KDFs, symmetric ciphers, AEAD, non-cryptographic hashes,
 * checksums and the system RNG) in one static registry.
 *
 * Algorithms (fixed set, no configurability):
 *   - ML-KEM-1024        (mlkem-native portable reference)
 *   - sntrup1277         (libntruprime portable reference; P2.1
 *                         RNG-error-propagation kernel patch, see
 *                         src/kernels/sntrup1277/RNG_ERROR_PATCH.json)
 *   - ML-DSA-87          (mldsa-native portable reference; APPROVED_WITH_LIMITATIONS)
 *
 * Guarantees:
 *   - C17, no threads, no mutable global state, no hidden contexts, no
 *     mandatory initialization, no external cryptographic runtime
 *     dependencies. No dynamic allocation in this library's own code (the
 *     wrapper, adapters, RNG bridge and test harness); imported upstream
 *     kernels may allocate internally, and the caller never has to release
 *     anything the API produced either way.
 *   - All output buffers are provided by the caller.
 *   - Thread-safe as long as concurrent calls operate on disjoint buffers.
 *   - The returned descriptors are immutable and valid for the lifetime
 *     of the process.
 */
#ifndef CRYPTO_H
#define CRYPTO_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Algorithm kinds. The first two values are the post-quantum kinds and keep
 * their numeric values; the Foundation kinds are appended. A descriptor
 * exposes exactly one ops struct, selected by this tag.
 */
typedef enum {
    CRYPTO_ALG_KEM,
    CRYPTO_ALG_SIGN,
    CRYPTO_ALG_HASH,       /* fixed-output cryptographic digest        */
    CRYPTO_ALG_XOF,        /* extendable output (SHAKE and friends)    */
    CRYPTO_ALG_MAC,        /* keyed tag, constant-time verification    */
    CRYPTO_ALG_KDF,        /* key derivation from key material         */
    CRYPTO_ALG_PBKDF,      /* password-based (memory-hard) KDF         */
    CRYPTO_ALG_CIPHER,     /* block primitive or stream cipher         */
    CRYPTO_ALG_AEAD,       /* authenticated encryption with AD         */
    CRYPTO_ALG_FAST_HASH,  /* non-cryptographic hash                   */
    CRYPTO_ALG_CHECKSUM,   /* CRC family                               */
    CRYPTO_ALG_RNG         /* operating-system random source           */
} crypto_algorithm_type;

/*
 * Status codes. Every operation returns one of these values.
 *
 * CRYPTO_ERR_RANDOM is returned only when the operating system random
 * source failed. On this condition no output buffer contains useful key
 * material (buffers are zeroed by the library before the error is
 * reported).
 *
 * KEM decapsulation never reports CRYPTO_ERR_VERIFY: decapsulation of a
 * malformed ciphertext is a normal operation that returns CRYPTO_OK with a
 * pseudo-random shared secret (FIPS 203 implicit rejection). The library
 * therefore does not act as a ciphertext-validity oracle.
 *
 * Foundation status codes:
 *   CRYPTO_ERR_OUTPUT_TOO_SMALL -- a caller-provided output buffer is shorter
 *        than the descriptor requires. Nothing is written.
 *   CRYPTO_ERR_CONTEXT          -- the streaming context is in a state that
 *        does not allow this operation (not initialised, already finalised,
 *        or double finalised).
 *   CRYPTO_ERR_MEMORY           -- an imported upstream could not obtain the
 *        memory it needs. This is the documented OOM channel: the library
 *        itself never allocates, so the failure is reported, never retried
 *        and never converted into an abort. No output is written.
 *   CRYPTO_ERR_UNSUPPORTED      -- the operation is not provided by this
 *        algorithm (a NULL function pointer in the descriptor).
 */
typedef enum {
    CRYPTO_OK                   =  0,
    CRYPTO_ERR_INVALID_ARG      = -1,
    CRYPTO_ERR_RANDOM           = -2,
    CRYPTO_ERR_VERIFY           = -3,
    CRYPTO_ERR_INTERNAL         = -4,
    CRYPTO_ERR_OUTPUT_TOO_SMALL = -5,
    CRYPTO_ERR_CONTEXT          = -6,
    CRYPTO_ERR_MEMORY           = -7,
    CRYPTO_ERR_UNSUPPORTED      = -8
} crypto_status;

/*
 * KEM operations. All buffers are caller-provided with sizes taken from
 * the descriptor; the API never allocates a caller-visible buffer and never
 * asks the caller to free anything.
 *
 * keygen(pk, sk)          writes pk (public_key_size) and sk (secret_key_size).
 * encaps(ct, ss, pk)      writes ct (ciphertext_size) and ss (shared_secret_size),
 *                         reads pk. ct and ss must not overlap each other or pk.
 * decaps(ss, ct, sk)      writes ss (shared_secret_size), reads ct and sk.
 *                         ss must not overlap ct or sk. Returns CRYPTO_OK with a
 *                         pseudo-random ss when ct is malformed (implicit
 *                         rejection); no error code distinguishes it.
 */
typedef struct {
    size_t ciphertext_size;
    size_t shared_secret_size;

    int (*keygen)(
        uint8_t *pk,
        uint8_t *sk
    );

    int (*encaps)(
        uint8_t *ct,
        uint8_t *ss,
        const uint8_t *pk
    );

    int (*decaps)(
        uint8_t *ss,
        const uint8_t *ct,
        const uint8_t *sk
    );
} crypto_kem_ops;

/*
 * Signature operations. All buffers are caller-provided.
 *
 * The context string is fixed to the empty context (FIPS 204 pure ML-DSA,
 * ctxlen = 0); the public API deliberately exposes no context parameter.
 *
 * keygen(pk, sk)              writes pk (public_key_size) and sk (secret_key_size).
 * sign(sig, msg, msglen, sk)  writes sig (signature_size), reads msg[0..msglen)
 *                             and sk. msg may be NULL only when msglen == 0.
 *                             sig must not overlap msg or sk.
 * verify(sig, msg, msglen, pk)
 *                             reads sig (signature_size), msg[0..msglen), pk.
 *                             Returns CRYPTO_OK on a valid signature and
 *                             CRYPTO_ERR_VERIFY otherwise. All arguments are
 *                             read-only inputs.
 */
typedef struct {
    size_t signature_size;

    int (*keygen)(
        uint8_t *pk,
        uint8_t *sk
    );

    int (*sign)(
        uint8_t *sig,
        const uint8_t *msg,
        size_t msglen,
        const uint8_t *sk
    );

    int (*verify)(
        const uint8_t *sig,
        const uint8_t *msg,
        size_t msglen,
        const uint8_t *pk
    );
} crypto_sign_ops;

/*
 * Foundation: capability bits.
 *
 * A descriptor declares what it can do through `capabilities`; the matching
 * function pointer is NULL when an operation is not provided. Callers must
 * test the bit (or the pointer) before calling; the library never calls a
 * NULL member internally.
 */
#define CRYPTO_CAP_ONESHOT    0x00000001u /* single-call operation available  */
#define CRYPTO_CAP_STREAMING  0x00000002u /* ctx_* lifecycle is available     */
#define CRYPTO_CAP_RESET      0x00000004u /* ctx_reset(): reuse without init  */
#define CRYPTO_CAP_CLONE      0x00000008u /* a context may be memcpy'd        */
#define CRYPTO_CAP_SEEDED     0x00000010u /* seeded variant available         */
#define CRYPTO_CAP_DETACHED   0x00000020u /* tag separate from ciphertext     */
#define CRYPTO_CAP_COMBINED   0x00000040u /* tag appended to ciphertext       */
#define CRYPTO_CAP_INPLACE    0x00000080u /* out == in is a defined operation */
#define CRYPTO_CAP_VARIABLE   0x00000100u /* output length chosen by caller   */
#define CRYPTO_CAP_CUSTOM     0x00000200u /* name/suffix customization exists */
#define CRYPTO_CAP_PHC        0x00000400u /* PHC string encode/verify exists  */

/*
 * Foundation: nonce management contract (§14 of the design record).
 */
typedef enum {
    CRYPTO_NONCE_UNIQUE_REQUIRED = 0, /* reuse under a key breaks confidentiality
                                         and, for AEAD, authenticity            */
    CRYPTO_NONCE_MISUSE_RESISTANT  = 1 /* nonce repetition is survivable within
                                          the scheme's own security claim, but
                                          nonce management is still required    */
} crypto_nonce_policy;

/*
 * Cryptographic hash operations (CRYPTO_ALG_HASH).
 *
 * Fixed-output digests have digest_size == min_output_size == max_output_size;
 * BLAKE2 additionally accepts shorter outputs (CRYPTO_CAP_VARIABLE).
 *
 * hash(out, out_len, in, in_len)      writes out_len bytes.
 * ctx_*                                streaming over caller-owned memory of
 *                                      context_size bytes, aligned to
 *                                      context_alignment.
 * A NULL in is only allowed when in_len == 0. ctx_finalize leaves the context
 * finalised: further updates return CRYPTO_ERR_CONTEXT until ctx_reset or a
 * fresh ctx_init. Contexts are safe to share across threads only when used by
 * one thread at a time.
 */
typedef struct {
    size_t digest_size;
    size_t min_output_size;
    size_t max_output_size;
    size_t block_size;        /* inner block length, 0 when not meaningful */
    size_t context_size;
    size_t context_alignment;
    uint32_t capabilities;

    int (*hash)(uint8_t *out, size_t out_len,
                const uint8_t *in, size_t in_len);
    int (*ctx_init)(void *ctx);
    int (*ctx_update)(void *ctx, const uint8_t *in, size_t in_len);
    int (*ctx_finalize)(void *ctx, uint8_t *out, size_t out_len);
    int (*ctx_reset)(void *ctx);
    void (*ctx_clear)(void *ctx);
} crypto_hash_ops;

/*
 * Extendable output functions (CRYPTO_ALG_XOF).
 *
 * absorb()/squeeze() follow the SP 800-185 discipline: all absorb calls must
 * precede the first squeeze call, and squeeze may then run arbitrarily long,
 * including in-place over previously squeezed data. finalize() is optional and
 * only needed by constructions that must commit the input before squeezing; it
 * may be NULL. ctx_init_params() carries the function-name N and the suffix S
 * (for KangarooTwelve, N is NULL and S is the customization string); it is
 * NULL for plain SHAKE, whose parameters are empty.
 */
typedef struct {
    size_t context_size;
    size_t context_alignment;
    uint32_t capabilities;

    int (*xof)(uint8_t *out, size_t out_len,
               const uint8_t *in, size_t in_len);
    int (*ctx_init)(void *ctx);
    int (*ctx_init_params)(void *ctx,
                           const uint8_t *name, size_t name_len,
                           const uint8_t *suffix, size_t suffix_len);
    int (*absorb)(void *ctx, const uint8_t *in, size_t in_len);
    int (*finalize)(void *ctx);
    int (*squeeze)(void *ctx, uint8_t *out, size_t out_len);
    int (*ctx_reset)(void *ctx);
    void (*ctx_clear)(void *ctx);
} crypto_xof_ops;

/*
 * Message authentication codes (CRYPTO_ALG_MAC).
 *
 * Verification is constant-time in the tag: a wrong tag never leaks how many
 * bytes differ. Poly1305 is a one-time MAC: its (key, nonce) pair must never
 * be reused with a second message. nonce/nonce_len are NULL/0 for the
 * nonceless algorithms; name/suffix are the SP 800-185 customization strings
 * and are NULL/0 for every MAC except KMAC.
 */
typedef struct {
    size_t key_size;
    size_t min_key_size;
    size_t max_key_size;
    size_t tag_size;
    size_t min_tag_size;
    size_t max_tag_size;
    size_t nonce_size;
    size_t context_size;
    size_t context_alignment;
    uint32_t capabilities;

    int (*generate)(uint8_t *tag, size_t tag_len,
                    const uint8_t *key, size_t key_len,
                    const uint8_t *nonce, size_t nonce_len,
                    const uint8_t *msg, size_t msg_len);
    int (*verify)(const uint8_t *tag, size_t tag_len,
                  const uint8_t *key, size_t key_len,
                  const uint8_t *nonce, size_t nonce_len,
                  const uint8_t *msg, size_t msg_len);
    int (*generate_ext)(uint8_t *tag, size_t tag_len,
                        const uint8_t *key, size_t key_len,
                        const uint8_t *nonce, size_t nonce_len,
                        const uint8_t *name, size_t name_len,
                        const uint8_t *suffix, size_t suffix_len,
                        const uint8_t *msg, size_t msg_len);
    int (*verify_ext)(const uint8_t *tag, size_t tag_len,
                      const uint8_t *key, size_t key_len,
                      const uint8_t *nonce, size_t nonce_len,
                      const uint8_t *name, size_t name_len,
                      const uint8_t *suffix, size_t suffix_len,
                      const uint8_t *msg, size_t msg_len);
    int (*ctx_init)(void *ctx, const uint8_t *key, size_t key_len,
                    const uint8_t *nonce, size_t nonce_len);
    int (*ctx_update)(void *ctx, const uint8_t *in, size_t in_len);
    int (*ctx_generate)(void *ctx, uint8_t *tag, size_t tag_len);
    int (*ctx_verify)(void *ctx, const uint8_t *tag, size_t tag_len);
    void (*ctx_clear)(void *ctx);
} crypto_mac_ops;

/*
 * Key derivation from key material (CRYPTO_ALG_KDF).
 *
 * HKDF: derive() is the full Extract-then-Expand operation, secret is IKM,
 * salt is the optional salt and info the context string; salt or info may be
 * NULL only when their length is 0. extract() writes a prk of hash length and
 * expand() consumes a prk produced by extract() of the same descriptor.
 *
 * BLAKE3-derive-key: salt must be NULL/0; the context string is passed as
 * info and must be printable ASCII and non-empty (spec limit).
 */
typedef struct {
    size_t max_output_size;
    size_t min_secret_size;
    size_t max_secret_size;
    uint32_t capabilities;

    int (*derive)(uint8_t *out, size_t out_len,
                  const uint8_t *secret, size_t secret_len,
                  const uint8_t *salt, size_t salt_len,
                  const uint8_t *info, size_t info_len);
    int (*extract)(uint8_t *prk, size_t prk_len,
                   const uint8_t *secret, size_t secret_len,
                   const uint8_t *salt, size_t salt_len);
    int (*expand)(uint8_t *out, size_t out_len,
                  const uint8_t *prk, size_t prk_len,
                  const uint8_t *info, size_t info_len);
} crypto_kdf_ops;

/*
 * Password-based KDF (CRYPTO_ALG_PBKDF).
 *
 * Passwords are byte strings, not NUL-terminated C strings: password_len is
 * authoritative and embedded NUL bytes are part of the password. The limits
 * are the values the wrapper enforces before any computation starts, so a
 * password hash string parsed from an untrusted source can never launch an
 * unbounded computation. encode() produces a PHC string
 * ($argon2id$v=19$m=,t=,p=$salt$hash) and needs a buffer of at least
 * phc_string_capacity bytes; verify_string() re-derives from the parameters
 * inside the string and compares the tag in constant time, refusing the input
 * first if any parameter exceeds the supplied maximum.
 */
typedef struct {
    size_t min_output_size;
    size_t max_output_size;
    size_t min_salt_size;
    size_t max_salt_size;
    size_t min_password_size;
    size_t max_password_size;
    uint32_t min_memory_kib;
    uint32_t max_memory_kib;
    uint32_t min_iterations;
    uint32_t max_iterations;
    uint32_t min_lanes;
    uint32_t max_lanes;
    size_t phc_string_capacity;
    uint32_t capabilities;

    int (*derive)(uint8_t *out, size_t out_len,
                  const uint8_t *password, size_t password_len,
                  const uint8_t *salt, size_t salt_len,
                  uint32_t iterations, uint32_t memory_kib, uint32_t lanes);
    int (*encode)(char *out, size_t out_len, size_t *written,
                  const uint8_t *password, size_t password_len,
                  const uint8_t *salt, size_t salt_len,
                  uint32_t iterations, uint32_t memory_kib, uint32_t lanes);
    int (*verify_string)(const char *phc,
                         const uint8_t *password, size_t password_len,
                         uint32_t max_memory_kib, uint32_t max_iterations,
                         uint32_t max_lanes);
} crypto_pbkdf_ops;

/*
 * Symmetric primitives (CRYPTO_ALG_CIPHER).
 *
 * Block ciphers (AES) expose block_encrypt/block_decrypt over exactly
 * block_size bytes with an unexpanded key passed per call; they are not a
 * message-processing mode and no chaining is provided. Stream ciphers expose
 * xor() (one-shot from a given counter block) and a caller-owned context for
 * long messages. These primitives provide no authentication and no integrity;
 * confidentiality is lost completely if a nonce or counter is reused.
 */
typedef struct {
    size_t key_size;
    size_t nonce_size;
    size_t block_size;        /* 16 for AES, 0 for stream ciphers       */
    size_t max_data_size;
    size_t context_size;
    size_t context_alignment;
    uint32_t capabilities;

    int (*block_encrypt)(uint8_t *out, const uint8_t *in, const uint8_t *key);
    int (*block_decrypt)(uint8_t *out, const uint8_t *in, const uint8_t *key);
    int (*xor)(uint8_t *out, const uint8_t *in, size_t in_len,
               const uint8_t *key, const uint8_t *nonce, uint64_t counter);
    int (*ctx_init)(void *ctx, const uint8_t *key, const uint8_t *nonce,
                    uint64_t counter);
    int (*ctx_xor)(void *ctx, uint8_t *out, const uint8_t *in, size_t in_len);
    void (*ctx_clear)(void *ctx);
} crypto_cipher_ops;

/*
 * AEAD (CRYPTO_ALG_AEAD).
 *
 * detached: ciphertext and tag are written to separate buffers. combined:
 * the tag is appended after the ciphertext (encrypt) or expected in the last
 * tag_size bytes (decrypt). A failed authentication never hands usable
 * plaintext to the caller: decrypt_* zeroizes the plaintext output before
 * returning CRYPTO_ERR_VERIFY, whether or not the upstream wrote to it.
 * out == in is allowed only when CRYPTO_CAP_INPLACE is set.
 */
typedef struct {
    size_t key_size;
    size_t nonce_size;
    size_t tag_size;
    size_t min_tag_size;
    size_t max_tag_size;
    size_t max_plaintext_size;
    size_t max_ad_size;
    crypto_nonce_policy nonce_policy;
    uint32_t capabilities;

    int (*encrypt_detached)(uint8_t *ct, uint8_t *tag,
                            const uint8_t *pt, size_t pt_len,
                            const uint8_t *nonce, size_t nonce_len,
                            const uint8_t *ad, size_t ad_len,
                            const uint8_t *key, size_t key_len);
    int (*decrypt_detached)(uint8_t *pt, const uint8_t *ct, size_t ct_len,
                            const uint8_t *tag, size_t tag_len,
                            const uint8_t *nonce, size_t nonce_len,
                            const uint8_t *ad, size_t ad_len,
                            const uint8_t *key, size_t key_len);
    int (*encrypt_combined)(uint8_t *out, size_t out_len, size_t *written,
                            const uint8_t *pt, size_t pt_len,
                            const uint8_t *nonce, size_t nonce_len,
                            const uint8_t *ad, size_t ad_len,
                            const uint8_t *key, size_t key_len);
    int (*decrypt_combined)(uint8_t *out, size_t out_len, size_t *written,
                            const uint8_t *ct, size_t ct_len,
                            const uint8_t *nonce, size_t nonce_len,
                            const uint8_t *ad, size_t ad_len,
                            const uint8_t *key, size_t key_len);
} crypto_aead_ops;

/*
 * Non-cryptographic hashes (CRYPTO_ALG_FAST_HASH).
 *
 * These are distribution-oriented hash functions. They are not collision
 * resistant, must not be used for integrity, and must not be trusted with
 * secret inputs. Output is written little-endian (4, 8 or 16 bytes).
 */
typedef struct {
    size_t output_size;
    size_t context_size;
    size_t context_alignment;
    uint32_t capabilities;

    int (*hash)(uint8_t *out, size_t out_len,
                const uint8_t *in, size_t in_len);
    int (*hash_seeded)(uint8_t *out, size_t out_len,
                       const uint8_t *in, size_t in_len, uint64_t seed);
    int (*ctx_init)(void *ctx);
    int (*ctx_init_seeded)(void *ctx, uint64_t seed);
    int (*ctx_update)(void *ctx, const uint8_t *in, size_t in_len);
    int (*ctx_finalize)(void *ctx, uint8_t *out, size_t out_len);
    void (*ctx_clear)(void *ctx);
} crypto_fast_hash_ops;

/*
 * CRC parameters, exactly as in the catalogue reflected by the algorithm.
 */
typedef struct {
    uint64_t polynomial;
    uint64_t init_value;
    uint64_t xor_value;
    uint32_t width_bits;
    uint32_t refin;           /* 1 = reflected input  (Catalogue "RefIn")  */
    uint32_t refout;          /* 1 = reflected output (Catalogue "RefOut") */
    uint64_t check_value;     /* CRC("123456789") as an integer            */
} crypto_crc_params;

/*
 * Checksums (CRYPTO_ALG_CHECKSUM).
 *
 * Output is written little-endian over output_size bytes and the state is the
 * register value, so streaming is associative: hashing a message in arbitrary
 * blocks equals hashing it whole.
 */
typedef struct {
    size_t output_size;
    size_t context_size;
    size_t context_alignment;
    const crypto_crc_params *params;
    uint32_t capabilities;

    int (*checksum)(uint8_t *out, size_t out_len,
                    const uint8_t *in, size_t in_len);
    int (*ctx_init)(void *ctx);
    int (*ctx_update)(void *ctx, const uint8_t *in, size_t in_len);
    int (*ctx_finalize)(void *ctx, uint8_t *out, size_t out_len);
    void (*ctx_clear)(void *ctx);
} crypto_checksum_ops;

/*
 * Random number generation (CRYPTO_ALG_RNG).
 *
 * The operating-system CSPRNG, with no internal state, no fallback and no
 * seeding interface. A failure of the system source returns CRYPTO_ERR_RANDOM
 * and leaves the destination zeroed.
 */
typedef struct {
    size_t max_request_size;
    uint32_t capabilities;

    int (*random)(uint8_t *out, size_t out_len);
} crypto_rng_ops;



/*
 * Immutable algorithm descriptor. Instances live in a static const registry;
 * pointers to them remain valid for the lifetime of the process and may be
 * freely shared across threads.
 *
 * public_key_size / secret_key_size are meaningful for both post-quantum
 * kinds. The union matches `type`: read the member that corresponds to the
 * tag (kem, sign, hash, xof, mac, kdf, pbkdf, cipher, aead, fast_hash,
 * checksum, rng). For Foundation algorithms public_key_size and
 * secret_key_size are 0; key material lengths live in the ops struct.
 *
 * Buffer sizes (authoritative source: the descriptor fields; informational
 * values below come from the kernel headers):
 *
 *   kem_ml1024        pk 1568  sk 3168  ct 1568  ss 32
 *   kem_sntrup1277    pk 2067  sk 3059  ct 1847  ss 32
 *   sign_ml87         pk 2592  sk 4896  sig 4627
 *   slh-dsa-sha2-256f pk 64    sk 128   sig 49856
 */
typedef struct {
    const char *name;
    crypto_algorithm_type type;

    size_t public_key_size;
    size_t secret_key_size;

    union {
        crypto_kem_ops kem;
        crypto_sign_ops sign;
        crypto_hash_ops hash;
        crypto_xof_ops xof;
        crypto_mac_ops mac;
        crypto_kdf_ops kdf;
        crypto_pbkdf_ops pbkdf;
        crypto_cipher_ops cipher;
        crypto_aead_ops aead;
        crypto_fast_hash_ops fast_hash;
        crypto_checksum_ops checksum;
        crypto_rng_ops rng;
    };
} crypto_algorithm;

/*
 * Look up an algorithm by name. Returns NULL if name is NULL or unknown.
 *
 * Names: "kem_ml1024", "kem_sntrup1277", "sign_ml87", "slh-dsa-sha2-256f",
 * plus the Foundation names tabulated in README.md; crypto_get_algorithms()
 * reports the whole set.
 * The returned pointer is immutable and valid for the lifetime of the
 * process. No initialization is required before calling this function.
 */
const crypto_algorithm *crypto_get_alg(const char *name);

/*
 * Return the registry base and, optionally, the number of algorithms.
 * count may be NULL. The returned array is immutable, ordered, and valid
 * for the lifetime of the process.
 */
const crypto_algorithm *crypto_get_algorithms(size_t *count);

#ifdef __cplusplus
}
#endif

#endif /* CRYPTO_H */
