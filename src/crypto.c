/*
 * Immutable static registry and the two exported lookup functions.
 *
 * The registry is a const array with designated initializers: the PQ fixed
 * set (sntrup1277 uses the P2.1 approved RNG-error-propagation kernel patch,
 * see adapters/sntrup1277.c) and the Foundation algorithms of the approved
 * registry tables. Which entries a build contains is decided by
 * cmake/CryptoComposition.cmake; the guards in the array below are the only
 * place that decision appears in C. Lookup is a plain strcmp loop over the
 * array; no dynamic state exists anywhere in the library.
 */
#include <stddef.h>
#include <string.h>

#include "adapters.h"
#include "crypto.h"
#include "sizes.h"
#include "crypto_composition.h"
#if CRYPTO_COMPOSITION_HAS_FOUNDATION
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

#if CRYPTO_ENABLE_ALG_CRC32 || CRYPTO_ENABLE_ALG_CRC32C || CRYPTO_ENABLE_ALG_CRC64_XZ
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

/*
 * Parameter tables of the registry: one row per numeric parameter an entry
 * accepts, with every bound taken from the same wrapper constant that the
 * enforcing check uses. A table therefore cannot drift from the code it
 * documents, and the check_param_tables gate compares the two.
 *
 * Stage convention (design 5.2, 6.1): CRYPTO_PARAM_STAGE_AT_INIT is reserved
 * for values that ctx_init_ex sets, and that slot exists only in the hash and
 * mac families. Arguments fixed at an initialisation call that has its own
 * signature -- ctx_init_params(), *_ext(), ctx_init_seeded() -- are
 * AT_OPERATION rows whose modes name the path that takes them, so a consumer
 * never meets an AT_INIT row it has no way to pass.
 */

/* Rows of the tables below. Absent fields stay zero, which is the documented
 * value for them: flags 0, rule NONE, other_id 0, step 0, set NULL. */
#define PT_OP      CRYPTO_PARAM_STAGE_AT_OPERATION
#define PT_INIT    CRYPTO_PARAM_STAGE_AT_INIT
#define PT_ONE     CRYPTO_MODE_ONE_SHOT
#define PT_STREAM  CRYPTO_MODE_STREAMING
#define PT_ANY     (CRYPTO_MODE_ONE_SHOT | CRYPTO_MODE_STREAMING)

#define PT_FIX(id_, stage_, modes_, v_)                                        \
    { .id = (id_),                                                             \
      .shape = CRYPTO_PARAM_SHAPE_FIXED,                                       \
      .stage = (stage_),                                                       \
      .modes = (modes_),                                                       \
      .min = (v_),                                                             \
      .max = (v_) }

#define PT_RANGE(id_, stage_, modes_, lo_, hi_)                                \
    { .id = (id_),                                                             \
      .shape = CRYPTO_PARAM_SHAPE_RANGE,                                       \
      .stage = (stage_),                                                       \
      .modes = (modes_),                                                       \
      .min = (lo_),                                                            \
      .max = (hi_) }

#define PT_RANGE_OPT(id_, stage_, modes_, lo_, hi_)                            \
    { .id = (id_),                                                             \
      .shape = CRYPTO_PARAM_SHAPE_RANGE,                                       \
      .stage = (stage_),                                                       \
      .modes = (modes_),                                                       \
      .flags = CRYPTO_PARAM_F_OPTIONAL,                                        \
      .min = (lo_),                                                            \
      .max = (hi_) }

/* min and max repeat the first and last element of the set because indexing a
 * file-scope array is not a constant expression in C17. */
#define PT_SET(id_, stage_, modes_, set_, lo_, hi_)                            \
    { .id = (id_),                                                             \
      .shape = CRYPTO_PARAM_SHAPE_SET,                                         \
      .stage = (stage_),                                                       \
      .modes = (modes_),                                                       \
      .min = (lo_),                                                            \
      .max = (hi_),                                                            \
      .set = (set_),                                                           \
      .set_len = (size_t)(sizeof(set_) / sizeof((set_)[0])) }

#define PT_DEP(id_, stage_, modes_, rule_, other_, lo_, hi_, step_)             \
    { .id = (id_),                                                             \
      .shape = CRYPTO_PARAM_SHAPE_DEPENDS,                                     \
      .stage = (stage_),                                                       \
      .modes = (modes_),                                                       \
      .rule = (rule_),                                                         \
      .other_id = (other_),                                                    \
      .min = (lo_),                                                            \
      .max = (hi_),                                                            \
      .step = (step_) }

#define PT_COUNT(t_) ((uint32_t)(sizeof(t_) / sizeof((t_)[0])))

/*
 * Entries that take no numeric parameter: the model is present and empty
 * (design 7.1, 7.2, 7.11). param_count is 0, so no consumer reads this row;
 * its id deliberately lies outside the closed dictionary so that a caller or a
 * tool which ignores param_count fails an invariant instead of finding a
 * plausible FIXED parameter.
 */
static const crypto_param_desc crypto_param_none[1] = {
    { .id = UINT16_MAX,
      .shape = CRYPTO_PARAM_SHAPE_FIXED,
      .stage = PT_OP,
      .modes = 0u,
      .min = 0u,
      .max = 0u },
};

#if CRYPTO_COMPOSITION_HAS_FOUNDATION
#if CRYPTO_ENABLE_ALG_SYSTEM_RNG
static const crypto_param_desc tbl_system_rng[] = {
    /* The BCrypt bridge refuses a request wider than one ULONG; the legacy
     * max_request_size carries the same number and means nothing else (5.4-1). */
    PT_RANGE(CRYPTO_PARAM_MAX_REQUEST, PT_OP, PT_ONE, 1u, CF_RNG_MAX_REQUEST),
};
#endif /* CRYPTO_ENABLE_ALG_SYSTEM_RNG */

#if CRYPTO_ENABLE_ALG_BLAKE2B
static const crypto_param_desc tbl_blake2b[] = {
    /* One id at two stages is the answer to OQ-10: the one-shot takes any
     * length, the streaming length is fixed at init and ctx_finalize then
     * requires it back (cf_blake2.c:195-212). */
    PT_RANGE_OPT(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ANY, 1u, CF_BLAKE2B_OUT_MAX),
    PT_RANGE_OPT(CRYPTO_PARAM_OUTPUT_SIZE, PT_INIT, PT_STREAM, 1u, CF_BLAKE2B_OUT_MAX),
};
#endif /* CRYPTO_ENABLE_ALG_BLAKE2B */

#if CRYPTO_ENABLE_ALG_BLAKE2S
static const crypto_param_desc tbl_blake2s[] = {
    PT_RANGE_OPT(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ANY, 1u, CF_BLAKE2S_OUT_MAX),
    PT_RANGE_OPT(CRYPTO_PARAM_OUTPUT_SIZE, PT_INIT, PT_STREAM, 1u, CF_BLAKE2S_OUT_MAX),
};
#endif /* CRYPTO_ENABLE_ALG_BLAKE2S */

/* Fixed-output digests: the only accepted length is the digest itself, in both
 * modes, so the table says what the descriptor's digest_size already means. */
