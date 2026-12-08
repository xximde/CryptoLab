/*
 * cf_blake3.c -- CryptoLab Foundation wrapper for the imported BLAKE3
 * portable implementation (Group D). Own code: allocation-free, no mutable
 * globals, strict C17.
 *
 * Every blake3_hasher object lives in wrapper-owned stack memory or in the
 * caller-provided context (never allocated, never referenced from a global).
 * The hasher embeds the key when used in keyed/derive-key modes, so each
 * wrapper path scrubs it with cf_scrub on every exit.
 *
 * Lifecycle model (crypto_xof_ops / crypto_mac_ops contract):
 *   state 0 = live, absorbing;  first squeeze (or finalize) moves to state
 *   1 = squeezing; absorb after that returns CRYPTO_ERR_CONTEXT.
 *   blake3_hasher_finalize_seek is const with respect to the hasher, so an
 *   unlimited number of squeezes is served from the same context with a
 *   monotonically increasing byte offset.
 */
#include <stdint.h>

#include "cf_blake3_namespace.h"
#include "blake3.h"

#include "cf_util.h"
#include "cf_blake3.h"
#include "crypto.h"

#define CF_B3_MAGIC_XOF 0xB3C00001u
#define CF_B3_MAGIC_KEYED 0xB3C00002u

#define CF_B3_ST_ABSORBING 0u
#define CF_B3_ST_SQUEEZING 1u

struct cf_blake3_ctx {
    uint32_t magic;
    uint32_t state; /* CF_B3_ST_* */
    uint64_t seek;  /* bytes already squeezed (XOF contexts) */
    blake3_hasher h;
};

_Static_assert(sizeof(struct cf_blake3_ctx) <= CF_BLAKE3_CTX_SIZE,
               "CF_BLAKE3_CTX_SIZE too small for the imported blake3_hasher");
_Static_assert(_Alignof(struct cf_blake3_ctx) <= CF_BLAKE3_CTX_ALIGN,
               "CF_BLAKE3_CTX_ALIGN too small");

/* ------------------------------------------------------------------ */
/* CRYPTO_ALG_XOF surface (ID blake3)                                  */
/* ------------------------------------------------------------------ */

