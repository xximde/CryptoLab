/*
 * Argon2id wrapper surface (own code).
 *
 * CryptoLab exposes the Argon2id kernel imported under
 * src/foundation/upstream/argon2 through the validation layer in cf_argon2.c.
 * The wrapper itself never allocates, never touches global state and never
 * returns a buffer the caller has to free; the kernel may malloc its working
 * memory internally (owner decision D-0) and owns that memory for the whole
 * duration of the call, so no pointer crosses this boundary.
 *
 * The caps below are enforced BEFORE any computation starts -- including before
 * the kernel is allowed to allocate -- because the upstream constants are
 * effectively unbounded on a 64-bit host (ARGON2_MAX_MEMORY is UINT32_MAX,
 * i.e. a memory_cost field in the terabytes) and because a password hash
 * string parsed from an untrusted source must never launch an unbounded
 * computation. A parameter outside these ranges is CRYPTO_ERR_INVALID_ARG and
 * nothing is computed.
 *
 * Output sizes are the Raw-interface range. The PHC encode/verify interface
 * always uses a 32-byte tag, the Argon2 reference default and the only tag
 * length CryptoLab round-trips.
 */
#ifndef CF_ARGON2_H
#define CF_ARGON2_H

#include <stddef.h>
#include <stdint.h>

/*
 * Digest version accepted by every entry point: Argon2id v1.3 (0x13).
 * CF_ARGON2ID_VERSION_LEGACY (0x10) is additionally accepted when a stored
 * PHC string declares it, because refusing it would silently break existing
 * hashes; nothing else is ever accepted.
 */
#define CF_ARGON2ID_VERSION 0x13u
#define CF_ARGON2ID_VERSION_LEGACY 0x10u

/* Derived key length, bytes. Upstream floor is 4; the ceiling is CryptoLab's
 * own choice -- a password hash is a key-derivation step, not a stream. */
#define CF_ARGON2ID_MIN_OUTPUT_SIZE 4u
#define CF_ARGON2ID_MAX_OUTPUT_SIZE 1024u

/* Salt length, bytes. Upstream floor is ARGON2_MIN_SALT_LENGTH (8); RFC 9106
 * recommends 16 bytes of fresh salt, 32 for a parallel server fleet. */
#define CF_ARGON2ID_MIN_SALT_SIZE 8u
#define CF_ARGON2ID_MAX_SALT_SIZE 256u

/* Password length, bytes. An empty password is legal Argon2 input (it simply
 * has no entropy) and rejecting it would make the wrapper disagree with every
 * Argon2 implementation a stored hash may come from. */
#define CF_ARGON2ID_MIN_PASSWORD_SIZE 0u
#define CF_ARGON2ID_MAX_PASSWORD_SIZE 0x100000u /* 1 MiB */

/* Ceiling for the two optional inputs of cf_argon2id_derive_ext: the secret
 * (pepper) and the associated data. Same reasoning as the password field. */
#define CF_ARGON2ID_MAX_AUX_SIZE 0x100000u /* 1 MiB */

/* Memory cost, KiB of blocks. The floor is upstream's ARGON2_MIN_MEMORY (8),
 * which is also the smallest value that supports a 1-lane fill. The ceiling is
 * 4 GiB: RFC 9106 section 4 recommends at most 2 GiB for the strongest setting
 * in use, so 4 GiB bounds a hostile parameter to something a real machine can
 * refuse to allocate instead of mapping terabytes. */
#define CF_ARGON2ID_MIN_MEMORY_KIB 8u
#define CF_ARGON2ID_MAX_MEMORY_KIB 4194304u /* 2^22 KiB = 4 GiB */

/* Time cost, passes over the whole memory array. Floor 1 (upstream rejects 0
 * as ARGON2_ITERATION_TOO_SMALL); ceiling 64 is far above any deployment. */
#define CF_ARGON2ID_MIN_ITERATIONS 1u
#define CF_ARGON2ID_MAX_ITERATIONS 64u

/* Lanes (parallelism parameter). RFC 9106 section 4 step 4 selects p = 4;
 * p = 8 appears in the "GPU breaker" corner. Threads are pinned to lanes by
 * the wrapper and Argon2_NO_THREADS makes the kernel run them sequentially, so
 * a larger p only costs memory, never spawns anything. */
#define CF_ARGON2ID_MIN_LANES 1u
#define CF_ARGON2ID_MAX_LANES 8u

/* Tag length used by the PHC interface, and the buffer size a caller needs for
 * encode(). Worst case for these caps is "$argon2id$v=19$m=4194304,t=64,p=8$"
 * (34 bytes, NUL excluded) + base64(256-byte salt) (343 bytes) + base64(32-byte
 * tag) (43 bytes) + two ':' separators; 512 leaves headroom. encode() returns
 * CRYPTO_ERR_OUTPUT_TOO_SMALL without writing a partial string when out_len
 * is smaller than the requirement; *written is 0 on that path, never the
 * required size. */
#define CF_ARGON2ID_PHC_TAG_SIZE 32u
#define CF_ARGON2ID_PHC_CAPACITY 512u