#if CRYPTO_ENABLE_ALG_SHA224
static const crypto_param_desc tbl_sha224[] = {
    PT_FIX(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ANY, 28u),
};
#endif /* CRYPTO_ENABLE_ALG_SHA224 */
#if CRYPTO_ENABLE_ALG_SHA256
static const crypto_param_desc tbl_sha256[] = {
    PT_FIX(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ANY, 32u),
};
#endif /* CRYPTO_ENABLE_ALG_SHA256 */
#if CRYPTO_ENABLE_ALG_SHA384
static const crypto_param_desc tbl_sha384[] = {
    PT_FIX(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ANY, 48u),
};
#endif /* CRYPTO_ENABLE_ALG_SHA384 */
#if CRYPTO_ENABLE_ALG_SHA512
static const crypto_param_desc tbl_sha512[] = {
    PT_FIX(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ANY, 64u),
};
#endif /* CRYPTO_ENABLE_ALG_SHA512 */
#if CRYPTO_ENABLE_ALG_SHA3_224
static const crypto_param_desc tbl_sha3_224[] = {
    PT_FIX(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ANY, 28u),
};
#endif /* CRYPTO_ENABLE_ALG_SHA3_224 */
#if CRYPTO_ENABLE_ALG_SHA3_256
static const crypto_param_desc tbl_sha3_256[] = {
    PT_FIX(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ANY, 32u),
};
#endif /* CRYPTO_ENABLE_ALG_SHA3_256 */
#if CRYPTO_ENABLE_ALG_SHA3_384
static const crypto_param_desc tbl_sha3_384[] = {
    PT_FIX(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ANY, 48u),
};
#endif /* CRYPTO_ENABLE_ALG_SHA3_384 */
#if CRYPTO_ENABLE_ALG_SHA3_512
static const crypto_param_desc tbl_sha3_512[] = {
    PT_FIX(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ANY, 64u),
};
#endif /* CRYPTO_ENABLE_ALG_SHA3_512 */

#if CRYPTO_ENABLE_ALG_SHAKE128
static const crypto_param_desc tbl_shake128[] = {
    /* No wrapper-side ceiling: the sponge squeezes as far as size_t reaches
     * (design 5.4-5). */
    PT_RANGE(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ANY, 1u, SIZE_MAX),
};
#endif /* CRYPTO_ENABLE_ALG_SHAKE128 */
#if CRYPTO_ENABLE_ALG_SHAKE256
static const crypto_param_desc tbl_shake256[] = {
    PT_RANGE(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ANY, 1u, SIZE_MAX),
};
#endif /* CRYPTO_ENABLE_ALG_SHAKE256 */

#if CRYPTO_ENABLE_ALG_BLAKE3
static const crypto_param_desc tbl_blake3[] = {
    PT_RANGE(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ANY, 1u,
             CF_BLAKE3_XOF_MAX_OUTPUT),
};
#endif /* CRYPTO_ENABLE_ALG_BLAKE3 */

#if CRYPTO_ENABLE_ALG_CSHAKE128
static const crypto_param_desc tbl_cshake128[] = {
    PT_RANGE(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ANY, 1u, CF_XKCP_MAX_BYTES),
    /* N and S reach the library only through ctx_init_params(); the one-shot
     * xof() slot has no customization string. Above
     * CF_XKCP_CSHAKE_PARAM_MAX the pair is not cached and ctx_reset reports
     * UNSUPPORTED (cf_xkcp.c:290), which a window cannot express. */
    PT_RANGE_OPT(CRYPTO_PARAM_CUSTOM_SIZE, PT_OP, PT_STREAM, 0u,
                 CF_XKCP_MAX_BYTES),
};
#endif /* CRYPTO_ENABLE_ALG_CSHAKE128 */
#if CRYPTO_ENABLE_ALG_CSHAKE256
static const crypto_param_desc tbl_cshake256[] = {
    PT_RANGE(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ANY, 1u, CF_XKCP_MAX_BYTES),
    PT_RANGE_OPT(CRYPTO_PARAM_CUSTOM_SIZE, PT_OP, PT_STREAM, 0u,
                 CF_XKCP_MAX_BYTES),
};
#endif /* CRYPTO_ENABLE_ALG_CSHAKE256 */

#if CRYPTO_ENABLE_ALG_TURBOSHAKE128
static const crypto_param_desc tbl_turboshake128[] = {
    PT_RANGE(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ANY, 1u, SIZE_MAX),
    /* The suffix IS the domain-separation byte: length 0 selects the default,
     * length 1 supplies it (cf_xkcp.c:429-435). The value domain D in
     * 0x01..0x7F is not a size and stays code validation (design 7.13-1). */
    PT_RANGE_OPT(CRYPTO_PARAM_CUSTOM_SIZE, PT_OP, PT_STREAM, 0u, 1u),
};
#endif /* CRYPTO_ENABLE_ALG_TURBOSHAKE128 */
#if CRYPTO_ENABLE_ALG_TURBOSHAKE256
static const crypto_param_desc tbl_turboshake256[] = {
    PT_RANGE(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ANY, 1u, SIZE_MAX),
    PT_RANGE_OPT(CRYPTO_PARAM_CUSTOM_SIZE, PT_OP, PT_STREAM, 0u, 1u),
};
#endif /* CRYPTO_ENABLE_ALG_TURBOSHAKE256 */

#if CRYPTO_ENABLE_ALG_KT128
static const crypto_param_desc tbl_kt128[] = {
    PT_RANGE(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ANY, 1u, SIZE_MAX),
    /* KangarooTwelve has no function name N; only C is buffered, and only up
     * to the context cache (cf_xkcp.c:645-650). */
    PT_RANGE(CRYPTO_PARAM_CUSTOM_SIZE, PT_OP, PT_STREAM, 0u,
             CF_XKCP_KT_CUSTOM_MAX),
};
#endif /* CRYPTO_ENABLE_ALG_KT128 */
#if CRYPTO_ENABLE_ALG_KT256
static const crypto_param_desc tbl_kt256[] = {
    PT_RANGE(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ANY, 1u, SIZE_MAX),
    PT_RANGE(CRYPTO_PARAM_CUSTOM_SIZE, PT_OP, PT_STREAM, 0u,
             CF_XKCP_KT_CUSTOM_MAX),
};
#endif /* CRYPTO_ENABLE_ALG_KT256 */

#if CRYPTO_ENABLE_ALG_BLAKE2B_KEYED
static const crypto_param_desc tbl_blake2b_keyed[] = {
    /* The key length arrives as an argument of generate/verify/ctx_init, never
     * as a value ctx_init_ex sets, so it is an operation-stage row. */
    PT_RANGE(CRYPTO_PARAM_KEY_SIZE, PT_OP, PT_ANY, 1u, CF_BLAKE2B_OUT_MAX),
    /* One stage only, unlike the unkeyed hash above: a keyed context needs its
     * key to initialise, and ctx_init_ex carries no key, so the streaming tag
     * stays the full length the key-init folded into the parameter block
     * (cf_blake2.c:307; design 7.13-6). Truncate the returned tag instead. */
    PT_RANGE_OPT(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ANY, 1u, CF_BLAKE2B_OUT_MAX),
};
#endif /* CRYPTO_ENABLE_ALG_BLAKE2B_KEYED */
#if CRYPTO_ENABLE_ALG_BLAKE2S_KEYED
static const crypto_param_desc tbl_blake2s_keyed[] = {
    PT_RANGE(CRYPTO_PARAM_KEY_SIZE, PT_OP, PT_ANY, 1u, CF_BLAKE2S_OUT_MAX),
    PT_RANGE_OPT(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ANY, 1u, CF_BLAKE2S_OUT_MAX),
};
#endif /* CRYPTO_ENABLE_ALG_BLAKE2S_KEYED */

