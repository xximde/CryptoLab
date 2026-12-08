/*
 * cf_blake2.c -- CryptoLab Foundation wrapper for the BLAKE2 reference
 * kernels (Group D). Own code: allocation-free, no mutable globals, strict
 * C17.
 *
 * The wrapper drives the upstream through explicit init/update/final calls
 * on state objects that live in wrapper-owned stack or caller-provided
 * context memory, so every buffer that ever held key material or an
 * intermediate hash state is scrubbed on every exit path (the upstream
 * one-shot API is deliberately not used for the keyed paths).
 *
 * Validation order follows the integration brief: pointer sanity, sizes,
 * overlap, then the kernel. Error paths never leave partial material in an
 * output buffer the wrapper could have written.
 *
 * BLAKE2 binds the digest length into the IV, so a streaming context fixes
 * its output length at init time (cf_blake2*_ctx_init uses the descriptor
 * default, cf_blake2*_ctx_init_len a caller-chosen length) and
 * ctx_finalize then requires out_len to match. The one-shot hash() and the
 * one-shot keyed generate()/verify() accept any length in [1, max].
 */
#include <stdint.h>

#include "cf_blake2_namespace.h"
#include "blake2.h"

#include "cf_util.h"
#include "cf_blake2.h"
#include "crypto.h"

/* Variant selector (compile-time constant at every call site). */
#define CF_B2_B 0
#define CF_B2_S 1

/* In-band context tags. A context that was never initialised, was cleared
 * or is stack garbage fails the magic check: CRYPTO_ERR_CONTEXT. */
#define CF_B2_MAGIC_B_HASH 0xB2480001u
#define CF_B2_MAGIC_S_HASH 0xB2480002u
#define CF_B2_MAGIC_B_KEYED 0xB24B0001u
#define CF_B2_MAGIC_S_KEYED 0xB24B0002u

#define CF_B2_F_FINALIZED 1u

struct cf_blake2b_ctx {
    uint32_t magic;
    uint32_t outlen;
    uint32_t flags;
    uint32_t pad_;
    blake2b_state st;
};

struct cf_blake2s_ctx {
    uint32_t magic;
    uint32_t outlen;
    uint32_t flags;
    uint32_t pad_;
    blake2s_state st;
};

_Static_assert(sizeof(struct cf_blake2b_ctx) <= CF_BLAKE2B_CTX_SIZE,
               "CF_BLAKE2B_CTX_SIZE too small");
_Static_assert(_Alignof(struct cf_blake2b_ctx) <= CF_BLAKE2B_CTX_ALIGN,
               "CF_BLAKE2B_CTX_ALIGN too small");
_Static_assert(sizeof(struct cf_blake2s_ctx) <= CF_BLAKE2S_CTX_SIZE,
               "CF_BLAKE2S_CTX_SIZE too small");
_Static_assert(_Alignof(struct cf_blake2s_ctx) <= CF_BLAKE2S_CTX_ALIGN,
               "CF_BLAKE2S_CTX_ALIGN too small");

static size_t cf_b2_outmax(const int is_b) {
    return is_b == CF_B2_B ? (size_t)CF_BLAKE2B_OUT_MAX
                           : (size_t)CF_BLAKE2S_OUT_MAX;
}

static uint32_t cf_b2_magic(const int is_b, const int keyed) {
    if (!keyed)
        return is_b == CF_B2_B ? CF_B2_MAGIC_B_HASH : CF_B2_MAGIC_S_HASH;
    return is_b == CF_B2_B ? CF_B2_MAGIC_B_KEYED : CF_B2_MAGIC_S_KEYED;
}

static size_t cf_b2_ctxsize(const int is_b) {
    return is_b == CF_B2_B ? (size_t)CF_BLAKE2B_CTX_SIZE
                           : (size_t)CF_BLAKE2S_CTX_SIZE;
}

/* Thin per-variant kernel calls. The state pointer addresses the `st`
 * member at a fixed offset inside the corresponding context struct; the
 * cast is valid because every path reaches it through that struct. */
static void *cf_b2_state(const int is_b, void *ctx) {
    return is_b == CF_B2_B ? (void *)&((struct cf_blake2b_ctx *)ctx)->st
                           : (void *)&((struct cf_blake2s_ctx *)ctx)->st;
}

static int cf_b2_init(const int is_b, void *st, size_t outlen) {
    return is_b == CF_B2_B ? blake2b_init((blake2b_state *)st, outlen)
                           : blake2s_init((blake2s_state *)st, outlen);
}

