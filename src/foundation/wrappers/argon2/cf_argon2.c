/*
 * Argon2id validation wrapper (own code).
 *
 * This file is CryptoLab-written. It is allocation-free, has no global state,
 * spawns nothing, and every secret-bearing object it creates lives on the
 * stack and is scrubbed on every exit path. It calls into the Argon2 kernel
 * imported under src/foundation/upstream/argon2 through the context interface
 * only (argon2id_ctx) plus the two PHC helpers from encoding.c
 * (encode_string/decode_string).
 *
 * Two upstream entry points are deliberately NOT used:
 *
 *   argon2_hash()   -- mallocs a hashlen buffer of its own and keeps a second
 *                      copy of the tag alive across the encoding step. The
 *                      wrapper needs one tag buffer, not two, and wants the
 *                      tag lifetime under its own control.
 *   argon2_verify() -- strlen()s the attacker-supplied string and then mallocs
 *                      TWO buffers sized from the decoded field lengths before
 *                      any limit check, so a hostile stored hash can request an
 *                      allocation of the attacker's choosing (up to 4 GiB each
 *                      on this build) without ever completing a parse. The
 *                      wrapper decodes straight into fixed, capped stack
 *                      buffers instead and checks every parameter before the
 *                      kernel is entered.
 *
 * The kernel still allocates its own memory array (owner decision D-0 permits
 * it); the wrapper bounds that allocation by capping m_cost before calling in.
 */
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "crypto.h"
#include "cf_util.h"
#include "cf_argon2.h"

#include "cf_argon2_namespace.h"

#include "argon2.h"
#include "encoding.h"

/*
 * The kernel takes non-const pointers for inputs it only reads. Casting
 * through uintptr_t is the portable spelling of the idiom upstream itself uses
 * for the same purpose (CONST_CAST in core.h) and avoids a const-stripping
 * warning in our own translation unit.
 */
#define CF_ARGON2_RW(p) ((uint8_t *)(uintptr_t)(const void *)(p))

/* Shortest string verify_string() will hand to the parser: "$argon2id$v=19$"
 * alone is 15 characters, so anything shorter is already malformed. */
#define CF_ARGON2_PHC_SHORTEST 15u

/*
 * Cost parameter caps, checked before any computation and before the kernel is
 * allowed to allocate. m_cost >= 8*lanes is the upstream floor for a valid
 * fill (two segments per lane over ARGON2_SYNC_POINTS slices) and is repeated
 * here so a rejected call never reaches allocate_memory().
 */
static int cf_argon2_check_costs(uint32_t iterations, uint32_t memory_kib,
                                 uint32_t lanes) {
    if (iterations < CF_ARGON2ID_MIN_ITERATIONS ||
        iterations > CF_ARGON2ID_MAX_ITERATIONS)
        return CRYPTO_ERR_INVALID_ARG;
    if (lanes < CF_ARGON2ID_MIN_LANES || lanes > CF_ARGON2ID_MAX_LANES)
        return CRYPTO_ERR_INVALID_ARG;
    if (memory_kib < CF_ARGON2ID_MIN_MEMORY_KIB ||
        memory_kib > CF_ARGON2ID_MAX_MEMORY_KIB)
        return CRYPTO_ERR_INVALID_ARG;
    if ((uint64_t)lanes * 8u > (uint64_t)memory_kib)
        return CRYPTO_ERR_INVALID_ARG;
    return CRYPTO_OK;
}

/*
 * Kernel status -> CryptoLab status. Everything in the validate_inputs range
 * is a bad argument; allocation failure is CRYPTO_ERR_MEMORY, which is the
 * only way a machine limit becomes visible to a caller.
 */