#if CRYPTO_ENABLE_ALG_BLAKE3_KEYED
static const crypto_param_desc tbl_blake3_keyed[] = {
    /* The standard allows a variable tag; this build exposes the 32-byte full
     * tag only, which is a narrowing of the implementation (design 7.13-3). */
    PT_FIX(CRYPTO_PARAM_KEY_SIZE, PT_OP, PT_ANY, CF_BLAKE3_KEY_LEN),
    PT_FIX(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ANY, CF_BLAKE3_OUT_LEN),
};
#endif /* CRYPTO_ENABLE_ALG_BLAKE3_KEYED */

#if CRYPTO_ENABLE_ALG_SIPHASH_2_4
static const crypto_param_desc tbl_siphash_2_4[] = {
    PT_FIX(CRYPTO_PARAM_KEY_SIZE, PT_OP, PT_ONE, CF_SIPHASH_24_KEY_SIZE),
    PT_FIX(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ONE, CF_SIPHASH_24_TAG_SIZE),
};
#endif /* CRYPTO_ENABLE_ALG_SIPHASH_2_4 */

#if CRYPTO_ENABLE_ALG_KMAC128
static const crypto_param_desc tbl_kmac128[] = {
    /* 2^61-1 is the SP 800-185 ceiling the wrapper checks, not a sentinel. The
     * default key length is the descriptor's key_size (32) -- design 7.13-4,
     * read from the live registry dump rather than guessed. */
    PT_RANGE_OPT(CRYPTO_PARAM_KEY_SIZE, PT_OP, PT_ANY, CF_XKCP_KMAC128_KEY_MIN,
                 CF_XKCP_MAX_BYTES),
    PT_RANGE_OPT(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ANY, CF_XKCP_KMAC_TAG_MIN,
                 CF_XKCP_MAX_BYTES),
    /* Only generate_ext()/verify_ext() carry the strings, and N must be NULL/0
     * or "KMAC": a value rule, not a size (design 7.13-1). */
    PT_RANGE(CRYPTO_PARAM_CUSTOM_SIZE, PT_OP, PT_ONE, 0u, CF_XKCP_MAX_BYTES),
};
#endif /* CRYPTO_ENABLE_ALG_KMAC128 */
#if CRYPTO_ENABLE_ALG_KMAC256
static const crypto_param_desc tbl_kmac256[] = {
    PT_RANGE_OPT(CRYPTO_PARAM_KEY_SIZE, PT_OP, PT_ANY, CF_XKCP_KMAC256_KEY_MIN,
                 CF_XKCP_MAX_BYTES),
    PT_RANGE_OPT(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ANY, CF_XKCP_KMAC_TAG_MIN,
                 CF_XKCP_MAX_BYTES),
    PT_RANGE(CRYPTO_PARAM_CUSTOM_SIZE, PT_OP, PT_ONE, 0u, CF_XKCP_MAX_BYTES),
};
#endif /* CRYPTO_ENABLE_ALG_KMAC256 */

/* HMAC exposes the full tag only: the wrapper rejects a shorter tag_len rather
 * than truncating, so no CRYPTO_CAP_VARIABLE and no optional row. */
#if CRYPTO_ENABLE_ALG_HMAC_SHA256
static const crypto_param_desc tbl_hmac_sha256[] = {
    PT_RANGE(CRYPTO_PARAM_KEY_SIZE, PT_OP, PT_ONE, 1u, CF_HACL_MAX_LEN),
    PT_FIX(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ONE, 32u),
};
#endif /* CRYPTO_ENABLE_ALG_HMAC_SHA256 */
#if CRYPTO_ENABLE_ALG_HMAC_SHA384
static const crypto_param_desc tbl_hmac_sha384[] = {
    PT_RANGE(CRYPTO_PARAM_KEY_SIZE, PT_OP, PT_ONE, 1u, CF_HACL_MAX_LEN),
    PT_FIX(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ONE, 48u),
};
#endif /* CRYPTO_ENABLE_ALG_HMAC_SHA384 */
#if CRYPTO_ENABLE_ALG_HMAC_SHA512
static const crypto_param_desc tbl_hmac_sha512[] = {
    PT_RANGE(CRYPTO_PARAM_KEY_SIZE, PT_OP, PT_ONE, 1u, CF_HACL_MAX_LEN),
    PT_FIX(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ONE, 64u),
};
#endif /* CRYPTO_ENABLE_ALG_HMAC_SHA512 */
#if CRYPTO_ENABLE_ALG_HMAC_SHA3_256
static const crypto_param_desc tbl_hmac_sha3_256[] = {
    PT_RANGE(CRYPTO_PARAM_KEY_SIZE, PT_OP, PT_ONE, 1u, CF_HACL_MAX_LEN),
    PT_FIX(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ONE, 32u),
};
#endif /* CRYPTO_ENABLE_ALG_HMAC_SHA3_256 */
#if CRYPTO_ENABLE_ALG_HMAC_SHA3_384
static const crypto_param_desc tbl_hmac_sha3_384[] = {
    PT_RANGE(CRYPTO_PARAM_KEY_SIZE, PT_OP, PT_ONE, 1u, CF_HACL_MAX_LEN),
    PT_FIX(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ONE, 48u),
};
#endif /* CRYPTO_ENABLE_ALG_HMAC_SHA3_384 */
#if CRYPTO_ENABLE_ALG_HMAC_SHA3_512
static const crypto_param_desc tbl_hmac_sha3_512[] = {
    PT_RANGE(CRYPTO_PARAM_KEY_SIZE, PT_OP, PT_ONE, 1u, CF_HACL_MAX_LEN),
    PT_FIX(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ONE, 64u),
};
#endif /* CRYPTO_ENABLE_ALG_HMAC_SHA3_512 */

#if CRYPTO_ENABLE_ALG_POLY1305
static const crypto_param_desc tbl_poly1305[] = {
    PT_FIX(CRYPTO_PARAM_KEY_SIZE, PT_OP, PT_ONE, CF_HACL_POLY1305_KEY_LEN),
    PT_FIX(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ONE, CF_HACL_POLY1305_TAG_LEN),
};
#endif /* CRYPTO_ENABLE_ALG_POLY1305 */

#if CRYPTO_ENABLE_ALG_BLAKE3_DERIVE_KEY
static const crypto_param_desc tbl_blake3_derive_key[] = {
    PT_RANGE(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ONE, 1u,
             CF_BLAKE3_KDF_MAX_OUTPUT),
    PT_RANGE_OPT(CRYPTO_PARAM_SECRET_SIZE, PT_OP, PT_ONE, 0u, SIZE_MAX),
    /* Passed as info; salt must be NULL/0. The context string must be
     * non-empty printable ASCII (cf_blake3.c:272-279) -- the character domain
     * is not a size (design 7.13-1). */
    PT_RANGE(CRYPTO_PARAM_CUSTOM_SIZE, PT_OP, PT_ONE, 1u, CF_BLAKE3_CONTEXT_MAX),
};
#endif /* CRYPTO_ENABLE_ALG_BLAKE3_DERIVE_KEY */

