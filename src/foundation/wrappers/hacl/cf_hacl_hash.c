/*
 * cf_hacl_hash.c -- CryptoLab Foundation wrapper for the HACL* SHA-2 and
 * SHA-3 kernels (Group B, hash half). Own code: allocation-free, no global
 * state, no fail-stop, strict C17.
 *
 * Surface implemented here:
 *   - SHA-224/256/384/512 one-shot hash plus the caller-owned streaming
 *     lifecycle (init / update / finalize / reset / clear), built from the
 *     allocation-free HACL* primitives only:
 *     Hacl_Hash_SHA2_sha*_init, *_update_nblocks, *_finish. The upstream
 *     malloc-based streaming API (Hacl_Hash_SHA2_malloc_*, *_update,
 *     *_digest, *_copy, *_free) is never referenced, and neither is the
 *     *_update_last entry point: for SHA-384/512 it takes a 128-bit total
 *     length, which would pull FStar_UInt128 into a strict-class translation
 *     unit, so the wrapper builds and absorbs the padding block itself (see
 *     cf_hacl_sha2_pad). The SHA-224/256 variant of that entry point is
 *     deliberately skipped as well so all four instances share one path.
 *   - SHA-3 224/256/384/512 ONE-SHOT, on Hacl_Hash_SHA3_sha3_*, which is
 *     a closed-form single-call kernel (no state object, no allocation).
 *     The incremental SHA-3 side of this component lives in
 *     cf_hacl_keccak.c, which drives Hacl_Hash_SHA3_init_ /
 *     *_update_multi_sha3 / *_update_last_sha3 over the raw 25-lane state;
 *     those entry points allocate nothing, so the streaming capability of the
 *     sha3-* descriptors is claimed here and not delegated to XKCP (D-6 keeps
 *     the cSHAKE/KMAC/TurboSHAKE/KangarooTwelve family on XKCP).
 *
 * Validation order is fixed everywhere: pointer sanity, sizes, ceilings,
 * overlap, context magic -- and only then the kernel. Nothing is written to a
 * caller buffer before the arguments are known to be usable.
 *
 * Bounds that make the neutralised upstream fail-stops unreachable. Every
 * length handed to a KaRaMeL entry point is a uint32_t, so
 *
 *   (1) in_len <= CF_HACL_MAX_LEN (UINT32_MAX) is checked before any cast;
 *       cf_size_to_u32() re-checks it, so a truncating conversion is
 *       impossible rather than merely unlikely;
 *   (2) the one-shot kernels derive every internal offset from input_len
 *       (input_len / block * block, input_len - rem, rem < block), all of
 *       which stay inside [0, UINT32_MAX] under (1);
 *   (3) the streaming byte counter cannot wrap: each call absorbs at most
 *       in_len <= UINT32_MAX bytes and cf_hacl_sha2_ctx::total is checked
 *       with cf_add_overflow_u64() before it is updated, plus an instance
 *       ceiling of 2^61-1 bytes for SHA-224/256 -- exactly the limit the
 *       upstream streaming API itself documents -- so total << 3 in the
 *       64-bit length field is exact. For SHA-384/512 the 128-bit length
 *       field is written as (total >> 61, total << 3), which is exact for
 *       every representable total (2^125-1 bytes is not reachable);
 *   (4) the padding block the wrapper builds is at most 2*128 bytes and the
 *       partial block buffer keeps buflen < block, so the fixed 128/256-byte
 *       stack buffers inside the kernels are never overrun;
 *   (5) KRML_CHECK_SIZE appears in this component only in the streaming
 *       malloc/copy paths (Hacl_Hash_SHA3_malloc/copy) and in HKDF expand,
 *       none of which (1)-(4) ever route through, and whose predicate is
 *       unsatisfiable for uint8_t elements anyway.
 *
 * Context layout: cf_hacl_sha2_ctx from cf_hacl.h is the private layout; the
 * size/alignment macros are contract fields of the descriptor, asserted below.
 * A context carries an in-band magic plus the instance tag, so use-before-init,
 * clear-then-reuse, and handing a sha256 context to sha512 are reported as
 * CRYPTO_ERR_CONTEXT before the kernel sees possibly uninitialised state.
 */
#include <stdint.h>
#include <string.h>

#include "cf_util.h"
#include "cf_hacl.h"
#include "crypto.h"

#include "cf_hacl_namespace.h"
#include "cf_hacl_kernels.h"

