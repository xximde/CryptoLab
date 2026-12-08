/*
 * cf_xkcp.c -- CryptoLab Foundation wrapper for the imported XKCP portable C
 * (Group C). Own code: allocation-free, no mutable global state, no TLS, no
 * initialization entry point, strict C17.
 *
 * This file adds validation and a lifecycle to the upstream sources and nothing
 * else. The upstream instances live in the caller-provided context (owner
 * decision D-13) or in wrapper-owned stack frames; nothing is allocated, no
 * pointer to a context is retained past the call, and every buffer that held
 * key material or an intermediate sponge state is scrubbed with cf_scrub on
 * every exit path.
 *
 * Validation order (integration brief rules 1-4): pointer sanity, then sizes,
 * then overlap, then the kernel. On an error path an output buffer that the
 * wrapper could have written is scrubbed first, so a failed call never leaves a
 * partial result behind.
 *
 * Upstream convention: every XKCP entry point returns 0 on success and 1 on a
 * rejected argument. Everything reachable from here has already been validated,
 * so a non-zero return means an internal inconsistency and maps to
 * CRYPTO_ERR_INTERNAL -- never to an abort, never to a partial output.
 */
#include <stdint.h>

#include "cf_xkcp_namespace.h"

#include "SP800-185.h"
#include "TurboSHAKE.h"
#include "KangarooTwelve.h"
#include "KeccakP-1600-SnP.h"

#include "cf_util.h"
#include "cf_xkcp.h"
#include "crypto.h"

/* ------------------------------------------------------------------ */
/* Context bookkeeping                                                 */
/* ------------------------------------------------------------------ */

/* In-band context tags. The security level is part of the tag, so handing a
 * cshake256 context to the cshake128 operations (or stack garbage to anything)
 * fails the magic check instead of silently producing the wrong digest. */
#define CF_XKCP_MAGIC_CSHAKE128 0xC5480128u
#define CF_XKCP_MAGIC_CSHAKE256 0xC5480256u
#define CF_XKCP_MAGIC_KMAC128 0xCA4C0128u
#define CF_XKCP_MAGIC_KMAC256 0xCA4C0256u
#define CF_XKCP_MAGIC_TS128 0x7D5B0128u
#define CF_XKCP_MAGIC_TS256 0x7D5B0256u
#define CF_XKCP_MAGIC_KT128 0x4B540128u
#define CF_XKCP_MAGIC_KT256 0x4B540256u

/* Context phases. PHASE_NONE is what a scrubbed context contains, which is how
 * "never initialised", "already cleared" and "failed init" are detected. */
#define CF_XKCP_PHASE_NONE 0u
#define CF_XKCP_PHASE_ABSORBING 1u
#define CF_XKCP_PHASE_FROZEN 2u

/* Security-level selector: a compile-time constant at every call site, so the
 * variant dispatch in the statics folds away. */
#define CF_XKCP_V128 0
#define CF_XKCP_V256 1

/* Scratch block used when a tag is produced or checked in chunks (rule 8: any
 * temporary that carries tag material is wrapper-owned and scrubbed). */
#define CF_XKCP_KMAC_BLOCK 64u

struct cf_xkcp_cshake_ctx {
    uint32_t magic; /* CF_XKCP_MAGIC_CSHAKE* */
    uint32_t phase; /* CF_XKCP_PHASE_*       */
    uint32_t name_len;
    uint32_t suffix_len;
    uint32_t cached; /* 1 = N and S fit in pcache, so ctx_reset can replay */
    unsigned char pcache[2u * CF_XKCP_CSHAKE_PARAM_MAX];
    cSHAKE_Instance inst;
};

struct cf_xkcp_ts_ctx {
    uint32_t magic; /* CF_XKCP_MAGIC_TS* */
    uint32_t phase;
    unsigned char d; /* domain separation byte, absorbed at finalize */
    unsigned char pad[3];
    TurboSHAKE_Instance inst;
};

struct cf_xkcp_kt_ctx {
    uint32_t magic; /* CF_XKCP_MAGIC_KT* */
    uint32_t phase;
    uint32_t custom_len;
    unsigned char custom[CF_XKCP_KT_CUSTOM_MAX];
    KangarooTwelve_Instance inst;
};

struct cf_xkcp_kmac_ctx {
    uint32_t magic; /* CF_XKCP_MAGIC_KMAC* */
    uint32_t phase;
    KMAC_Instance inst;
};

_Static_assert(sizeof(struct cf_xkcp_cshake_ctx) <= CF_XKCP_CSHAKE_CTX_SIZE,
               "CF_XKCP_CSHAKE_CTX_SIZE too small");
_Static_assert(_Alignof(struct cf_xkcp_cshake_ctx) <= CF_XKCP_CSHAKE_CTX_ALIGN,
               "CF_XKCP_CSHAKE_CTX_ALIGN too small");
_Static_assert(sizeof(struct cf_xkcp_ts_ctx) <= CF_XKCP_TURBOSHAKE_CTX_SIZE,
               "CF_XKCP_TURBOSHAKE_CTX_SIZE too small");
_Static_assert(_Alignof(struct cf_xkcp_ts_ctx) <= CF_XKCP_TURBOSHAKE_CTX_ALIGN,
               "CF_XKCP_TURBOSHAKE_CTX_ALIGN too small");
_Static_assert(sizeof(struct cf_xkcp_kt_ctx) <= CF_XKCP_KT_CTX_SIZE,
               "CF_XKCP_KT_CTX_SIZE too small");
_Static_assert(_Alignof(struct cf_xkcp_kt_ctx) <= CF_XKCP_KT_CTX_ALIGN,
               "CF_XKCP_KT_CTX_ALIGN too small");
_Static_assert(sizeof(struct cf_xkcp_kmac_ctx) <= CF_XKCP_KMAC_CTX_SIZE,
               "CF_XKCP_KMAC_CTX_SIZE too small");
_Static_assert(_Alignof(struct cf_xkcp_kmac_ctx) <= CF_XKCP_KMAC_CTX_ALIGN,
               "CF_XKCP_KMAC_CTX_ALIGN too small");
_Static_assert(sizeof(BitLength) >= 4u, "unexpectedly small BitLength");
_Static_assert(CF_XKCP_KT_CUSTOM_MAX * 2u > CF_XKCP_KT_CUSTOM_MAX,
               "KT custom cap overflowed");

/* Upstream 0 means success; anything else is an internal inconsistency. */
static int cf_xkcp_map(int upstream_rc) {
    return upstream_rc == 0 ? CRYPTO_OK : CRYPTO_ERR_INTERNAL;
}

/* Byte length to the upstream bit length, refusing an unrepresentable value. */
static int cf_xkcp_to_bits(size_t len, BitLength *bits) {
    uint64_t b;
    if (cf_mul_overflow_u64((uint64_t)len, 8u, &b) != 0)
        return -1;
    if (b > (uint64_t)(~(size_t)0u))
        return -1;
    *bits = (BitLength)b;
    return 0;
}

/* Copy a caller string into a fixed context cache; -1 if it does not fit. */
static int cf_xkcp_cache(unsigned char *dst, size_t dst_cap, const uint8_t *src,
                         size_t src_len) {
    size_t i;
    if (src_len > dst_cap)
        return -1;
    for (i = 0; i < src_len; i++)
        dst[i] = src[i];
    return 0;
}

/* ------------------------------------------------------------------ */
/* cSHAKE128 / cSHAKE256 (SP 800-185 4 and 5.1/5.2; SHAKE when N,S empty)*/
/* ------------------------------------------------------------------ */