/* Longest PHC string verify_string() will even look at, NUL excluded. Keeps
 * the parse cheap and stops an unterminated or absurdly long hostile input
 * from being scanned without limit. Anything longer (or missing its
 * terminator inside this window) is rejected before parsing. */
#define CF_ARGON2ID_PHC_MAX_INPUT 1024u

/*
 * Raw Argon2id: out[0..out_len) = Argon2id(password, salt, ...).
 *
 * out must be writable and out_len inside [CF_ARGON2ID_MIN_OUTPUT_SIZE,
 * CF_ARGON2ID_MAX_OUTPUT_SIZE]. password may be NULL only when password_len
 * is 0; salt may not be NULL. password/salt must not overlap out. This variant
 * carries no secret and no associated data, which is the shape
 * crypto_pbkdf_ops.derive needs.
 *
 * On success returns CRYPTO_OK. On failure the call returns
 * CRYPTO_ERR_INVALID_ARG (a parameter or pointer is outside contract),
 * CRYPTO_ERR_MEMORY (the kernel could not obtain its working memory) or
 * CRYPTO_ERR_INTERNAL. Once the output span itself has been validated, every
 * failure path zeroes the whole output buffer before returning, so no partial
 * material is ever left behind; a contract violation rejected before that
 * point leaves the buffer untouched (its length is not yet trusted).
 */
int cf_argon2id_derive(uint8_t *out, size_t out_len,
                       const uint8_t *password, size_t password_len,
                       const uint8_t *salt, size_t salt_len,
                       uint32_t iterations, uint32_t memory_kib,
                       uint32_t lanes);

/*
 * Same as cf_argon2id_derive plus the two optional Argon2 inputs: a
 * pepper/secret and associated data, each either NULL with length 0 or a span
 * of at most CF_ARGON2ID_MAX_PASSWORD_SIZE bytes. They are mixed into the
 * initial hash only, never into the PHC string, so a hash produced here is
 * NOT reproducible from the encoded string alone.
 *
 * This entry point exists because crypto_pbkdf_ops has no fields for them and
 * because the RFC 9106 test vectors set both. Registry-backed callers go
 * through cf_argon2id_derive.
 */
int cf_argon2id_derive_ext(uint8_t *out, size_t out_len,
                           const uint8_t *password, size_t password_len,
                           const uint8_t *salt, size_t salt_len,
                           const uint8_t *secret, size_t secret_len,
                           const uint8_t *ad, size_t ad_len,
                           uint32_t iterations, uint32_t memory_kib,
                           uint32_t lanes);

/*
 * Derive and encode a PHC string:
 *   $argon2id$v=19$m=<memory_kib>,t=<iterations>,p=<lanes>$<salt>$<tag>
 *
 * out must be writable and at least CF_ARGON2ID_PHC_CAPACITY bytes for the
 * supplied cost parameters (smaller buffers are accepted when they fit; the
 * exact requirement is computed up front). *written receives the string length
 * excluding the NUL, and the buffer is always NUL-terminated on success.
 * The pointer may be NULL; on failure *written is set to 0. A refusal raised
 * before the derivation leaves out byte-exact; the one failure that can
 * happen after encoding started zeroizes min(out_len, capacity) bytes, so a
 * caller never sees a half-written hash string. written must not overlap
 * out, the password or the salt (then CRYPTO_ERR_INVALID_ARG and the pointer
 * is left untouched).
 *
 * The salt is caller-supplied, never generated here -- CryptoLab's randomness
 * comes from crypto_randombytes and a wrapper must not pick it implicitly.
 */
int cf_argon2id_encode(char *out, size_t out_len, size_t *written,
                       const uint8_t *password, size_t password_len,
                       const uint8_t *salt, size_t salt_len,
                       uint32_t iterations, uint32_t memory_kib,
                       uint32_t lanes);

/*
 * Verify a stored PHC string against a password.
 *
 * Every parameter taken from the string (memory cost, time cost, lanes) is
 * compared against both the wrapper caps and the caller's own maxima BEFORE
 * the kernel is entered, so a hostile string cannot request a bigger
 * computation than the caller agreed to. A maximum of 0 means "no caller
 * limit" and falls back to the wrapper cap; it can never widen one. The
 * version field must be 16 or 19 -- an omitted "$v=" field means 16, the PHC
 * convention -- and anything else, including v=17 and v=20, is refused rather
 * than silently computed with v1.3 semantics. The tag comparison is constant
 * time over the full decoded tag, which may be any length from the Argon2
 * 4-byte minimum up to the 32-byte ceiling of this interface.
 *
 * Returns CRYPTO_OK when the password matches, CRYPTO_ERR_VERIFY when it does
 * not, CRYPTO_ERR_INVALID_ARG for a string that is malformed, unsupported or
 * over any limit, and CRYPTO_ERR_MEMORY when the kernel could not allocate.
 * There is no output buffer, so nothing can leak material on any path; all
 * intermediate buffers are scrubbed on every exit.
 */
int cf_argon2id_verify_string(const char *phc,
                              const uint8_t *password, size_t password_len,
                              uint32_t max_memory_kib,
                              uint32_t max_iterations, uint32_t max_lanes);

#endif /* CF_ARGON2_H */