#if CRYPTO_ENABLE_ALG_HKDF_SHA256
static const crypto_param_desc tbl_hkdf_sha256[] = {
    /* modes 0: a descriptive source row. It takes no argument anywhere and is
     * the constant a dependency would point at (design 5.3). */
    PT_FIX(CRYPTO_PARAM_HASHLEN, PT_OP, 0u, 32u),
    PT_RANGE(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ONE, 1u,
             CF_HACL_KDF_MAX_OUTPUT(32u)),
    PT_RANGE(CRYPTO_PARAM_SECRET_SIZE, PT_OP, PT_ONE, 0u, CF_HACL_MAX_LEN),
    PT_RANGE(CRYPTO_PARAM_SALT_SIZE, PT_OP, PT_ONE, 0u, CF_HACL_MAX_LEN),
    PT_RANGE_OPT(CRYPTO_PARAM_INFO_SIZE, PT_OP, PT_ONE, 0u,
                 CF_HACL_KDF_INFO_LIMIT),
};
#endif /* CRYPTO_ENABLE_ALG_HKDF_SHA256 */
#if CRYPTO_ENABLE_ALG_HKDF_SHA384
static const crypto_param_desc tbl_hkdf_sha384[] = {
    PT_FIX(CRYPTO_PARAM_HASHLEN, PT_OP, 0u, 48u),
    PT_RANGE(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ONE, 1u,
             CF_HACL_KDF_MAX_OUTPUT(48u)),
    PT_RANGE(CRYPTO_PARAM_SECRET_SIZE, PT_OP, PT_ONE, 0u, CF_HACL_MAX_LEN),
    PT_RANGE(CRYPTO_PARAM_SALT_SIZE, PT_OP, PT_ONE, 0u, CF_HACL_MAX_LEN),
    PT_RANGE_OPT(CRYPTO_PARAM_INFO_SIZE, PT_OP, PT_ONE, 0u,
                 CF_HACL_KDF_INFO_LIMIT),
};
#endif /* CRYPTO_ENABLE_ALG_HKDF_SHA384 */
#if CRYPTO_ENABLE_ALG_HKDF_SHA512
static const crypto_param_desc tbl_hkdf_sha512[] = {
    PT_FIX(CRYPTO_PARAM_HASHLEN, PT_OP, 0u, 64u),
    PT_RANGE(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ONE, 1u,
             CF_HACL_KDF_MAX_OUTPUT(64u)),
    PT_RANGE(CRYPTO_PARAM_SECRET_SIZE, PT_OP, PT_ONE, 0u, CF_HACL_MAX_LEN),
    PT_RANGE(CRYPTO_PARAM_SALT_SIZE, PT_OP, PT_ONE, 0u, CF_HACL_MAX_LEN),
    PT_RANGE_OPT(CRYPTO_PARAM_INFO_SIZE, PT_OP, PT_ONE, 0u,
                 CF_HACL_KDF_INFO_LIMIT),
};
#endif /* CRYPTO_ENABLE_ALG_HKDF_SHA512 */

#if CRYPTO_ENABLE_ALG_ARGON2ID
static const crypto_param_desc tbl_argon2id[] = {
    PT_RANGE(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ONE,
             CF_ARGON2ID_MIN_OUTPUT_SIZE, CF_ARGON2ID_MAX_OUTPUT_SIZE),
    PT_RANGE(CRYPTO_PARAM_SALT_SIZE, PT_OP, PT_ONE, CF_ARGON2ID_MIN_SALT_SIZE,
             CF_ARGON2ID_MAX_SALT_SIZE),
    PT_RANGE_OPT(CRYPTO_PARAM_PASSWORD_SIZE, PT_OP, PT_ONE,
                 CF_ARGON2ID_MIN_PASSWORD_SIZE, CF_ARGON2ID_MAX_PASSWORD_SIZE),
    /* The standard floor, mem_kib >= 8 * lanes, checked at
     * cf_argon2.c:70 -- the one non-equality rule in this dictionary. */
    PT_DEP(CRYPTO_PARAM_MEMORY_KIB, PT_OP, PT_ONE,
           CRYPTO_PARAM_RULE_DEP_MIN_MULT, CRYPTO_PARAM_LANES,
           CF_ARGON2ID_MIN_MEMORY_KIB, CF_ARGON2ID_MAX_MEMORY_KIB, 8u),
    PT_RANGE(CRYPTO_PARAM_ITERATIONS, PT_OP, PT_ONE,
             CF_ARGON2ID_MIN_ITERATIONS, CF_ARGON2ID_MAX_ITERATIONS),
    PT_RANGE(CRYPTO_PARAM_LANES, PT_OP, PT_ONE, CF_ARGON2ID_MIN_LANES,
             CF_ARGON2ID_MAX_LANES),
};
#endif /* CRYPTO_ENABLE_ALG_ARGON2ID */

/* Block ciphers take a key and nothing else: max_data_size == 0 is the legacy
 * convention for "one block per call" (design 5.4-1), and the block is a
 * capacity field, not a parameter. */
#if CRYPTO_ENABLE_ALG_AES_128
static const crypto_param_desc tbl_aes_128[] = {
    PT_FIX(CRYPTO_PARAM_KEY_SIZE, PT_OP, PT_ONE, 16u),
};
#endif /* CRYPTO_ENABLE_ALG_AES_128 */
#if CRYPTO_ENABLE_ALG_AES_192
static const crypto_param_desc tbl_aes_192[] = {
    PT_FIX(CRYPTO_PARAM_KEY_SIZE, PT_OP, PT_ONE, 24u),
};
#endif /* CRYPTO_ENABLE_ALG_AES_192 */
#if CRYPTO_ENABLE_ALG_AES_256
static const crypto_param_desc tbl_aes_256[] = {
    PT_FIX(CRYPTO_PARAM_KEY_SIZE, PT_OP, PT_ONE, 32u),
};
#endif /* CRYPTO_ENABLE_ALG_AES_256 */

#if CRYPTO_ENABLE_ALG_CHACHA20
static const crypto_param_desc tbl_chacha20[] = {
    PT_FIX(CRYPTO_PARAM_KEY_SIZE, PT_OP, PT_ANY, CF_HACL_CHACHA20_KEY_LEN),
    PT_FIX(CRYPTO_PARAM_NONCE_SIZE, PT_OP, PT_ANY, CF_HACL_CHACHA20_NONCE_LEN),
};
#endif /* CRYPTO_ENABLE_ALG_CHACHA20 */
#if CRYPTO_ENABLE_ALG_XCHACHA20
static const crypto_param_desc tbl_xchacha20[] = {
    /* No streaming path in this build (RD-6), so modes carry one-shot only.
     * The block counter is a position, not a size, and stays unmodelled. */
    PT_FIX(CRYPTO_PARAM_KEY_SIZE, PT_OP, PT_ONE,
           CF_LIBSODIUM_XCHACHA20_KEY_SIZE),
    PT_FIX(CRYPTO_PARAM_NONCE_SIZE, PT_OP, PT_ONE,
           CF_LIBSODIUM_XCHACHA20_NONCE_SIZE),
};
#endif /* CRYPTO_ENABLE_ALG_XCHACHA20 */