static int cf_xkcp_cshake_init(void *ctx, uint32_t magic, int variant,
                               const uint8_t *name, size_t name_len,
                               const uint8_t *suffix, size_t suffix_len) {
    struct cf_xkcp_cshake_ctx *c = (struct cf_xkcp_cshake_ctx *)ctx;
    BitLength nbits, sbits;
    int rc;

    if (c == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(name, name_len) != 0 ||
        cf_check_input(suffix, suffix_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (name_len > CF_XKCP_MAX_BYTES || suffix_len > CF_XKCP_MAX_BYTES)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(ctx, CF_XKCP_CSHAKE_CTX_SIZE, name, name_len) ||
        cf_spans_overlap(ctx, CF_XKCP_CSHAKE_CTX_SIZE, suffix, suffix_len))
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_xkcp_to_bits(name_len, &nbits) != 0 ||
        cf_xkcp_to_bits(suffix_len, &sbits) != 0)
        return CRYPTO_ERR_INVALID_ARG;

    /* Burn any previous session first: on every failure below the context is
     * left inert (magic zero), never half-initialised. */
    cf_scrub(c, CF_XKCP_CSHAKE_CTX_SIZE);
    c->magic = magic;
    c->phase = CF_XKCP_PHASE_ABSORBING;

    /* outputBitLen 0 is XOF mode: the length is chosen at squeeze time. N and S
     * are absorbed here, before the message, as SP 800-185 requires. */
    rc = (variant == CF_XKCP_V128)
             ? cSHAKE128_Initialize(&c->inst, 0, name, nbits, suffix, sbits)
             : cSHAKE256_Initialize(&c->inst, 0, name, nbits, suffix, sbits);
    if (rc != 0) {
        cf_scrub(c, CF_XKCP_CSHAKE_CTX_SIZE);
        return CRYPTO_ERR_INTERNAL;
    }
    /* Cache the parameters so ctx_reset() can replay them. They are public
     * strings, not secrets, so keeping a copy in the context is safe; a pair
     * that does not fit simply disables reset. */
    if (cf_xkcp_cache(c->pcache, CF_XKCP_CSHAKE_PARAM_MAX, name, name_len) == 0 &&
        cf_xkcp_cache(c->pcache + CF_XKCP_CSHAKE_PARAM_MAX,
                      CF_XKCP_CSHAKE_PARAM_MAX, suffix, suffix_len) == 0 &&
        cf_size_to_u32(name_len, &c->name_len) == 0 &&
        cf_size_to_u32(suffix_len, &c->suffix_len) == 0) {
        c->cached = 1u;
    } else {
        c->cached = 0u;
        c->name_len = 0u;
        c->suffix_len = 0u;
    }
    return CRYPTO_OK;
}

static int cf_xkcp_cshake_absorb(void *ctx, uint32_t magic, int variant,
                                 const uint8_t *in, size_t in_len) {
    struct cf_xkcp_cshake_ctx *c = (struct cf_xkcp_cshake_ctx *)ctx;
    BitLength bits;

    if (c == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (c->magic != magic)
        return CRYPTO_ERR_CONTEXT;
    if (c->phase != CF_XKCP_PHASE_ABSORBING)
        return CRYPTO_ERR_CONTEXT;
    if (cf_check_input(in, in_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (in_len > CF_XKCP_MAX_BYTES || cf_xkcp_to_bits(in_len, &bits) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(ctx, CF_XKCP_CSHAKE_CTX_SIZE, in, in_len))
        return CRYPTO_ERR_INVALID_ARG;
    if (in_len == 0u)
        return CRYPTO_OK;
    return cf_xkcp_map(variant == CF_XKCP_V128
                           ? cSHAKE128_Update(&c->inst, in, bits)
                           : cSHAKE256_Update(&c->inst, in, bits));
}

static int cf_xkcp_cshake_finalize(void *ctx, uint32_t magic, int variant) {
    struct cf_xkcp_cshake_ctx *c = (struct cf_xkcp_cshake_ctx *)ctx;
    int rc;

    if (c == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (c->magic != magic)
        return CRYPTO_ERR_CONTEXT;
    if (c->phase != CF_XKCP_PHASE_ABSORBING)
        return CRYPTO_ERR_CONTEXT;
    /* NULL output: the instance was created in XOF mode (fixedOutputLength 0),
     * so upstream's Final closes the absorb phase and writes nothing. */
    rc = cf_xkcp_map(variant == CF_XKCP_V128 ? cSHAKE128_Final(&c->inst, NULL)
                                             : cSHAKE256_Final(&c->inst, NULL));
    if (rc != CRYPTO_OK)
        return rc;
    c->phase = CF_XKCP_PHASE_FROZEN;
    return CRYPTO_OK;
}

static int cf_xkcp_cshake_squeeze(void *ctx, uint32_t magic, int variant,
                                  uint8_t *out, size_t out_len) {
    struct cf_xkcp_cshake_ctx *c = (struct cf_xkcp_cshake_ctx *)ctx;
    BitLength bits;
    int rc;

    if (c == NULL || out == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (c->magic != magic)
        return CRYPTO_ERR_CONTEXT;
    /* OQ-3: nothing requested — no output, no stream advance, no phase
     * change; the context and NULL checks above still apply. */
    if (out_len == 0u)
        return CRYPTO_OK;
    if (out_len > CF_XKCP_MAX_BYTES || cf_xkcp_to_bits(out_len, &bits) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(ctx, CF_XKCP_CSHAKE_CTX_SIZE, out, out_len))
        return CRYPTO_ERR_INVALID_ARG;
    if (c->phase == CF_XKCP_PHASE_ABSORBING) {
        /* SP 800-185 discipline: finalize() is optional, the first squeeze
         * commits whatever was absorbed. */
        rc = cf_xkcp_cshake_finalize(ctx, magic, variant);
        if (rc != CRYPTO_OK)
            return rc;
    }
    rc = cf_xkcp_map(variant == CF_XKCP_V128
                         ? cSHAKE128_Squeeze(&c->inst, out, bits)
                         : cSHAKE256_Squeeze(&c->inst, out, bits));
    if (rc != CRYPTO_OK)
        cf_scrub(out, out_len);
    return rc;
}

static int cf_xkcp_cshake_reset(void *ctx, uint32_t magic, int variant) {
    struct cf_xkcp_cshake_ctx *c = (struct cf_xkcp_cshake_ctx *)ctx;
    unsigned char namebuf[CF_XKCP_CSHAKE_PARAM_MAX];
    unsigned char sufbuf[CF_XKCP_CSHAKE_PARAM_MAX];
    size_t i;

    if (c == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (c->magic != magic)
        return CRYPTO_ERR_CONTEXT;
    if (c->cached != 1u)
        return CRYPTO_ERR_UNSUPPORTED;
    /* cached == 1 means both lengths fit the parameter cache. Replay from a
     * copy, not from pcache itself: init() rejects any input that overlaps the
     * context, and that rule must keep guarding real caller pointers instead of
     * being switched off for the reset path. */
    for (i = 0u; i < (size_t)c->name_len; i++) namebuf[i] = c->pcache[i];
    for (i = 0u; i < (size_t)c->suffix_len; i++)
        sufbuf[i] = c->pcache[CF_XKCP_CSHAKE_PARAM_MAX + i];
    return cf_xkcp_cshake_init(ctx, magic, variant,
                               c->name_len == 0u ? NULL : namebuf,
                               (size_t)c->name_len,
                               c->suffix_len == 0u ? NULL : sufbuf,
                               (size_t)c->suffix_len);
}

static int cf_xkcp_cshake_oneshot(uint8_t *out, size_t out_len,
                                  const uint8_t *in, size_t in_len, int variant,
                                  const uint8_t *name, size_t name_len,
                                  const uint8_t *suffix, size_t suffix_len) {
    struct cf_xkcp_cshake_ctx c;
    BitLength ibits, obits, nbits, sbits;
    int rc;

    if (out == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(in, in_len) != 0 ||
        cf_check_input(name, name_len) != 0 ||
        cf_check_input(suffix, suffix_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (in_len > CF_XKCP_MAX_BYTES || out_len > CF_XKCP_MAX_BYTES ||
        name_len > CF_XKCP_MAX_BYTES || suffix_len > CF_XKCP_MAX_BYTES)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_xkcp_to_bits(in_len, &ibits) != 0 ||
        cf_xkcp_to_bits(out_len, &obits) != 0 ||
        cf_xkcp_to_bits(name_len, &nbits) != 0 ||
        cf_xkcp_to_bits(suffix_len, &sbits) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, out_len, in, in_len) ||
        cf_spans_overlap(out, out_len, name, name_len) ||
        cf_spans_overlap(out, out_len, suffix, suffix_len))
        return CRYPTO_ERR_INVALID_ARG;
    /* OQ-3: a zero-length request is valid and writes nothing, but it must
     * not skip the parameter checks above. */
    if (out_len == 0u)
        return CRYPTO_OK;

    /* The instance is wrapper-owned stack memory rather than the upstream
     * one-shot's own frame, so the intermediate sponge state is scrubbed here. */
    cf_scrub(&c, sizeof c);
    rc = (variant == CF_XKCP_V128)
             ? cSHAKE128_Initialize(&c.inst, obits, name, nbits, suffix, sbits)
             : cSHAKE256_Initialize(&c.inst, obits, name, nbits, suffix, sbits);
    if (rc == 0)
        rc = (variant == CF_XKCP_V128) ? cSHAKE128_Update(&c.inst, in, ibits)
                                       : cSHAKE256_Update(&c.inst, in, ibits);
    if (rc == 0)
        rc = (variant == CF_XKCP_V128) ? cSHAKE128_Final(&c.inst, out)
                                       : cSHAKE256_Final(&c.inst, out);
    cf_scrub(&c, sizeof c);
    if (rc != 0) {
        cf_scrub(out, out_len);
        return CRYPTO_ERR_INTERNAL;
    }
    return CRYPTO_OK;
}

int cf_xkcp_cshake128(uint8_t *out, size_t out_len, const uint8_t *in,
                      size_t in_len) {
    return cf_xkcp_cshake_oneshot(out, out_len, in, in_len, CF_XKCP_V128, NULL,
                                  0u, NULL, 0u);
}

int cf_xkcp_cshake256(uint8_t *out, size_t out_len, const uint8_t *in,
                      size_t in_len) {
    return cf_xkcp_cshake_oneshot(out, out_len, in, in_len, CF_XKCP_V256, NULL,
                                  0u, NULL, 0u);
}

int cf_xkcp_cshake128_params(uint8_t *out, size_t out_len, const uint8_t *in,
                             size_t in_len, const uint8_t *name, size_t name_len,
                             const uint8_t *suffix, size_t suffix_len) {
    return cf_xkcp_cshake_oneshot(out, out_len, in, in_len, CF_XKCP_V128, name,
                                  name_len, suffix, suffix_len);
}

int cf_xkcp_cshake256_params(uint8_t *out, size_t out_len, const uint8_t *in,
                             size_t in_len, const uint8_t *name, size_t name_len,
                             const uint8_t *suffix, size_t suffix_len) {
    return cf_xkcp_cshake_oneshot(out, out_len, in, in_len, CF_XKCP_V256, name,
                                  name_len, suffix, suffix_len);
}

#define CF_XKCP_DEFINE_CSHAKE(ID, MAGIC, VARIANT)                              \
    int cf_xkcp_##ID##_ctx_init(void *ctx) {                                   \
        return cf_xkcp_cshake_init(ctx, MAGIC, VARIANT, NULL, 0u, NULL, 0u);    \
    }                                                                          \
    int cf_xkcp_##ID##_ctx_init_params(void *ctx, const uint8_t *name,          \
                                       size_t name_len, const uint8_t *suffix,  \
                                       size_t suffix_len) {                     \
        return cf_xkcp_cshake_init(ctx, MAGIC, VARIANT, name, name_len, suffix, \
                                   suffix_len);                                \
    }                                                                          \
    int cf_xkcp_##ID##_absorb(void *ctx, const uint8_t *in, size_t in_len) {    \
        return cf_xkcp_cshake_absorb(ctx, MAGIC, VARIANT, in, in_len);          \
    }                                                                          \
    int cf_xkcp_##ID##_finalize(void *ctx) {                                    \
        return cf_xkcp_cshake_finalize(ctx, MAGIC, VARIANT);                    \
    }                                                                          \
    int cf_xkcp_##ID##_squeeze(void *ctx, uint8_t *out, size_t out_len) {       \
        return cf_xkcp_cshake_squeeze(ctx, MAGIC, VARIANT, out, out_len);       \
    }                                                                          \
    int cf_xkcp_##ID##_ctx_reset(void *ctx) {                                   \
        return cf_xkcp_cshake_reset(ctx, MAGIC, VARIANT);                       \
    }                                                                          \
    void cf_xkcp_##ID##_ctx_clear(void *ctx) {                                  \
        if (ctx != NULL)                                                        \
            cf_scrub(ctx, CF_XKCP_CSHAKE_CTX_SIZE);                            \
    }

