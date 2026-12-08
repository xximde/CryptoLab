/*
 * cf_crc.c -- Foundation checksum family: CRC-32, CRC-32C, CRC-64/XZ (owner
 * decisions RD-7, RD-8). Own C17 code; the only upstream contribution is the
 * *values* of the frozen tables, which are compile-time constants here, so this
 * module needs no initialization, allocates nothing, holds no mutable global
 * state and links no imported object.
 *
 * The update loop is the reflected table-driven form of the catalogue
 * definitions (refin = refout = 1):
 *
 *   register = (register >> 8) ^ table[(register ^ byte) & 0xFF]
 *
 * with init and final xor both all-ones for the register width of the
 * algorithm. CRC-64/XZ runs that recurrence four bytes at a time over the four
 * slices of its table, which is algebraically the byte loop. The streaming
 * state stores the value *after* the final xor, the way the XZ public
 * lzma_crc64() parameter does, so a context split at any boundary reproduces
 * the one-shot result without a fold at digest time.
 */
#include <stdint.h>

#include "cf_crc.h"
#include "cf_util.h"
#include "crypto.h"

#include "cf_crc32_table.h"
#include "cf_crc32c_table.h"
#include "cf_crc64_xz_table.h"

/* Context tags. A wrong tag means the buffer was never initialised by this
 * wrapper, belongs to another variant, or was overwritten. */
#define CF_CRC_MAGIC 0x43464352u /* "CRCR" */
#define CF_CRC_V32 1u
#define CF_CRC_V32C 2u
#define CF_CRC_V64XZ 3u
#define CF_CRC_F_FINALIZED 0x1u

struct cf_crc32_ctx {
    uint32_t magic;
    uint32_t flags;
    uint32_t crc;
};

struct cf_crc32c_ctx {
    uint32_t magic;
    uint32_t flags;
    uint32_t crc;
};

/* The 64-bit register needs 8-byte alignment, which is why this context costs
 * the same 16 bytes as the others only by packing magic and flags into the
 * first word pair. */
struct cf_crc64_xz_ctx {
    uint32_t magic;
    uint32_t flags;
    uint64_t crc;
};

_Static_assert(sizeof(cf_crc32_tab) / sizeof(cf_crc32_tab[0]) == 256u,
               "cf_crc32_table.h must hold exactly 256 values");
_Static_assert(sizeof(cf_crc32c_tab) / sizeof(cf_crc32c_tab[0]) == 256u,
               "cf_crc32c_table.h must hold exactly 256 values");
_Static_assert(sizeof(cf_crc64_xz_tab) / sizeof(cf_crc64_xz_tab[0]) == 4u,
               "cf_crc64_xz_table.h must hold four slices");
_Static_assert(sizeof(cf_crc64_xz_tab[0]) / sizeof(cf_crc64_xz_tab[0][0]) ==
                   256u,
               "each CRC-64/XZ slice must hold exactly 256 values");
_Static_assert(sizeof(struct cf_crc32_ctx) <= CF_CRC32_CTX_SIZE,
               "CF_CRC32_CTX_SIZE too small for struct cf_crc32_ctx");
_Static_assert(_Alignof(struct cf_crc32_ctx) <= CF_CRC32_CTX_ALIGN,
               "CF_CRC32_CTX_ALIGN too small for struct cf_crc32_ctx");
_Static_assert(sizeof(struct cf_crc32c_ctx) <= CF_CRC32C_CTX_SIZE,
               "CF_CRC32C_CTX_SIZE too small for struct cf_crc32c_ctx");
_Static_assert(_Alignof(struct cf_crc32c_ctx) <= CF_CRC32C_CTX_ALIGN,
               "CF_CRC32C_CTX_ALIGN too small for struct cf_crc32c_ctx");
_Static_assert(sizeof(struct cf_crc64_xz_ctx) <= CF_CRC64_XZ_CTX_SIZE,
               "CF_CRC64_XZ_CTX_SIZE too small for struct cf_crc64_xz_ctx");
_Static_assert(_Alignof(struct cf_crc64_xz_ctx) <= CF_CRC64_XZ_CTX_ALIGN,
               "CF_CRC64_XZ_CTX_ALIGN too small for struct cf_crc64_xz_ctx");