static int cf_argon2_map(int rc) {
    switch (rc) {
    case ARGON2_OK:
        return CRYPTO_OK;
    case ARGON2_MEMORY_ALLOCATION_ERROR:
        return CRYPTO_ERR_MEMORY;
    case ARGON2_VERIFY_MISMATCH:
        return CRYPTO_ERR_VERIFY;
    case ARGON2_OUTPUT_TOO_SHORT:
    case ARGON2_OUTPUT_TOO_LONG:
    case ARGON2_PWD_PTR_MISMATCH:
    case ARGON2_SALT_PTR_MISMATCH:
    case ARGON2_SECRET_PTR_MISMATCH:
    case ARGON2_AD_PTR_MISMATCH:
    case ARGON2_PWD_TOO_SHORT:
    case ARGON2_PWD_TOO_LONG:
    case ARGON2_SALT_TOO_SHORT:
    case ARGON2_SALT_TOO_LONG:
    case ARGON2_SECRET_TOO_SHORT:
    case ARGON2_SECRET_TOO_LONG:
    case ARGON2_AD_TOO_SHORT:
    case ARGON2_AD_TOO_LONG:
    case ARGON2_MEMORY_TOO_LITTLE:
    case ARGON2_MEMORY_TOO_MUCH:
    case ARGON2_TIME_TOO_SMALL:
    case ARGON2_TIME_TOO_LARGE:
    case ARGON2_LANES_TOO_FEW:
    case ARGON2_LANES_TOO_MANY:
    case ARGON2_THREADS_TOO_FEW:
    case ARGON2_THREADS_TOO_MANY:
    case ARGON2_MISSING_ARGS:
    case ARGON2_DECODING_FAIL:
    case ARGON2_DECODING_LENGTH_FAIL:
    case ARGON2_INCORRECT_TYPE:
        return CRYPTO_ERR_INVALID_ARG;
    case ARGON2_ENCODING_FAIL:
        return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    default:
        return CRYPTO_ERR_INTERNAL;
    }
}

/*
 * Bounded length of a caller-supplied string: returns limit when no NUL byte
 * was found within limit bytes. strlen() on untrusted input would let an
 * unterminated buffer drive both the parse and (upstream) an allocation.
 */
static size_t cf_argon2_strnlen(const char *s, size_t limit) {
    size_t n;

    for (n = 0; n < limit; n++) {
        if (s[n] == '\0')
            return n;
    }
    return limit;
}

/*
 * Populate the kernel context. Every pointer is caller-owned memory or one of
 * the caller's stack buffers; the callbacks stay NULL so the kernel uses its
 * internal allocator (which is the D-0 sanctioned allocation site) and the
 * flags stay 0 -- the upstream ARGON2_FLAG_CLEAR_PASSWORD / CLEAR_SECRET bits
 * only describe a buffer the kernel does not own here, and the wrapper scrubs
 * the password's derivatives itself instead of relying on either.
 */
static void cf_argon2_fill_ctx(argon2_context *ctx, uint8_t *out,
                               uint32_t out_len, const uint8_t *password,
                               uint32_t password_len, const uint8_t *salt,
                               uint32_t salt_len, const uint8_t *secret,
                               uint32_t secret_len, const uint8_t *ad,
                               uint32_t ad_len, uint32_t iterations,
                               uint32_t memory_kib, uint32_t lanes,
                               uint32_t version) {
    ctx->out = out;
    ctx->outlen = out_len;
    ctx->pwd = CF_ARGON2_RW(password);
    ctx->pwdlen = password_len;
    ctx->salt = CF_ARGON2_RW(salt);
    ctx->saltlen = salt_len;
    ctx->secret = CF_ARGON2_RW(secret);
    ctx->secretlen = secret_len;
    ctx->ad = CF_ARGON2_RW(ad);
    ctx->adlen = ad_len;
    ctx->t_cost = iterations;
    ctx->m_cost = memory_kib;
    ctx->lanes = lanes;
    /* Threads are pinned to lanes: with -DARGON2_NO_THREADS (required by the
     * no-threads rule) the kernel runs every lane sequentially, and keeping the
     * two fields equal is what upstream's own entry points do. */
    ctx->threads = lanes;
    ctx->version = version;
    ctx->allocate_cbk = NULL;
    ctx->free_cbk = NULL;
    ctx->flags = 0;
}

/* Validate the Raw-interface arguments that are common to derive and encode.
 * Returns a CryptoLab status; 0 means the spans are usable and narrowed. */
