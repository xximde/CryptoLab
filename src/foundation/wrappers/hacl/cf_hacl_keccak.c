/*
 * Foundation wrapper implementation: HACL* Keccak layer (own code, group B).
 *
 * Streaming SHA-3 and one-shot plus streaming SHAKE128/256 over the imported
 * KaRaMeL output. The upstream streaming API for this family
 * (Hacl_Hash_SHA3_state_malloc and friends) is malloc-based, so it is never
 * called; instead the wrapper drives the allocation-free primitives that take
 * the raw Keccak-f[1600] state pointer:
 *
 *   Hacl_Hash_SHA3_init_(alg, st)          zero the state
 *   Hacl_Hash_SHA3_update_multi_sha3(...)  absorb whole blocks
 *   Hacl_Hash_SHA3_update_last_sha3(...)   absorb the tail + pad + permute
 *
 * Squeezing has no rate-generic primitive in this extraction (only SHAKE128
 * ships shake128_squeeze_nblocks), so the wrapper serialises the state itself
 * in the upstream's lane order -- lane i occupies bytes 8i..8i+7, little-endian
 * -- and advances the sponge by absorbing an all-zero block, which for Keccak
 * is exactly a permutation: xor with nothing, then the same 24 rounds
 * update_multi_sha3 runs for real input.
 *
 * As everywhere else in this component: validate first, then call the kernel;
 * no allocation, no global or TLS state, no thread primitive, no abort/exit;
 * every error path scrubs the bytes the operation would have written.
 */
#include "cf_hacl.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "crypto.h"
#include "cf_util.h"
#include "cf_hacl_namespace.h"
#include "cf_hacl_kernels.h"

/* Instance tags stored in cf_hacl_keccak_ctx::kind. */
enum {
    CF_KECCAK_SHA3_224 = 0u,
    CF_KECCAK_SHA3_256 = 1u,
    CF_KECCAK_SHA3_384 = 2u,
    CF_KECCAK_SHA3_512 = 3u,
    CF_KECCAK_SHAKE128 = 4u,
    CF_KECCAK_SHAKE256 = 5u
};

/* Largest rate of the imported instances (SHAKE128); every staged buffer is
 * sized from this single constant. */
#define CF_KECCAK_RATE_MAX 168u

/* State width in bytes: 25 lanes of 8 bytes. */
#define CF_KECCAK_STATE_BYTES 200u

/* Upstream Spec_Hash_Definitions tags for the SHAKE instances (the SHA-3 ones
 * are in cf_hacl_kernels.h); verified against Hacl_Streaming_Types.h. */
#define CF_HACL_ALG_SHAKE128 ((uint8_t)12)
#define CF_HACL_ALG_SHAKE256 ((uint8_t)13)

_Static_assert(sizeof(((cf_hacl_keccak_ctx *)0)->buf) >= CF_KECCAK_RATE_MAX,
               "cf_hacl_keccak_ctx.buf shorter than the largest rate");
_Static_assert(sizeof(((cf_hacl_keccak_ctx *)0)->st) == CF_KECCAK_STATE_BYTES,
               "cf_hacl_keccak_ctx.st is not a 1600-bit state");
_Static_assert(CF_KECCAK_SHAKE256 <= 255u, "keccak instance tag too wide");

/* Casting away const on an input the kernels only read: KaRaMeL spells these
 * parameters non-const and the wrapper does not want to propagate that. */
#define CF_HACL_RW(p) ((uint8_t *)(uintptr_t)(const void *)(p))

/* ------------------------------------------------------------------ */
/* per-instance constants                                              */
/* ------------------------------------------------------------------ */

static uint8_t cf_keccak_alg(unsigned k) {
    switch (k) {
    case CF_KECCAK_SHA3_224: return CF_HACL_ALG_SHA3_224;
    case CF_KECCAK_SHA3_256: return CF_HACL_ALG_SHA3_256;
    case CF_KECCAK_SHA3_384: return CF_HACL_ALG_SHA3_384;
    case CF_KECCAK_SHA3_512: return CF_HACL_ALG_SHA3_512;
    case CF_KECCAK_SHAKE128: return CF_HACL_ALG_SHAKE128;
    default: return CF_HACL_ALG_SHAKE256;
    }
}

