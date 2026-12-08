/*
 * cf_xxhash.c -- Foundation wrapper for the imported xxHash v0.8.4 scalar
 * backend. Own code (src/foundation/wrappers is the strict class): no
 * allocation, no mutable global state, no mandatory initialization, strict
 * C17 with -pedantic-errors.
 *
 * Every upstream call goes through the CFLAB_ namespace that
 * -DXXH_NAMESPACE=CFLAB_ installs (owner decision D-7 mechanism (a): the
 * upstream provides the mechanism, so no rename header is needed here and the
 * imported sources stay byte-identical). -DXXH_VECTOR=XXH_SCALAR selects the
 * portable scalar backend, which is what the library builds (revised D-8), and
 * -DXXH_FORCE_MEMORY_ACCESS=0 makes every word load a memcpy, so no unaligned
 * access and no strict-aliasing assumption enters the objects.
 *
 * The wrapper never calls the upstream entry points that allocate
 * (XXH*_createState / XXH*_freeState) or that take a caller-supplied secret;
 * contexts are the caller's own memory, validated through an in-band magic and
 * a finalized flag exactly as the BLAKE2 wrapper does.
 */
#include <stdint.h>

#include "cf_util.h"
#include "cf_xxhash.h"
#include "crypto.h"

#define XXH_STATIC_LINKING_ONLY /* the state structs live in our contexts */
#include "xxhash.h"

/* Context tags. A wrong tag means the buffer was never initialised by this
 * wrapper, belongs to another variant, or was overwritten. */
#define CF_XXH_MAGIC 0x43465850u /* "CFXP" */
#define CF_XXH_V32 1u
#define CF_XXH_V64 2u
#define CF_XXH_V364 3u
#define CF_XXH_V3128 4u
#define CF_XXH_F_FINALIZED 0x1u

struct cf_xxh32_ctx {
    uint32_t magic;
    uint32_t flags;
    XXH32_state_t st;
};

struct cf_xxh64_ctx {
    uint32_t magic;
    uint32_t flags;
    XXH64_state_t st;
};

/* One layout serves xxh3-64 and xxh3-128: upstream shares XXH3_state_t
 * between the two widths and the width is chosen at digest time. The magic
 * keeps the two descriptors from accepting each other's contexts. */
struct cf_xxh3_ctx {
    uint32_t magic;
    uint32_t flags;
    XXH3_state_t st;
};

_Static_assert(sizeof(struct cf_xxh32_ctx) <= CF_XXH32_CTX_SIZE,
               "CF_XXH32_CTX_SIZE too small for XXH32_state_t");
_Static_assert(_Alignof(struct cf_xxh32_ctx) <= CF_XXH32_CTX_ALIGN,
               "CF_XXH32_CTX_ALIGN too small for XXH32_state_t");
_Static_assert(sizeof(struct cf_xxh64_ctx) <= CF_XXH64_CTX_SIZE,
               "CF_XXH64_CTX_SIZE too small for XXH64_state_t");
_Static_assert(_Alignof(struct cf_xxh64_ctx) <= CF_XXH64_CTX_ALIGN,
               "CF_XXH64_CTX_ALIGN too small for XXH64_state_t");
_Static_assert(sizeof(struct cf_xxh3_ctx) <= CF_XXH3_CTX_SIZE,
               "CF_XXH3_CTX_SIZE too small for XXH3_state_t");
_Static_assert(_Alignof(struct cf_xxh3_ctx) <= CF_XXH3_CTX_ALIGN,
               "CF_XXH3_CTX_ALIGN too small for XXH3_state_t");

/* ------------------------------------------------------------------ */
/* shared argument validation                                          */
/* ------------------------------------------------------------------ */

/* Fixed-output descriptors: too small is a buffer that cannot hold the
 * digest, too large is a request this algorithm does not define (the same
 * split the fixed-output cryptographic hashes use). */
static int cf_xxh_check_out(const uint8_t *out, size_t out_len, size_t need,
                            const uint8_t *in, size_t in_len) {
    if (out == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(in, in_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    if (out_len == 0u) return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (out_len < need) return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (out_len > need) return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, need, in, in_len)) return CRYPTO_ERR_INVALID_ARG;
    return CRYPTO_OK;
}

