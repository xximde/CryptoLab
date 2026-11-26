/*
 * crypto -- minimal production wrapper over audited cryptographic kernels.
 *
 * The library is a general-purpose minimalist cryptographic library; the
 * current release integrates three post-quantum kernels. Hash functions,
 * symmetric encryption, AEAD and KDFs will join the same registry later.
 *
 * Algorithms (fixed set, no configurability):
 *   - ML-KEM-1024        (mlkem-native portable reference)
 *   - sntrup1277         (libntruprime portable reference; P2.1
 *                         RNG-error-propagation kernel patch, see
 *                         src/kernels/sntrup1277/RNG_ERROR_PATCH.json)
 *   - ML-DSA-87          (mldsa-native portable reference; APPROVED_WITH_LIMITATIONS)
 *
 * Guarantees:
 *   - C17, no dynamic allocation, no threads, no mutable global state,
 *     no hidden contexts, no mandatory initialization, no external
 *     cryptographic runtime dependencies.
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
 * Algorithm kinds.
 */
typedef enum {
    CRYPTO_ALG_KEM,
    CRYPTO_ALG_SIGN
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
 */
typedef enum {
    CRYPTO_OK              =  0,
    CRYPTO_ERR_INVALID_ARG = -1,
    CRYPTO_ERR_RANDOM      = -2,
    CRYPTO_ERR_VERIFY      = -3,
    CRYPTO_ERR_INTERNAL    = -4
} crypto_status;

/*
 * KEM operations. All buffers are caller-provided with sizes taken from
 * the descriptor; the library never allocates.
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
 * Immutable algorithm descriptor. Instances live in a static const registry;
 * pointers to them remain valid for the lifetime of the process and may be
 * freely shared across threads.
 *
 * public_key_size / secret_key_size are meaningful for both kinds.
 * The union matches `type`: read `kem` when type == CRYPTO_ALG_KEM and
 * `sign` when type == CRYPTO_ALG_SIGN.
 *
 * Buffer sizes (authoritative source: the descriptor fields; informational
 * values below come from the kernel headers):
 *
 *   kem_ml1024        pk 1568  sk 3168  ct 1568  ss 32
 *   kem_sntrup1277    pk 2067  sk 3059  ct 1847  ss 32
 *   sign_ml87         pk 2592  sk 4896  sig 4627
 */
typedef struct {
    const char *name;
    crypto_algorithm_type type;

    size_t public_key_size;
    size_t secret_key_size;

    union {
        crypto_kem_ops kem;
        crypto_sign_ops sign;
    };
} crypto_algorithm;

/*
 * Look up an algorithm by name. Returns NULL if name is NULL or unknown.
 *
 * Names: "kem_ml1024", "kem_sntrup1277", "sign_ml87".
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