/* ------------------------------------------------------------------ */
/* shared core                                                         */
/* ------------------------------------------------------------------ */

static uint32_t cf_crc32_reflected(uint32_t reg, const uint8_t *m, size_t n,
                                   const uint32_t *tab) {
    while (n != 0u) {
        reg = (reg >> 8) ^ tab[(reg ^ *m++) & 0xFFu];
        --n;
    }
    return reg;
}

/* Fixed-output descriptors: too small is a buffer that cannot hold the
 * checksum, too large is a request this algorithm does not define. */
static int cf_crc_check_out(const uint8_t *out, size_t out_len, size_t need,
                            const uint8_t *in, size_t in_len) {
    if (out == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(in, in_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    if (out_len == 0u) return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (out_len < need) return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (out_len > need) return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, need, in, in_len)) return CRYPTO_ERR_INVALID_ARG;
    return CRYPTO_OK;
}

static int cf_crc_check_ctx(const void *ctx, size_t align, uint32_t want) {
    const uint32_t *head;
    if (ctx == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (((uintptr_t)ctx % align) != 0u)
        return CRYPTO_ERR_INVALID_ARG; /* register would be misaligned */
    head = (const uint32_t *)ctx;
    if (head[0] != want) return CRYPTO_ERR_CONTEXT;
    return CRYPTO_OK;
}

/* ------------------------------------------------------------------ */
/* crc32                                                               */
/* ------------------------------------------------------------------ */

int cf_crc32_checksum(uint8_t *out, size_t out_len, const uint8_t *in,
                      size_t in_len) {
    int rc = cf_crc_check_out(out, out_len, CF_CRC32_OUT_SIZE, in, in_len);
    if (rc != CRYPTO_OK) return rc;
    cf_store32_le(out, cf_crc32_reflected(0xFFFFFFFFu, in, in_len,
                                          cf_crc32_tab) ^
                          0xFFFFFFFFu);
    return CRYPTO_OK;
}

int cf_crc32_ctx_init(void *ctx) {
    struct cf_crc32_ctx *c;
    if (ctx == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (((uintptr_t)ctx % CF_CRC32_CTX_ALIGN) != 0u)
        return CRYPTO_ERR_INVALID_ARG;
    cf_scrub(ctx, CF_CRC32_CTX_SIZE); /* burn any previous session */
    c = (struct cf_crc32_ctx *)ctx;
    c->magic = CF_CRC_MAGIC + CF_CRC_V32;
    c->crc = 0u; /* the checksum of the empty message */
    return CRYPTO_OK;
}

int cf_crc32_ctx_update(void *ctx, const uint8_t *in, size_t in_len) {
    struct cf_crc32_ctx *c;
    int rc = cf_crc_check_ctx(ctx, CF_CRC32_CTX_ALIGN,
                              CF_CRC_MAGIC + CF_CRC_V32);
    if (rc != CRYPTO_OK) return rc;
    if (cf_check_input(in, in_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(in, in_len, (const uint8_t *)ctx, CF_CRC32_CTX_SIZE)) return CRYPTO_ERR_INVALID_ARG;
    c = (struct cf_crc32_ctx *)ctx;
    if (c->flags != 0u) return CRYPTO_ERR_CONTEXT; /* finalized: no more input */
    if (in_len == 0u) return CRYPTO_OK;
    c->crc = cf_crc32_reflected(~c->crc, in, in_len, cf_crc32_tab) ^
             0xFFFFFFFFu;
    return CRYPTO_OK;
}

int cf_crc32_ctx_finalize(void *ctx, uint8_t *out, size_t out_len) {
    struct cf_crc32_ctx *c;
    int rc = cf_crc_check_ctx(ctx, CF_CRC32_CTX_ALIGN,
                              CF_CRC_MAGIC + CF_CRC_V32);
    if (rc != CRYPTO_OK) return rc;
    c = (struct cf_crc32_ctx *)ctx;
    if (out == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (out_len < CF_CRC32_OUT_SIZE) return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (out_len > CF_CRC32_OUT_SIZE) return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, CF_CRC32_OUT_SIZE, (const uint8_t *)ctx,
                         CF_CRC32_CTX_SIZE))
        return CRYPTO_ERR_INVALID_ARG;
    if (c->flags != 0u) return CRYPTO_ERR_CONTEXT; /* double finalize */
    cf_store32_le(out, c->crc);
    c->flags = CF_CRC_F_FINALIZED;
    return CRYPTO_OK;
}

void cf_crc32_ctx_clear(void *ctx) {
    if (ctx == NULL) return;
    cf_scrub(ctx, CF_CRC32_CTX_SIZE);
}

/* ------------------------------------------------------------------ */
/* crc32c                                                              */
/* ------------------------------------------------------------------ */

int cf_crc32c_checksum(uint8_t *out, size_t out_len, const uint8_t *in,
                       size_t in_len) {
    int rc = cf_crc_check_out(out, out_len, CF_CRC32C_OUT_SIZE, in, in_len);
    if (rc != CRYPTO_OK) return rc;
    cf_store32_le(out, cf_crc32_reflected(0xFFFFFFFFu, in, in_len,
                                          cf_crc32c_tab) ^
                          0xFFFFFFFFu);
    return CRYPTO_OK;
}

int cf_crc32c_ctx_init(void *ctx) {
    struct cf_crc32c_ctx *c;
    if (ctx == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (((uintptr_t)ctx % CF_CRC32C_CTX_ALIGN) != 0u)
        return CRYPTO_ERR_INVALID_ARG;
    cf_scrub(ctx, CF_CRC32C_CTX_SIZE);
    c = (struct cf_crc32c_ctx *)ctx;
    c->magic = CF_CRC_MAGIC + CF_CRC_V32C;
    c->crc = 0u;
    return CRYPTO_OK;
}

int cf_crc32c_ctx_update(void *ctx, const uint8_t *in, size_t in_len) {
    struct cf_crc32c_ctx *c;
    int rc = cf_crc_check_ctx(ctx, CF_CRC32C_CTX_ALIGN,
                              CF_CRC_MAGIC + CF_CRC_V32C);
    if (rc != CRYPTO_OK) return rc;
    if (cf_check_input(in, in_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(in, in_len, (const uint8_t *)ctx, CF_CRC32C_CTX_SIZE)) return CRYPTO_ERR_INVALID_ARG;
    c = (struct cf_crc32c_ctx *)ctx;
    if (c->flags != 0u) return CRYPTO_ERR_CONTEXT;
    if (in_len == 0u) return CRYPTO_OK;
    c->crc = cf_crc32_reflected(~c->crc, in, in_len, cf_crc32c_tab) ^
             0xFFFFFFFFu;
    return CRYPTO_OK;
}

int cf_crc32c_ctx_finalize(void *ctx, uint8_t *out, size_t out_len) {
    struct cf_crc32c_ctx *c;
    int rc = cf_crc_check_ctx(ctx, CF_CRC32C_CTX_ALIGN,
                              CF_CRC_MAGIC + CF_CRC_V32C);
    if (rc != CRYPTO_OK) return rc;
    c = (struct cf_crc32c_ctx *)ctx;
    if (out == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (out_len < CF_CRC32C_OUT_SIZE) return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (out_len > CF_CRC32C_OUT_SIZE) return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, CF_CRC32C_OUT_SIZE, (const uint8_t *)ctx,
                         CF_CRC32C_CTX_SIZE))
        return CRYPTO_ERR_INVALID_ARG;
    if (c->flags != 0u) return CRYPTO_ERR_CONTEXT;
    cf_store32_le(out, c->crc);
    c->flags = CF_CRC_F_FINALIZED;
    return CRYPTO_OK;
}

void cf_crc32c_ctx_clear(void *ctx) {
    if (ctx == NULL) return;
    cf_scrub(ctx, CF_CRC32C_CTX_SIZE);
}

/* ------------------------------------------------------------------ */
/* crc64-xz                                                            */
/* ------------------------------------------------------------------ */

/* Slice-by-4 over the four 256-entry slices, which is the layout XZ writes
 * crc64_table_le.h in. cf_load32_le() copies the bytes, so the caller's buffer
 * needs no alignment, and the byte loop below is the same table at slice 0. */
static uint64_t cf_crc64_slice4(uint64_t crc, const uint8_t *m, size_t n) {
    while (n >= 4u) {
        uint32_t tmp = (uint32_t)crc ^ cf_load32_le(m);
        crc = cf_crc64_xz_tab[3][tmp & 0xFFu] ^
              cf_crc64_xz_tab[2][(tmp >> 8) & 0xFFu] ^
              cf_crc64_xz_tab[1][(tmp >> 16) & 0xFFu] ^
              cf_crc64_xz_tab[0][tmp >> 24] ^ (crc >> 32);
        m += 4u;
        n -= 4u;
    }
    while (n != 0u) {
        crc = cf_crc64_xz_tab[0][*m++ ^ (uint8_t)crc] ^ (crc >> 8);
        --n;
    }
    return crc;
}

int cf_crc64_xz_checksum(uint8_t *out, size_t out_len, const uint8_t *in,
                         size_t in_len) {
    int rc = cf_crc_check_out(out, out_len, CF_CRC64_XZ_OUT_SIZE, in, in_len);
    if (rc != CRYPTO_OK) return rc;
    cf_store64_le(out, cf_crc64_slice4(UINT64_MAX, in, in_len) ^ UINT64_MAX);
    return CRYPTO_OK;
}

int cf_crc64_xz_ctx_init(void *ctx) {
    struct cf_crc64_xz_ctx *c;
    if (ctx == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (((uintptr_t)ctx % CF_CRC64_XZ_CTX_ALIGN) != 0u)
        return CRYPTO_ERR_INVALID_ARG;
    cf_scrub(ctx, CF_CRC64_XZ_CTX_SIZE);
    c = (struct cf_crc64_xz_ctx *)ctx;
    c->magic = CF_CRC_MAGIC + CF_CRC_V64XZ;
    c->crc = 0u;
    return CRYPTO_OK;
}

int cf_crc64_xz_ctx_update(void *ctx, const uint8_t *in, size_t in_len) {
    struct cf_crc64_xz_ctx *c;
    int rc = cf_crc_check_ctx(ctx, CF_CRC64_XZ_CTX_ALIGN,
                              CF_CRC_MAGIC + CF_CRC_V64XZ);
    if (rc != CRYPTO_OK) return rc;
    if (cf_check_input(in, in_len) != 0) return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(in, in_len, (const uint8_t *)ctx, CF_CRC64_XZ_CTX_SIZE)) return CRYPTO_ERR_INVALID_ARG;
    c = (struct cf_crc64_xz_ctx *)ctx;
    if (c->flags != 0u) return CRYPTO_ERR_CONTEXT;
    if (in_len == 0u) return CRYPTO_OK;
    c->crc = cf_crc64_slice4(~c->crc, in, in_len) ^ UINT64_MAX;
    return CRYPTO_OK;
}

int cf_crc64_xz_ctx_finalize(void *ctx, uint8_t *out, size_t out_len) {
    struct cf_crc64_xz_ctx *c;
    int rc = cf_crc_check_ctx(ctx, CF_CRC64_XZ_CTX_ALIGN,
                              CF_CRC_MAGIC + CF_CRC_V64XZ);
    if (rc != CRYPTO_OK) return rc;
    c = (struct cf_crc64_xz_ctx *)ctx;
    if (out == NULL) return CRYPTO_ERR_INVALID_ARG;
    if (out_len < CF_CRC64_XZ_OUT_SIZE) return CRYPTO_ERR_OUTPUT_TOO_SMALL;
    if (out_len > CF_CRC64_XZ_OUT_SIZE) return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, CF_CRC64_XZ_OUT_SIZE, (const uint8_t *)ctx,
                         CF_CRC64_XZ_CTX_SIZE))
        return CRYPTO_ERR_INVALID_ARG;
    if (c->flags != 0u) return CRYPTO_ERR_CONTEXT;
    cf_store64_le(out, c->crc);
    c->flags = CF_CRC_F_FINALIZED;
    return CRYPTO_OK;
}

void cf_crc64_xz_ctx_clear(void *ctx) {
    if (ctx == NULL) return;
    cf_scrub(ctx, CF_CRC64_XZ_CTX_SIZE);
}
