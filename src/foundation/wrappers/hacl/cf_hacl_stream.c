/*
 * Foundation wrapper: HACL* ChaCha20 (own code, group B).
 *
 * Scope: the one-shot and streaming ChaCha20 surface declared in cf_hacl.h.
 * Poly1305 and ChaCha20-Poly1305 are in cf_hacl_aead.c, the hash/MAC/KDF half
 * of the component in cf_hacl_hash.c / cf_hacl_mac.c / cf_hacl_kdf.c.
 * XChaCha20 and XChaCha20-Poly1305 are deliberately absent: cf_hacl.h declares
 * no extended-nonce entry point, and the owner decision on that variant is
 * still open.
 *
 * Discipline (as in the sibling Foundation wrappers): every pointer, length and
 * context field is validated before the kernel is entered, no byte is written
 * to an output before the last check passed, and secret state -- the key
 * material in a caller-owned context, the scratch keystream block -- is scrubbed
 * on every exit path. Nothing is allocated, no global or TLS state is kept, no
 * I/O happens, and the result depends only on the arguments.
 *
 * The single kernel used here, Hacl_Chacha20_chacha20_encrypt, is stack-only in
 * the imported source (uint32_t ctx[16] plus a local block copy): it contains no
 * KRML_CHECK_SIZE, no allocation and no KRML_HOST_EXIT site, and the block-space
 * bounds below keep its 32-bit counter from wrapping, so no upstream fail-stop
 * or silent re-keying path is reachable from this file.
 *
 * cf_hacl_namespace.h must precede cf_hacl_kernels.h: it renames the Hacl_*
 * declarations to the cf_Hacl_* link names the imported objects export (D-7).
 */
#include "cf_hacl.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "crypto.h"
#include "cf_util.h"
#include "cf_hacl_namespace.h"
#include "cf_hacl_kernels.h"

/* Cast a caller input pointer to the kernel's non-const spelling; the kernel
 * never writes through its text argument unless the caller aliased it with
 * out, which is the documented in-place case. */
#define CF_IN(p) ((uint8_t *)(void *)(p))

#define CF_CC20_KEY_LEN     CF_HACL_CHACHA20_KEY_LEN
#define CF_CC20_NONCE_LEN   CF_HACL_CHACHA20_NONCE_LEN
#define CF_CC20_BLOCK       ((uint64_t)64)
#define CF_CC20_BLOCK_BYTES ((size_t)64)

/* Byte space of one ChaCha20 keystream: CF_HACL_CHACHA20_BLOCKS blocks of
 * CF_CC20_BLOCK bytes, i.e. 2^38 bytes for a 32-bit block counter. */
#define CF_CC20_MAX_BYTES ((uint64_t)CF_HACL_CHACHA20_BLOCKS * CF_CC20_BLOCK)

_Static_assert(CF_CC20_BLOCK == CF_CC20_BLOCK_BYTES, "block size spelling");
_Static_assert(sizeof(cf_hacl_chacha20_ctx) == 64u, "chacha20 context size is a public contract");
_Static_assert(_Alignof(cf_hacl_chacha20_ctx) == 8u, "chacha20 context alignment");
_Static_assert(offsetof(cf_hacl_chacha20_ctx, magic) == 0u, "magic at offset 0");
_Static_assert(offsetof(cf_hacl_chacha20_ctx, blocks) == 8u, "blocks at offset 8");
_Static_assert(offsetof(cf_hacl_chacha20_ctx, key) == 16u, "key at offset 16");
_Static_assert(offsetof(cf_hacl_chacha20_ctx, nonce) == 48u, "nonce at offset 48");
_Static_assert(offsetof(cf_hacl_chacha20_ctx, pad_) == 60u, "pad_ at offset 60");
_Static_assert(sizeof(((cf_hacl_chacha20_ctx *)0)->key) == CF_CC20_KEY_LEN, "key field width");
_Static_assert(sizeof(((cf_hacl_chacha20_ctx *)0)->nonce) == CF_CC20_NONCE_LEN, "nonce field width");
_Static_assert(CF_CC20_MAX_BYTES == (uint64_t)1ULL << 38, "block space is 2^38 bytes");