CF_XKCP_DEFINE_CSHAKE(cshake128, CF_XKCP_MAGIC_CSHAKE128, CF_XKCP_V128)
CF_XKCP_DEFINE_CSHAKE(cshake256, CF_XKCP_MAGIC_CSHAKE256, CF_XKCP_V256)

/* ------------------------------------------------------------------ */
/* TurboSHAKE128 / TurboSHAKE256 (RFC 9861 2)                           */
/* ------------------------------------------------------------------ */

static int cf_xkcp_ts_init(void *ctx, uint32_t magic, int variant,
                           const uint8_t *name, size_t name_len,
                           const uint8_t *suffix, size_t suffix_len) {
    struct cf_xkcp_ts_ctx *c = (struct cf_xkcp_ts_ctx *)ctx;
    unsigned char d;

    if (c == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (name != NULL || name_len != 0u)
        return CRYPTO_ERR_INVALID_ARG; /* TurboSHAKE has no function name */
    if (cf_check_input(suffix, suffix_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (suffix_len == 0u) {
        d = CF_XKCP_TURBOSHAKE_DEFAULT_D;
    } else if (suffix_len == 1u) {
        d = suffix[0];
    } else {
        return CRYPTO_ERR_INVALID_ARG; /* D is exactly one byte */
    }
    /* RFC 9861 2: D is 0x01..0x7F. Upstream absorbs D raw and completes the
     * pad with a separate 0x80 byte (KeccakSponge.inc SpongeAbsorbLastFewBits),
     * so a high bit in D merges with the first padding bit and 0 is the
     * all-zero delimiter; neither is a TurboSHAKE domain. */
    if (d == 0u || d > 0x7Fu)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(ctx, CF_XKCP_TURBOSHAKE_CTX_SIZE, suffix, suffix_len))
        return CRYPTO_ERR_INVALID_ARG;

    cf_scrub(c, CF_XKCP_TURBOSHAKE_CTX_SIZE);
    c->magic = magic;
    c->phase = CF_XKCP_PHASE_ABSORBING;
    c->d = d;
    /* capacity 256 is TurboSHAKE128, 512 is TurboSHAKE256 (RFC 9861 2.1/2.2);
     * both use Keccak-p[1600] with 12 rounds. */
    if (TurboSHAKE_Initialize(&c->inst,
                              (unsigned int)(variant == CF_XKCP_V128 ? 256 : 512)) !=
        0) {
        cf_scrub(c, CF_XKCP_TURBOSHAKE_CTX_SIZE);
        return CRYPTO_ERR_INTERNAL;
    }
    return CRYPTO_OK;
}

static int cf_xkcp_ts_absorb(void *ctx, uint32_t magic, const uint8_t *in,
                             size_t in_len) {
    struct cf_xkcp_ts_ctx *c = (struct cf_xkcp_ts_ctx *)ctx;

    if (c == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (c->magic != magic)
        return CRYPTO_ERR_CONTEXT;
    if (c->phase != CF_XKCP_PHASE_ABSORBING)
        return CRYPTO_ERR_CONTEXT;
    if (cf_check_input(in, in_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(ctx, CF_XKCP_TURBOSHAKE_CTX_SIZE, in, in_len))
        return CRYPTO_ERR_INVALID_ARG;
    if (in_len == 0u)
        return CRYPTO_OK;
    return cf_xkcp_map(TurboSHAKE_Absorb(&c->inst, in, in_len));
}

static int cf_xkcp_ts_finalize(void *ctx, uint32_t magic) {
    struct cf_xkcp_ts_ctx *c = (struct cf_xkcp_ts_ctx *)ctx;
    int rc;

    if (c == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (c->magic != magic)
        return CRYPTO_ERR_CONTEXT;
    if (c->phase != CF_XKCP_PHASE_ABSORBING)
        return CRYPTO_ERR_CONTEXT;
    /* D is absorbed after the message, which is what TurboSHAKE(M, D, L)
     * specifies; upstream folds it into the padding delimiter. */
    rc = cf_xkcp_map(TurboSHAKE_AbsorbDomainSeparationByte(&c->inst, c->d));
    if (rc != CRYPTO_OK)
        return rc;
    c->phase = CF_XKCP_PHASE_FROZEN;
    return CRYPTO_OK;
}

static int cf_xkcp_ts_squeeze(void *ctx, uint32_t magic, int variant,
                              uint8_t *out, size_t out_len) {
    struct cf_xkcp_ts_ctx *c = (struct cf_xkcp_ts_ctx *)ctx;
    int rc;

    if (c == NULL || out == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (c->magic != magic)
        return CRYPTO_ERR_CONTEXT;
    /* OQ-3: nothing requested — no output, no stream advance, no phase
     * change; the context and NULL checks above still apply. */
    if (out_len == 0u)
        return CRYPTO_OK;
    if (cf_spans_overlap(ctx, CF_XKCP_TURBOSHAKE_CTX_SIZE, out, out_len))
        return CRYPTO_ERR_INVALID_ARG;
    if (c->phase == CF_XKCP_PHASE_ABSORBING) {
        rc = cf_xkcp_ts_finalize(ctx, magic);
        if (rc != CRYPTO_OK)
            return rc;
    }
    rc = cf_xkcp_map(TurboSHAKE_Squeeze(&c->inst, out, out_len));
    if (rc != CRYPTO_OK)
        cf_scrub(out, out_len);
    (void)variant;
    return rc;
}

static int cf_xkcp_ts_reset(void *ctx, uint32_t magic, int variant) {
    struct cf_xkcp_ts_ctx *c = (struct cf_xkcp_ts_ctx *)ctx;
    unsigned char d;

    if (c == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (c->magic != magic)
        return CRYPTO_ERR_CONTEXT;
    d = c->d;
    return cf_xkcp_ts_init(ctx, magic, variant, NULL, 0u, &d, 1u);
}

static int cf_xkcp_ts_oneshot(uint8_t *out, size_t out_len, const uint8_t *in,
                              size_t in_len, int variant, unsigned char d) {
    struct cf_xkcp_ts_ctx c;
    int rc;

    if (out == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(in, in_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    /* Same range as the streaming init: RFC 9861 2 restricts D to 0x01..0x7F;
     * upstream absorbs D raw, so 0x80 and above would merge the domain with
     * the first padding bit. */
    if (d == 0u || d > 0x7Fu)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, out_len, in, in_len))
        return CRYPTO_ERR_INVALID_ARG;
    /* OQ-3: a zero-length request is valid and writes nothing, but it must
     * not skip the parameter checks above. */
    if (out_len == 0u)
        return CRYPTO_OK;

    /* The instance is wrapper-owned stack memory rather than the upstream
     * one-shot's own frame: TurboSHAKE() declares its TurboSHAKE_Instance
     * locally and returns without scrubbing it, so going through it would leave
     * the sponge state - derived from the input - in a stack frame nobody owns.
     * The four upstream calls below are the ones that convenience function makes
     * itself, in its order, so the digest is unchanged; only the lifetime of the
     * state differs. */
    cf_scrub(&c, sizeof c);
    rc = cf_xkcp_map(TurboSHAKE_Initialize(
            &c.inst, (unsigned int)(variant == CF_XKCP_V128 ? 256 : 512)));
    if (rc == CRYPTO_OK && in_len != 0u)
        rc = cf_xkcp_map(TurboSHAKE_Absorb(&c.inst, in, in_len));
    if (rc == CRYPTO_OK)
        rc = cf_xkcp_map(TurboSHAKE_AbsorbDomainSeparationByte(&c.inst, d));
    if (rc == CRYPTO_OK)
        rc = cf_xkcp_map(TurboSHAKE_Squeeze(&c.inst, out, out_len));
    cf_scrub(&c, sizeof c);
    if (rc != CRYPTO_OK) {
        cf_scrub(out, out_len);
        return rc;
    }
    return CRYPTO_OK;
}

int cf_xkcp_turboshake128(uint8_t *out, size_t out_len, const uint8_t *in,
                          size_t in_len) {
    return cf_xkcp_ts_oneshot(out, out_len, in, in_len, CF_XKCP_V128,
                              CF_XKCP_TURBOSHAKE_DEFAULT_D);
}

int cf_xkcp_turboshake256(uint8_t *out, size_t out_len, const uint8_t *in,
                          size_t in_len) {
    return cf_xkcp_ts_oneshot(out, out_len, in, in_len, CF_XKCP_V256,
                              CF_XKCP_TURBOSHAKE_DEFAULT_D);
}

int cf_xkcp_turboshake128_d(uint8_t *out, size_t out_len, const uint8_t *in,
                            size_t in_len, uint8_t d) {
    return cf_xkcp_ts_oneshot(out, out_len, in, in_len, CF_XKCP_V128, d);
}

int cf_xkcp_turboshake256_d(uint8_t *out, size_t out_len, const uint8_t *in,
                            size_t in_len, uint8_t d) {
    return cf_xkcp_ts_oneshot(out, out_len, in, in_len, CF_XKCP_V256, d);
}

#define CF_XKCP_DEFINE_TS(ID, MAGIC, VARIANT)                                  \
    int cf_xkcp_##ID##_ctx_init(void *ctx) {                                   \
        return cf_xkcp_ts_init(ctx, MAGIC, VARIANT, NULL, 0u, NULL, 0u);        \
    }                                                                          \
    int cf_xkcp_##ID##_ctx_init_params(void *ctx, const uint8_t *name,          \
                                       size_t name_len, const uint8_t *suffix,  \
                                       size_t suffix_len) {                     \
        return cf_xkcp_ts_init(ctx, MAGIC, VARIANT, name, name_len, suffix,     \
                               suffix_len);                                    \
    }                                                                          \
    int cf_xkcp_##ID##_absorb(void *ctx, const uint8_t *in, size_t in_len) {    \
        return cf_xkcp_ts_absorb(ctx, MAGIC, in, in_len);                       \
    }                                                                          \
    int cf_xkcp_##ID##_finalize(void *ctx) {                                    \
        return cf_xkcp_ts_finalize(ctx, MAGIC);                                 \
    }                                                                          \
    int cf_xkcp_##ID##_squeeze(void *ctx, uint8_t *out, size_t out_len) {       \
        return cf_xkcp_ts_squeeze(ctx, MAGIC, VARIANT, out, out_len);           \
    }                                                                          \
    int cf_xkcp_##ID##_ctx_reset(void *ctx) {                                   \
        return cf_xkcp_ts_reset(ctx, MAGIC, VARIANT);                           \
    }                                                                          \
    void cf_xkcp_##ID##_ctx_clear(void *ctx) {                                  \
        if (ctx != NULL)                                                        \
            cf_scrub(ctx, CF_XKCP_TURBOSHAKE_CTX_SIZE);                        \
    }