#if CRYPTO_ENABLE_ALG_ASCON_AEAD128
static const crypto_param_desc tbl_ascon_aead128[] = {
    PT_FIX(CRYPTO_PARAM_KEY_SIZE, PT_OP, PT_ONE, CF_ASCON_AEAD128_KEY_SIZE),
    PT_FIX(CRYPTO_PARAM_NONCE_SIZE, PT_OP, PT_ONE, CF_ASCON_AEAD128_NONCE_SIZE),
    PT_FIX(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ONE, CF_ASCON_AEAD128_TAG_SIZE),
};
#endif /* CRYPTO_ENABLE_ALG_ASCON_AEAD128 */

#if CRYPTO_ENABLE_ALG_AEGIS_256
/* The two AEGIS-256 tags are the short and the full one; a length strictly
 * between them does not exist, so this is a set rather than a window (OQ-4). */
static const uint64_t aegis_256_tag_lengths[] = { CF_AEGIS256_TAG_SIZE_MIN,
                                                  CF_AEGIS256_TAG_SIZE };
static const crypto_param_desc tbl_aegis_256[] = {
    PT_FIX(CRYPTO_PARAM_KEY_SIZE, PT_OP, PT_ONE, CF_AEGIS256_KEY_SIZE),
    PT_FIX(CRYPTO_PARAM_NONCE_SIZE, PT_OP, PT_ONE, CF_AEGIS256_NONCE_SIZE),
    PT_SET(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ONE, aegis_256_tag_lengths,
           CF_AEGIS256_TAG_SIZE_MIN, CF_AEGIS256_TAG_SIZE),
};
#endif /* CRYPTO_ENABLE_ALG_AEGIS_256 */

#if CRYPTO_ENABLE_ALG_AES_128_GCM
static const crypto_param_desc tbl_aes_128_gcm[] = {
    /* 12 bytes only and one tag length: both narrow the standard, which allows
     * other nonces and shorter tags (design 7.13-3). */
    PT_FIX(CRYPTO_PARAM_KEY_SIZE, PT_OP, PT_ONE, 16u),
    PT_FIX(CRYPTO_PARAM_NONCE_SIZE, PT_OP, PT_ONE,
           CF_BEARSSL_AES_GCM_NONCE_SIZE),
    PT_FIX(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ONE, CF_BEARSSL_AES_GCM_TAG_SIZE),
};
#endif /* CRYPTO_ENABLE_ALG_AES_128_GCM */
#if CRYPTO_ENABLE_ALG_AES_192_GCM
static const crypto_param_desc tbl_aes_192_gcm[] = {
    PT_FIX(CRYPTO_PARAM_KEY_SIZE, PT_OP, PT_ONE, 24u),
    PT_FIX(CRYPTO_PARAM_NONCE_SIZE, PT_OP, PT_ONE,
           CF_BEARSSL_AES_GCM_NONCE_SIZE),
    PT_FIX(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ONE, CF_BEARSSL_AES_GCM_TAG_SIZE),
};
#endif /* CRYPTO_ENABLE_ALG_AES_192_GCM */
#if CRYPTO_ENABLE_ALG_AES_256_GCM
static const crypto_param_desc tbl_aes_256_gcm[] = {
    PT_FIX(CRYPTO_PARAM_KEY_SIZE, PT_OP, PT_ONE, 32u),
    PT_FIX(CRYPTO_PARAM_NONCE_SIZE, PT_OP, PT_ONE,
           CF_BEARSSL_AES_GCM_NONCE_SIZE),
    PT_FIX(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ONE, CF_BEARSSL_AES_GCM_TAG_SIZE),
};
#endif /* CRYPTO_ENABLE_ALG_AES_256_GCM */

#if CRYPTO_ENABLE_ALG_CHACHA20_POLY1305
static const crypto_param_desc tbl_chacha20_poly1305[] = {
    PT_FIX(CRYPTO_PARAM_KEY_SIZE, PT_OP, PT_ONE, CF_HACL_AEAD_KEY_LEN),
    PT_FIX(CRYPTO_PARAM_NONCE_SIZE, PT_OP, PT_ONE, CF_HACL_AEAD_NONCE_LEN),
    PT_FIX(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ONE, CF_HACL_AEAD_TAG_LEN),
};
#endif /* CRYPTO_ENABLE_ALG_CHACHA20_POLY1305 */
#if CRYPTO_ENABLE_ALG_XCHACHA20_POLY1305
static const crypto_param_desc tbl_xchacha20_poly1305[] = {
    PT_FIX(CRYPTO_PARAM_KEY_SIZE, PT_OP, PT_ONE,
           CF_LIBSODIUM_XCHACHAPOLY_KEY_SIZE),
    PT_FIX(CRYPTO_PARAM_NONCE_SIZE, PT_OP, PT_ONE,
           CF_LIBSODIUM_XCHACHAPOLY_NONCE_SIZE),
    PT_FIX(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ONE,
           CF_LIBSODIUM_XCHACHAPOLY_TAG_SIZE),
};
#endif /* CRYPTO_ENABLE_ALG_XCHACHA20_POLY1305 */

#if CRYPTO_ENABLE_ALG_XXH32
static const crypto_param_desc tbl_xxh32[] = {
    PT_FIX(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ANY, CF_XXH32_OUT_SIZE),
    /* XXH32's avalanche is defined on a 32-bit seed and the wrapper refuses a
     * wider value instead of truncating it (cf_xxhash.c:119, :131). */
    PT_RANGE_OPT(CRYPTO_PARAM_SEED, PT_OP, PT_ANY, 0u, 0xFFFFFFFFull),
};
#endif /* CRYPTO_ENABLE_ALG_XXH32 */
#if CRYPTO_ENABLE_ALG_XXH64
static const crypto_param_desc tbl_xxh64[] = {
    PT_FIX(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ANY, CF_XXH64_OUT_SIZE),
    PT_RANGE_OPT(CRYPTO_PARAM_SEED, PT_OP, PT_ANY, 0u, UINT64_MAX),
};
#endif /* CRYPTO_ENABLE_ALG_XXH64 */
#if CRYPTO_ENABLE_ALG_XXH3_64
static const crypto_param_desc tbl_xxh3_64[] = {
    PT_FIX(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ANY, CF_XXH3_64_OUT_SIZE),
    PT_RANGE_OPT(CRYPTO_PARAM_SEED, PT_OP, PT_ANY, 0u, UINT64_MAX),
};
#endif /* CRYPTO_ENABLE_ALG_XXH3_64 */
#if CRYPTO_ENABLE_ALG_XXH3_128
static const crypto_param_desc tbl_xxh3_128[] = {
    PT_FIX(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ANY, CF_XXH3_128_OUT_SIZE),
    PT_RANGE_OPT(CRYPTO_PARAM_SEED, PT_OP, PT_ANY, 0u, UINT64_MAX),
};
#endif /* CRYPTO_ENABLE_ALG_XXH3_128 */
#if CRYPTO_ENABLE_ALG_RAPIDHASH
static const crypto_param_desc tbl_rapidhash[] = {
    /* No streaming interface upstream (RD-9), so one-shot modes only. */
    PT_FIX(CRYPTO_PARAM_OUTPUT_SIZE, PT_OP, PT_ONE, CF_RAPIDHASH_OUT_SIZE),
    PT_RANGE_OPT(CRYPTO_PARAM_SEED, PT_OP, PT_ONE, 0u, UINT64_MAX),
};
#endif /* CRYPTO_ENABLE_ALG_RAPIDHASH */
#endif /* CRYPTO_COMPOSITION_HAS_FOUNDATION */