/* Instance tags stored in cf_hacl_sha2_ctx::kind (private spelling of the
 * algorithm identity; the magic alone does not distinguish the instances). */
#define CF_SHA2_224 0u
#define CF_SHA2_256 1u
#define CF_SHA2_384 2u
#define CF_SHA2_512 3u

/* SHA-3 instance tags for the one-shot table (streaming: cf_hacl_keccak.c). */
#define CF_SHA3_224 0u
#define CF_SHA3_256 1u
#define CF_SHA3_384 2u
#define CF_SHA3_512 3u

/* SHA-224/256 message-length ceiling in bytes (2^61 - 1, FIPS 180-4 5.2.2
 * and the documented limit of the upstream streaming update). */
#define CF_SHA2_32_MAX_TOTAL ((uint64_t)0x1fffffffffffffffull)

/* Largest padding the wrapper can build: two 128-byte blocks. */
#define CF_SHA2_PAD_MAX 256u

/* The KaRaMeL entry points take non-const pointers for data they only read.
 * Casting through uintptr_t is the portable spelling used by the sibling
 * Foundation wrappers and keeps this translation unit warning-free. */
#define CF_HACL_RW(p) ((uint8_t *)(uintptr_t)(const void *)(p))

_Static_assert(sizeof(cf_hacl_sha2_ctx) == CF_HACL_SHA2_CTX_SIZE,
               "CF_HACL_SHA2_CTX_SIZE does not match cf_hacl_sha2_ctx");
_Static_assert(_Alignof(cf_hacl_sha2_ctx) == CF_HACL_SHA2_CTX_ALIGN,
               "CF_HACL_SHA2_CTX_ALIGN does not match cf_hacl_sha2_ctx");
/* buf must be able to hold every block size minus one byte. */
_Static_assert(sizeof(((cf_hacl_sha2_ctx *)0)->buf) >= 128u,
               "cf_hacl_sha2_ctx.buf shorter than the SHA-512 block");
_Static_assert(sizeof(((cf_hacl_sha2_ctx *)0)->st.h32) >= 32u &&
                   sizeof(((cf_hacl_sha2_ctx *)0)->st.h64) >= 64u,
               "cf_hacl_sha2_ctx.st too small for the SHA-2 state");

/* ------------------------------------------------------------------ */
/* per-instance constants                                              */
/* ------------------------------------------------------------------ */

/* Digest length written by the kernel (224/256 share the 32-bit state,
 * 384/512 the 64-bit one). */
static size_t cf_sha2_digsz(unsigned k) {
    return k == CF_SHA2_224 ? (size_t)28u
                            : k == CF_SHA2_256
                                  ? (size_t)32u
                                  : k == CF_SHA2_384 ? (size_t)48u
                                                     : (size_t)64u;
}

static size_t cf_sha2_block(unsigned k) {
    return k < CF_SHA2_384 ? (size_t)64u : (size_t)128u;
}

/* Width of the trailing message-length field in the padding block. */
static size_t cf_sha2_lenfield(unsigned k) {
    return k < CF_SHA2_384 ? (size_t)8u : (size_t)16u;
}

static size_t cf_sha3_digsz(unsigned k) {
    return k == CF_SHA3_224 ? (size_t)28u
                            : k == CF_SHA3_256
                                  ? (size_t)32u
                                  : k == CF_SHA3_384 ? (size_t)48u
                                                     : (size_t)64u;
}

/* ------------------------------------------------------------------ */
/* kernel dispatch (one switch per primitive family)                   */
/* ------------------------------------------------------------------ */

static void cf_sha2_kernel_oneshot(unsigned k, uint8_t *out, uint8_t *in,
                                   uint32_t len) {
    switch (k) {
    case CF_SHA2_224:
        Hacl_Hash_SHA2_hash_224(out, in, len);
        break;
    case CF_SHA2_256:
        Hacl_Hash_SHA2_hash_256(out, in, len);
        break;
    case CF_SHA2_384:
        Hacl_Hash_SHA2_hash_384(out, in, len);
        break;
    default:
        Hacl_Hash_SHA2_hash_512(out, in, len);
        break;
    }
}

static void cf_sha2_kernel_init(unsigned k, uint32_t *h32, uint64_t *h64) {
    switch (k) {
    case CF_SHA2_224:
        Hacl_Hash_SHA2_sha224_init(h32);
        break;
    case CF_SHA2_256:
        Hacl_Hash_SHA2_sha256_init(h32);
        break;
    case CF_SHA2_384:
        Hacl_Hash_SHA2_sha384_init(h64);
        break;
    default:
        Hacl_Hash_SHA2_sha512_init(h64);
        break;
    }
}