CF_XKCP_DEFINE_TS(turboshake128, CF_XKCP_MAGIC_TS128, CF_XKCP_V128)
CF_XKCP_DEFINE_TS(turboshake256, CF_XKCP_MAGIC_TS256, CF_XKCP_V256)

/* ------------------------------------------------------------------ */
/* KangarooTwelve KT128 / KT256 (RFC 9861 3)                            */
/* ------------------------------------------------------------------ */

static int cf_xkcp_kt_init(void *ctx, uint32_t magic, int variant,
                           const uint8_t *name, size_t name_len,
                           const uint8_t *suffix, size_t suffix_len) {
    struct cf_xkcp_kt_ctx *c = (struct cf_xkcp_kt_ctx *)ctx;

    if (c == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (name != NULL || name_len != 0u)
        return CRYPTO_ERR_INVALID_ARG; /* KangarooTwelve has no N */
    if (cf_check_input(suffix, suffix_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (suffix_len > CF_XKCP_KT_CUSTOM_MAX)
        return CRYPTO_ERR_INVALID_ARG; /* buffered in the context */
    if (cf_spans_overlap(ctx, CF_XKCP_KT_CTX_SIZE, suffix, suffix_len))
        return CRYPTO_ERR_INVALID_ARG;

    cf_scrub(c, CF_XKCP_KT_CTX_SIZE);
    c->magic = magic;
    c->phase = CF_XKCP_PHASE_ABSORBING;
    /* outputByteLen 0 is XOF mode. securityLevel 128 gives KT128 (capacity
     * 256, 32-byte chaining values); 256 gives the real KT256 (capacity 512,
     * 64-byte chaining values) -- not KT128 squeezed longer. */
    if (KangarooTwelve_Initialize(
            &c->inst, variant == CF_XKCP_V128 ? 128 : 256, 0u) != 0) {
        cf_scrub(c, CF_XKCP_KT_CTX_SIZE);
        return CRYPTO_ERR_INTERNAL;
    }
    if (cf_xkcp_cache(c->custom, CF_XKCP_KT_CUSTOM_MAX, suffix, suffix_len) !=
        0) {
        cf_scrub(c, CF_XKCP_KT_CTX_SIZE);
        return CRYPTO_ERR_INTERNAL;
    }
    /* The bound above guarantees the cast to uint32_t is exact. */
    c->custom_len = (uint32_t)suffix_len;
    return CRYPTO_OK;
}

static int cf_xkcp_kt_absorb(void *ctx, uint32_t magic, const uint8_t *in,
                             size_t in_len) {
    struct cf_xkcp_kt_ctx *c = (struct cf_xkcp_kt_ctx *)ctx;

    if (c == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (c->magic != magic)
        return CRYPTO_ERR_CONTEXT;
    if (c->phase != CF_XKCP_PHASE_ABSORBING)
        return CRYPTO_ERR_CONTEXT;
    if (cf_check_input(in, in_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(ctx, CF_XKCP_KT_CTX_SIZE, in, in_len))
        return CRYPTO_ERR_INVALID_ARG;
    if (in_len == 0u)
        return CRYPTO_OK;
    return cf_xkcp_map(KangarooTwelve_Update(&c->inst, in, in_len));
}

static int cf_xkcp_kt_finalize(void *ctx, uint32_t magic) {
    struct cf_xkcp_kt_ctx *c = (struct cf_xkcp_kt_ctx *)ctx;
    int rc;

    if (c == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (c->magic != magic)
        return CRYPTO_ERR_CONTEXT;
    if (c->phase != CF_XKCP_PHASE_ABSORBING)
        return CRYPTO_ERR_CONTEXT;
    /* C is appended after M in the padded input, so it is fed from the buffer
     * taken at ctx_init_params(). With the XOF instance a NULL output writes
     * nothing and leaves the instance ready to squeeze. */
    rc = cf_xkcp_map(KangarooTwelve_Final(
        &c->inst, NULL, c->custom_len != 0u ? c->custom : NULL,
        (size_t)c->custom_len));
    if (rc != CRYPTO_OK)
        return rc;
    c->phase = CF_XKCP_PHASE_FROZEN;
    return CRYPTO_OK;
}

static int cf_xkcp_kt_squeeze(void *ctx, uint32_t magic, int variant,
                              uint8_t *out, size_t out_len) {
    struct cf_xkcp_kt_ctx *c = (struct cf_xkcp_kt_ctx *)ctx;
    int rc;

    if (c == NULL || out == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (c->magic != magic)
        return CRYPTO_ERR_CONTEXT;
    /* OQ-3: nothing requested — no output, no stream advance, no phase
     * change; the context and NULL checks above still apply. */
    if (out_len == 0u)
        return CRYPTO_OK;
    if (cf_spans_overlap(ctx, CF_XKCP_KT_CTX_SIZE, out, out_len))
        return CRYPTO_ERR_INVALID_ARG;
    if (c->phase == CF_XKCP_PHASE_ABSORBING) {
        rc = cf_xkcp_kt_finalize(ctx, magic);
        if (rc != CRYPTO_OK)
            return rc;
    }
    rc = cf_xkcp_map(KangarooTwelve_Squeeze(&c->inst, out, out_len));
    if (rc != CRYPTO_OK)
        cf_scrub(out, out_len);
    (void)variant;
    return rc;
}

static int cf_xkcp_kt_reset(void *ctx, uint32_t magic, int variant) {
    struct cf_xkcp_kt_ctx *c = (struct cf_xkcp_kt_ctx *)ctx;
    unsigned char cusbuf[CF_XKCP_KT_CUSTOM_MAX];
    size_t i;

    if (c == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (c->magic != magic)
        return CRYPTO_ERR_CONTEXT;
    /* Same reason as the cSHAKE reset: init() guards against inputs that alias
     * the context, so replay from a copy rather than from c->custom itself. */
    for (i = 0u; i < (size_t)c->custom_len; i++) cusbuf[i] = c->custom[i];
    return cf_xkcp_kt_init(ctx, magic, variant, NULL, 0u,
                           c->custom_len == 0u ? NULL : cusbuf,
                           (size_t)c->custom_len);
}

static int cf_xkcp_kt_oneshot(uint8_t *out, size_t out_len, const uint8_t *in,
                              size_t in_len, int variant, const uint8_t *suffix,
                              size_t suffix_len) {
    KangarooTwelve_Instance inst;
    int rc;

    if (out == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(in, in_len) != 0 ||
        cf_check_input(suffix, suffix_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, out_len, in, in_len) ||
        cf_spans_overlap(out, out_len, suffix, suffix_len))
        return CRYPTO_ERR_INVALID_ARG;
    /* OQ-3: a zero-length request is valid and writes nothing, but it must
     * not skip the parameter checks above. */
    if (out_len == 0u)
        return CRYPTO_OK;
    /* The one-shot path hands C straight to the tree mode, so it is not
     * bounded by the streaming buffer above.
     *
     * The instance is wrapper-owned stack memory rather than the upstream
     * one-shot's own frame, exactly as in cf_xkcp_cshake_oneshot: KangarooTwelve()
     * declares its KangarooTwelve_Instance locally and returns without scrubbing
     * it, which would leave the final node and the chaining values - derived from
     * the input - in a frame nobody owns. The three calls below are the ones that
     * convenience function makes, in its order and with its arguments, so the
     * result is unchanged; only the lifetime of the state differs. */
    cf_scrub(&inst, sizeof inst);
    rc = cf_xkcp_map(KangarooTwelve_Initialize(
        &inst, variant == CF_XKCP_V128 ? 128 : 256, out_len));
    if (rc == CRYPTO_OK && in_len != 0u)
        rc = cf_xkcp_map(KangarooTwelve_Update(&inst, in, in_len));
    if (rc == CRYPTO_OK)
        rc = cf_xkcp_map(KangarooTwelve_Final(&inst, out, suffix, suffix_len));
    cf_scrub(&inst, sizeof inst);
    if (rc != CRYPTO_OK) {
        cf_scrub(out, out_len);
        return CRYPTO_ERR_INTERNAL;
    }
    return CRYPTO_OK;
}

int cf_xkcp_kt128(uint8_t *out, size_t out_len, const uint8_t *in,
                  size_t in_len) {
    return cf_xkcp_kt_oneshot(out, out_len, in, in_len, CF_XKCP_V128, NULL, 0u);
}

int cf_xkcp_kt256(uint8_t *out, size_t out_len, const uint8_t *in,
                  size_t in_len) {
    return cf_xkcp_kt_oneshot(out, out_len, in, in_len, CF_XKCP_V256, NULL, 0u);
}

int cf_xkcp_kt128_params(uint8_t *out, size_t out_len, const uint8_t *in,
                         size_t in_len, const uint8_t *suffix,
                         size_t suffix_len) {
    return cf_xkcp_kt_oneshot(out, out_len, in, in_len, CF_XKCP_V128, suffix,
                              suffix_len);
}

int cf_xkcp_kt256_params(uint8_t *out, size_t out_len, const uint8_t *in,
                         size_t in_len, const uint8_t *suffix,
                         size_t suffix_len) {
    return cf_xkcp_kt_oneshot(out, out_len, in, in_len, CF_XKCP_V256, suffix,
                              suffix_len);
}

#define CF_XKCP_DEFINE_KT(ID, MAGIC, VARIANT)                                  \
    int cf_xkcp_##ID##_ctx_init(void *ctx) {                                   \
        return cf_xkcp_kt_init(ctx, MAGIC, VARIANT, NULL, 0u, NULL, 0u);        \
    }                                                                          \
    int cf_xkcp_##ID##_ctx_init_params(void *ctx, const uint8_t *name,          \
                                       size_t name_len, const uint8_t *suffix,  \
                                       size_t suffix_len) {                     \
        return cf_xkcp_kt_init(ctx, MAGIC, VARIANT, name, name_len, suffix,     \
                               suffix_len);                                    \
    }                                                                          \
    int cf_xkcp_##ID##_absorb(void *ctx, const uint8_t *in, size_t in_len) {    \
        return cf_xkcp_kt_absorb(ctx, MAGIC, in, in_len);                       \
    }                                                                          \
    int cf_xkcp_##ID##_finalize(void *ctx) {                                    \
        return cf_xkcp_kt_finalize(ctx, MAGIC);                                 \
    }                                                                          \
    int cf_xkcp_##ID##_squeeze(void *ctx, uint8_t *out, size_t out_len) {       \
        return cf_xkcp_kt_squeeze(ctx, MAGIC, VARIANT, out, out_len);           \
    }                                                                          \
    int cf_xkcp_##ID##_ctx_reset(void *ctx) {                                   \
        return cf_xkcp_kt_reset(ctx, MAGIC, VARIANT);                           \
    }                                                                          \
    void cf_xkcp_##ID##_ctx_clear(void *ctx) {                                  \
        if (ctx != NULL)                                                        \
            cf_scrub(ctx, CF_XKCP_KT_CTX_SIZE);                                \
    }

CF_XKCP_DEFINE_KT(kt128, CF_XKCP_MAGIC_KT128, CF_XKCP_V128)
CF_XKCP_DEFINE_KT(kt256, CF_XKCP_MAGIC_KT256, CF_XKCP_V256)

/* ------------------------------------------------------------------ */
/* KMAC128 / KMAC256 (SP 800-185 5.4/5.5, 8.4)                          */
/* ------------------------------------------------------------------ */

/* The function name KMAC uses is fixed by the standard. The wrapper accepts it
 * as NULL/0 (the default) or literally "KMAC"; any other N is not KMAC and is
 * rejected rather than silently computed. */
static int cf_xkcp_kmac_name_ok(const uint8_t *name, size_t name_len) {
    static const uint8_t kmac[4] = {0x4B, 0x4D, 0x41, 0x43u}; /* "KMAC" */
    size_t i;
    if (name == NULL && name_len == 0u)
        return 0;
    if (name == NULL || name_len != 4u)
        return -1;
    for (i = 0; i < 4u; i++) {
        if (name[i] != kmac[i])
            return -1;
    }
    return 0;
}

/* Commit the absorb phase at the given tag length. The upstream instance keeps
 * the declared output length only to fold right_encode(L) into the padded
 * input, so it is written here, immediately before the final block, exactly as
 * a one-shot KMAC call would have done at initialize time. With the instance
 * created in XOF mode the final call itself produces no bytes. */
static int cf_xkcp_kmac_commit(KMAC_Instance *km, int variant, size_t tag_len) {
    BitLength bits;

    if (cf_xkcp_to_bits(tag_len, &bits) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    km->outputBitLen = bits;
    return cf_xkcp_map(variant == CF_XKCP_V128 ? KMAC128_Final(km, NULL)
                                               : KMAC256_Final(km, NULL));
}

static int cf_xkcp_kmac_emit(KMAC_Instance *km, int variant, uint8_t *tag,
                             size_t tag_len) {
    BitLength bits;

    if (cf_xkcp_to_bits(tag_len, &bits) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    return cf_xkcp_map(variant == CF_XKCP_V128 ? KMAC128_Squeeze(km, tag, bits)
                                               : KMAC256_Squeeze(km, tag, bits));
}

/* Constant-time comparison of an already committed instance against a tag: the
 * tag is never written, the expected bytes are squeezed through a fixed
 * wrapper-owned block, and every block contributes to one accumulator, so the
 * only thing the timing can depend on is the public tag length. */
static int cf_xkcp_kmac_check(KMAC_Instance *km, int variant,
                              const uint8_t *tag, size_t tag_len,
                              int *verified) {
    uint8_t block[CF_XKCP_KMAC_BLOCK];
    size_t done = 0u;
    uint8_t diff = 0u;

    while (done < tag_len) {
        size_t n = tag_len - done;
        uint32_t eq;
        int rc;
        if (n > (size_t)CF_XKCP_KMAC_BLOCK)
            n = (size_t)CF_XKCP_KMAC_BLOCK;
        rc = cf_xkcp_kmac_emit(km, variant, block, n);
        if (rc != CRYPTO_OK) {
            cf_scrub(block, sizeof block);
            return rc;
        }
        eq = cf_ct_eq(block, tag + done, n);
        diff = (uint8_t)(diff | (uint8_t)(eq ^ 1u));
        done += n;
    }
    cf_scrub(block, sizeof block);
    *verified = (diff == 0u) ? 1 : 0;
    return CRYPTO_OK;
}

static int cf_xkcp_kmac_ctx_init(void *ctx, uint32_t magic, int variant,
                                 size_t min_key_len, const uint8_t *key,
                                 size_t key_len, const uint8_t *nonce,
                                 size_t nonce_len) {
    struct cf_xkcp_kmac_ctx *c = (struct cf_xkcp_kmac_ctx *)ctx;
    BitLength kbits;

    if (c == NULL || key == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (nonce != NULL || nonce_len != 0u)
        return CRYPTO_ERR_INVALID_ARG; /* KMAC is nonceless */
    if (cf_check_bounds(key_len, min_key_len, CF_XKCP_MAX_BYTES) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_xkcp_to_bits(key_len, &kbits) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(ctx, CF_XKCP_KMAC_CTX_SIZE, key, key_len))
        return CRYPTO_ERR_INVALID_ARG;

    cf_scrub(c, CF_XKCP_KMAC_CTX_SIZE);
    c->magic = magic;
    c->phase = CF_XKCP_PHASE_ABSORBING;
    /* XOF mode (outputBitLen 0) so the tag length may still be chosen at
     * ctx_generate(); the customization string is the empty one because
     * crypto_mac_ops.ctx_init has no name/suffix slot. */
    if ((variant == CF_XKCP_V128
             ? KMAC128_Initialize(&c->inst, key, kbits, 0, NULL, 0)
             : KMAC256_Initialize(&c->inst, key, kbits, 0, NULL, 0)) != 0) {
        cf_scrub(c, CF_XKCP_KMAC_CTX_SIZE);
        return CRYPTO_ERR_INTERNAL;
    }
    return CRYPTO_OK;
}

static int cf_xkcp_kmac_ctx_update(void *ctx, uint32_t magic, int variant,
                                   const uint8_t *in, size_t in_len) {
    struct cf_xkcp_kmac_ctx *c = (struct cf_xkcp_kmac_ctx *)ctx;
    BitLength bits;

    if (c == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (c->magic != magic)
        return CRYPTO_ERR_CONTEXT;
    if (c->phase != CF_XKCP_PHASE_ABSORBING)
        return CRYPTO_ERR_CONTEXT;
    if (cf_check_input(in, in_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (in_len > CF_XKCP_MAX_BYTES || cf_xkcp_to_bits(in_len, &bits) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(ctx, CF_XKCP_KMAC_CTX_SIZE, in, in_len))
        return CRYPTO_ERR_INVALID_ARG;
    if (in_len == 0u)
        return CRYPTO_OK;
    return cf_xkcp_map(variant == CF_XKCP_V128
                           ? KMAC128_Update(&c->inst, in, bits)
                           : KMAC256_Update(&c->inst, in, bits));
}

static int cf_xkcp_kmac_ctx_generate(void *ctx, uint32_t magic, int variant,
                                     size_t min_tag_len, uint8_t *tag,
                                     size_t tag_len) {
    struct cf_xkcp_kmac_ctx *c = (struct cf_xkcp_kmac_ctx *)ctx;
    int rc;

    if (c == NULL || tag == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (c->magic != magic)
        return CRYPTO_ERR_CONTEXT;
    if (c->phase != CF_XKCP_PHASE_ABSORBING)
        return CRYPTO_ERR_CONTEXT;
    if (tag_len == 0u)
        return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (cf_check_bounds(tag_len, min_tag_len, CF_XKCP_MAX_BYTES) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(ctx, CF_XKCP_KMAC_CTX_SIZE, tag, tag_len))
        return CRYPTO_ERR_INVALID_ARG;
    rc = cf_xkcp_kmac_commit(&c->inst, variant, tag_len);
    if (rc == CRYPTO_OK)
        rc = cf_xkcp_kmac_emit(&c->inst, variant, tag, tag_len);
    /* The absorb stream is consumed either way: the context is spent and only
     * ctx_clear or a fresh ctx_init may follow. */
    c->phase = (rc == CRYPTO_OK) ? CF_XKCP_PHASE_FROZEN : CF_XKCP_PHASE_NONE;
    if (rc != CRYPTO_OK)
        cf_scrub(tag, tag_len);
    return rc;
}

static int cf_xkcp_kmac_ctx_verify(void *ctx, uint32_t magic, int variant,
                                   size_t min_tag_len, const uint8_t *tag,
                                   size_t tag_len) {
    struct cf_xkcp_kmac_ctx *c = (struct cf_xkcp_kmac_ctx *)ctx;
    int verified = 0;
    int rc;

    if (c == NULL || tag == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (c->magic != magic)
        return CRYPTO_ERR_CONTEXT;
    if (c->phase != CF_XKCP_PHASE_ABSORBING)
        return CRYPTO_ERR_CONTEXT;
    if (tag_len == 0u)
        return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (cf_check_bounds(tag_len, min_tag_len, CF_XKCP_MAX_BYTES) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(ctx, CF_XKCP_KMAC_CTX_SIZE, tag, tag_len))
        return CRYPTO_ERR_INVALID_ARG;
    rc = cf_xkcp_kmac_commit(&c->inst, variant, tag_len);
    if (rc == CRYPTO_OK)
        rc = cf_xkcp_kmac_check(&c->inst, variant, tag, tag_len, &verified);
    c->phase = CF_XKCP_PHASE_NONE;
    if (rc != CRYPTO_OK)
        return rc;
    return verified == 1 ? CRYPTO_OK : CRYPTO_ERR_VERIFY;
}

/* One-shot KMAC on a wrapper-owned instance, so the absorbed key state is
 * scrubbed on every path. verify_mode 0 produces the tag, 1 checks it. */
static int cf_xkcp_kmac_oneshot(int variant, const uint8_t *key, size_t key_len,
                                const uint8_t *msg, size_t msg_len,
                                const uint8_t *suffix, size_t suffix_len,
                                uint8_t *tag, size_t tag_len, int verify_mode) {
    KMAC_Instance km;
    BitLength kbits, mbits, sbits;
    int rc;
    int verified = 0;

    if (cf_xkcp_to_bits(key_len, &kbits) != 0 ||
        cf_xkcp_to_bits(msg_len, &mbits) != 0 ||
        cf_xkcp_to_bits(suffix_len, &sbits) != 0)
        return CRYPTO_ERR_INVALID_ARG;

    cf_scrub(&km, sizeof km);
    rc = variant == CF_XKCP_V128
             ? KMAC128_Initialize(&km, key, kbits, 0, suffix, sbits)
             : KMAC256_Initialize(&km, key, kbits, 0, suffix, sbits);
    if (rc == 0 && msg_len != 0u)
        rc = variant == CF_XKCP_V128 ? KMAC128_Update(&km, msg, mbits)
                                     : KMAC256_Update(&km, msg, mbits);
    if (rc == 0)
        rc = cf_xkcp_kmac_commit(&km, variant, tag_len);
    if (rc == 0) {
        if (verify_mode == 0) {
            rc = cf_xkcp_kmac_emit(&km, variant, tag, tag_len);
        } else {
            rc = cf_xkcp_kmac_check(&km, variant, tag, tag_len, &verified);
        }
    }
    cf_scrub(&km, sizeof km);
    if (rc != CRYPTO_OK) {
        if (verify_mode == 0)
            cf_scrub(tag, tag_len);
        return rc;
    }
    if (verify_mode != 0)
        return verified == 1 ? CRYPTO_OK : CRYPTO_ERR_VERIFY;
    return CRYPTO_OK;
}

static int cf_xkcp_kmac_gen(int variant, size_t min_key_len,
                            uint8_t *tag, size_t tag_len, const uint8_t *key,
                            size_t key_len, const uint8_t *nonce,
                            size_t nonce_len, const uint8_t *name,
                            size_t name_len, const uint8_t *suffix,
                            size_t suffix_len, const uint8_t *msg,
                            size_t msg_len) {
    if (tag == NULL || key == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (nonce != NULL || nonce_len != 0u)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(msg, msg_len) != 0 ||
        cf_check_input(suffix, suffix_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_xkcp_kmac_name_ok(name, name_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (tag_len == 0u)
        return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (cf_check_bounds(key_len, min_key_len, CF_XKCP_MAX_BYTES) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_bounds(tag_len, CF_XKCP_KMAC_TAG_MIN, CF_XKCP_MAX_BYTES) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (msg_len > CF_XKCP_MAX_BYTES || suffix_len > CF_XKCP_MAX_BYTES)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(tag, tag_len, key, key_len) ||
        cf_spans_overlap(tag, tag_len, msg, msg_len) ||
        cf_spans_overlap(tag, tag_len, suffix, suffix_len))
        return CRYPTO_ERR_INVALID_ARG;
    return cf_xkcp_kmac_oneshot(variant, key, key_len, msg, msg_len, suffix,
                                suffix_len, tag, tag_len, 0);
}

static int cf_xkcp_kmac_vfy(int variant, size_t min_key_len,
                            const uint8_t *tag, size_t tag_len,
                            const uint8_t *key, size_t key_len,
                            const uint8_t *nonce, size_t nonce_len,
                            const uint8_t *name, size_t name_len,
                            const uint8_t *suffix, size_t suffix_len,
                            const uint8_t *msg, size_t msg_len) {
    if (tag == NULL || key == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (nonce != NULL || nonce_len != 0u)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(msg, msg_len) != 0 ||
        cf_check_input(suffix, suffix_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_xkcp_kmac_name_ok(name, name_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (tag_len == 0u)
        return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (cf_check_bounds(key_len, min_key_len, CF_XKCP_MAX_BYTES) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_bounds(tag_len, CF_XKCP_KMAC_TAG_MIN, CF_XKCP_MAX_BYTES) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (msg_len > CF_XKCP_MAX_BYTES || suffix_len > CF_XKCP_MAX_BYTES)
        return CRYPTO_ERR_INVALID_ARG;
    /* No output is written, so there is nothing to scrub and no overlap that
     * matters: the tag is read-only for this call. */
    return cf_xkcp_kmac_oneshot(variant, key, key_len, msg, msg_len, suffix,
                                suffix_len, (uint8_t *)tag, tag_len, 1);
}

int cf_xkcp_kmac128_generate(uint8_t *tag, size_t tag_len, const uint8_t *key,
                             size_t key_len, const uint8_t *nonce,
                             size_t nonce_len, const uint8_t *msg,
                             size_t msg_len) {
    return cf_xkcp_kmac_gen(CF_XKCP_V128,
                            CF_XKCP_KMAC128_KEY_MIN, tag, tag_len, key, key_len,
                            nonce, nonce_len, NULL, 0u, NULL, 0u, msg, msg_len);
}

int cf_xkcp_kmac128_verify(const uint8_t *tag, size_t tag_len, const uint8_t *key,
                           size_t key_len, const uint8_t *nonce,
                           size_t nonce_len, const uint8_t *msg,
                           size_t msg_len) {
    return cf_xkcp_kmac_vfy(CF_XKCP_V128,
                            CF_XKCP_KMAC128_KEY_MIN, tag, tag_len, key, key_len,
                            nonce, nonce_len, NULL, 0u, NULL, 0u, msg, msg_len);
}

int cf_xkcp_kmac128_generate_ext(uint8_t *tag, size_t tag_len,
                                 const uint8_t *key, size_t key_len,
                                 const uint8_t *nonce, size_t nonce_len,
                                 const uint8_t *name, size_t name_len,
                                 const uint8_t *suffix, size_t suffix_len,
                                 const uint8_t *msg, size_t msg_len) {
    return cf_xkcp_kmac_gen(CF_XKCP_V128,
                            CF_XKCP_KMAC128_KEY_MIN, tag, tag_len, key, key_len,
                            nonce, nonce_len, name, name_len, suffix,
                            suffix_len, msg, msg_len);
}

int cf_xkcp_kmac128_verify_ext(const uint8_t *tag, size_t tag_len,
                               const uint8_t *key, size_t key_len,
                               const uint8_t *nonce, size_t nonce_len,
                               const uint8_t *name, size_t name_len,
                               const uint8_t *suffix, size_t suffix_len,
                               const uint8_t *msg, size_t msg_len) {
    return cf_xkcp_kmac_vfy(CF_XKCP_V128,
                            CF_XKCP_KMAC128_KEY_MIN, tag, tag_len, key, key_len,
                            nonce, nonce_len, name, name_len, suffix,
                            suffix_len, msg, msg_len);
}

int cf_xkcp_kmac256_generate(uint8_t *tag, size_t tag_len, const uint8_t *key,
                             size_t key_len, const uint8_t *nonce,
                             size_t nonce_len, const uint8_t *msg,
                             size_t msg_len) {
    return cf_xkcp_kmac_gen(CF_XKCP_V256,
                            CF_XKCP_KMAC256_KEY_MIN, tag, tag_len, key, key_len,
                            nonce, nonce_len, NULL, 0u, NULL, 0u, msg, msg_len);
}

int cf_xkcp_kmac256_verify(const uint8_t *tag, size_t tag_len, const uint8_t *key,
                           size_t key_len, const uint8_t *nonce,
                           size_t nonce_len, const uint8_t *msg,
                           size_t msg_len) {
    return cf_xkcp_kmac_vfy(CF_XKCP_V256,
                            CF_XKCP_KMAC256_KEY_MIN, tag, tag_len, key, key_len,
                            nonce, nonce_len, NULL, 0u, NULL, 0u, msg, msg_len);
}

int cf_xkcp_kmac256_generate_ext(uint8_t *tag, size_t tag_len,
                                 const uint8_t *key, size_t key_len,
                                 const uint8_t *nonce, size_t nonce_len,
                                 const uint8_t *name, size_t name_len,
                                 const uint8_t *suffix, size_t suffix_len,
                                 const uint8_t *msg, size_t msg_len) {
    return cf_xkcp_kmac_gen(CF_XKCP_V256,
                            CF_XKCP_KMAC256_KEY_MIN, tag, tag_len, key, key_len,
                            nonce, nonce_len, name, name_len, suffix,
                            suffix_len, msg, msg_len);
}

int cf_xkcp_kmac256_verify_ext(const uint8_t *tag, size_t tag_len,
                               const uint8_t *key, size_t key_len,
                               const uint8_t *nonce, size_t nonce_len,
                               const uint8_t *name, size_t name_len,
                               const uint8_t *suffix, size_t suffix_len,
                               const uint8_t *msg, size_t msg_len) {
    return cf_xkcp_kmac_vfy(CF_XKCP_V256,
                            CF_XKCP_KMAC256_KEY_MIN, tag, tag_len, key, key_len,
                            nonce, nonce_len, name, name_len, suffix,
                            suffix_len, msg, msg_len);
}

#define CF_XKCP_DEFINE_KMAC(ID, MAGIC, VARIANT, MINKEY)                         \
    int cf_xkcp_##ID##_ctx_init(void *ctx, const uint8_t *key, size_t key_len,  \
                                const uint8_t *nonce, size_t nonce_len) {       \
        return cf_xkcp_kmac_ctx_init(ctx, MAGIC, VARIANT, MINKEY, key, key_len, \
                                     nonce, nonce_len);                        \
    }                                                                          \
    int cf_xkcp_##ID##_ctx_update(void *ctx, const uint8_t *in, size_t in_len) {\
        return cf_xkcp_kmac_ctx_update(ctx, MAGIC, VARIANT, in, in_len);        \
    }                                                                          \
    int cf_xkcp_##ID##_ctx_generate(void *ctx, uint8_t *tag, size_t tag_len) {  \
        return cf_xkcp_kmac_ctx_generate(ctx, MAGIC, VARIANT,                   \
                                        CF_XKCP_KMAC_TAG_MIN, tag, tag_len);   \
    }                                                                          \
    int cf_xkcp_##ID##_ctx_verify(void *ctx, const uint8_t *tag, size_t tag_len) {\
        return cf_xkcp_kmac_ctx_verify(ctx, MAGIC, VARIANT,                     \
                                      CF_XKCP_KMAC_TAG_MIN, tag, tag_len);     \
    }                                                                          \
    void cf_xkcp_##ID##_ctx_clear(void *ctx) {                                  \
        if (ctx != NULL)                                                        \
            cf_scrub(ctx, CF_XKCP_KMAC_CTX_SIZE);                              \
    }

CF_XKCP_DEFINE_KMAC(kmac128, CF_XKCP_MAGIC_KMAC128, CF_XKCP_V128,
                    CF_XKCP_KMAC128_KEY_MIN)
CF_XKCP_DEFINE_KMAC(kmac256, CF_XKCP_MAGIC_KMAC256, CF_XKCP_V256,
                    CF_XKCP_KMAC256_KEY_MIN)

/* ------------------------------------------------------------------ */
/* The imported permutation (no registry entry points here)            */
/* ------------------------------------------------------------------ */

void cf_xkcp_keccakp1600_permute_12rounds(uint8_t state[200]) {
    KeccakP1600_state s;
    size_t i;
    for (i = 0; i < 200u; i++)
        s.A[i] = state[i];
    KeccakP1600_Permute_12rounds(&s);
    for (i = 0; i < 200u; i++)
        state[i] = s.A[i];
    cf_scrub(&s, sizeof s);
}

void cf_xkcp_keccakp1600_permute_24rounds(uint8_t state[200]) {
    KeccakP1600_state s;
    size_t i;
    for (i = 0; i < 200u; i++)
        s.A[i] = state[i];
    KeccakP1600_Permute_24rounds(&s);
    for (i = 0; i < 200u; i++)
        state[i] = s.A[i];
    cf_scrub(&s, sizeof s);
}