static size_t cf_keccak_rate(unsigned k) {
    switch (k) {
    case CF_KECCAK_SHA3_224: return 144u;
    case CF_KECCAK_SHA3_256: return 136u;
    case CF_KECCAK_SHA3_384: return 104u;
    case CF_KECCAK_SHA3_512: return 72u;
    case CF_KECCAK_SHAKE128: return 168u;
    default: return 136u;
    }
}

/* Meaningful for the fixed-output instances only; SHAKE has no digest size. */
static size_t cf_keccak_digsz(unsigned k) {
    switch (k) {
    case CF_KECCAK_SHA3_224: return 28u;
    case CF_KECCAK_SHA3_256: return 32u;
    case CF_KECCAK_SHA3_384: return 48u;
    default: return 64u;
    }
}

/* Serialize `lanes` state words into `out`, lane-major little-endian. */
static void cf_keccak_serialize(const uint64_t *st, uint8_t *out,
                                size_t lanes) {
    size_t i;

    for (i = 0u; i < lanes; i++) cf_store64_le(out + i * 8u, st[i]);
}

/*
 * Move the sponge to the next output block.
 *
 * Absorbing an all-zero block leaves the state words unchanged before the
 * rounds, so the kernel runs nothing but the permutation. The zero staging
 * buffer is the largest rate, so whichever instance this is, the kernel reads
 * only zero bytes.
 */
static void cf_keccak_advance(uint8_t alg, uint64_t *st) {
    uint8_t zeros[CF_KECCAK_RATE_MAX];
    size_t i;

    for (i = 0u; i < CF_KECCAK_RATE_MAX; i++) zeros[i] = 0u;
    Hacl_Hash_SHA3_update_multi_sha3(alg, st, zeros, 1u);
}

/* ------------------------------------------------------------------ */
/* context discipline                                                  */
/* ------------------------------------------------------------------ */

/*
 * Read the caller's context and prove it belongs to this instance before a
 * single state word is interpreted: a garbage, cleared or wrong-instance
 * context is CRYPTO_ERR_CONTEXT and never reaches a kernel.
 */