/* ------------------------------------------------------------------------ */
/* Context state                                                             */
/* ------------------------------------------------------------------------ */

/* The context is caller-owned (D-13) and holds no pointer, so a memcpy clone
 * of a live context keeps working (CRYPTO_CAP_CLONE) and the struct needs no
 * internal buffer. The four reserved bytes at the end are what makes a
 * resumable stream possible without a keystream buffer: pad_[0] is the number
 * of bytes already consumed inside block `blocks` (0..63), pad_[1..3] stay
 * zero. `blocks` is thus the index of the block the NEXT byte comes from,
 * counted from the start of the keystream (the init counter plus every full
 * block consumed), and the byte position of the stream is
 *
 *     pos = blocks * 64 + pad_[0]
 *
 * which is the quantity the block-space bound is applied to. The comment on
 * cf_hacl_chacha20_ctx in cf_hacl.h says "a partial block always ends a
 * call": that is true of the kernel call this wrapper makes, not of the
 * caller's chunking -- a caller may stop mid-block -- so the intra-block
 * offset has to be remembered somewhere. The layout assertions above pin the
 * field assumption against the header. */
static uint64_t cf_cc20_pos(const cf_hacl_chacha20_ctx *c)
{
    /* cf_cc20_ctx_state() admits blocks <= 2^32 and pad_[0] < 64, so the
     * product is at most 2^38 + 63 and cannot overflow a uint64_t. */
    return c->blocks * CF_CC20_BLOCK + (uint64_t)c->pad_[0];
}

/* Advance the context by n bytes (n <= 64, never across more than one block
 * boundary); only called with the block-space bound already checked. */
static void cf_cc20_advance(cf_hacl_chacha20_ctx *c, uint64_t n)
{
    uint64_t off = (uint64_t)c->pad_[0] + n;

    c->blocks += off / CF_CC20_BLOCK;
    c->pad_[0] = (uint8_t)(off % CF_CC20_BLOCK);
}

/* A use-before-init, a clear-then-reuse, a context written past the pad_ field
 * or one whose counter is not a block index at all is a context error: nothing
 * is read from the key material and no kernel call happens. blocks == 2^32 is
 * NOT a context error -- that is the legitimate state of a context that has
 * consumed the whole block space, and the next call reports it as an argument
 * error because the stream cannot continue. */
static int cf_cc20_ctx_state(const cf_hacl_chacha20_ctx *c)
{
    if (c->magic != CF_HACL_CC20_MAGIC)
        return CRYPTO_ERR_CONTEXT;
    if (c->pad_[0] >= CF_CC20_BLOCK)
        return CRYPTO_ERR_CONTEXT;
    if (c->pad_[1] != 0u || c->pad_[2] != 0u || c->pad_[3] != 0u)
        return CRYPTO_ERR_CONTEXT;
    if (c->blocks > CF_HACL_CHACHA20_BLOCKS)
        return CRYPTO_ERR_CONTEXT;
    return CRYPTO_OK;
}

/* ------------------------------------------------------------------------ */
/* Shared validation                                                         */
/* ------------------------------------------------------------------------ */

/* Zero the buffer the library owns: a context being cleared or a scratch block
 * being retired. Refusals never go through here, because a refusal that happens
 * before the kernel has run has produced nothing and must leave the caller's
 * output exactly as it was (include/crypto.h, "Nothing is written"). */
static void cf_zeroize(void *p, size_t n)
{
    if (p != NULL && n != 0)
        cf_scrub(p, n);
}