static const crypto_algorithm crypto_registry[] = {
#if CRYPTO_ENABLE_ALG_KEM_ML1024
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
        .param_table = crypto_param_none,
        .param_count = 0u,
    },
#endif /* CRYPTO_ENABLE_ALG_KEM_ML1024 */
#if CRYPTO_ENABLE_ALG_SIGN_ML87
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
        .param_table = crypto_param_none,
        .param_count = 0u,
    },
#endif /* CRYPTO_ENABLE_ALG_SIGN_ML87 */
#if CRYPTO_ENABLE_ALG_KEM_SNTRUP1277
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
        .param_table = crypto_param_none,
        .param_count = 0u,
    },
#endif /* CRYPTO_ENABLE_ALG_KEM_SNTRUP1277 */
#if CRYPTO_ENABLE_ALG_SLH_DSA_SHA2_256F
    {
        /* Owner decision RD-10 of 2026-12-06: integrated, and the constant-time
         * audit stays conditional (the SLH-DSA-SHA2-256f integration review of 2026-12-06, an internal working record),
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
        .param_table = crypto_param_none,
        .param_count = 0u,
    },
#endif /* CRYPTO_ENABLE_ALG_SLH_DSA_SHA2_256F */
#if CRYPTO_COMPOSITION_HAS_FOUNDATION
    /*
     * Foundation registry entries. The system CSPRNG bridge is reused as
     * delivered: no new random source, no DRBG, no fallback. Group I.
     */
#if CRYPTO_ENABLE_ALG_SYSTEM_RNG
    {
        .name = "system-rng",
        .type = CRYPTO_ALG_RNG,
        .rng = {
            .max_request_size = CF_RNG_MAX_REQUEST,
            .capabilities = CRYPTO_CAP_ONESHOT,
            .random = cf_rng_system_random,
        },
        .param_table = tbl_system_rng,
        .param_count = PT_COUNT(tbl_system_rng),
    },
#endif /* CRYPTO_ENABLE_ALG_SYSTEM_RNG */
#if CRYPTO_ENABLE_ALG_BLAKE2B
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
                            CRYPTO_CAP_RESET | CRYPTO_CAP_VARIABLE,
            .hash = cf_blake2b_hash,
            .ctx_init = cf_blake2b_ctx_init,
            .ctx_init_ex = cf_blake2b_ctx_init_ex,
            .ctx_update = cf_blake2b_ctx_update,
            .ctx_finalize = cf_blake2b_ctx_finalize,
            .ctx_reset = cf_blake2b_ctx_reset,
            .ctx_clear = cf_blake2b_ctx_clear,
        },
        .param_table = tbl_blake2b,
        .param_count = PT_COUNT(tbl_blake2b),
    },
#endif /* CRYPTO_ENABLE_ALG_BLAKE2B */
#if CRYPTO_ENABLE_ALG_BLAKE2S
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
                            CRYPTO_CAP_RESET | CRYPTO_CAP_VARIABLE,
            .hash = cf_blake2s_hash,
            .ctx_init = cf_blake2s_ctx_init,
            .ctx_init_ex = cf_blake2s_ctx_init_ex,
            .ctx_update = cf_blake2s_ctx_update,
            .ctx_finalize = cf_blake2s_ctx_finalize,
            .ctx_reset = cf_blake2s_ctx_reset,
            .ctx_clear = cf_blake2s_ctx_clear,
        },
        .param_table = tbl_blake2s,
        .param_count = PT_COUNT(tbl_blake2s),
    },
#endif /* CRYPTO_ENABLE_ALG_BLAKE2S */
#if CRYPTO_ENABLE_ALG_BLAKE3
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
        .param_table = tbl_blake3,
        .param_count = PT_COUNT(tbl_blake3),
    },
#endif /* CRYPTO_ENABLE_ALG_BLAKE3 */
#if CRYPTO_ENABLE_ALG_BLAKE2B_KEYED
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
                            CRYPTO_CAP_VARIABLE,
            .generate = cf_blake2b_keyed_generate,
            .verify = cf_blake2b_keyed_verify,
            .ctx_init = cf_blake2b_keyed_ctx_init,
            .ctx_update = cf_blake2b_keyed_ctx_update,
            .ctx_generate = cf_blake2b_keyed_ctx_generate,
            .ctx_verify = cf_blake2b_keyed_ctx_verify,
            .ctx_clear = cf_blake2b_keyed_ctx_clear,
        },
        .param_table = tbl_blake2b_keyed,
        .param_count = PT_COUNT(tbl_blake2b_keyed),
    },
#endif /* CRYPTO_ENABLE_ALG_BLAKE2B_KEYED */
#if CRYPTO_ENABLE_ALG_BLAKE2S_KEYED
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
                            CRYPTO_CAP_VARIABLE,
            .generate = cf_blake2s_keyed_generate,
            .verify = cf_blake2s_keyed_verify,
            .ctx_init = cf_blake2s_keyed_ctx_init,
            .ctx_update = cf_blake2s_keyed_ctx_update,
            .ctx_generate = cf_blake2s_keyed_ctx_generate,
            .ctx_verify = cf_blake2s_keyed_ctx_verify,
            .ctx_clear = cf_blake2s_keyed_ctx_clear,
        },
        .param_table = tbl_blake2s_keyed,
        .param_count = PT_COUNT(tbl_blake2s_keyed),
    },
#endif /* CRYPTO_ENABLE_ALG_BLAKE2S_KEYED */
#if CRYPTO_ENABLE_ALG_BLAKE3_KEYED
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
                            CRYPTO_CAP_ONESHOT | CRYPTO_CAP_STREAMING,
            .generate = cf_blake3_keyed_generate,
            .verify = cf_blake3_keyed_verify,
            .ctx_init = cf_blake3_keyed_ctx_init,
            .ctx_update = cf_blake3_keyed_ctx_update,
            .ctx_generate = cf_blake3_keyed_ctx_generate,
            .ctx_verify = cf_blake3_keyed_ctx_verify,
            .ctx_clear = cf_blake3_keyed_ctx_clear,
        },
        .param_table = tbl_blake3_keyed,
        .param_count = PT_COUNT(tbl_blake3_keyed),
    },
#endif /* CRYPTO_ENABLE_ALG_BLAKE3_KEYED */
#if CRYPTO_ENABLE_ALG_SIPHASH_2_4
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
        .param_table = tbl_siphash_2_4,
        .param_count = PT_COUNT(tbl_siphash_2_4),
    },
#endif /* CRYPTO_ENABLE_ALG_SIPHASH_2_4 */
#if CRYPTO_ENABLE_ALG_BLAKE3_DERIVE_KEY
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
        .param_table = tbl_blake3_derive_key,
        .param_count = PT_COUNT(tbl_blake3_derive_key),
    },
#endif /* CRYPTO_ENABLE_ALG_BLAKE3_DERIVE_KEY */
#if CRYPTO_ENABLE_ALG_ASCON_AEAD128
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
        .param_table = tbl_ascon_aead128,
        .param_count = PT_COUNT(tbl_ascon_aead128),
    },
#endif /* CRYPTO_ENABLE_ALG_ASCON_AEAD128 */
#if CRYPTO_ENABLE_ALG_AEGIS_256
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
        .param_table = tbl_aegis_256,
        .param_count = PT_COUNT(tbl_aegis_256),
    },