static int cf_keccak_ctx_check(unsigned k, const void *ctx,
                               const cf_hacl_keccak_ctx **out) {
    const cf_hacl_keccak_ctx *c = (const cf_hacl_keccak_ctx *)ctx;

    if (c == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (c->magic != CF_HACL_SHA3_MAGIC || c->kind != (uint8_t)k)
        return CRYPTO_ERR_CONTEXT;
    *out = c;
    return CRYPTO_OK;
}

static int cf_keccak_ctx_init(unsigned k, void *ctx) {
    cf_hacl_keccak_ctx *c = (cf_hacl_keccak_ctx *)ctx;

    if (c == NULL) return CRYPTO_ERR_INVALID_ARG;
    cf_scrub(c, sizeof *c);
    c->kind = (uint8_t)k;
    /* magic last: until it is set, every check above treats this as garbage. */
    Hacl_Hash_SHA3_init_(cf_keccak_alg(k), c->st);
    c->magic = CF_HACL_SHA3_MAGIC;
    return CRYPTO_OK;
}

static int cf_keccak_ctx_update(unsigned k, void *ctx, const uint8_t *in,
                                size_t in_len) {
    const cf_hacl_keccak_ctx *ck;
    cf_hacl_keccak_ctx *c;
    size_t rate, take, whole, rem;
    uint64_t next;
    int rc;

    rc = cf_keccak_ctx_check(k, ctx, &ck);
    if (rc != CRYPTO_OK) return rc;
    c = (cf_hacl_keccak_ctx *)ctx;
    if (c->finalized != 0u) return CRYPTO_ERR_CONTEXT;
    if (cf_check_input(in, in_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    if (in_len == 0u) return CRYPTO_OK; /* no state change, no kernel call */
    /* The kernels count bytes and blocks in uint32_t, and the tail staging
     * needs one call per block run, so a longer single call is refused rather
     * than silently split. */
    if (in_len > CF_HACL_MAX_LEN) return CRYPTO_ERR_INVALID_ARG;
    if (cf_add_overflow_u64(c->total, (uint64_t)in_len, &next) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    /* Feeding input that overlaps the context would let the absorb loop read
     * bytes it has just staged into c->buf. */
    if (cf_spans_overlap(in, in_len, ctx, sizeof *c))
        return CRYPTO_ERR_INVALID_ARG;

    rate = cf_keccak_rate(k);
    if (c->buflen != 0u) {
        take = rate - (size_t)c->buflen;
        if (take > in_len) take = in_len;
        memcpy(c->buf + c->buflen, in, take);
        c->buflen = (uint32_t)((size_t)c->buflen + take);
        in = in + take;
        in_len -= take;
        if ((size_t)c->buflen == rate) {
            Hacl_Hash_SHA3_update_multi_sha3(cf_keccak_alg(k), c->st, c->buf,
                                             1u);
            c->buflen = 0u;
        }
    }
    whole = in_len / rate;
    if (whole != 0u) {
        /* whole * rate <= in_len <= UINT32_MAX, so the block count fits the
         * kernel's uint32_t and no length can truncate. */
        Hacl_Hash_SHA3_update_multi_sha3(cf_keccak_alg(k), c->st,
                                         CF_HACL_RW(in), (uint32_t)whole);
    }
    rem = in_len % rate;
    if (rem != 0u) {
        memcpy(c->buf, in + (in_len - rem), rem);
        c->buflen = (uint32_t)rem;
    }
    c->total = next;
    return CRYPTO_OK;
}

/*
 * Commit the absorbed input: absorb the buffered tail with the domain suffix
 * (0x06 for SHA-3, 0x1F for SHAKE, selected by the kernel from the algorithm
 * tag) and permute. Afterwards the state holds the first output block.
 */
static int cf_keccak_commit(unsigned k, cf_hacl_keccak_ctx *c) {
    Hacl_Hash_SHA3_update_last_sha3(cf_keccak_alg(k), c->st, c->buf,
                                    c->buflen);
    cf_scrub(c->buf, c->buflen);
    c->buflen = 0u;
    c->sqoff = 0u;
    c->finalized = 1u;
    return CRYPTO_OK;
}

/* Fixed-output finalize: serialize the state into the context staging buffer
 * and hand over exactly digest_size bytes, so no lane padding can reach a
 * caller buffer that is shorter than a whole lane. */
static int cf_keccak_ctx_finalize(unsigned k, void *ctx, uint8_t *out,
                                  size_t out_len) {
    const cf_hacl_keccak_ctx *ck;
    cf_hacl_keccak_ctx *c;
    size_t digsz = cf_keccak_digsz(k);
    int rc;

    if (out == NULL) return CRYPTO_ERR_INVALID_ARG;
    rc = cf_keccak_ctx_check(k, ctx, &ck);
    if (rc != CRYPTO_OK) {
        if (out_len != 0u && out_len <= CF_HACL_MAX_LEN) cf_scrub(out, out_len);
        return rc;
    }
    c = (cf_hacl_keccak_ctx *)ctx;
    if (out_len == 0u) return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (out_len != digsz) {
        if (out_len < digsz) cf_scrub(out, out_len);
        return out_len < digsz ? CRYPTO_ERR_OUTPUT_TOO_SMALL
                               : CRYPTO_ERR_INVALID_ARG;
    }
    if (c->finalized != 0u) {
        cf_scrub(out, out_len);
        return CRYPTO_ERR_CONTEXT;
    }
    if (cf_spans_overlap(out, out_len, ctx, sizeof *c)) {
        cf_scrub(out, out_len);
        return CRYPTO_ERR_INVALID_ARG;
    }
    rc = cf_keccak_commit(k, c);
    if (rc != CRYPTO_OK) {
        cf_scrub(out, out_len);
        return rc;
    }
    cf_keccak_serialize(c->st, c->buf, (digsz + 7u) / 8u);
    memcpy(out, c->buf, digsz);
    return CRYPTO_OK;
}

static int cf_keccak_ctx_reset(unsigned k, void *ctx) {
    const cf_hacl_keccak_ctx *ck;
    cf_hacl_keccak_ctx *c;
    int rc = cf_keccak_ctx_check(k, ctx, &ck);

    if (rc != CRYPTO_OK) return rc;
    c = (cf_hacl_keccak_ctx *)ctx;
    cf_scrub(c->buf, sizeof c->buf);
    c->total = 0u;
    c->buflen = 0u;
    c->sqoff = 0u;
    c->finalized = 0u;
    Hacl_Hash_SHA3_init_(cf_keccak_alg(k), c->st);
    return CRYPTO_OK;
}

static void cf_keccak_ctx_clear(void *ctx) {
    if (ctx == NULL) return;
    cf_scrub(ctx, sizeof(cf_hacl_keccak_ctx));
}

/* ------------------------------------------------------------------ */
/* SHA-3 streaming entry points                                        */
/* ------------------------------------------------------------------ */

/* The SHA-3 one-shots live in cf_hacl_hash.c, which owns the argument
 * validation shared by both spellings; this TU adds only the streaming half. */

#define CF_IMPL_SHA3(NAME, KIND)                                               \
    int NAME##_ctx_init(void *ctx) { return cf_keccak_ctx_init(KIND, ctx); }   \
    int NAME##_ctx_update(void *ctx, const uint8_t *in, size_t in_len) {       \
        return cf_keccak_ctx_update(KIND, ctx, in, in_len);                    \
    }                                                                          \
    int NAME##_ctx_finalize(void *ctx, uint8_t *out, size_t out_len) {         \
        return cf_keccak_ctx_finalize(KIND, ctx, out, out_len);                \
    }                                                                          \
    int NAME##_ctx_reset(void *ctx) { return cf_keccak_ctx_reset(KIND, ctx); } \
    void NAME##_ctx_clear(void *ctx) { cf_keccak_ctx_clear(ctx); }

CF_IMPL_SHA3(cf_hacl_sha3_224, CF_KECCAK_SHA3_224)
CF_IMPL_SHA3(cf_hacl_sha3_256, CF_KECCAK_SHA3_256)
CF_IMPL_SHA3(cf_hacl_sha3_384, CF_KECCAK_SHA3_384)
CF_IMPL_SHA3(cf_hacl_sha3_512, CF_KECCAK_SHA3_512)

/* ------------------------------------------------------------------ */
/* SHAKE                                                               */
/* ------------------------------------------------------------------ */

/*
 * One-shot: the upstream shake128/shake256 kernels keep the whole sponge on
 * the stack and write exactly output_len bytes, so they need no context and
 * no staging of their own.
 */
static int cf_shake_xof(unsigned k, uint8_t *out, size_t out_len,
                        const uint8_t *in, size_t in_len) {
    uint32_t o32, n32;
    uint8_t nz = 0u;
    uint8_t *inp;

    if (out == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(in, in_len) != 0) {
        if (out_len <= CF_HACL_MAX_LEN) cf_scrub(out, out_len);
        return CRYPTO_ERR_INVALID_ARG;
    }
    if (cf_size_to_u32(out_len, &o32) != 0 ||
        cf_size_to_u32(in_len, &n32) != 0) {
        if (out_len <= CF_HACL_MAX_LEN) cf_scrub(out, out_len);
        return CRYPTO_ERR_INVALID_ARG;
    }
    if (cf_spans_overlap(out, out_len, in, in_len)) {
        cf_scrub(out, out_len);
        return CRYPTO_ERR_INVALID_ARG;
    }
    /* An empty message still needs a valid pointer: the kernels reach through
     * input + 0 even when they copy nothing. */
    inp = in != NULL ? CF_HACL_RW(in) : &nz;
    if (k == CF_KECCAK_SHAKE128)
        Hacl_Hash_SHA3_shake128(out, o32, inp, n32);
    else
        Hacl_Hash_SHA3_shake256(out, o32, inp, n32);
    return CRYPTO_OK;
}

/*
 * Squeeze from a streaming context.
 *
 * The state always holds one ready output block, of which sqoff bytes have
 * already been handed out; the not-yet-delivered part of that block lives in
 * c->buf, which is free once the input is committed. A block-aligned request
 * of at least one block is serialized straight into the caller's buffer,
 * anything shorter goes through the staging buffer so only the requested
 * prefix is touched.
 */
static int cf_shake_ctx_squeeze(unsigned k, void *ctx, uint8_t *out,
                                size_t out_len) {
    const cf_hacl_keccak_ctx *ck;
    cf_hacl_keccak_ctx *c;
    size_t rate, lanes, take;
    int rc;

    if (out == NULL) return CRYPTO_ERR_INVALID_ARG;
    rc = cf_keccak_ctx_check(k, ctx, &ck);
    if (rc != CRYPTO_OK) {
        if (out_len != 0u && out_len <= CF_HACL_MAX_LEN) cf_scrub(out, out_len);
        return rc;
    }
    c = (cf_hacl_keccak_ctx *)ctx;
    if (out_len == 0u) return CRYPTO_OK; /* nothing requested, no state change */
    if (cf_spans_overlap(out, out_len, ctx, sizeof *c)) {
        cf_scrub(out, out_len);
        return CRYPTO_ERR_INVALID_ARG;
    }
    rc = c->finalized != 0u ? CRYPTO_OK : cf_keccak_commit(k, c);
    if (rc != CRYPTO_OK) {
        cf_scrub(out, out_len);
        return rc;
    }
    rate = cf_keccak_rate(k);
    lanes = rate / 8u;
    while (out_len != 0u) {
        if (c->sqoff == 0u && out_len >= rate) {
            cf_keccak_serialize(c->st, out, lanes);
            cf_keccak_advance(cf_keccak_alg(k), c->st);
            out += rate;
            out_len -= rate;
            continue;
        }
        if (c->sqoff == 0u) cf_keccak_serialize(c->st, c->buf, lanes);
        take = rate - (size_t)c->sqoff;
        if (take > out_len) take = out_len;
        memcpy(out, c->buf + (size_t)c->sqoff, take);
        out += take;
        out_len -= take;
        c->sqoff = (uint32_t)((size_t)c->sqoff + take);
        if ((size_t)c->sqoff == rate) {
            cf_keccak_advance(cf_keccak_alg(k), c->st);
            c->sqoff = 0u;
        }
    }
    return CRYPTO_OK;
}

static int cf_shake_ctx_finalize(unsigned k, void *ctx) {
    const cf_hacl_keccak_ctx *ck;
    cf_hacl_keccak_ctx *c;
    int rc = cf_keccak_ctx_check(k, ctx, &ck);

    if (rc != CRYPTO_OK) return rc;
    c = (cf_hacl_keccak_ctx *)ctx;
    if (c->finalized != 0u) return CRYPTO_OK; /* already committed: idempotent */
    return cf_keccak_commit(k, c);
}

#define CF_IMPL_SHAKE(NAME, KIND)                                              \
    int NAME##_xof(uint8_t *out, size_t out_len, const uint8_t *in,             \
                   size_t in_len) {                                            \
        return cf_shake_xof(KIND, out, out_len, in, in_len);                    \
    }                                                                          \
    int NAME##_ctx_init(void *ctx) { return cf_keccak_ctx_init(KIND, ctx); }    \
    int NAME##_absorb(void *ctx, const uint8_t *in, size_t in_len) {            \
        return cf_keccak_ctx_update(KIND, ctx, in, in_len);                     \
    }                                                                          \
    int NAME##_finalize(void *ctx) { return cf_shake_ctx_finalize(KIND, ctx); } \
    int NAME##_squeeze(void *ctx, uint8_t *out, size_t out_len) {               \
        return cf_shake_ctx_squeeze(KIND, ctx, out, out_len);                   \
    }                                                                          \
    int NAME##_ctx_reset(void *ctx) { return cf_keccak_ctx_reset(KIND, ctx); }  \
    void NAME##_ctx_clear(void *ctx) { cf_keccak_ctx_clear(ctx); }

CF_IMPL_SHAKE(cf_hacl_shake128, CF_KECCAK_SHAKE128)
CF_IMPL_SHAKE(cf_hacl_shake256, CF_KECCAK_SHAKE256)