int cf_blake3_xof(uint8_t *out, size_t out_len, const uint8_t *in,
                  size_t in_len) {
    struct cf_blake3_ctx c;
    if (out == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(in, in_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    if (out_len == 0u) return CRYPTO_OK; /* OQ-3: valid, writes nothing */
    if (cf_check_bounds(out_len, 1u, (size_t)CF_BLAKE3_XOF_MAX_OUTPUT) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, out_len, in, in_len))
        return CRYPTO_ERR_INVALID_ARG;
    cf_scrub(&c, sizeof c);
    blake3_hasher_init(&c.h);
    if (in_len > 0u) blake3_hasher_update(&c.h, in, in_len);
    blake3_hasher_finalize(&c.h, out, out_len);
    cf_scrub(&c, sizeof c); /* intermediate hash state (rule 8) */
    return CRYPTO_OK;
}

int cf_blake3_ctx_init(void *ctx) {
    struct cf_blake3_ctx *c = (struct cf_blake3_ctx *)ctx;
    if (c == NULL) return CRYPTO_ERR_INVALID_ARG;
    cf_scrub(c, sizeof *c); /* burn any previous session */
    c->magic = CF_B3_MAGIC_XOF;
    c->state = CF_B3_ST_ABSORBING;
    c->seek = 0u;
    blake3_hasher_init(&c->h);
    return CRYPTO_OK;
}

int cf_blake3_absorb(void *ctx, const uint8_t *in, size_t in_len) {
    struct cf_blake3_ctx *c = (struct cf_blake3_ctx *)ctx;
    if (c == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (c->magic != CF_B3_MAGIC_XOF) return CRYPTO_ERR_CONTEXT;
    if (c->state != CF_B3_ST_ABSORBING) return CRYPTO_ERR_CONTEXT;
    if (cf_check_input(in, in_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(in, in_len, (const uint8_t *)ctx, CF_BLAKE3_CTX_SIZE)) return CRYPTO_ERR_INVALID_ARG;
    if (in_len == 0u) return CRYPTO_OK;
    blake3_hasher_update(&c->h, in, in_len);
    return CRYPTO_OK;
}

int cf_blake3_finalize(void *ctx) {
    struct cf_blake3_ctx *c = (struct cf_blake3_ctx *)ctx;
    if (c == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (c->magic != CF_B3_MAGIC_XOF) return CRYPTO_ERR_CONTEXT;
    /* Nothing to commit: the first squeeze finalizes internally. The call
     * only marks the absorb phase closed, exactly like SHAKE's. */
    c->state = CF_B3_ST_SQUEEZING;
    return CRYPTO_OK;
}

int cf_blake3_squeeze(void *ctx, uint8_t *out, size_t out_len) {
    struct cf_blake3_ctx *c = (struct cf_blake3_ctx *)ctx;
    uint64_t end;
    if (c == NULL || out == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (c->magic != CF_B3_MAGIC_XOF) return CRYPTO_ERR_CONTEXT;
    if (out_len == 0u) return CRYPTO_OK; /* OQ-3: no output, no seek advance */
    if (cf_check_bounds(out_len, 1u, (size_t)CF_BLAKE3_XOF_MAX_OUTPUT) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, out_len, (const uint8_t *)ctx, CF_BLAKE3_CTX_SIZE)) return CRYPTO_ERR_INVALID_ARG;
    if (cf_add_overflow_u64(c->seek, (uint64_t)out_len, &end) != 0)
        return CRYPTO_ERR_INVALID_ARG; /* stream past 2^64 bytes */
    if (end > (uint64_t)CF_BLAKE3_XOF_MAX_OUTPUT)
        return CRYPTO_ERR_INVALID_ARG; /* wrapper resource limit */
    /* seek-based squeeze: the hasher is not modified, so squeezing is
     * repeatable and may span any number of calls. */
    blake3_hasher_finalize_seek(&c->h, c->seek, out, out_len);
    c->state = CF_B3_ST_SQUEEZING;
    c->seek = end;
    return CRYPTO_OK;
}

int cf_blake3_ctx_reset(void *ctx) {
    struct cf_blake3_ctx *c = (struct cf_blake3_ctx *)ctx;
    if (c == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (c->magic != CF_B3_MAGIC_XOF) return CRYPTO_ERR_CONTEXT;
    blake3_hasher_reset(&c->h);
    c->state = CF_B3_ST_ABSORBING;
    c->seek = 0u;
    return CRYPTO_OK;
}

void cf_blake3_ctx_clear(void *ctx) {
    if (ctx != NULL) cf_scrub(ctx, CF_BLAKE3_CTX_SIZE);
}

/* ------------------------------------------------------------------ */
/* CRYPTO_ALG_MAC surface (ID blake3-keyed)                            */
/* ------------------------------------------------------------------ */

static int cf_b3_keyed_gen(uint8_t *tag, const uint8_t *key,
                           const uint8_t *msg, size_t msg_len) {
    struct cf_blake3_ctx c;
    cf_scrub(&c, sizeof c);
    blake3_hasher_init_keyed(&c.h, key);
    if (msg_len > 0u) blake3_hasher_update(&c.h, msg, msg_len);
    blake3_hasher_finalize(&c.h, tag, CF_BLAKE3_OUT_LEN);
    cf_scrub(&c, sizeof c); /* burns the key kept inside the hasher */
    return CRYPTO_OK;
}

int cf_blake3_keyed_generate(uint8_t *tag, size_t tag_len,
                             const uint8_t *key, size_t key_len,
                             const uint8_t *nonce, size_t nonce_len,
                             const uint8_t *msg, size_t msg_len) {
    if (tag == NULL || key == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (nonce != NULL || nonce_len != 0u) return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(msg, msg_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    if (tag_len == 0u) return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (tag_len != (size_t)CF_BLAKE3_OUT_LEN)
        return tag_len < (size_t)CF_BLAKE3_OUT_LEN ? CRYPTO_ERR_OUTPUT_TOO_SMALL
                                                   : CRYPTO_ERR_INVALID_ARG;
    if (key_len != (size_t)CF_BLAKE3_KEY_LEN) return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(tag, tag_len, msg, msg_len) ||
        cf_spans_overlap(tag, tag_len, key, key_len))
        return CRYPTO_ERR_INVALID_ARG;
    return cf_b3_keyed_gen(tag, key, msg, msg_len);
}

int cf_blake3_keyed_verify(const uint8_t *tag, size_t tag_len,
                           const uint8_t *key, size_t key_len,
                           const uint8_t *nonce, size_t nonce_len,
                           const uint8_t *msg, size_t msg_len) {
    uint8_t expect[CF_BLAKE3_OUT_LEN];
    uint32_t eq;
    int rc;
    if (tag == NULL || key == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (nonce != NULL || nonce_len != 0u) return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(msg, msg_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    if (tag_len == 0u) return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (tag_len != (size_t)CF_BLAKE3_OUT_LEN) return CRYPTO_ERR_INVALID_ARG;
    if (key_len != (size_t)CF_BLAKE3_KEY_LEN) return CRYPTO_ERR_INVALID_ARG;
    cf_scrub(expect, sizeof expect);
    rc = cf_b3_keyed_gen(expect, key, msg, msg_len);
    if (rc != CRYPTO_OK) return rc;
    eq = cf_ct_eq(expect, tag, tag_len); /* constant time in the tag */
    cf_scrub(expect, sizeof expect);
    return eq == 1u ? CRYPTO_OK : CRYPTO_ERR_VERIFY;
}

int cf_blake3_keyed_ctx_init(void *ctx, const uint8_t *key, size_t key_len,
                             const uint8_t *nonce, size_t nonce_len) {
    struct cf_blake3_ctx *c = (struct cf_blake3_ctx *)ctx;
    if (c == NULL || key == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (nonce != NULL || nonce_len != 0u) return CRYPTO_ERR_INVALID_ARG;
    if (key_len != (size_t)CF_BLAKE3_KEY_LEN) return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap((const uint8_t *)ctx, CF_BLAKE3_CTX_SIZE, key, key_len)) return CRYPTO_ERR_INVALID_ARG;
    cf_scrub(c, sizeof *c);
    c->magic = CF_B3_MAGIC_KEYED;
    c->state = CF_B3_ST_ABSORBING;
    c->seek = 0u;
    blake3_hasher_init_keyed(&c->h, key);
    return CRYPTO_OK;
}

int cf_blake3_keyed_ctx_update(void *ctx, const uint8_t *in, size_t in_len) {
    struct cf_blake3_ctx *c = (struct cf_blake3_ctx *)ctx;
    if (c == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (c->magic != CF_B3_MAGIC_KEYED) return CRYPTO_ERR_CONTEXT;
    if (c->state != CF_B3_ST_ABSORBING) return CRYPTO_ERR_CONTEXT;
    if (cf_check_input(in, in_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(in, in_len, (const uint8_t *)ctx, CF_BLAKE3_CTX_SIZE)) return CRYPTO_ERR_INVALID_ARG;
    if (in_len == 0u) return CRYPTO_OK;
    blake3_hasher_update(&c->h, in, in_len);
    return CRYPTO_OK;
}

int cf_blake3_keyed_ctx_generate(void *ctx, uint8_t *tag, size_t tag_len) {
    struct cf_blake3_ctx *c = (struct cf_blake3_ctx *)ctx;
    if (c == NULL || tag == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (c->magic != CF_B3_MAGIC_KEYED) return CRYPTO_ERR_CONTEXT;
    if (tag_len == 0u) return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (tag_len != (size_t)CF_BLAKE3_OUT_LEN)
        return tag_len < (size_t)CF_BLAKE3_OUT_LEN ? CRYPTO_ERR_OUTPUT_TOO_SMALL
                                                   : CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(tag, tag_len, (const uint8_t *)ctx, CF_BLAKE3_CTX_SIZE)) return CRYPTO_ERR_INVALID_ARG;
    /* finalize does not modify the hasher, so the context stays usable for
     * repeated generates (and further updates remain possible). */
    blake3_hasher_finalize(&c->h, tag, CF_BLAKE3_OUT_LEN);
    return CRYPTO_OK;
}

int cf_blake3_keyed_ctx_verify(void *ctx, const uint8_t *tag, size_t tag_len) {
    struct cf_blake3_ctx *c = (struct cf_blake3_ctx *)ctx;
    uint8_t expect[CF_BLAKE3_OUT_LEN];
    uint32_t eq;
    int rc;
    if (c == NULL || tag == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (c->magic != CF_B3_MAGIC_KEYED) return CRYPTO_ERR_CONTEXT;
    if (tag_len == 0u) return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (tag_len != (size_t)CF_BLAKE3_OUT_LEN) return CRYPTO_ERR_INVALID_ARG;
    cf_scrub(expect, sizeof expect);
    blake3_hasher_finalize(&c->h, expect, CF_BLAKE3_OUT_LEN);
    eq = cf_ct_eq(expect, tag, tag_len);
    cf_scrub(expect, sizeof expect);
    if (eq == 1u) rc = CRYPTO_OK;
    else rc = CRYPTO_ERR_VERIFY;
    return rc;
}

void cf_blake3_keyed_ctx_clear(void *ctx) {
    if (ctx != NULL) cf_scrub(ctx, CF_BLAKE3_CTX_SIZE);
}

/* ------------------------------------------------------------------ */
/* CRYPTO_ALG_KDF surface (ID blake3-derive-key)                       */
/* ------------------------------------------------------------------ */

int cf_blake3_derive_key(uint8_t *out, size_t out_len,
                         const uint8_t *secret, size_t secret_len,
                         const uint8_t *salt, size_t salt_len,
                         const uint8_t *info, size_t info_len) {
    struct cf_blake3_ctx c;
    size_t i;
    (void)salt; /* BLAKE3 derive-key carries no salt; only salt_len is
                   inspected and it must be zero. */
    if (out == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(secret, secret_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    /* BLAKE3 derive-key has no salt; the contract is salt == NULL/0. */
    if (salt_len != 0u) return CRYPTO_ERR_INVALID_ARG;
    if (out_len == 0u) return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (cf_check_bounds(out_len, 1u, (size_t)CF_BLAKE3_KDF_MAX_OUTPUT) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    /* Context string rules (BLAKE3 spec): non-empty, printable ASCII
     * 0x20..0x7E, and within the wrapper limit. */
    if (info == NULL || info_len == 0u) return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_bounds(info_len, 1u, (size_t)CF_BLAKE3_CONTEXT_MAX) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    for (i = 0; i < info_len; i++) {
        if (info[i] < 0x20u || info[i] > 0x7Eu)
            return CRYPTO_ERR_INVALID_ARG;
    }
    if (cf_spans_overlap(out, out_len, secret, secret_len) ||
        cf_spans_overlap(out, out_len, info, info_len))
        return CRYPTO_ERR_INVALID_ARG;
    cf_scrub(&c, sizeof c);
    /* The context string hashes into the key slots, so it is treated as
     * secret-equivalent and the whole hasher is scrubbed on exit. */
    blake3_hasher_init_derive_key_raw(&c.h, info, info_len);
    if (secret_len > 0u) blake3_hasher_update(&c.h, secret, secret_len);
    blake3_hasher_finalize(&c.h, out, out_len);
    cf_scrub(&c, sizeof c);
    return CRYPTO_OK;
}