#endif /* CRYPTO_ENABLE_ALG_AEGIS_256 */
#if CRYPTO_ENABLE_ALG_ARGON2ID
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
        .param_table = tbl_argon2id,
        .param_count = PT_COUNT(tbl_argon2id),
    },
#endif /* CRYPTO_ENABLE_ALG_ARGON2ID */
#if CRYPTO_ENABLE_ALG_AES_128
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
        .param_table = tbl_aes_128,
        .param_count = PT_COUNT(tbl_aes_128),
    },
#endif /* CRYPTO_ENABLE_ALG_AES_128 */
#if CRYPTO_ENABLE_ALG_AES_192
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
        .param_table = tbl_aes_192,
        .param_count = PT_COUNT(tbl_aes_192),
    },
#endif /* CRYPTO_ENABLE_ALG_AES_192 */
#if CRYPTO_ENABLE_ALG_AES_256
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
        .param_table = tbl_aes_256,
        .param_count = PT_COUNT(tbl_aes_256),
    },
#endif /* CRYPTO_ENABLE_ALG_AES_256 */
#if CRYPTO_ENABLE_ALG_AES_128_GCM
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
        .param_table = tbl_aes_128_gcm,
        .param_count = PT_COUNT(tbl_aes_128_gcm),
    },
#endif /* CRYPTO_ENABLE_ALG_AES_128_GCM */
#if CRYPTO_ENABLE_ALG_AES_192_GCM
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
        .param_table = tbl_aes_192_gcm,
        .param_count = PT_COUNT(tbl_aes_192_gcm),
    },
#endif /* CRYPTO_ENABLE_ALG_AES_192_GCM */
#if CRYPTO_ENABLE_ALG_AES_256_GCM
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
        .param_table = tbl_aes_256_gcm,
        .param_count = PT_COUNT(tbl_aes_256_gcm),
    },
#endif /* CRYPTO_ENABLE_ALG_AES_256_GCM */
    /*
     * XKCP Keccak layer (owner decision D-6): the SP 800-185 family and the
     * Twelvers. SHA3/SHAKE themselves come from HACL*, so the two approved
     * Keccak sources stay isolated per algorithm rather than duplicated.
     * Every context is caller-owned (D-13) and the upstream sponge keeps no
     * state of its own.
     */
#if CRYPTO_ENABLE_ALG_CSHAKE128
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
        .param_table = tbl_cshake128,
        .param_count = PT_COUNT(tbl_cshake128),
    },
#endif /* CRYPTO_ENABLE_ALG_CSHAKE128 */
#if CRYPTO_ENABLE_ALG_CSHAKE256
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
        .param_table = tbl_cshake256,
        .param_count = PT_COUNT(tbl_cshake256),
    },
#endif /* CRYPTO_ENABLE_ALG_CSHAKE256 */
#if CRYPTO_ENABLE_ALG_TURBOSHAKE128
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
        .param_table = tbl_turboshake128,
        .param_count = PT_COUNT(tbl_turboshake128),
    },
#endif /* CRYPTO_ENABLE_ALG_TURBOSHAKE128 */
#if CRYPTO_ENABLE_ALG_TURBOSHAKE256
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
        .param_table = tbl_turboshake256,
        .param_count = PT_COUNT(tbl_turboshake256),
    },
#endif /* CRYPTO_ENABLE_ALG_TURBOSHAKE256 */
#if CRYPTO_ENABLE_ALG_KT128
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
        .param_table = tbl_kt128,
        .param_count = PT_COUNT(tbl_kt128),
    },
#endif /* CRYPTO_ENABLE_ALG_KT128 */
#if CRYPTO_ENABLE_ALG_KT256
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
        .param_table = tbl_kt256,
        .param_count = PT_COUNT(tbl_kt256),
    },
#endif /* CRYPTO_ENABLE_ALG_KT256 */
#if CRYPTO_ENABLE_ALG_KMAC128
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
                            CRYPTO_CAP_CUSTOM | CRYPTO_CAP_VARIABLE,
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
        .param_table = tbl_kmac128,
        .param_count = PT_COUNT(tbl_kmac128),
    },
#endif /* CRYPTO_ENABLE_ALG_KMAC128 */
#if CRYPTO_ENABLE_ALG_KMAC256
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
                            CRYPTO_CAP_CUSTOM | CRYPTO_CAP_VARIABLE,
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
        .param_table = tbl_kmac256,
        .param_count = PT_COUNT(tbl_kmac256),
    },
#endif /* CRYPTO_ENABLE_ALG_KMAC256 */
    /*
     * HACL* layer (owner decisions D-6, D-7): the SHA-2 and SHA-3 families,
     * SHAKE, HMAC, HKDF, ChaCha20, Poly1305 and ChaCha20-Poly1305. The digest,
     * block and rate constants below are the FIPS 180-4 and FIPS 202 values;
     * each wrapper checks them again against its own instance table, and the
     * Foundation suite fails if descriptor and wrapper ever disagree.
     */
#if CRYPTO_ENABLE_ALG_SHA224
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
        .param_table = tbl_sha224,
        .param_count = PT_COUNT(tbl_sha224),
    },
#endif /* CRYPTO_ENABLE_ALG_SHA224 */
#if CRYPTO_ENABLE_ALG_SHA256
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
        .param_table = tbl_sha256,
        .param_count = PT_COUNT(tbl_sha256),
    },
#endif /* CRYPTO_ENABLE_ALG_SHA256 */
#if CRYPTO_ENABLE_ALG_SHA384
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
        .param_table = tbl_sha384,
        .param_count = PT_COUNT(tbl_sha384),
    },
#endif /* CRYPTO_ENABLE_ALG_SHA384 */
#if CRYPTO_ENABLE_ALG_SHA512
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
        .param_table = tbl_sha512,
        .param_count = PT_COUNT(tbl_sha512),
    },
#endif /* CRYPTO_ENABLE_ALG_SHA512 */
#if CRYPTO_ENABLE_ALG_SHA3_224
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
        .param_table = tbl_sha3_224,
        .param_count = PT_COUNT(tbl_sha3_224),
    },
#endif /* CRYPTO_ENABLE_ALG_SHA3_224 */
#if CRYPTO_ENABLE_ALG_SHA3_256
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
        .param_table = tbl_sha3_256,
        .param_count = PT_COUNT(tbl_sha3_256),
    },
#endif /* CRYPTO_ENABLE_ALG_SHA3_256 */
#if CRYPTO_ENABLE_ALG_SHA3_384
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
        .param_table = tbl_sha3_384,
        .param_count = PT_COUNT(tbl_sha3_384),
    },
#endif /* CRYPTO_ENABLE_ALG_SHA3_384 */
#if CRYPTO_ENABLE_ALG_SHA3_512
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
        .param_table = tbl_sha3_512,
        .param_count = PT_COUNT(tbl_sha3_512),
    },
#endif /* CRYPTO_ENABLE_ALG_SHA3_512 */
    /*
     * SHAKE here is the plain Keccak XOF: no ctx_init_params, because the SP
     * 800-185 customization family is the cSHAKE entry of the XKCP layer.
     */
#if CRYPTO_ENABLE_ALG_SHAKE128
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
        .param_table = tbl_shake128,
        .param_count = PT_COUNT(tbl_shake128),
    },
#endif /* CRYPTO_ENABLE_ALG_SHAKE128 */
#if CRYPTO_ENABLE_ALG_SHAKE256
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
        .param_table = tbl_shake256,
        .param_count = PT_COUNT(tbl_shake256),
    },