static void cf_sha2_kernel_nblocks(unsigned k, uint32_t nbytes, uint8_t *b,
                                   uint32_t *h32, uint64_t *h64) {
    if (nbytes == 0u)
        return; /* nothing to absorb: never hand the kernel a NULL span */
    switch (k) {
    case CF_SHA2_224:
        Hacl_Hash_SHA2_sha224_update_nblocks(nbytes, b, h32);
        break;
    case CF_SHA2_256:
        Hacl_Hash_SHA2_sha256_update_nblocks(nbytes, b, h32);
        break;
    case CF_SHA2_384:
        Hacl_Hash_SHA2_sha384_update_nblocks(nbytes, b, h64);
        break;
    default:
        Hacl_Hash_SHA2_sha512_update_nblocks(nbytes, b, h64);
        break;
    }
}

static void cf_sha2_kernel_finish(unsigned k, uint8_t *h, uint32_t *h32,
                                  uint64_t *h64) {
    switch (k) {
    case CF_SHA2_224:
        Hacl_Hash_SHA2_sha224_finish(h32, h);
        break;
    case CF_SHA2_256:
        Hacl_Hash_SHA2_sha256_finish(h32, h);
        break;
    case CF_SHA2_384:
        Hacl_Hash_SHA2_sha384_finish(h64, h);
        break;
    default:
        Hacl_Hash_SHA2_sha512_finish(h64, h);
        break;
    }
}

static void cf_sha3_kernel_oneshot(unsigned k, uint8_t *out, uint8_t *in,
                                   uint32_t len) {
    switch (k) {
    case CF_SHA3_224:
        Hacl_Hash_SHA3_sha3_224(out, in, len);
        break;
    case CF_SHA3_256:
        Hacl_Hash_SHA3_sha3_256(out, in, len);
        break;
    case CF_SHA3_384:
        Hacl_Hash_SHA3_sha3_384(out, in, len);
        break;
    default:
        Hacl_Hash_SHA3_sha3_512(out, in, len);
        break;
    }
}

/* ------------------------------------------------------------------ */
/* one-shot cores                                                      */
/* ------------------------------------------------------------------ */

/*
 * Fixed-output one-shot core shared by SHA-2 and SHA-3.
 *
 * The kernel always writes exactly digsz bytes, so out_len has to match:
 * shorter is CRYPTO_ERR_OUTPUT_TOO_SMALL (the caller's buffer cannot hold
 * the digest), longer is CRYPTO_ERR_INVALID_ARG (this descriptor publishes a
 * fixed digest; nothing may be written past it). digsz comes from a validated
 * instance tag, so it is bounded by construction.
 */
static int cf_hacl_fixed_hash(int is_sha3, unsigned k, uint8_t *out,
                              size_t out_len, const uint8_t *in,
                              size_t in_len) {
    size_t digsz;
    uint32_t n32;
    uint8_t nz = 0u;
    uint8_t *inp;

    if (out == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(in, in_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    digsz = is_sha3 ? cf_sha3_digsz(k) : cf_sha2_digsz(k);
    if (out_len == 0u) return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (out_len != digsz)
        return out_len < digsz ? CRYPTO_ERR_OUTPUT_TOO_SMALL
                               : CRYPTO_ERR_INVALID_ARG;
    /* Bound (1): a uint32_t kernel length must not truncate. */
    if (cf_size_to_u32(in_len, &n32) != 0) return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, out_len, in, in_len))
        return CRYPTO_ERR_INVALID_ARG;
    /* Bound (2): an empty message is passed as a valid 1-byte pointer; the
     * kernels memcpy(..., 0) from it, which must not be a NULL dereference
     * even though nothing is read. */
    inp = in != NULL ? CF_HACL_RW(in) : &nz;
    if (is_sha3)
        cf_sha3_kernel_oneshot(k, out, inp, n32);
    else
        cf_sha2_kernel_oneshot(k, out, inp, n32);
    return CRYPTO_OK;
}

/* ------------------------------------------------------------------ */
/* SHA-2 streaming                                                     */
/* ------------------------------------------------------------------ */