static int cf_xxh_check_ctx(const void *ctx, size_t align, uint32_t want) {
    const uint32_t *head;
    if (ctx == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (((uintptr_t)ctx % align) != 0u)
        return CRYPTO_ERR_INVALID_ARG; /* state words would be misaligned */
    head = (const uint32_t *)ctx;
    if (head[0] != want) return CRYPTO_ERR_CONTEXT;
    return CRYPTO_OK;
}

/* ------------------------------------------------------------------ */
/* xxh32                                                               */
/* ------------------------------------------------------------------ */

int cf_xxh32_hash(uint8_t *out, size_t out_len, const uint8_t *in,
                  size_t in_len) {
    int rc = cf_xxh_check_out(out, out_len, CF_XXH32_OUT_SIZE, in, in_len);
    if (rc != CRYPTO_OK) return rc;
    cf_store32_le(out, XXH32(in, in_len, 0u));
    return CRYPTO_OK;
}

int cf_xxh32_hash_seeded(uint8_t *out, size_t out_len, const uint8_t *in,
                         size_t in_len, uint64_t seed) {
    int rc = cf_xxh_check_out(out, out_len, CF_XXH32_OUT_SIZE, in, in_len);
    if (rc != CRYPTO_OK) return rc;
    /* XXH32's avalanche is defined on a 32-bit seed; a wider value has no
     * meaning here, and truncating one silently would give the caller a
     * different hash than the one they asked for. */
    if (seed > 0xFFFFFFFFull) return CRYPTO_ERR_INVALID_ARG;
    cf_store32_le(out, XXH32(in, in_len, (XXH32_hash_t)seed));
    return CRYPTO_OK;
}

int cf_xxh32_ctx_init(void *ctx) { return cf_xxh32_ctx_init_seeded(ctx, 0u); }

int cf_xxh32_ctx_init_seeded(void *ctx, uint64_t seed) {
    struct cf_xxh32_ctx *c;
    if (ctx == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (((uintptr_t)ctx % CF_XXH32_CTX_ALIGN) != 0u)
        return CRYPTO_ERR_INVALID_ARG;
    if (seed > 0xFFFFFFFFull) return CRYPTO_ERR_INVALID_ARG;
    cf_scrub(ctx, CF_XXH32_CTX_SIZE); /* burn any previous session */
    c = (struct cf_xxh32_ctx *)ctx;
    c->magic = CF_XXH_MAGIC + CF_XXH_V32;
    if (XXH32_reset(&c->st, (XXH32_hash_t)seed) != XXH_OK) {
        cf_scrub(ctx, CF_XXH32_CTX_SIZE);
        return CRYPTO_ERR_INTERNAL;
    }
    return CRYPTO_OK;
}

int cf_xxh32_ctx_update(void *ctx, const uint8_t *in, size_t in_len) {
    struct cf_xxh32_ctx *c;
    int rc = cf_xxh_check_ctx(ctx, CF_XXH32_CTX_ALIGN, CF_XXH_MAGIC +
                                                                  CF_XXH_V32);
    if (rc != CRYPTO_OK) return rc;
    if (cf_check_input(in, in_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(in, in_len, (const uint8_t *)ctx, CF_XXH32_CTX_SIZE)) return CRYPTO_ERR_INVALID_ARG;
    c = (struct cf_xxh32_ctx *)ctx;
    if (c->flags != 0u) return CRYPTO_ERR_CONTEXT; /* finalized: no more input */
    if (in_len == 0u) return CRYPTO_OK;
    if (XXH32_update(&c->st, in, in_len) != XXH_OK) return CRYPTO_ERR_INTERNAL;
    return CRYPTO_OK;
}

int cf_xxh32_ctx_finalize(void *ctx, uint8_t *out, size_t out_len) {
    struct cf_xxh32_ctx *c;
    int rc = cf_xxh_check_ctx(ctx, CF_XXH32_CTX_ALIGN, CF_XXH_MAGIC +
                                                                  CF_XXH_V32);
    if (rc != CRYPTO_OK) return rc;
    c = (struct cf_xxh32_ctx *)ctx;
    if (out == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (out_len < CF_XXH32_OUT_SIZE) return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (out_len > CF_XXH32_OUT_SIZE) return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, CF_XXH32_OUT_SIZE, (const uint8_t *)ctx,
                         CF_XXH32_CTX_SIZE))
        return CRYPTO_ERR_INVALID_ARG;
    if (c->flags != 0u) return CRYPTO_ERR_CONTEXT; /* double finalize */
    cf_store32_le(out, XXH32_digest(&c->st));
    c->flags = CF_XXH_F_FINALIZED;
    return CRYPTO_OK;
}

void cf_xxh32_ctx_clear(void *ctx) {
    if (ctx == NULL) return;
    cf_scrub(ctx, CF_XXH32_CTX_SIZE);
}

/* ------------------------------------------------------------------ */
/* xxh64                                                               */
/* ------------------------------------------------------------------ */

int cf_xxh64_hash(uint8_t *out, size_t out_len, const uint8_t *in,
                  size_t in_len) {
    int rc = cf_xxh_check_out(out, out_len, CF_XXH64_OUT_SIZE, in, in_len);
    if (rc != CRYPTO_OK) return rc;
    cf_store64_le(out, XXH64(in, in_len, 0ull));
    return CRYPTO_OK;
}

int cf_xxh64_hash_seeded(uint8_t *out, size_t out_len, const uint8_t *in,
                         size_t in_len, uint64_t seed) {
    int rc = cf_xxh_check_out(out, out_len, CF_XXH64_OUT_SIZE, in, in_len);
    if (rc != CRYPTO_OK) return rc;
    cf_store64_le(out, XXH64(in, in_len, seed));
    return CRYPTO_OK;
}

int cf_xxh64_ctx_init(void *ctx) { return cf_xxh64_ctx_init_seeded(ctx, 0ull); }

int cf_xxh64_ctx_init_seeded(void *ctx, uint64_t seed) {
    struct cf_xxh64_ctx *c;
    if (ctx == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (((uintptr_t)ctx % CF_XXH64_CTX_ALIGN) != 0u)
        return CRYPTO_ERR_INVALID_ARG;
    cf_scrub(ctx, CF_XXH64_CTX_SIZE);
    c = (struct cf_xxh64_ctx *)ctx;
    c->magic = CF_XXH_MAGIC + CF_XXH_V64;
    if (XXH64_reset(&c->st, seed) != XXH_OK) {
        cf_scrub(ctx, CF_XXH64_CTX_SIZE);
        return CRYPTO_ERR_INTERNAL;
    }
    return CRYPTO_OK;
}

int cf_xxh64_ctx_update(void *ctx, const uint8_t *in, size_t in_len) {
    struct cf_xxh64_ctx *c;
    int rc = cf_xxh_check_ctx(ctx, CF_XXH64_CTX_ALIGN, CF_XXH_MAGIC +
                                                                  CF_XXH_V64);
    if (rc != CRYPTO_OK) return rc;
    if (cf_check_input(in, in_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(in, in_len, (const uint8_t *)ctx, CF_XXH64_CTX_SIZE)) return CRYPTO_ERR_INVALID_ARG;
    c = (struct cf_xxh64_ctx *)ctx;
    if (c->flags != 0u) return CRYPTO_ERR_CONTEXT;
    if (in_len == 0u) return CRYPTO_OK;
    if (XXH64_update(&c->st, in, in_len) != XXH_OK) return CRYPTO_ERR_INTERNAL;
    return CRYPTO_OK;
}

int cf_xxh64_ctx_finalize(void *ctx, uint8_t *out, size_t out_len) {
    struct cf_xxh64_ctx *c;
    int rc = cf_xxh_check_ctx(ctx, CF_XXH64_CTX_ALIGN, CF_XXH_MAGIC +
                                                                  CF_XXH_V64);
    if (rc != CRYPTO_OK) return rc;
    c = (struct cf_xxh64_ctx *)ctx;
    if (out == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (out_len < CF_XXH64_OUT_SIZE) return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (out_len > CF_XXH64_OUT_SIZE) return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, CF_XXH64_OUT_SIZE, (const uint8_t *)ctx,
                         CF_XXH64_CTX_SIZE))
        return CRYPTO_ERR_INVALID_ARG;
    if (c->flags != 0u) return CRYPTO_ERR_CONTEXT;
    cf_store64_le(out, XXH64_digest(&c->st));
    c->flags = CF_XXH_F_FINALIZED;
    return CRYPTO_OK;
}

void cf_xxh64_ctx_clear(void *ctx) {
    if (ctx == NULL) return;
    cf_scrub(ctx, CF_XXH64_CTX_SIZE);
}

/* ------------------------------------------------------------------ */
/* xxh3-64                                                             */
/* ------------------------------------------------------------------ */

int cf_xxh3_64_hash(uint8_t *out, size_t out_len, const uint8_t *in,
                    size_t in_len) {
    int rc = cf_xxh_check_out(out, out_len, CF_XXH3_64_OUT_SIZE, in, in_len);
    if (rc != CRYPTO_OK) return rc;
    cf_store64_le(out, XXH3_64bits(in, in_len));
    return CRYPTO_OK;
}

int cf_xxh3_64_hash_seeded(uint8_t *out, size_t out_len, const uint8_t *in,
                           size_t in_len, uint64_t seed) {
    int rc = cf_xxh_check_out(out, out_len, CF_XXH3_64_OUT_SIZE, in, in_len);
    if (rc != CRYPTO_OK) return rc;
    cf_store64_le(out, XXH3_64bits_withSeed(in, in_len, seed));
    return CRYPTO_OK;
}

int cf_xxh3_64_ctx_init(void *ctx) {
    return cf_xxh3_64_ctx_init_seeded(ctx, 0ull);
}

int cf_xxh3_64_ctx_init_seeded(void *ctx, uint64_t seed) {
    struct cf_xxh3_ctx *c;
    if (ctx == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (((uintptr_t)ctx % CF_XXH3_CTX_ALIGN) != 0u)
        return CRYPTO_ERR_INVALID_ARG;
    cf_scrub(ctx, CF_XXH3_CTX_SIZE);
    c = (struct cf_xxh3_ctx *)ctx;
    c->magic = CF_XXH_MAGIC + CF_XXH_V364;
    if (XXH3_64bits_reset_withSeed(&c->st, seed) != XXH_OK) {
        cf_scrub(ctx, CF_XXH3_CTX_SIZE);
        return CRYPTO_ERR_INTERNAL;
    }
    return CRYPTO_OK;
}

int cf_xxh3_64_ctx_update(void *ctx, const uint8_t *in, size_t in_len) {
    struct cf_xxh3_ctx *c;
    int rc = cf_xxh_check_ctx(ctx, CF_XXH3_CTX_ALIGN,
                              CF_XXH_MAGIC + CF_XXH_V364);
    if (rc != CRYPTO_OK) return rc;
    if (cf_check_input(in, in_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(in, in_len, (const uint8_t *)ctx, CF_XXH3_CTX_SIZE)) return CRYPTO_ERR_INVALID_ARG;
    c = (struct cf_xxh3_ctx *)ctx;
    if (c->flags != 0u) return CRYPTO_ERR_CONTEXT;
    if (in_len == 0u) return CRYPTO_OK;
    if (XXH3_64bits_update(&c->st, in, in_len) != 0u)
        return CRYPTO_ERR_INTERNAL;
    return CRYPTO_OK;
}

int cf_xxh3_64_ctx_finalize(void *ctx, uint8_t *out, size_t out_len) {
    struct cf_xxh3_ctx *c;
    int rc = cf_xxh_check_ctx(ctx, CF_XXH3_CTX_ALIGN,
                              CF_XXH_MAGIC + CF_XXH_V364);
    if (rc != CRYPTO_OK) return rc;
    c = (struct cf_xxh3_ctx *)ctx;
    if (out == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (out_len < CF_XXH3_64_OUT_SIZE) return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (out_len > CF_XXH3_64_OUT_SIZE) return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, CF_XXH3_64_OUT_SIZE, (const uint8_t *)ctx,
                         CF_XXH3_CTX_SIZE))
        return CRYPTO_ERR_INVALID_ARG;
    if (c->flags != 0u) return CRYPTO_ERR_CONTEXT;
    cf_store64_le(out, XXH3_64bits_digest(&c->st));
    c->flags = CF_XXH_F_FINALIZED;
    return CRYPTO_OK;
}

void cf_xxh3_64_ctx_clear(void *ctx) {
    if (ctx == NULL) return;
    cf_scrub(ctx, CF_XXH3_CTX_SIZE);
}

/* ------------------------------------------------------------------ */
/* xxh3-128                                                            */
/* ------------------------------------------------------------------ */

/* Little-endian over the 128-bit value: low half first, then high half. */
static void cf_xxh_store128_le(uint8_t *out, XXH128_hash_t h) {
    cf_store64_le(out, h.low64);
    cf_store64_le(out + 8, h.high64);
}

int cf_xxh3_128_hash(uint8_t *out, size_t out_len, const uint8_t *in,
                     size_t in_len) {
    int rc = cf_xxh_check_out(out, out_len, CF_XXH3_128_OUT_SIZE, in, in_len);
    if (rc != CRYPTO_OK) return rc;
    cf_xxh_store128_le(out, XXH3_128bits(in, in_len));
    return CRYPTO_OK;
}

int cf_xxh3_128_hash_seeded(uint8_t *out, size_t out_len, const uint8_t *in,
                            size_t in_len, uint64_t seed) {
    int rc = cf_xxh_check_out(out, out_len, CF_XXH3_128_OUT_SIZE, in, in_len);
    if (rc != CRYPTO_OK) return rc;
    cf_xxh_store128_le(out, XXH3_128bits_withSeed(in, in_len, seed));
    return CRYPTO_OK;
}

int cf_xxh3_128_ctx_init(void *ctx) {
    return cf_xxh3_128_ctx_init_seeded(ctx, 0ull);
}

int cf_xxh3_128_ctx_init_seeded(void *ctx, uint64_t seed) {
    struct cf_xxh3_ctx *c;
    if (ctx == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (((uintptr_t)ctx % CF_XXH3_CTX_ALIGN) != 0u)
        return CRYPTO_ERR_INVALID_ARG;
    cf_scrub(ctx, CF_XXH3_CTX_SIZE);
    c = (struct cf_xxh3_ctx *)ctx;
    c->magic = CF_XXH_MAGIC + CF_XXH_V3128;
    if (XXH3_128bits_reset_withSeed(&c->st, seed) != XXH_OK) {
        cf_scrub(ctx, CF_XXH3_CTX_SIZE);
        return CRYPTO_ERR_INTERNAL;
    }
    return CRYPTO_OK;
}

int cf_xxh3_128_ctx_update(void *ctx, const uint8_t *in, size_t in_len) {
    struct cf_xxh3_ctx *c;
    int rc = cf_xxh_check_ctx(ctx, CF_XXH3_CTX_ALIGN,
                              CF_XXH_MAGIC + CF_XXH_V3128);
    if (rc != CRYPTO_OK) return rc;
    if (cf_check_input(in, in_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(in, in_len, (const uint8_t *)ctx, CF_XXH3_CTX_SIZE)) return CRYPTO_ERR_INVALID_ARG;
    c = (struct cf_xxh3_ctx *)ctx;
    if (c->flags != 0u) return CRYPTO_ERR_CONTEXT;
    if (in_len == 0u) return CRYPTO_OK;
    if (XXH3_128bits_update(&c->st, in, in_len) != 0u)
        return CRYPTO_ERR_INTERNAL;
    return CRYPTO_OK;
}

int cf_xxh3_128_ctx_finalize(void *ctx, uint8_t *out, size_t out_len) {
    struct cf_xxh3_ctx *c;
    int rc = cf_xxh_check_ctx(ctx, CF_XXH3_CTX_ALIGN,
                              CF_XXH_MAGIC + CF_XXH_V3128);
    if (rc != CRYPTO_OK) return rc;
    c = (struct cf_xxh3_ctx *)ctx;
    if (out == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (out_len < CF_XXH3_128_OUT_SIZE) return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (out_len > CF_XXH3_128_OUT_SIZE) return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, CF_XXH3_128_OUT_SIZE, (const uint8_t *)ctx,
                         CF_XXH3_CTX_SIZE))
        return CRYPTO_ERR_INVALID_ARG;
    if (c->flags != 0u) return CRYPTO_ERR_CONTEXT;
    cf_xxh_store128_le(out, XXH3_128bits_digest(&c->st));
    c->flags = CF_XXH_F_FINALIZED;
    return CRYPTO_OK;
}

void cf_xxh3_128_ctx_clear(void *ctx) {
    if (ctx == NULL) return;
    cf_scrub(ctx, CF_XXH3_CTX_SIZE);
}