#endif /* CRYPTO_ENABLE_ALG_SHAKE256 */
    /*
     * HMAC exposes the full tag only: the wrapper rejects a shorter tag_len
     * rather than silently truncating, so min and max tag are the digest size
     * and CRYPTO_CAP_VARIABLE stays clear. Any non-empty key is accepted,
     * including keys longer than the block (RFC 2104 hashing).
     */
#if CRYPTO_ENABLE_ALG_HMAC_SHA256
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
        .param_table = tbl_hmac_sha256,
        .param_count = PT_COUNT(tbl_hmac_sha256),
    },
#endif /* CRYPTO_ENABLE_ALG_HMAC_SHA256 */
#if CRYPTO_ENABLE_ALG_HMAC_SHA384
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
        .param_table = tbl_hmac_sha384,
        .param_count = PT_COUNT(tbl_hmac_sha384),
    },
#endif /* CRYPTO_ENABLE_ALG_HMAC_SHA384 */
#if CRYPTO_ENABLE_ALG_HMAC_SHA512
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
        .param_table = tbl_hmac_sha512,
        .param_count = PT_COUNT(tbl_hmac_sha512),
    },
#endif /* CRYPTO_ENABLE_ALG_HMAC_SHA512 */
#if CRYPTO_ENABLE_ALG_HMAC_SHA3_256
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
        .param_table = tbl_hmac_sha3_256,
        .param_count = PT_COUNT(tbl_hmac_sha3_256),
    },
#endif /* CRYPTO_ENABLE_ALG_HMAC_SHA3_256 */
#if CRYPTO_ENABLE_ALG_HMAC_SHA3_384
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
        .param_table = tbl_hmac_sha3_384,
        .param_count = PT_COUNT(tbl_hmac_sha3_384),
    },
#endif /* CRYPTO_ENABLE_ALG_HMAC_SHA3_384 */
#if CRYPTO_ENABLE_ALG_HMAC_SHA3_512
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
        .param_table = tbl_hmac_sha3_512,
        .param_count = PT_COUNT(tbl_hmac_sha3_512),
    },
#endif /* CRYPTO_ENABLE_ALG_HMAC_SHA3_512 */
#if CRYPTO_ENABLE_ALG_POLY1305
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
        .param_table = tbl_poly1305,
        .param_count = PT_COUNT(tbl_poly1305),
    },
#endif /* CRYPTO_ENABLE_ALG_POLY1305 */
#if CRYPTO_ENABLE_ALG_HKDF_SHA256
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
        .param_table = tbl_hkdf_sha256,
        .param_count = PT_COUNT(tbl_hkdf_sha256),
    },
#endif /* CRYPTO_ENABLE_ALG_HKDF_SHA256 */
#if CRYPTO_ENABLE_ALG_HKDF_SHA384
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
        .param_table = tbl_hkdf_sha384,
        .param_count = PT_COUNT(tbl_hkdf_sha384),
    },
#endif /* CRYPTO_ENABLE_ALG_HKDF_SHA384 */
#if CRYPTO_ENABLE_ALG_HKDF_SHA512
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
        .param_table = tbl_hkdf_sha512,
        .param_count = PT_COUNT(tbl_hkdf_sha512),
    },
#endif /* CRYPTO_ENABLE_ALG_HKDF_SHA512 */
#if CRYPTO_ENABLE_ALG_CHACHA20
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
        .param_table = tbl_chacha20,
        .param_count = PT_COUNT(tbl_chacha20),
    },
#endif /* CRYPTO_ENABLE_ALG_CHACHA20 */
#if CRYPTO_ENABLE_ALG_CHACHA20_POLY1305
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
        .param_table = tbl_chacha20_poly1305,
        .param_count = PT_COUNT(tbl_chacha20_poly1305),
    },
#endif /* CRYPTO_ENABLE_ALG_CHACHA20_POLY1305 */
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
#if CRYPTO_ENABLE_ALG_XCHACHA20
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
        .param_table = tbl_xchacha20,
        .param_count = PT_COUNT(tbl_xchacha20),
    },
#endif /* CRYPTO_ENABLE_ALG_XCHACHA20 */
    /*
     * libsodium XChaCha20-Poly1305 (RD-6). One tag length, so min_tag_size and
     * max_tag_size both equal tag_size: a shorter tag would be a truncation this
     * construction cannot express, and the wrapper rejects it as an argument
     * error rather than reporting it as an authentication failure.
     */
#if CRYPTO_ENABLE_ALG_XCHACHA20_POLY1305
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
        .param_table = tbl_xchacha20_poly1305,
        .param_count = PT_COUNT(tbl_xchacha20_poly1305),
    },
#endif /* CRYPTO_ENABLE_ALG_XCHACHA20_POLY1305 */
    /*
     * Non-cryptographic hashes (owner decision RD-2). Seeded variants take
     * the public uint64_t seed; XXH32 refuses anything above 32 bits rather
     * than truncating. These are distribution helpers: not collision
     * resistant, not integrity protection, not for secret inputs.
     */
#if CRYPTO_ENABLE_ALG_XXH32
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
        .param_table = tbl_xxh32,
        .param_count = PT_COUNT(tbl_xxh32),
    },
#endif /* CRYPTO_ENABLE_ALG_XXH32 */
#if CRYPTO_ENABLE_ALG_XXH64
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
        .param_table = tbl_xxh64,
        .param_count = PT_COUNT(tbl_xxh64),
    },
#endif /* CRYPTO_ENABLE_ALG_XXH64 */
#if CRYPTO_ENABLE_ALG_XXH3_64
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
        .param_table = tbl_xxh3_64,
        .param_count = PT_COUNT(tbl_xxh3_64),
    },
#endif /* CRYPTO_ENABLE_ALG_XXH3_64 */
#if CRYPTO_ENABLE_ALG_XXH3_128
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
        .param_table = tbl_xxh3_128,
        .param_count = PT_COUNT(tbl_xxh3_128),
    },
#endif /* CRYPTO_ENABLE_ALG_XXH3_128 */
#if CRYPTO_ENABLE_ALG_RAPIDHASH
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
        .param_table = tbl_rapidhash,
        .param_count = PT_COUNT(tbl_rapidhash),
    },
#endif /* CRYPTO_ENABLE_ALG_RAPIDHASH */
    /*
     * Checksums (owner decisions RD-7, RD-8). Error-detection codes, not MACs:
     * unkeyed, linear, and trivially forgeable by anyone who may write the
     * message. They protect against transmission and storage corruption only.
     * The state is the bare register value, so any update split reproduces the
     * one-shot result; see src/foundation/wrappers/crc/cf_crc.h.
     */
#if CRYPTO_ENABLE_ALG_CRC32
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
        .param_table = crypto_param_none,
        .param_count = 0u,
    },
#endif /* CRYPTO_ENABLE_ALG_CRC32 */
#if CRYPTO_ENABLE_ALG_CRC32C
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
        .param_table = crypto_param_none,
        .param_count = 0u,
    },
#endif /* CRYPTO_ENABLE_ALG_CRC32C */
#if CRYPTO_ENABLE_ALG_CRC64_XZ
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
        .param_table = crypto_param_none,
        .param_count = 0u,
    },
#endif /* CRYPTO_ENABLE_ALG_CRC64_XZ */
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