static int cf_argon2_check_spans(const uint8_t *password, size_t password_len,
                                 const uint8_t *salt, size_t salt_len,
                                 uint32_t *password_len32,
                                 uint32_t *salt_len32) {
    if (cf_check_input(password, password_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_bounds(password_len, CF_ARGON2ID_MIN_PASSWORD_SIZE,
                        CF_ARGON2ID_MAX_PASSWORD_SIZE) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (salt == NULL ||
        cf_check_bounds(salt_len, CF_ARGON2ID_MIN_SALT_SIZE,
                        CF_ARGON2ID_MAX_SALT_SIZE) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_size_to_u32(password_len, password_len32) != 0 ||
        cf_size_to_u32(salt_len, salt_len32) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    return CRYPTO_OK;
}

int cf_argon2id_derive(uint8_t *out, size_t out_len,
                       const uint8_t *password, size_t password_len,
                       const uint8_t *salt, size_t salt_len,
                       uint32_t iterations, uint32_t memory_kib,
                       uint32_t lanes) {
    return cf_argon2id_derive_ext(out, out_len, password, password_len, salt,
                                  salt_len, NULL, 0u, NULL, 0u, iterations,
                                  memory_kib, lanes);
}

int cf_argon2id_derive_ext(uint8_t *out, size_t out_len,
                           const uint8_t *password, size_t password_len,
                           const uint8_t *salt, size_t salt_len,
                           const uint8_t *secret, size_t secret_len,
                           const uint8_t *ad, size_t ad_len,
                           uint32_t iterations, uint32_t memory_kib,
                           uint32_t lanes) {
    argon2_context ctx;
    uint32_t out32 = 0u, pwd32 = 0u, salt32 = 0u, secret32 = 0u, ad32 = 0u;
    int rc;

    if (out == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    /* A zero-length output is a capacity refusal in the sense the public header
     * uses, and it comes first because it is what the other wrappers do; the
     * range check below is about the algorithm's own [4, 2^32-1] tag lengths. */
    if (out_len == 0u)
        return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (cf_check_bounds(out_len, CF_ARGON2ID_MIN_OUTPUT_SIZE,
                        CF_ARGON2ID_MAX_OUTPUT_SIZE) != 0)
        return CRYPTO_ERR_INVALID_ARG;

    /* The checks below all reject before the kernel has produced anything, so
     * they write nothing: include/crypto.h promises "Nothing is written" for a
     * capacity refusal, and the colliding spans on the alias path belong to the
     * caller. Only a failure returned by the kernel itself can have left key
     * material in out, and that is handled at the single exit below. */
    rc = cf_argon2_check_spans(password, password_len, salt, salt_len, &pwd32,
                               &salt32);
    if (rc != CRYPTO_OK)
        return rc;
    if (cf_check_input(secret, secret_len) != 0 ||
        secret_len > CF_ARGON2ID_MAX_AUX_SIZE ||
        cf_check_input(ad, ad_len) != 0 || ad_len > CF_ARGON2ID_MAX_AUX_SIZE) {
        return CRYPTO_ERR_INVALID_ARG;
    }
    if (cf_size_to_u32(out_len, &out32) != 0 ||
        cf_size_to_u32(secret_len, &secret32) != 0 ||
        cf_size_to_u32(ad_len, &ad32) != 0) {
        return CRYPTO_ERR_INVALID_ARG;
    }
    rc = cf_argon2_check_costs(iterations, memory_kib, lanes);
    if (rc != CRYPTO_OK)
        return rc;

    /* out is written, everything else is read-only input for the kernel. */
    if (cf_spans_overlap(out, out_len, password, password_len) ||
        cf_spans_overlap(out, out_len, salt, salt_len) ||
        cf_spans_overlap(out, out_len, secret, secret_len) ||
        cf_spans_overlap(out, out_len, ad, ad_len)) {
        return CRYPTO_ERR_INVALID_ARG;
    }

    cf_scrub(&ctx, sizeof ctx);
    cf_argon2_fill_ctx(&ctx, out, out32, password, pwd32, salt, salt32, secret,
                       secret32, ad, ad32, iterations, memory_kib, lanes,
                       CF_ARGON2ID_VERSION);
    rc = argon2id_ctx(&ctx);
    cf_scrub(&ctx, sizeof ctx);
    if (rc != ARGON2_OK) {
        rc = cf_argon2_map(rc);
        /* The kernel failed after it may have written to out, so the span is
         * cleared before the status is reported. The one exception is the
         * documented OOM channel: core.c:633 allocates before initial_hash()
         * at :643, so an allocation failure proves that no output byte was
         * produced, and include/crypto.h promises the same to the caller. */
        if (rc != CRYPTO_ERR_MEMORY)
            cf_scrub(out, out_len);
        return rc;
    }
    return CRYPTO_OK;
}

int cf_argon2id_encode(char *out, size_t out_len, size_t *written,
                       const uint8_t *password, size_t password_len,
                       const uint8_t *salt, size_t salt_len,
                       uint32_t iterations, uint32_t memory_kib,
                       uint32_t lanes) {
    uint8_t tag[CF_ARGON2ID_PHC_TAG_SIZE];
    argon2_context ctx;
    uint32_t pwd32 = 0u, salt32 = 0u;
    size_t need = 0u;
    int rc;

    /* OQ-2: the counter is optional, and the zero a failed call stores through
     * it must not land inside the password, the salt or the output, so an
     * aliased counter is refused before anything is written through it and
     * the pointer is left untouched in that case. */
    if (written != NULL) {
        if (cf_spans_overlap(written, sizeof *written, out, out_len) ||
            cf_spans_overlap(written, sizeof *written, password, password_len) ||
            cf_spans_overlap(written, sizeof *written, salt, salt_len))
            return CRYPTO_ERR_INVALID_ARG;
        *written = 0u;
    }
    if (out == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    /* Everything up to the derivation is a refusal, and a refusal writes
     * nothing: out has not been produced from anything yet, and the alias path
     * would otherwise destroy caller input. */
    rc = cf_argon2_check_spans(password, password_len, salt, salt_len, &pwd32,
                               &salt32);
    if (rc != CRYPTO_OK)
        return rc;
    rc = cf_argon2_check_costs(iterations, memory_kib, lanes);
    if (rc != CRYPTO_OK)
        return rc;
    if (cf_spans_overlap(out, out_len, password, password_len) ||
        cf_spans_overlap(out, out_len, salt, salt_len))
        return CRYPTO_ERR_INVALID_ARG;

    /* Exact buffer requirement for this parameter set, computed by the same
     * helper the upstream encoders use so the two can never disagree. */
    need = argon2_encodedlen(iterations, memory_kib, lanes, salt32,
                             (uint32_t)CF_ARGON2ID_PHC_TAG_SIZE, Argon2_id);
    if (need == 0u || need > out_len)
        return CRYPTO_ERR_OUTPUT_TOO_SMALL;

    /* Tag first, into a stack buffer the wrapper owns and wipes. */
    cf_scrub(tag, sizeof tag);
    cf_scrub(&ctx, sizeof ctx);
    cf_argon2_fill_ctx(&ctx, tag, (uint32_t)sizeof tag, password, pwd32, salt,
                       salt32, NULL, 0u, NULL, 0u, iterations, memory_kib,
                       lanes, CF_ARGON2ID_VERSION);
    rc = argon2id_ctx(&ctx);
    if (rc != ARGON2_OK) {
        cf_scrub(&ctx, sizeof ctx);
        cf_scrub(tag, sizeof tag);
        /* The derivation writes its tag into the stack buffer above, never
         * into out, so out is still untouched here. */
        return cf_argon2_map(rc);
    }

    /* encode_string() re-validates the context and writes the PHC string plus
     * its terminator; the "must be Argon2id" and version fields are fixed by
     * the context filled above. */
    rc = encode_string(out, out_len, &ctx, Argon2_id);
    cf_scrub(&ctx, sizeof ctx);
    cf_scrub(tag, sizeof tag);
    if (rc != ARGON2_OK) {
        cf_scrub(out, out_len);
        return cf_argon2_map(rc);
    }
    if (written != NULL)
        *written = strlen(out);
    return CRYPTO_OK;
}

int cf_argon2id_verify_string(const char *phc,
                              const uint8_t *password, size_t password_len,
                              uint32_t max_memory_kib,
                              uint32_t max_iterations, uint32_t max_lanes) {
    uint8_t salt[CF_ARGON2ID_MAX_SALT_SIZE];
    uint8_t want[CF_ARGON2ID_PHC_TAG_SIZE];
    uint8_t got[CF_ARGON2ID_PHC_TAG_SIZE];
    argon2_context ctx;
    uint32_t pwd32 = 0u, cap_mem, cap_t, cap_lanes;
    uint32_t ok = 0u;
    size_t n;
    int rc, ret = CRYPTO_ERR_INVALID_ARG;

    if (phc == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(password, password_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_bounds(password_len, CF_ARGON2ID_MIN_PASSWORD_SIZE,
                        CF_ARGON2ID_MAX_PASSWORD_SIZE) != 0 ||
        cf_size_to_u32(password_len, &pwd32) != 0)
        return CRYPTO_ERR_INVALID_ARG;

    /* Refuse an unbounded input before the parser touches it. */
    n = cf_argon2_strnlen(phc, CF_ARGON2ID_PHC_MAX_INPUT + 1u);
    if (n > CF_ARGON2ID_PHC_MAX_INPUT || n < CF_ARGON2_PHC_SHORTEST)
        return CRYPTO_ERR_INVALID_ARG;

    /* A caller maximum of 0 means "no caller-imposed limit"; the wrapper cap
     * still applies, so this can never widen a bound. */
    cap_mem = (max_memory_kib != 0u &&
               max_memory_kib < CF_ARGON2ID_MAX_MEMORY_KIB)
                  ? max_memory_kib
                  : CF_ARGON2ID_MAX_MEMORY_KIB;
    cap_t = (max_iterations != 0u &&
             max_iterations < CF_ARGON2ID_MAX_ITERATIONS)
                ? max_iterations
                : CF_ARGON2ID_MAX_ITERATIONS;
    cap_lanes =
        (max_lanes != 0u && max_lanes < CF_ARGON2ID_MAX_LANES)
            ? max_lanes
            : CF_ARGON2ID_MAX_LANES;

    cf_scrub(salt, sizeof salt);
    cf_scrub(want, sizeof want);
    cf_scrub(got, sizeof got);
    cf_scrub(&ctx, sizeof ctx);

    /* saltlen/outlen are the buffer capacities going in and the decoded
     * lengths coming out, which is the encoding.c convention. */
    ctx.out = want;
    ctx.outlen = (uint32_t)sizeof want;
    ctx.pwd = CF_ARGON2_RW(password);
    ctx.pwdlen = pwd32;
    ctx.salt = salt;
    ctx.saltlen = (uint32_t)sizeof salt;

    rc = decode_string(&ctx, phc, Argon2_id);
    if (rc != ARGON2_OK) {
        ret = cf_argon2_map(rc);
        goto cleanup;
    }

    /* Everything below is a property of untrusted text and is checked before
     * the kernel runs. */
    if (ctx.version != CF_ARGON2ID_VERSION &&
        ctx.version != CF_ARGON2ID_VERSION_LEGACY) {
        ret = CRYPTO_ERR_INVALID_ARG; /* v=16 and v=19 only */
        goto cleanup;
    }
    if (ctx.saltlen > (uint32_t)sizeof salt ||
        ctx.outlen > (uint32_t)sizeof want ||
        ctx.m_cost < CF_ARGON2ID_MIN_MEMORY_KIB || ctx.m_cost > cap_mem ||
        ctx.t_cost < CF_ARGON2ID_MIN_ITERATIONS || ctx.t_cost > cap_t ||
        ctx.lanes < CF_ARGON2ID_MIN_LANES || ctx.lanes > cap_lanes ||
        (uint64_t)ctx.lanes * 8u > (uint64_t)ctx.m_cost) {
        ret = CRYPTO_ERR_INVALID_ARG;
        goto cleanup;
    }
    /* decode_string() pins the version-independent fields; anything else it
     * defaults is fixed, but a parser change must not widen what we execute. */
    if (ctx.secret != NULL || ctx.secretlen != 0u || ctx.ad != NULL ||
        ctx.adlen != 0u || ctx.allocate_cbk != NULL || ctx.free_cbk != NULL ||
        ctx.threads != ctx.lanes) {
        ret = CRYPTO_ERR_INTERNAL;
        goto cleanup;
    }

    ctx.out = got; /* outlen stays the decoded tag length */
    rc = argon2id_ctx(&ctx);
    if (rc != ARGON2_OK) {
        ret = cf_argon2_map(rc);
        goto cleanup;
    }

    ok = cf_ct_eq(want, got, (size_t)ctx.outlen);
    ret = (ok == 1u) ? CRYPTO_OK : CRYPTO_ERR_VERIFY;

cleanup:
    cf_scrub(&ctx, sizeof ctx);
    cf_scrub(got, sizeof got);
    cf_scrub(want, sizeof want);
    cf_scrub(salt, sizeof salt);
    return ret;
}