/*
 * Everything a streaming call may assume about the caller's context. The
 * magic and the instance tag are read before a single byte of the structure
 * is interpreted as state, so a garbage, cleared or wrong-instance context
 * cannot reach the kernel (CRYPTO_ERR_CONTEXT, and no output written).
 */
static int cf_sha2_ctx_check(unsigned k, const void *ctx,
                             const cf_hacl_sha2_ctx **out) {
    const cf_hacl_sha2_ctx *c = (const cf_hacl_sha2_ctx *)ctx;
    if (ctx == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (((uintptr_t)ctx % (uintptr_t)CF_HACL_SHA2_CTX_ALIGN) != 0u)
        return CRYPTO_ERR_INVALID_ARG; /* state words would be misaligned */
    if (c->magic != CF_HACL_SHA2_MAGIC) return CRYPTO_ERR_CONTEXT;
    if ((unsigned)c->kind != k) return CRYPTO_ERR_CONTEXT;
    *out = c;
    return CRYPTO_OK;
}

static int cf_sha2_ctx_init(unsigned k, void *ctx) {
    cf_hacl_sha2_ctx *c = (cf_hacl_sha2_ctx *)ctx;
    if (ctx == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (((uintptr_t)ctx % (uintptr_t)CF_HACL_SHA2_CTX_ALIGN) != 0u)
        return CRYPTO_ERR_INVALID_ARG;
    cf_scrub(c, sizeof *c); /* burn any previous session, including padding */
    c->kind = (uint8_t)k;
    c->finalized = 0u;
    c->total = 0u;
    c->buflen = 0u;
    cf_sha2_kernel_init(k, c->st.h32, c->st.h64);
    c->magic = CF_HACL_SHA2_MAGIC; /* published last: init either fully holds
                                    * or leaves a zeroed, unusable context */
    return CRYPTO_OK;
}

static int cf_sha2_ctx_update(unsigned k, void *ctx, const uint8_t *in,
                              size_t in_len) {
    const cf_hacl_sha2_ctx *ck;
    cf_hacl_sha2_ctx *c;
    size_t block, take, whole, rem;
    uint64_t next;
    uint32_t n32;
    int rc;

    rc = cf_sha2_ctx_check(k, ctx, &ck);
    if (rc != CRYPTO_OK) return rc;
    c = (cf_hacl_sha2_ctx *)ctx;
    if (c->finalized != 0u) return CRYPTO_ERR_CONTEXT;
    if (cf_check_input(in, in_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    if (in_len == 0u) return CRYPTO_OK; /* no state change, no kernel call */
    if (cf_size_to_u32(in_len, &n32) != 0) return CRYPTO_ERR_INVALID_ARG;
    /* Bound (3): the running total must stay representable and inside the
     * instance's own message-length ceiling. */
    if (cf_add_overflow_u64(c->total, (uint64_t)in_len, &next) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (k < CF_SHA2_384 && next > CF_SHA2_32_MAX_TOTAL)
        return CRYPTO_ERR_INVALID_ARG;
    /* Overlap of the source with the context itself would let the absorb
     * loop read bytes it is about to overwrite. */
    if (cf_spans_overlap(in, in_len, ctx, sizeof *c))
        return CRYPTO_ERR_INVALID_ARG;

    block = cf_sha2_block(k);
    if (c->buflen != 0u) {
        take = block - (size_t)c->buflen;
        if (take > in_len) take = in_len;
        memcpy(c->buf + c->buflen, in, take);
        c->buflen = (uint32_t)((size_t)c->buflen + take);
        in = in + take;
        in_len -= take;
        if ((size_t)c->buflen == block) {
            /* Bound (4): exactly one buffered block, block <= 128. */
            cf_sha2_kernel_nblocks(k, (uint32_t)block, c->buf, c->st.h32,
                                   c->st.h64);
            c->buflen = 0u;
        }
    }
    whole = in_len / block;
    if (whole != 0u) {
        /* Bound (1)+(2): whole * block <= in_len <= UINT32_MAX. */
        cf_sha2_kernel_nblocks(k, (uint32_t)(whole * block),
                               CF_HACL_RW(in), c->st.h32, c->st.h64);
    }
    rem = in_len % block;
    if (rem != 0u) {
        memcpy(c->buf, in + (in_len - rem), rem);
        c->buflen = (uint32_t)rem;
    }
    c->total = next;
    return CRYPTO_OK;
}

/*
 * Finalize: build the FIPS 180-4 padding in wrapper stack memory and absorb
 * it as whole blocks. One block when buflen + 1 + lenfield fits the block,
 * two otherwise (buflen < block is the streaming invariant, so two is the
 * maximum). The tail buffer is scrubbed afterwards because a hash context
 * may have been fed secret material.
 */
static int cf_sha2_ctx_finalize(unsigned k, void *ctx, uint8_t *out,
                                size_t out_len) {
    const cf_hacl_sha2_ctx *ck;
    cf_hacl_sha2_ctx *c;
    size_t block, lenfield, digsz, padblocks;
    uint8_t tail[CF_SHA2_PAD_MAX];
    int rc;

    if (out == NULL) return CRYPTO_ERR_INVALID_ARG;
    digsz = cf_sha2_digsz(k);
    rc = cf_sha2_ctx_check(k, ctx, &ck);
    if (rc != CRYPTO_OK) {
        if (out_len != 0u && out_len <= digsz) cf_scrub(out, out_len);
        return rc;
    }
    c = (cf_hacl_sha2_ctx *)ctx;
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

    block = cf_sha2_block(k);
    lenfield = cf_sha2_lenfield(k);
    padblocks = ((size_t)c->buflen + 1u + lenfield <= block) ? 1u : 2u;
    cf_scrub(tail, padblocks * block);
    memcpy(tail, c->buf, c->buflen);
    tail[c->buflen] = 0x80u;
    if (k < CF_SHA2_384) {
        /* Bound (3): total <= 2^61-1, so total << 3 is exact in 64 bits. */
        cf_store64_be(tail + padblocks * block - 8u,
                      (uint64_t)(c->total << 3u));
    } else {
        /* Any uint64_t total is exact in the 128-bit field: the high word is
         * total / 2^61 and the low word is the (masked) shift. */
        cf_store64_be(tail + padblocks * block - 16u, c->total >> 61u);
        cf_store64_be(tail + padblocks * block - 8u, c->total << 3u);
    }
    cf_sha2_kernel_nblocks(k, (uint32_t)block, tail, c->st.h32, c->st.h64);
    if (padblocks == 2u)
        cf_sha2_kernel_nblocks(k, (uint32_t)block, tail + block, c->st.h32,
                               c->st.h64);
    cf_sha2_kernel_finish(k, out, c->st.h32, c->st.h64);
    cf_scrub(tail, sizeof tail);
    cf_scrub(c->buf, sizeof c->buf);
    c->buflen = 0u;
    c->finalized = 1u; /* further updates need an explicit reset (crypto.h) */
    return CRYPTO_OK;
}

static int cf_sha2_ctx_reset(unsigned k, void *ctx) {
    const cf_hacl_sha2_ctx *ck;
    cf_hacl_sha2_ctx *c;
    int rc = cf_sha2_ctx_check(k, ctx, &ck);
    if (rc != CRYPTO_OK) return rc;
    c = (cf_hacl_sha2_ctx *)ctx;
    cf_scrub(c->buf, sizeof c->buf);
    c->buflen = 0u;
    c->total = 0u;
    c->finalized = 0u;
    cf_sha2_kernel_init(k, c->st.h32, c->st.h64);
    return CRYPTO_OK;
}

static void cf_sha2_ctx_clear(void *ctx) {
    if (ctx == NULL) return;
    cf_scrub(ctx, sizeof(cf_hacl_sha2_ctx));
}

/* ------------------------------------------------------------------ */
/* SHA-2 one-shot + streaming entry points                             */
/* ------------------------------------------------------------------ */

int cf_hacl_sha224_hash(uint8_t *out, size_t out_len, const uint8_t *in,
                        size_t in_len) {
    return cf_hacl_fixed_hash(0, CF_SHA2_224, out, out_len, in, in_len);
}
int cf_hacl_sha256_hash(uint8_t *out, size_t out_len, const uint8_t *in,
                        size_t in_len) {
    return cf_hacl_fixed_hash(0, CF_SHA2_256, out, out_len, in, in_len);
}
int cf_hacl_sha384_hash(uint8_t *out, size_t out_len, const uint8_t *in,
                        size_t in_len) {
    return cf_hacl_fixed_hash(0, CF_SHA2_384, out, out_len, in, in_len);
}
int cf_hacl_sha512_hash(uint8_t *out, size_t out_len, const uint8_t *in,
                        size_t in_len) {
    return cf_hacl_fixed_hash(0, CF_SHA2_512, out, out_len, in, in_len);
}

int cf_hacl_sha224_ctx_init(void *ctx) {
    return cf_sha2_ctx_init(CF_SHA2_224, ctx);
}
int cf_hacl_sha224_ctx_update(void *ctx, const uint8_t *in, size_t in_len) {
    return cf_sha2_ctx_update(CF_SHA2_224, ctx, in, in_len);
}
int cf_hacl_sha224_ctx_finalize(void *ctx, uint8_t *out, size_t out_len) {
    return cf_sha2_ctx_finalize(CF_SHA2_224, ctx, out, out_len);
}
int cf_hacl_sha224_ctx_reset(void *ctx) {
    return cf_sha2_ctx_reset(CF_SHA2_224, ctx);
}
void cf_hacl_sha224_ctx_clear(void *ctx) { cf_sha2_ctx_clear(ctx); }

int cf_hacl_sha256_ctx_init(void *ctx) {
    return cf_sha2_ctx_init(CF_SHA2_256, ctx);
}
int cf_hacl_sha256_ctx_update(void *ctx, const uint8_t *in, size_t in_len) {
    return cf_sha2_ctx_update(CF_SHA2_256, ctx, in, in_len);
}
int cf_hacl_sha256_ctx_finalize(void *ctx, uint8_t *out, size_t out_len) {
    return cf_sha2_ctx_finalize(CF_SHA2_256, ctx, out, out_len);
}
int cf_hacl_sha256_ctx_reset(void *ctx) {
    return cf_sha2_ctx_reset(CF_SHA2_256, ctx);
}
void cf_hacl_sha256_ctx_clear(void *ctx) { cf_sha2_ctx_clear(ctx); }

int cf_hacl_sha384_ctx_init(void *ctx) {
    return cf_sha2_ctx_init(CF_SHA2_384, ctx);
}
int cf_hacl_sha384_ctx_update(void *ctx, const uint8_t *in, size_t in_len) {
    return cf_sha2_ctx_update(CF_SHA2_384, ctx, in, in_len);
}
int cf_hacl_sha384_ctx_finalize(void *ctx, uint8_t *out, size_t out_len) {
    return cf_sha2_ctx_finalize(CF_SHA2_384, ctx, out, out_len);
}
int cf_hacl_sha384_ctx_reset(void *ctx) {
    return cf_sha2_ctx_reset(CF_SHA2_384, ctx);
}
void cf_hacl_sha384_ctx_clear(void *ctx) { cf_sha2_ctx_clear(ctx); }

int cf_hacl_sha512_ctx_init(void *ctx) {
    return cf_sha2_ctx_init(CF_SHA2_512, ctx);
}
int cf_hacl_sha512_ctx_update(void *ctx, const uint8_t *in, size_t in_len) {
    return cf_sha2_ctx_update(CF_SHA2_512, ctx, in, in_len);
}
int cf_hacl_sha512_ctx_finalize(void *ctx, uint8_t *out, size_t out_len) {
    return cf_sha2_ctx_finalize(CF_SHA2_512, ctx, out, out_len);
}
int cf_hacl_sha512_ctx_reset(void *ctx) {
    return cf_sha2_ctx_reset(CF_SHA2_512, ctx);
}
void cf_hacl_sha512_ctx_clear(void *ctx) { cf_sha2_ctx_clear(ctx); }

/* ------------------------------------------------------------------ */
/* SHA-3 one-shot (incremental form: cf_hacl_keccak.c)                  */
/* ------------------------------------------------------------------ */

int cf_hacl_sha3_224_hash(uint8_t *out, size_t out_len, const uint8_t *in,
                          size_t in_len) {
    return cf_hacl_fixed_hash(1, CF_SHA3_224, out, out_len, in, in_len);
}
int cf_hacl_sha3_256_hash(uint8_t *out, size_t out_len, const uint8_t *in,
                          size_t in_len) {
    return cf_hacl_fixed_hash(1, CF_SHA3_256, out, out_len, in, in_len);
}
int cf_hacl_sha3_384_hash(uint8_t *out, size_t out_len, const uint8_t *in,
                          size_t in_len) {
    return cf_hacl_fixed_hash(1, CF_SHA3_384, out, out_len, in, in_len);
}
int cf_hacl_sha3_512_hash(uint8_t *out, size_t out_len, const uint8_t *in,
                          size_t in_len) {
    return cf_hacl_fixed_hash(1, CF_SHA3_512, out, out_len, in, in_len);
}