static int cf_b2_init_key(const int is_b, void *st, size_t outlen,
                          const void *key, size_t keylen) {
    return is_b == CF_B2_B
               ? blake2b_init_key((blake2b_state *)st, outlen, key, keylen)
               : blake2s_init_key((blake2s_state *)st, outlen, key, keylen);
}

static int cf_b2_update(const int is_b, void *st, const void *in,
                        size_t inlen) {
    return is_b == CF_B2_B
               ? blake2b_update((blake2b_state *)st, in, inlen)
               : blake2s_update((blake2s_state *)st, in, inlen);
}

static int cf_b2_final(const int is_b, void *st, void *out, size_t outlen) {
    return is_b == CF_B2_B ? blake2b_final((blake2b_state *)st, out, outlen)
                           : blake2s_final((blake2s_state *)st, out, outlen);
}

/* ------------------------------------------------------------------ */
/* shared core                                                         */
/* ------------------------------------------------------------------ */

static int cf_b2_core_hash(const int is_b, uint8_t *out, size_t out_len,
                           const uint8_t *in, size_t in_len) {
    /* The state lives in wrapper-owned stack memory so the unkeyed hash
     * state (an intermediate digest per rule 8) is scrubbed on exit. */
    union st_u {
        blake2b_state b;
        blake2s_state s;
    } u;
    int rc;

    if (out == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(in, in_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    if (out_len == 0u) return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (cf_check_bounds(out_len, 1u, cf_b2_outmax(is_b)) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, out_len, in, in_len))
        return CRYPTO_ERR_INVALID_ARG;
    cf_scrub(&u, sizeof u);
    if (cf_b2_init(is_b, &u, out_len) != 0) return CRYPTO_ERR_INTERNAL;
    if (in_len > 0u && cf_b2_update(is_b, &u, in, in_len) != 0) {
        cf_scrub(&u, sizeof u);
        return CRYPTO_ERR_INTERNAL;
    }
    rc = cf_b2_final(is_b, &u, out, out_len);
    cf_scrub(&u, sizeof u);
    return rc == 0 ? CRYPTO_OK : CRYPTO_ERR_INTERNAL;
}

static int cf_b2_core_ctx_init_len(const int is_b, void *ctx, size_t out_len) {
    uint32_t *head;
    if (ctx == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (out_len == 0u) return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (cf_check_bounds(out_len, 1u, cf_b2_outmax(is_b)) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    cf_scrub(ctx, cf_b2_ctxsize(is_b)); /* burn any previous session */
    head = (uint32_t *)ctx; /* magic, outlen, flags at fixed offsets */
    head[0] = cf_b2_magic(is_b, 0);
    head[1] = (uint32_t)out_len;
    head[2] = 0u;
    if (cf_b2_init(is_b, cf_b2_state(is_b, ctx), out_len) != 0) {
        cf_scrub(ctx, cf_b2_ctxsize(is_b));
        return CRYPTO_ERR_INTERNAL;
    }
    return CRYPTO_OK;
}

static int cf_b2_core_check(const int is_b, const int keyed, const void *ctx,
                            uint32_t *magic_out, size_t *outlen_out,
                            uint32_t *flags_out) {
    const uint32_t *head;
    if (ctx == NULL) return CRYPTO_ERR_INVALID_ARG;
    head = (const uint32_t *)ctx;
    *magic_out = head[0];
    *outlen_out = (size_t)head[1];
    *flags_out = head[2];
    if (head[0] != cf_b2_magic(is_b, keyed)) return CRYPTO_ERR_CONTEXT;
    return CRYPTO_OK;
}

static int cf_b2_core_ctx_update(const int is_b, void *ctx,
                                 const uint8_t *in, size_t in_len) {
    uint32_t magic, flags;
    size_t outlen;
    int rc = cf_b2_core_check(is_b, 0, ctx, &magic, &outlen, &flags);
    if (rc != CRYPTO_OK) return rc;
    if ((flags & CF_B2_F_FINALIZED) != 0u) return CRYPTO_ERR_CONTEXT;
    if (cf_check_input(in, in_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(in, in_len, (const uint8_t *)ctx, cf_b2_ctxsize(is_b))) return CRYPTO_ERR_INVALID_ARG;
    if (in_len == 0u) return CRYPTO_OK;
    if (cf_b2_update(is_b, cf_b2_state(is_b, ctx), in, in_len) != 0)
        return CRYPTO_ERR_CONTEXT; /* upstream rejects post-final states */
    return CRYPTO_OK;
}

static int cf_b2_core_ctx_finalize(const int is_b, void *ctx, uint8_t *out,
                                   size_t out_len) {
    uint32_t magic, flags;
    size_t outlen;
    uint32_t *head;
    int rc;
    if (out == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, out_len, (const uint8_t *)ctx, cf_b2_ctxsize(is_b))) return CRYPTO_ERR_INVALID_ARG;
    rc = cf_b2_core_check(is_b, 0, ctx, &magic, &outlen, &flags);
    if (rc != CRYPTO_OK) return rc;
    if ((flags & CF_B2_F_FINALIZED) != 0u)
        return CRYPTO_ERR_CONTEXT; /* finalize-after-finalize */
    if (out_len == 0u) return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (cf_check_bounds(out_len, 1u, cf_b2_outmax(is_b)) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (out_len != outlen)
        return CRYPTO_ERR_INVALID_ARG; /* length is bound into the IV */
    rc = cf_b2_final(is_b, cf_b2_state(is_b, ctx), out, out_len);
    head = (uint32_t *)ctx;
    head[2] |= CF_B2_F_FINALIZED;
    return rc == 0 ? CRYPTO_OK : CRYPTO_ERR_INTERNAL;
}

static int cf_b2_core_ctx_reset(const int is_b, void *ctx) {
    uint32_t magic, flags;
    size_t outlen;
    int rc = cf_b2_core_check(is_b, 0, ctx, &magic, &outlen, &flags);
    if (rc != CRYPTO_OK) return rc;
    if (cf_b2_init(is_b, cf_b2_state(is_b, ctx), outlen) != 0)
        return CRYPTO_ERR_INTERNAL;
    ((uint32_t *)ctx)[2] = 0u;
    return CRYPTO_OK;
}

/*
 * The parameterised form of a streaming initialisation, and the only place in
 * the library where the digest length of a context is chosen. Everything is
 * validated before the context is touched, so a rejected call leaves an earlier
 * session exactly as it was (fail-closed, design 6.1 p.6). ctx_init is this
 * with no values, so the two paths cannot disagree.
 */
static int cf_b2_core_ctx_init_ex(const int is_b, void *ctx,
                                  const crypto_param_value *vals,
                                  size_t count) {
    size_t out_len = cf_b2_outmax(is_b);
    size_t i;

    if (ctx == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (vals == NULL && count != 0u) return CRYPTO_ERR_INVALID_ARG;
    for (i = 0u; i < count; i++) {
        size_t j;
        /* OUTPUT_SIZE at AT_INIT is the only row this family models, so any
         * other id is unknown here and a repeat of this one is a duplicate. */
        if (vals[i].id != CRYPTO_PARAM_OUTPUT_SIZE)
            return CRYPTO_ERR_INVALID_ARG;
        for (j = 0u; j < i; j++)
            if (vals[j].id == vals[i].id) return CRYPTO_ERR_INVALID_ARG;
        out_len = vals[i].value;
    }
    return cf_b2_core_ctx_init_len(is_b, ctx, out_len);
}

static int cf_b2_core_keyed_gen(const int is_b, uint8_t *out, size_t out_len,
                                const uint8_t *key, size_t key_len,
                                const uint8_t *msg, size_t msg_len) {
    union st_u {
        blake2b_state b;
        blake2s_state s;
    } u;
    int rc;
    cf_scrub(&u, sizeof u);
    if (cf_b2_init_key(is_b, &u, out_len, key, key_len) != 0)
        return CRYPTO_ERR_INTERNAL;
    if (msg_len > 0u && cf_b2_update(is_b, &u, msg, msg_len) != 0) {
        cf_scrub(&u, sizeof u);
        return CRYPTO_ERR_INTERNAL;
    }
    rc = cf_b2_final(is_b, &u, out, out_len);
    cf_scrub(&u, sizeof u); /* burns the padded key block kept in st.buf */
    return rc == 0 ? CRYPTO_OK : CRYPTO_ERR_INTERNAL;
}

static int cf_b2_core_keyed_generate(const int is_b, uint8_t *tag,
                                     size_t tag_len, const uint8_t *key,
                                     size_t key_len, const uint8_t *nonce,
                                     size_t nonce_len, const uint8_t *msg,
                                     size_t msg_len) {
    if (tag == NULL || key == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (nonce != NULL || nonce_len != 0u) return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(msg, msg_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    if (tag_len == 0u) return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (cf_check_bounds(tag_len, 1u, cf_b2_outmax(is_b)) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_bounds(key_len, 1u, cf_b2_outmax(is_b)) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(tag, tag_len, msg, msg_len) ||
        cf_spans_overlap(tag, tag_len, key, key_len))
        return CRYPTO_ERR_INVALID_ARG;
    return cf_b2_core_keyed_gen(is_b, tag, tag_len, key, key_len, msg, msg_len);
}

static int cf_b2_core_keyed_verify(const int is_b, const uint8_t *tag,
                                   size_t tag_len, const uint8_t *key,
                                   size_t key_len, const uint8_t *nonce,
                                   size_t nonce_len, const uint8_t *msg,
                                   size_t msg_len) {
    uint8_t expect[CF_BLAKE2B_OUT_MAX]; /* fits both variants */
    uint32_t eq;
    int rc;
    if (tag == NULL || key == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (nonce != NULL || nonce_len != 0u) return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(msg, msg_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    if (tag_len == 0u) return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (cf_check_bounds(tag_len, 1u, cf_b2_outmax(is_b)) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_bounds(key_len, 1u, cf_b2_outmax(is_b)) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    cf_scrub(expect, sizeof expect);
    /* verify() is read-only: no overlap checks needed, the computed tag
     * stays in the wrapper's stack frame. */
    rc = cf_b2_core_keyed_gen(is_b, expect, tag_len, key, key_len, msg,
                              msg_len);
    if (rc != CRYPTO_OK) return rc;
    eq = cf_ct_eq(expect, tag, tag_len); /* constant time in the tag */
    cf_scrub(expect, sizeof expect);
    return eq == 1u ? CRYPTO_OK : CRYPTO_ERR_VERIFY;
}

static int cf_b2_core_keyed_ctx_init(const int is_b, void *ctx,
                                     const uint8_t *key, size_t key_len,
                                     const uint8_t *nonce, size_t nonce_len) {
    uint32_t *head;
    if (ctx == NULL || key == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (nonce != NULL || nonce_len != 0u) return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_bounds(key_len, 1u, cf_b2_outmax(is_b)) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap((const uint8_t *)ctx, cf_b2_ctxsize(is_b), key, key_len)) return CRYPTO_ERR_INVALID_ARG;
    cf_scrub(ctx, cf_b2_ctxsize(is_b));
    head = (uint32_t *)ctx;
    head[0] = cf_b2_magic(is_b, 1);
    head[1] = (uint32_t)cf_b2_outmax(is_b); /* streaming tag = full length */
    head[2] = 0u;
    if (cf_b2_init_key(is_b, cf_b2_state(is_b, ctx), (size_t)head[1], key,
                       key_len) != 0) {
        cf_scrub(ctx, cf_b2_ctxsize(is_b));
        return CRYPTO_ERR_INTERNAL;
    }
    return CRYPTO_OK;
}

static int cf_b2_core_keyed_ctx_update(const int is_b, void *ctx,
                                       const uint8_t *in, size_t in_len) {
    uint32_t magic, flags;
    size_t outlen;
    int rc = cf_b2_core_check(is_b, 1, ctx, &magic, &outlen, &flags);
    if (rc != CRYPTO_OK) return rc;
    if (cf_check_input(in, in_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(in, in_len, (const uint8_t *)ctx, cf_b2_ctxsize(is_b))) return CRYPTO_ERR_INVALID_ARG;
    if (in_len == 0u) return CRYPTO_OK;
    if (cf_b2_update(is_b, cf_b2_state(is_b, ctx), in, in_len) != 0)
        return CRYPTO_ERR_CONTEXT;
    return CRYPTO_OK;
}

/*
 * ctx_generate copies the state first: blake2*_final mutates it, and a
 * streaming MAC context must stay usable for a repeated generate (the
 * caller can also keep absorbing). The copy lives in wrapper-owned stack
 * memory and is scrubbed because it embeds key-derived material.
 */
static int cf_b2_core_keyed_ctx_generate(const int is_b, void *ctx,
                                         uint8_t *tag, size_t tag_len) {
    /* Stack copy first: blake2*_final mutates the state, and a streaming
     * MAC context must stay usable for a repeated generate or further
     * absorbing. The copy holds key-derived material and is scrubbed. */
    union st_u {
        blake2b_state b;
        blake2s_state s;
    } copy;
    uint32_t magic, flags;
    size_t outlen;
    int rc;
    if (tag == NULL) return CRYPTO_ERR_INVALID_ARG;
    rc = cf_b2_core_check(is_b, 1, ctx, &magic, &outlen, &flags);
    if (rc != CRYPTO_OK) return rc;
    if (tag_len == 0u) return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (tag_len != outlen) return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(tag, tag_len, (const uint8_t *)ctx, cf_b2_ctxsize(is_b))) return CRYPTO_ERR_INVALID_ARG;
    cf_scrub(&copy, sizeof copy);
    if (is_b == CF_B2_B)
        *(blake2b_state *)&copy =
            *(const blake2b_state *)cf_b2_state(is_b, ctx);
    else
        *(blake2s_state *)&copy =
            *(const blake2s_state *)cf_b2_state(is_b, ctx);
    rc = cf_b2_final(is_b, &copy, tag, tag_len);
    cf_scrub(&copy, sizeof copy);
    return rc == 0 ? CRYPTO_OK : CRYPTO_ERR_INTERNAL;
}

static int cf_b2_core_keyed_ctx_verify(const int is_b, void *ctx,
                                       const uint8_t *tag, size_t tag_len) {
    uint8_t expect[CF_BLAKE2B_OUT_MAX];
    uint32_t eq;
    int rc;
    if (tag == NULL) return CRYPTO_ERR_INVALID_ARG;
    rc = cf_b2_core_keyed_ctx_generate(is_b, ctx, expect, tag_len);
    if (rc != CRYPTO_OK) return rc;
    eq = cf_ct_eq(expect, tag, tag_len);
    cf_scrub(expect, sizeof expect);
    return eq == 1u ? CRYPTO_OK : CRYPTO_ERR_VERIFY;
}

/* ------------------------------------------------------------------ */
/* public per-variant entry points (signatures match crypto_hash_ops   */
/* and crypto_mac_ops exactly so src/crypto.c can take their address)  */
/* ------------------------------------------------------------------ */

int cf_blake2b_hash(uint8_t *out, size_t out_len, const uint8_t *in,
                    size_t in_len) {
    return cf_b2_core_hash(CF_B2_B, out, out_len, in, in_len);
}
int cf_blake2b_ctx_init(void *ctx) {
    return cf_b2_core_ctx_init_ex(CF_B2_B, ctx, NULL, 0u);
}
int cf_blake2b_ctx_init_ex(void *ctx, const crypto_param_value *vals,
                           size_t count) {
    return cf_b2_core_ctx_init_ex(CF_B2_B, ctx, vals, count);
}
int cf_blake2b_ctx_init_len(void *ctx, size_t out_len) {
    return cf_b2_core_ctx_init_len(CF_B2_B, ctx, out_len);
}
int cf_blake2b_ctx_update(void *ctx, const uint8_t *in, size_t in_len) {
    return cf_b2_core_ctx_update(CF_B2_B, ctx, in, in_len);
}
int cf_blake2b_ctx_finalize(void *ctx, uint8_t *out, size_t out_len) {
    return cf_b2_core_ctx_finalize(CF_B2_B, ctx, out, out_len);
}
int cf_blake2b_ctx_reset(void *ctx) {
    return cf_b2_core_ctx_reset(CF_B2_B, ctx);
}
void cf_blake2b_ctx_clear(void *ctx) {
    if (ctx != NULL) cf_scrub(ctx, CF_BLAKE2B_CTX_SIZE);
}

int cf_blake2s_hash(uint8_t *out, size_t out_len, const uint8_t *in,
                    size_t in_len) {
    return cf_b2_core_hash(CF_B2_S, out, out_len, in, in_len);
}
int cf_blake2s_ctx_init(void *ctx) {
    return cf_b2_core_ctx_init_ex(CF_B2_S, ctx, NULL, 0u);
}
int cf_blake2s_ctx_init_ex(void *ctx, const crypto_param_value *vals,
                           size_t count) {
    return cf_b2_core_ctx_init_ex(CF_B2_S, ctx, vals, count);
}
int cf_blake2s_ctx_init_len(void *ctx, size_t out_len) {
    return cf_b2_core_ctx_init_len(CF_B2_S, ctx, out_len);
}
int cf_blake2s_ctx_update(void *ctx, const uint8_t *in, size_t in_len) {
    return cf_b2_core_ctx_update(CF_B2_S, ctx, in, in_len);
}
int cf_blake2s_ctx_finalize(void *ctx, uint8_t *out, size_t out_len) {
    return cf_b2_core_ctx_finalize(CF_B2_S, ctx, out, out_len);
}
int cf_blake2s_ctx_reset(void *ctx) {
    return cf_b2_core_ctx_reset(CF_B2_S, ctx);
}
void cf_blake2s_ctx_clear(void *ctx) {
    if (ctx != NULL) cf_scrub(ctx, CF_BLAKE2S_CTX_SIZE);
}

int cf_blake2b_keyed_generate(uint8_t *tag, size_t tag_len,
                              const uint8_t *key, size_t key_len,
                              const uint8_t *nonce, size_t nonce_len,
                              const uint8_t *msg, size_t msg_len) {
    return cf_b2_core_keyed_generate(CF_B2_B, tag, tag_len, key, key_len,
                                     nonce, nonce_len, msg, msg_len);
}
int cf_blake2b_keyed_verify(const uint8_t *tag, size_t tag_len,
                            const uint8_t *key, size_t key_len,
                            const uint8_t *nonce, size_t nonce_len,
                            const uint8_t *msg, size_t msg_len) {
    return cf_b2_core_keyed_verify(CF_B2_B, tag, tag_len, key, key_len, nonce,
                                   nonce_len, msg, msg_len);
}
int cf_blake2b_keyed_ctx_init(void *ctx, const uint8_t *key, size_t key_len,
                              const uint8_t *nonce, size_t nonce_len) {
    return cf_b2_core_keyed_ctx_init(CF_B2_B, ctx, key, key_len, nonce,
                                     nonce_len);
}
int cf_blake2b_keyed_ctx_update(void *ctx, const uint8_t *in, size_t in_len) {
    return cf_b2_core_keyed_ctx_update(CF_B2_B, ctx, in, in_len);
}
int cf_blake2b_keyed_ctx_generate(void *ctx, uint8_t *tag, size_t tag_len) {
    return cf_b2_core_keyed_ctx_generate(CF_B2_B, ctx, tag, tag_len);
}
int cf_blake2b_keyed_ctx_verify(void *ctx, const uint8_t *tag, size_t tag_len) {
    return cf_b2_core_keyed_ctx_verify(CF_B2_B, ctx, tag, tag_len);
}
void cf_blake2b_keyed_ctx_clear(void *ctx) {
    if (ctx != NULL) cf_scrub(ctx, CF_BLAKE2B_CTX_SIZE);
}

int cf_blake2s_keyed_generate(uint8_t *tag, size_t tag_len,
                              const uint8_t *key, size_t key_len,
                              const uint8_t *nonce, size_t nonce_len,
                              const uint8_t *msg, size_t msg_len) {
    return cf_b2_core_keyed_generate(CF_B2_S, tag, tag_len, key, key_len,
                                     nonce, nonce_len, msg, msg_len);
}
int cf_blake2s_keyed_verify(const uint8_t *tag, size_t tag_len,
                            const uint8_t *key, size_t key_len,
                            const uint8_t *nonce, size_t nonce_len,
                            const uint8_t *msg, size_t msg_len) {
    return cf_b2_core_keyed_verify(CF_B2_S, tag, tag_len, key, key_len, nonce,
                                   nonce_len, msg, msg_len);
}
int cf_blake2s_keyed_ctx_init(void *ctx, const uint8_t *key, size_t key_len,
                              const uint8_t *nonce, size_t nonce_len) {
    return cf_b2_core_keyed_ctx_init(CF_B2_S, ctx, key, key_len, nonce,
                                     nonce_len);
}
int cf_blake2s_keyed_ctx_update(void *ctx, const uint8_t *in, size_t in_len) {
    return cf_b2_core_keyed_ctx_update(CF_B2_S, ctx, in, in_len);
}
int cf_blake2s_keyed_ctx_generate(void *ctx, uint8_t *tag, size_t tag_len) {
    return cf_b2_core_keyed_ctx_generate(CF_B2_S, ctx, tag, tag_len);
}
int cf_blake2s_keyed_ctx_verify(void *ctx, const uint8_t *tag, size_t tag_len) {
    return cf_b2_core_keyed_ctx_verify(CF_B2_S, ctx, tag, tag_len);
}
void cf_blake2s_keyed_ctx_clear(void *ctx) {
    if (ctx != NULL) cf_scrub(ctx, CF_BLAKE2S_CTX_SIZE);
}