static int cf_cc20_args(const uint8_t *key, const uint8_t *nonce,
                        const uint8_t *in, const uint8_t *out, size_t in_len)
{
    if (key == NULL || nonce == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_check_input(in, in_len) != 0 || in_len > CF_HACL_MAX_LEN)
        return CRYPTO_ERR_INVALID_ARG;
    if (in_len != 0 && out == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    /* out == in is the documented in-place case and is safe: the kernel loads
     * a whole block into a local before it xors and stores, and the trailing
     * partial block is copied out through a local buffer too. Anything less
     * than a perfect overlap would read bytes it has already overwritten. */
    if (out != in && cf_spans_overlap(out, in_len, in, in_len) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    /* The key and nonce are read to build every keystream block, so they are
     * still live while the output is being written. Overlapping them with out
     * would key the later blocks with bytes this call produced. In the
     * streaming case these are pointers into the caller-owned context, so the
     * same two tests cover the key material there. */
    if (cf_spans_overlap(out, in_len, key, CF_CC20_KEY_LEN) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (cf_spans_overlap(out, in_len, nonce, CF_CC20_NONCE_LEN) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    return CRYPTO_OK;
}

/* Blocks a call starting at block index `first` and carrying in_len bytes
 * touches: ceil(in_len / 64), plus the index of the first block itself.
 * in_len is already bounded by CF_HACL_MAX_LEN here, so `used` is at most
 * 2^26 + 1 and the subtraction below cannot underflow.
 *
 * The bound is what keeps the kernel's 32-bit counter honest:
 * chacha20_core() does k[12] += ctr_u32 on the *block index*, so a request
 * that runs past block 2^32-1 would wrap silently and reuse keystream blocks
 * from the start of the stream instead of failing. Rejecting it here is the
 * only place in this component where that can be noticed. */
static int cf_cc20_first_block(uint64_t first, size_t in_len, uint32_t *ctr32)
{
    uint64_t used = ((uint64_t)in_len + CF_CC20_BLOCK - 1u) / CF_CC20_BLOCK;

    if (first >= CF_HACL_CHACHA20_BLOCKS)
        return 1;
    if (used > CF_HACL_CHACHA20_BLOCKS - first)
        return 1;
    *ctr32 = (uint32_t)first;
    return 0;
}

/* ------------------------------------------------------------------------ */
/* One-shot                                                                  */
/* ------------------------------------------------------------------------ */

int cf_hacl_chacha20_xor(uint8_t *out, const uint8_t *in, size_t in_len,
                         const uint8_t *key, const uint8_t *nonce,
                         uint64_t counter)
{
    uint32_t n32, ctr32;
    int rc;

    rc = cf_cc20_args(key, nonce, in, out, in_len);
    if (rc != CRYPTO_OK)
        return rc;
    if (cf_cc20_first_block(counter, in_len, &ctr32) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (in_len == 0)
        return CRYPTO_OK;
    if (cf_size_to_u32(in_len, &n32) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    Hacl_Chacha20_chacha20_encrypt(n32, out, CF_IN(in), CF_IN(key),
                                   CF_IN(nonce), ctr32);
    return CRYPTO_OK;
}

/* ------------------------------------------------------------------------ */
/* Streaming                                                                 */
/* ------------------------------------------------------------------------ */

int cf_hacl_chacha20_ctx_init(void *ctx, const uint8_t *key,
                              const uint8_t *nonce, uint64_t counter)
{
    cf_hacl_chacha20_ctx *c = (cf_hacl_chacha20_ctx *)ctx;

    if (c == NULL || key == NULL || nonce == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    /* The context is scrubbed before the key material is copied in, so a
     * context that overlaps the caller's key or nonce would have those bytes
     * zeroed before the copy read them. */
    if (cf_spans_overlap(c, sizeof *c, key, CF_CC20_KEY_LEN) != 0 ||
        cf_spans_overlap(c, sizeof *c, nonce, CF_CC20_NONCE_LEN) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    /* The counter is a 32-bit block index in the kernel; a larger value has
     * no representation, so it is an argument error, not a context error. */
    if (counter >= CF_HACL_CHACHA20_BLOCKS)
        return CRYPTO_ERR_INVALID_ARG;
    cf_scrub(c, sizeof *c);
    memcpy(c->key, key, sizeof c->key);
    memcpy(c->nonce, nonce, sizeof c->nonce);
    c->blocks = counter;
    c->pad_[0] = 0u;
    c->magic = CF_HACL_CC20_MAGIC;
    return CRYPTO_OK;
}

int cf_hacl_chacha20_ctx_xor(void *ctx, uint8_t *out, const uint8_t *in,
                             size_t in_len)
{
    cf_hacl_chacha20_ctx *c = (cf_hacl_chacha20_ctx *)ctx;
    uint8_t ks[CF_CC20_BLOCK_BYTES];
    uint64_t pos, end, take;
    size_t done = 0;
    int rc;

    if (c == NULL)
        return CRYPTO_ERR_INVALID_ARG;
    rc = cf_cc20_ctx_state(c);
    if (rc != CRYPTO_OK)
        return rc;
    rc = cf_cc20_args(c->key, c->nonce, in, out, in_len);
    if (rc != CRYPTO_OK)
        return rc;
    /* cf_cc20_args() already kept out away from the key and nonce fields. The
     * rest of the context is written as the call advances (blocks, pad_[0])
     * and read again for the next block, so any span of this call may not live
     * inside the context at all -- neither the output nor the input. */
    if (cf_spans_overlap(out, in_len, c, sizeof *c) != 0 ||
        cf_spans_overlap(in, in_len, c, sizeof *c) != 0)
        return CRYPTO_ERR_INVALID_ARG;
    if (in_len == 0)
        return CRYPTO_OK;

    /* Bound, checked before anything is written and before the context moves:
     * the stream must end inside the block space. cf_cc20_ctx_state() gives
     * blocks <= 2^32 and pad_[0] < 64, so pos <= 2^38 + 63 and the sum below
     * cannot overflow a uint64_t; the overflow check is kept so the argument
     * does not depend on reading two comments at once.
     *
     * Because in_len >= 1, an accepted call has end <= 2^38 and therefore
     * pos < 2^38, which forces blocks < 2^32: the (uint32_t) casts of the block
     * index in steps 1 and 2 are lossless, and no kernel call can start from a
     * block index the 32-bit counter cannot represent. */
    pos = cf_cc20_pos(c);
    if (cf_add_overflow_u64(pos, (uint64_t)in_len, &end) != 0 ||
        end > CF_CC20_MAX_BYTES)
        return CRYPTO_ERR_INVALID_ARG;

    /* 1. Finish the partially consumed block, if the last call stopped inside
     * one. The kernel can only start a call at a block boundary, so that
     * block is regenerated into a scratch buffer (zeros in, keystream out)
     * and xored from pad_[0] onward. This is at most one extra 64-byte block
     * per call and costs no heap and no state beyond pad_[0]. */
    if (c->pad_[0] != 0u) {
        take = CF_CC20_BLOCK - (uint64_t)c->pad_[0];
        if (take > (uint64_t)in_len)
            take = (uint64_t)in_len;
        cf_scrub(ks, sizeof ks);
        Hacl_Chacha20_chacha20_encrypt((uint32_t)CF_CC20_BLOCK, ks, ks,
                                       c->key, c->nonce, (uint32_t)c->blocks);
        {
            size_t i;

            for (i = 0; i < (size_t)take; i++)
                out[i] = in[i] ^ ks[(size_t)c->pad_[0] + i];
        }
        cf_cc20_advance(c, take);
        done = (size_t)take;
        cf_scrub(ks, sizeof ks);
    }

    /* 2. Everything else starts at a block boundary and goes to the kernel in
     * one call: it walks the full blocks itself and copies only the trailing
     * partial block through a local buffer, so the same in-place guarantee
     * holds. rest <= in_len <= UINT32_MAX, so the conversion above covers
     * this call as well. */
    if (done < in_len) {
        size_t rest = in_len - done;

        Hacl_Chacha20_chacha20_encrypt((uint32_t)rest, out + done,
                                       CF_IN(in) + done, c->key, c->nonce,
                                       (uint32_t)c->blocks);
        c->blocks += (uint64_t)rest / CF_CC20_BLOCK;
        c->pad_[0] = (uint8_t)((uint64_t)rest % CF_CC20_BLOCK);
    }

    cf_scrub(ks, sizeof ks);
    return CRYPTO_OK;
}

void cf_hacl_chacha20_ctx_clear(void *ctx)
{
    cf_zeroize(ctx, sizeof(cf_hacl_chacha20_ctx));
}
