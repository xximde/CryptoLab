/*
 * Foundation wrapper tests: the HACL* Keccak XOF half.
 * Exercises src/foundation/wrappers/hacl/cf_hacl_keccak.c (SHAKE128/SHAKE256
 * one-shot and streaming) and the shake128/shake256 entries of the registry.
 *
 * Expectation sources, none of them the code under test:
 *   1. NIST CAVP SHAKE byte-oriented vectors, kept beside the suite in
 *      tests/foundation/data/xkcp/kat_shake.h with their .rsp files and SHA-256
 *      sums (SHAKE128ShortMsg, SHAKE256ShortMsg, SHAKE128VariableOut,
 *      SHAKE256VariableOut). The ShortMsg tables fix the output at 16/32 bytes;
 *      the VariableOut tables walk output lengths from 128 bits up to 2000 bytes
 *      and are what makes the squeeze loop, not just the absorb side, a
 *      known-answer test.
 *   2. SP 800-185 section 6.2: SHAKE is cSHAKE with empty N and S. Every
 *      SHAKE result here is cross-checked against the imported XKCP cSHAKE, so
 *      the two upstreams validate each other (owner decision D-6).
 *   3. FIPS 202 structural properties the standards do not spell out as
 *      vectors: extendability (a short request is the prefix of a long one),
 *      chunk independence (any split of the same stream gives the same bytes)
 *      and squeeze-boundary neutrality (the fast block-aligned path and the
 *      staged partial path must agree). These are equivalences between two code
 *      paths of one implementation, so they are stated as such and always
 *      anchored to a table from item 1 first.
 *
 * SHA-3 fixed-output streaming is covered by test_hacl_hash.c; the
 * customization-sensitive family (cSHAKE with parameters, KMAC, TurboSHAKE,
 * KangarooTwelve) is XKCP's and covered by test_xkcp.c. This suite is the
 * allocation-free HACL* XOF surface and the seam where it meets XKCP.
 *
 * It is a local scratch suite that runs on the host that built it, wired into
 * CMake by the integrator. It is not a constant-time audit: the permutation
 * timing claim for Keccak rests on the imported kernel, and nothing here
 * measures it.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "crypto.h"
#include "cf_hacl.h"
#include "cf_xkcp.h"
#include "kat_shake.h"

static int fails;
static int checks;

#define CHECK(cond, tag)                                          \
    do {                                                          \
        checks++;                                                 \
        if (!(cond)) { fails++; printf("FAIL %s\n", (tag)); }     \
    } while (0)

#define CHECKRC(expr, want, tag)                                  \
    do {                                                          \
        int rc_ = (expr);                                         \
                                                                  \
        checks++;                                                 \
        if (rc_ != (want)) {                                      \
            fails++;                                              \
            printf("FAIL %s: rc %d != %d\n", (tag), rc_, (want)); \
        }                                                         \
    } while (0)

#define CHECKMEM(a, b, n, tag)                                    \
    do {                                                          \
        checks++;                                                 \
        if (memcmp((a), (b), (n)) != 0) {                          \
            fails++;                                              \
            printf("FAIL %s: bytes differ\n", (tag));             \
        }                                                         \
    } while (0)

#define SECTION(name) printf("SECTION %s\n", name)

static char tagbuf[160];
#define T(...) (snprintf(tagbuf, sizeof tagbuf, __VA_ARGS__), tagbuf)

/* ------------------------------------------------------------------ */
/* storage (no dynamic allocation anywhere in this suite)              */
/* ------------------------------------------------------------------ */

/* BUF_N bounds every KAT row: the longest published message here is 8007
 * octets and the longest output 4492, so one table can hold either. */
#define BUF_N 8192u
#define CANARY 0xa5u

static uint8_t o[BUF_N];      /* output under test */
static uint8_t r[BUF_N];      /* reference output */
static uint8_t m[BUF_N];      /* message */
static uint8_t s[BUF_N];      /* second stream */
static uint8_t kb[64];        /* fixed filler for non-KAT messages */

static cf_hacl_keccak_ctx ctx_a, ctx_b;

/* Context storage for the registry surface: sized from the descriptor, with the
 * alignment the descriptor asks for supplied by the union. */
static union {
    cf_hacl_keccak_ctx align_;
    uint8_t b[CF_HACL_KECCAK_CTX_SIZE + 16];
} rawctx;

/* Fill the whole buffer with the canary so that CHECKTAIL sees the first byte
 * a call wrote past the length it was given. Whole buffers only. */
#define prime(buf) memset((buf), CANARY, sizeof(buf))
#define CHECKTAIL(buf, n, tag) \
    CHECK(all_val((buf) + (n), sizeof(buf) - (n), CANARY), (tag))

static int all_zero(const uint8_t *b, size_t n)
{
    size_t i;

    for (i = 0; i < n; i++) if (b[i] != 0u) return 0;
    return 1;
}

static int all_val(const uint8_t *b, size_t n, uint8_t v)
{
    size_t i;

    for (i = 0; i < n; i++) if (b[i] != v) return 0;
    return 1;
}

/* Deterministic, non-trivial message content: a byte counter mixed with a
 * rotating offset, so neither a whole-block repeat nor an all-zero block can
 * hide a permutation or staging error. */
static void fill_msg(uint8_t *b, size_t n)
{
    size_t i;

    for (i = 0; i < n; i++) b[i] = (uint8_t)((i * 31u + 7u) & 0xffu);
}

/* Lengths that cross the sponge rate, twice the rate and the squeeze block
 * boundaries in both directions. */
static const size_t lens[] = {
    0u, 1u, 2u, 7u, 63u, 64u, 65u, 127u, 128u, 129u, 135u, 136u, 137u, 143u,
    144u, 167u, 168u, 169u, 200u, 271u, 272u, 273u, 335u, 336u, 337u, 1000u,
    2048u, 4095u, 4096u
};
#define NLENS (sizeof lens / sizeof lens[0])

/* ------------------------------------------------------------------ */
/* per-instance table                                                  */
/* ------------------------------------------------------------------ */

typedef int (*xof_fn)(uint8_t *, size_t, const uint8_t *, size_t);
typedef int (*init_fn)(void *);
typedef int (*abs_fn)(void *, const uint8_t *, size_t);
typedef int (*fin_fn)(void *);
typedef int (*sqz_fn)(void *, uint8_t *, size_t);
typedef int (*rst_fn)(void *);
typedef void (*clr_fn)(void *);

typedef struct {
    const char *id;
    size_t rate;
    size_t sm_out;
    const uint8_t *sm_msg;
    const kat_xkcp_shake_sm_vec *sm;
    size_t sm_n;
    const uint8_t *var_msg;
    const uint8_t *var_out;
    const kat_xkcp_shake_var_vec *var;
    size_t var_n;
    xof_fn xof;
    init_fn ctx_init;
    abs_fn absorb;
    fin_fn finalize;
    sqz_fn squeeze;
    rst_fn ctx_reset;
    clr_fn ctx_clear;
    xof_fn cshake;
    init_fn x_init;
    abs_fn x_absorb;
    fin_fn x_finalize;
    sqz_fn x_squeeze;
    clr_fn x_clear;
    const crypto_algorithm *alg;
} inst;

static inst insts[2] = {
    {
        "shake128", 168u, 16u,
        kat_shake128_sm_msg, kat_shake128_sm, KAT_SHAKE128_SM_COUNT,
        kat_shake128_var_msg, kat_shake128_var_out, kat_shake128_var,
        KAT_SHAKE128_VAR_COUNT,
        cf_hacl_shake128_xof, cf_hacl_shake128_ctx_init,
        cf_hacl_shake128_absorb, cf_hacl_shake128_finalize,
        cf_hacl_shake128_squeeze, cf_hacl_shake128_ctx_reset,
        cf_hacl_shake128_ctx_clear, cf_xkcp_cshake128,
        cf_xkcp_cshake128_ctx_init, cf_xkcp_cshake128_absorb,
        cf_xkcp_cshake128_finalize, cf_xkcp_cshake128_squeeze,
        cf_xkcp_cshake128_ctx_clear, NULL
    },
    {
        "shake256", 136u, 32u,
        kat_shake256_sm_msg, kat_shake256_sm, KAT_SHAKE256_SM_COUNT,
        kat_shake256_var_msg, kat_shake256_var_out, kat_shake256_var,
        KAT_SHAKE256_VAR_COUNT,
        cf_hacl_shake256_xof, cf_hacl_shake256_ctx_init,
        cf_hacl_shake256_absorb, cf_hacl_shake256_finalize,
        cf_hacl_shake256_squeeze, cf_hacl_shake256_ctx_reset,
        cf_hacl_shake256_ctx_clear, cf_xkcp_cshake256,
        cf_xkcp_cshake256_ctx_init, cf_xkcp_cshake256_absorb,
        cf_xkcp_cshake256_finalize, cf_xkcp_cshake256_squeeze,
        cf_xkcp_cshake256_ctx_clear, NULL
    }
};

/* ------------------------------------------------------------------ */
/* streaming helpers                                                   */
/* ------------------------------------------------------------------ */

/* Absorb n bytes of src in chunks taken from parts (cycled). The call count is
 * returned so a section can pin how many kernel entries a shape really cost. */
static size_t absorb_chunks(const inst *in, void *ctx, const uint8_t *src,
                            size_t n, const size_t *parts, size_t np,
                            const char *who)
{
    size_t done = 0u, calls = 0u;

    while (done < n) {
        size_t take = parts[calls % np];

        if (take > n - done) take = n - done;
        CHECKRC(in->absorb(ctx, src + done, take), CRYPTO_OK, T("%s absorb", who));
        done += take;
        calls++;
    }
    return calls;
}

static size_t squeeze_chunks(const inst *in, void *ctx, uint8_t *dst, size_t n,
                             const size_t *parts, size_t np, const char *who)
{
    size_t done = 0u, calls = 0u;

    while (done < n) {
        size_t take = parts[calls % np];

        if (take > n - done) take = n - done;
        CHECKRC(in->squeeze(ctx, dst + done, take), CRYPTO_OK,
                T("%s squeeze", who));
        done += take;
        calls++;
    }
    return calls;
}

/* ------------------------------------------------------------------ */
/* S1: published SHAKE vectors, both tables                            */
/* ------------------------------------------------------------------ */

static void test_shake_oneshot(void)
{
    size_t k, i, n;

    SECTION("shake oneshot kat");
    for (k = 0u; k < 2u; k++) {
        const inst *in = &insts[k];

        for (i = 0u; i < in->sm_n; i++) {
            prime(o);
            CHECKRC(in->xof(o, in->sm_out, in->sm_msg + in->sm[i].msg_off,
                            in->sm[i].msg_len), CRYPTO_OK, T("%s sm rc", in->id));
            CHECKMEM(o, in->sm[i].out, in->sm_out, T("%s sm tag", in->id));
            CHECKTAIL(o, in->sm_out, T("%s sm tail", in->id));
        }
        for (i = 0u; i < in->var_n; i++) {
            n = in->var[i].out_bits / 8u;

            CHECK(in->var[i].out_bits % 8u == 0u, T("%s var byte aligned", in->id));
            prime(o);
            CHECKRC(in->xof(o, n, in->var_msg + in->var[i].msg_off,
                            in->var[i].msg_len), CRYPTO_OK, T("%s var rc", in->id));
            CHECKMEM(o, in->var_out + in->var[i].out_off, n, T("%s var tag", in->id));
            CHECKTAIL(o, n, T("%s var tail", in->id));
        }
    }

    SECTION("shake oneshot arguments");
    for (k = 0u; k < 2u; k++) {
        const inst *in = &insts[k];

        /* A NULL output is refused before anything is touched. */
        CHECKRC(in->xof(NULL, 32u, m, 8u), CRYPTO_ERR_INVALID_ARG,
                T("%s null out", in->id));
        /* A non-empty message with a NULL pointer is refused before the kernel
         * runs, and a refusal writes nothing: the offered output keeps its
         * canary because it was never touched, not because it was cleared. */
        prime(o);
        CHECKRC(in->xof(o, 32u, NULL, 8u), CRYPTO_ERR_INVALID_ARG,
                T("%s null msg", in->id));
        CHECK(all_val(o, 32u, CANARY), T("%s null msg untouched", in->id));
        CHECKTAIL(o, 32u, T("%s null msg tail", in->id));
        /* An empty message as NULL/0 is the documented valid spelling. */
        prime(o);
        CHECKRC(in->xof(o, 16u, NULL, 0u), CRYPTO_OK, T("%s empty msg", in->id));
        CHECKMEM(o, in->sm[0].out, 16u, T("%s empty msg tag", in->id));
        CHECKTAIL(o, 16u, T("%s empty msg tail", in->id));
        /* A zero-length request writes nothing and cannot fail on length. */
        prime(o);
        CHECKRC(in->xof(o, 0u, m, 16u), CRYPTO_OK, T("%s zero out len", in->id));
        CHECK(all_val(o, 64u, CANARY), T("%s zero out len untouched", in->id));
        /* The one-shot kernel writes to output_len and reads in_len, so the two
         * spans may not overlap at all - including the identical span, because
         * these ids do not advertise CRYPTO_CAP_INPLACE. The assertion below is
         * the contract; an accepted in-place call would be a regression. */
        CHECKRC(in->xof(o, 32u, o + 1u, 32u), CRYPTO_ERR_INVALID_ARG,
                T("%s out overlap", in->id));
        CHECK(all_val(o, 32u, CANARY), T("%s out overlap untouched", in->id));
        memcpy(m, in->sm_msg + in->sm[3].msg_off, in->sm[3].msg_len);
        prime(s);
        memcpy(s, m, in->sm[3].msg_len);
        CHECKRC(in->xof(s, in->sm[3].msg_len, s, in->sm[3].msg_len),
                CRYPTO_ERR_INVALID_ARG, T("%s exact overlap", in->id));
    }
}

/* ------------------------------------------------------------------ */
/* S2: streaming absorb equals the one-shot, for every shape           */
/* ------------------------------------------------------------------ */

static void test_shake_streaming(void)
{
    static const size_t ragged[] = { 1u, 3u, 7u, 64u, 135u, 136u, 137u, 168u,
                                     169u, 997u };
    size_t k, i, n, calls;

    SECTION("shake streaming");
    for (k = 0u; k < 2u; k++) {
        const inst *in = &insts[k];

        for (i = 0u; i < NLENS; i++) {
            n = lens[i];
            fill_msg(m, n);
            prime(r);
            CHECKRC(in->xof(r, n, m, n), CRYPTO_OK, T("%s one shot ref", in->id));
            CHECKTAIL(r, n, T("%s one shot ref tail", in->id));

            /* one absorb, then finalize, then one squeeze */
            CHECKRC(in->ctx_init(&ctx_a), CRYPTO_OK, T("%s init", in->id));
            CHECKRC(in->absorb(&ctx_a, m, n), CRYPTO_OK, T("%s absorb all", in->id));
            CHECKRC(in->finalize(&ctx_a), CRYPTO_OK, T("%s finalize", in->id));
            prime(o);
            (void) squeeze_chunks(in, &ctx_a, o, n, ragged,
                                  sizeof ragged / sizeof ragged[0], in->id);
            CHECKMEM(o, r, n, T("%s stream equals one shot", in->id));
            CHECKTAIL(o, n, T("%s stream tail", in->id));
            in->ctx_clear(&ctx_a);

            /* ragged absorbs: the same stream, cut at and across block
             * boundaries in both directions */
            CHECKRC(in->ctx_init(&ctx_b), CRYPTO_OK, T("%s init b", in->id));
            calls = absorb_chunks(in, &ctx_b, m, n, ragged,
                                  sizeof ragged / sizeof ragged[0], in->id);
            (void)calls;
            CHECKRC(in->finalize(&ctx_b), CRYPTO_OK, T("%s finalize b", in->id));
            prime(o);
            CHECKRC(in->squeeze(&ctx_b, o, n), CRYPTO_OK, T("%s squeeze b", in->id));
            CHECKMEM(o, r, n, T("%s ragged equals one shot", in->id));
            CHECKTAIL(o, n, T("%s ragged tail", in->id));
            in->ctx_clear(&ctx_b);
        }
    }
}

/* ------------------------------------------------------------------ */
/* S3: squeeze shapes and the extendability of the output stream       */
/* ------------------------------------------------------------------ */

static void test_shake_squeeze(void)
{
    static const size_t in_lens[] = { 0u, 1u, 100u, 1000u, 4096u };
    static const size_t out_lens[] = { 1u, 16u, 32u, 100u, 1500u, 4096u };
    size_t k, i, j, parts[6], byte_part[1], n, a, b;
    const inst *in;

    SECTION("shake squeeze shapes");
    byte_part[0] = 1u;
    for (k = 0u; k < 2u; k++) {
        in = &insts[k];
        parts[0] = 1u;
        parts[1] = in->rate - 1u;
        parts[2] = in->rate;
        parts[3] = in->rate + 1u;
        parts[4] = 7u;
        parts[5] = 1000u;
        for (i = 0u; i < sizeof in_lens / sizeof in_lens[0]; i++) {
            n = in_lens[i];
            fill_msg(m, n);
            for (j = 0u; j < sizeof out_lens / sizeof out_lens[0]; j++) {
                a = out_lens[j];
                prime(r);
                CHECKRC(in->xof(r, a, m, n), CRYPTO_OK, T("%s sq ref", in->id));
                CHECKTAIL(r, a, T("%s sq ref tail", in->id));

                /* rate-crossing chunks after an explicit finalize */
                CHECKRC(in->ctx_init(&ctx_a), CRYPTO_OK, T("%s sq init", in->id));
                CHECKRC(in->absorb(&ctx_a, m, n), CRYPTO_OK, T("%s sq absorb", in->id));
                CHECKRC(in->finalize(&ctx_a), CRYPTO_OK, T("%s sq finalize", in->id));
                prime(o);
                (void) squeeze_chunks(in, &ctx_a, o, a, parts,
                                      sizeof parts / sizeof parts[0], in->id);
                CHECKMEM(o, r, a, T("%s chunked squeeze", in->id));
                CHECKTAIL(o, a, T("%s chunked squeeze tail", in->id));
                in->ctx_clear(&ctx_a);

                /* byte at a time: the staged path, never the block-aligned fast
                 * path, so it checks the other half of the squeeze loop */
                if (a <= 256u) {
                    CHECKRC(in->ctx_init(&ctx_b), CRYPTO_OK, T("%s byte init", in->id));
                    CHECKRC(in->absorb(&ctx_b, m, n), CRYPTO_OK, T("%s byte absorb", in->id));
                    prime(o);
                    (void) squeeze_chunks(in, &ctx_b, o, a, byte_part, 1u, in->id);
                    CHECKMEM(o, r, a, T("%s byte squeeze", in->id));
                    CHECKTAIL(o, a, T("%s byte squeeze tail", in->id));
                    in->ctx_clear(&ctx_b);
                }

                /* squeezing without an explicit finalize commits on first use */
                CHECKRC(in->ctx_init(&ctx_b), CRYPTO_OK, T("%s implicit init", in->id));
                CHECKRC(in->absorb(&ctx_b, m, n), CRYPTO_OK, T("%s implicit absorb", in->id));
                prime(o);
                CHECKRC(in->squeeze(&ctx_b, o, a), CRYPTO_OK, T("%s implicit sq", in->id));
                CHECKMEM(o, r, a, T("%s implicit squeeze", in->id));

                /* extendability: a split of the same stream is the same stream.
                 * ctx_a delivers a in one call, ctx_b delivers a + b and the
                 * remainder must continue ctx_a exactly. */
                b = 37u;
                CHECKRC(in->ctx_init(&ctx_a), CRYPTO_OK, T("%s ext init a", in->id));
                CHECKRC(in->absorb(&ctx_a, m, n), CRYPTO_OK, T("%s ext absorb a", in->id));
                CHECKRC(in->finalize(&ctx_a), CRYPTO_OK, T("%s ext finalize a", in->id));
                CHECKRC(in->squeeze(&ctx_a, o, a), CRYPTO_OK, T("%s ext sq a", in->id));
                memset(o + a, CANARY, b);
                CHECKRC(in->squeeze(&ctx_a, o + a, b), CRYPTO_OK, T("%s ext sq b", in->id));
                CHECKRC(in->ctx_init(&ctx_b), CRYPTO_OK, T("%s ext init c", in->id));
                CHECKRC(in->absorb(&ctx_b, m, n), CRYPTO_OK, T("%s ext absorb c", in->id));
                CHECKRC(in->finalize(&ctx_b), CRYPTO_OK, T("%s ext finalize c", in->id));
                prime(s);
                CHECKRC(in->squeeze(&ctx_b, s, a + b), CRYPTO_OK, T("%s ext sq ab", in->id));
                CHECKMEM(o, s, a + b, T("%s extended stream", in->id));
                /* a zero-length request must not move the stream */
                CHECKRC(in->ctx_init(&ctx_b), CRYPTO_OK, T("%s zero init", in->id));
                CHECKRC(in->absorb(&ctx_b, m, n), CRYPTO_OK, T("%s zero absorb", in->id));
                CHECKRC(in->squeeze(&ctx_b, o, 0u), CRYPTO_OK, T("%s zero sq", in->id));
                CHECKRC(in->squeeze(&ctx_b, o, 0u), CRYPTO_OK, T("%s zero sq again", in->id));
                CHECKRC(in->squeeze(&ctx_b, o, a), CRYPTO_OK, T("%s after zero sq", in->id));
                CHECKRC(in->squeeze(&ctx_b, o, 0u), CRYPTO_OK, T("%s zero sq late", in->id));
                CHECKMEM(o, r, a, T("%s zero squeeze no advance", in->id));
                in->ctx_clear(&ctx_a);
                in->ctx_clear(&ctx_b);
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/* S4: HACL* SHAKE against XKCP cSHAKE with empty N and S               */
/* ------------------------------------------------------------------ */

/* One cSHAKE stream through the XKCP context API, into dst. */
static int xkcp_cshake_stream(const inst *in, const uint8_t *src, size_t src_len,
                              uint8_t *dst, size_t dst_len, void *ctx)
{
    int rc;

    rc = in->x_init(ctx);
    if (rc != CRYPTO_OK) return rc;
    rc = in->x_absorb(ctx, src, src_len);
    if (rc != CRYPTO_OK) return rc;
    rc = in->x_finalize(ctx);
    if (rc != CRYPTO_OK) return rc;
    rc = in->x_squeeze(ctx, dst, dst_len);
    in->x_clear(ctx);
    return rc;
}

static void test_shake_vs_cshake(void)
{
    static const size_t is[] = { 0u, 1u, 7u, 15u, 16u, 31u, 32u, 63u, 64u, 135u,
                                 136u, 137u, 167u, 168u, 169u, 336u, 1000u, 4096u };
    static const size_t os_[] = { 1u, 16u, 32u, 64u, 136u, 168u, 500u, 4096u };
    static union {
        uint64_t align_;
        uint8_t b[CF_XKCP_CSHAKE_CTX_SIZE];
    } xctx;
    size_t k, i, j, n, a;
    const inst *in;

    SECTION("shake against cshake");
    for (k = 0u; k < 2u; k++) {
        in = &insts[k];
        for (i = 0u; i < sizeof is / sizeof is[0]; i++) {
            n = is[i];
            fill_msg(m, n);
            for (j = 0u; j < sizeof os_ / sizeof os_[0]; j++) {
                a = os_[j];
                prime(o);
                prime(r);
                CHECKRC(in->xof(o, a, m, n), CRYPTO_OK, T("hacl %s", in->id));
                CHECKRC(in->cshake(r, a, m, n), CRYPTO_OK, T("xkcp %s", in->id));
                CHECKMEM(o, r, a, T("%s equals cshake empty n s", in->id));
                CHECKTAIL(o, a, T("%s hacl tail", in->id));
                CHECKTAIL(r, a, T("%s xkcp tail", in->id));
                /* the same through the XKCP streaming API, which is where the
                 * empty-customization decision is actually made */
                prime(r);
                CHECKRC(xkcp_cshake_stream(in, m, n, r, a, xctx.b), CRYPTO_OK,
                        T("%s xkcp stream rc", in->id));
                CHECKMEM(o, r, a, T("%s equals cshake stream", in->id));
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/* S5: context discipline                                              */
/* ------------------------------------------------------------------ */

static void test_shake_context(void)
{
    size_t k, other;
    const inst *in;

    SECTION("shake context discipline");
    fill_msg(m, 200u);
    for (k = 0u; k < 2u; k++) {
        in = &insts[k];
        other = 1u - k;

        /* A context that was never initialised, or one that was cleared, holds
         * no key material and reaches no kernel: it is a context error, and the
         * offered output is left exactly as the caller had it. */
        memset(&ctx_a, 0x5au, sizeof ctx_a);
        prime(o);
        CHECKRC(in->squeeze(&ctx_a, o, 32u), CRYPTO_ERR_CONTEXT, T("%s garbage sq", in->id));
        CHECK(all_val(o, 32u, CANARY), T("%s garbage sq untouched", in->id));
        CHECKTAIL(o, 32u, T("%s garbage sq tail", in->id));
        /* OQ-3: zero length must not bypass the context check */
        CHECKRC(in->squeeze(&ctx_a, o, 0u), CRYPTO_ERR_CONTEXT, T("%s garbage sq zero", in->id));
        CHECKRC(in->absorb(&ctx_a, m, 16u), CRYPTO_ERR_CONTEXT, T("%s garbage absorb", in->id));
        CHECKRC(in->finalize(&ctx_a), CRYPTO_ERR_CONTEXT, T("%s garbage finalize", in->id));
        CHECKRC(in->ctx_reset(&ctx_a), CRYPTO_ERR_CONTEXT, T("%s garbage reset", in->id));

        /* A context belongs to exactly one instance: handing a shake128 state
         * to shake256 (or the other way round) must not be read as Keccak
         * state at all. */
        CHECKRC(in->ctx_init(&ctx_a), CRYPTO_OK, T("%s cross init", in->id));
        CHECKRC(in->absorb(&ctx_a, m, 16u), CRYPTO_OK, T("%s cross own absorb", in->id));
        CHECKRC(insts[other].absorb(&ctx_a, m, 16u), CRYPTO_ERR_CONTEXT,
                T("%s cross absorb", in->id));
        CHECKRC(insts[other].finalize(&ctx_a), CRYPTO_ERR_CONTEXT,
                T("%s cross finalize", in->id));
        CHECKRC(insts[other].ctx_reset(&ctx_a), CRYPTO_ERR_CONTEXT,
                T("%s cross reset", in->id));
        prime(o);
        CHECKRC(insts[other].squeeze(&ctx_a, o, 32u), CRYPTO_ERR_CONTEXT,
                T("%s cross squeeze", in->id));
        CHECK(all_val(o, 32u, CANARY), T("%s cross squeeze untouched", in->id));
        /* the refused calls left the real context untouched: it still produces
         * the stream of its own instance */
        prime(r);
        CHECKRC(in->xof(r, 32u, m, 16u), CRYPTO_OK, T("%s cross ref", in->id));
        CHECKRC(in->squeeze(&ctx_a, o, 32u), CRYPTO_OK, T("%s own squeeze", in->id));
        CHECKMEM(o, r, 32u, T("%s cross calls did not advance", in->id));
        CHECKTAIL(o, 32u, T("%s own squeeze tail", in->id));

        /* cleared context: same refusal, and clear is idempotent */
        in->ctx_clear(&ctx_a);
        CHECKRC(in->absorb(&ctx_a, m, 16u), CRYPTO_ERR_CONTEXT, T("%s cleared absorb", in->id));
        in->ctx_clear(&ctx_a);
        CHECK(all_zero((const uint8_t *)&ctx_a, sizeof ctx_a), T("%s cleared zeroized", in->id));

        /* NULL is an argument error at every entry point */
        CHECKRC(in->ctx_init(NULL), CRYPTO_ERR_INVALID_ARG, T("%s null init", in->id));
        CHECKRC(in->absorb(NULL, m, 16u), CRYPTO_ERR_INVALID_ARG, T("%s null absorb", in->id));
        CHECKRC(in->finalize(NULL), CRYPTO_ERR_INVALID_ARG, T("%s null finalize", in->id));
        CHECKRC(in->squeeze(NULL, o, 16u), CRYPTO_ERR_INVALID_ARG, T("%s null squeeze", in->id));
        CHECKRC(in->ctx_reset(NULL), CRYPTO_ERR_INVALID_ARG, T("%s null reset", in->id));
        CHECKRC(in->squeeze(&ctx_b, NULL, 16u), CRYPTO_ERR_INVALID_ARG,
                T("%s squeeze null out", in->id));

        /* input that overlaps the context would be read after being staged */
        CHECKRC(in->ctx_init(&ctx_b), CRYPTO_OK, T("%s overlap init", in->id));
        CHECKRC(in->absorb(&ctx_b, (const uint8_t *)&ctx_b + 8u, 16u),
                CRYPTO_ERR_INVALID_ARG, T("%s absorb over ctx", in->id));
        CHECKRC(in->absorb(&ctx_b, m, 16u), CRYPTO_OK, T("%s absorb after refuse", in->id));
        prime(r);
        CHECKRC(in->xof(r, 32u, m, 16u), CRYPTO_OK, T("%s overlap ref", in->id));
        prime(o);
        CHECKRC(in->squeeze(&ctx_b, o, 32u), CRYPTO_OK, T("%s overlap squeeze", in->id));
        CHECKMEM(o, r, 32u, T("%s refused absorb changed nothing", in->id));
        CHECKTAIL(o, 32u, T("%s refused absorb tail", in->id));
        /* an output that overlaps the context is refused */
        CHECKRC(in->squeeze(&ctx_b, (uint8_t *)&ctx_b + 16u, 16u),
                CRYPTO_ERR_INVALID_ARG, T("%s squeeze over ctx", in->id));

        /* finalize is idempotent; absorb after it is a context error */
        CHECKRC(in->finalize(&ctx_b), CRYPTO_OK, T("%s finalize again", in->id));
        CHECKRC(in->absorb(&ctx_b, m, 1u), CRYPTO_ERR_CONTEXT, T("%s absorb after fin", in->id));
        in->ctx_clear(&ctx_b);

        /* reset reuses the same memory for a new stream */
        CHECKRC(in->ctx_init(&ctx_b), CRYPTO_OK, T("%s reset init", in->id));
        CHECKRC(in->absorb(&ctx_b, m, 16u), CRYPTO_OK, T("%s reset absorb", in->id));
        CHECKRC(in->squeeze(&ctx_b, o, 8u), CRYPTO_OK, T("%s reset squeeze", in->id));
        CHECKRC(in->ctx_reset(&ctx_b), CRYPTO_OK, T("%s reset", in->id));
        CHECKRC(in->absorb(&ctx_b, m + 16u, 16u), CRYPTO_OK, T("%s reset absorb 2", in->id));
        prime(r);
        CHECKRC(in->xof(r, 16u, m + 16u, 16u), CRYPTO_OK, T("%s reset ref", in->id));
        prime(o);
        CHECKRC(in->squeeze(&ctx_b, o, 16u), CRYPTO_OK, T("%s reset squeeze 2", in->id));
        CHECKMEM(o, r, 16u, T("%s reset restarts", in->id));
        in->ctx_clear(&ctx_b);

        /* an empty absorb changes nothing, including before any data at all */
        CHECKRC(in->ctx_init(&ctx_b), CRYPTO_OK, T("%s empty init", in->id));
        CHECKRC(in->absorb(&ctx_b, NULL, 0u), CRYPTO_OK, T("%s empty absorb", in->id));
        CHECKRC(in->absorb(&ctx_b, m, 0u), CRYPTO_OK, T("%s zero absorb", in->id));
        CHECKRC(in->finalize(&ctx_b), CRYPTO_OK, T("%s empty finalize", in->id));
        prime(r);
        CHECKRC(in->xof(r, 16u, NULL, 0u), CRYPTO_OK, T("%s empty ref", in->id));
        prime(o);
        CHECKRC(in->squeeze(&ctx_b, o, 16u), CRYPTO_OK, T("%s empty squeeze", in->id));
        CHECKMEM(o, r, 16u, T("%s empty stream", in->id));
        in->ctx_clear(&ctx_b);
    }
}

/* ------------------------------------------------------------------ */
/* S6: the registry surface                                            */
/* ------------------------------------------------------------------ */

static void test_shake_registry(void)
{
    const crypto_algorithm *a;
    size_t k;

    SECTION("shake registry");
    for (k = 0u; k < 2u; k++) {
        inst *in = &insts[k];

        a = crypto_get_alg(in->id);
        CHECK(a != NULL, T("%s present", in->id));
        if (a == NULL) continue;
        in->alg = a;
        CHECK(a->type == CRYPTO_ALG_XOF, T("%s type", in->id));
        CHECK((a->xof.capabilities & CRYPTO_CAP_ONESHOT) != 0u, T("%s oneshot cap", in->id));
        CHECK((a->xof.capabilities & CRYPTO_CAP_STREAMING) != 0u, T("%s stream cap", in->id));
        CHECK((a->xof.capabilities & CRYPTO_CAP_RESET) != 0u, T("%s reset cap", in->id));
        CHECK((a->xof.capabilities & CRYPTO_CAP_VARIABLE) != 0u, T("%s variable cap", in->id));
        /* An XOF context holds no key material, so nothing may claim it can be
         * seeded or cloned, and SHAKE has no customization entry point here:
         * that surface is the cshake128/cshake256 registry entries. */
        CHECK((a->xof.capabilities & CRYPTO_CAP_SEEDED) == 0u, T("%s not seeded", in->id));
        CHECK((a->xof.capabilities & CRYPTO_CAP_CLONE) == 0u, T("%s not clone", in->id));
        CHECK((a->xof.capabilities & CRYPTO_CAP_INPLACE) == 0u, T("%s not inplace", in->id));
        CHECK(a->xof.ctx_init_params == NULL, T("%s no params", in->id));
        CHECK(a->xof.context_size == CF_HACL_KECCAK_CTX_SIZE, T("%s ctx size", in->id));
        CHECK(a->xof.context_alignment != 0u &&
              (a->xof.context_alignment & (a->xof.context_alignment - 1u)) == 0u,
              T("%s ctx align", in->id));
        CHECK(a->xof.xof != NULL && a->xof.ctx_init != NULL && a->xof.absorb != NULL &&
              a->xof.finalize != NULL && a->xof.squeeze != NULL &&
              a->xof.ctx_reset != NULL && a->xof.ctx_clear != NULL,
              T("%s ops complete", in->id));

        /* Drive the published flow through the descriptor and compare it with
         * the direct entry point, so what the registry hands out is what runs. */
        fill_msg(m, 1000u);
        prime(r);
        CHECKRC(a->xof.xof(o, 200u, m, 1000u), CRYPTO_OK, T("%s registry xof", in->id));
        CHECKRC(in->xof(r, 200u, m, 1000u), CRYPTO_OK, T("%s direct xof", in->id));
        CHECKMEM(o, r, 200u, T("%s registry xof equals direct", in->id));
        CHECKRC(a->xof.ctx_init(rawctx.b), CRYPTO_OK, T("%s registry init", in->id));
        CHECKRC(a->xof.absorb(rawctx.b, m, 1000u), CRYPTO_OK, T("%s registry absorb", in->id));
        CHECKRC(a->xof.finalize(rawctx.b), CRYPTO_OK, T("%s registry finalize", in->id));
        prime(r);
        CHECKRC(a->xof.squeeze(rawctx.b, r, 500u), CRYPTO_OK, T("%s registry squeeze", in->id));
        CHECKMEM(o, r, 200u, T("%s registry stream prefix", in->id));
        a->xof.ctx_clear(rawctx.b);
    }

    /* D-6 boundary: the two upstreams own different halves of the Keccak
     * family, so shake and cshake must not resolve to the same functions. */
    SECTION("shake and cshake are different entries");
    for (k = 0u; k < 2u; k++) {
        const char *id = k == 0u ? "cshake128" : "cshake256";
        const crypto_algorithm *c = crypto_get_alg(id);

        CHECK(c != NULL, T("%s present", id));
        if (c == NULL) continue;
        CHECK(c->type == CRYPTO_ALG_XOF, T("%s type", id));
        CHECK(c->xof.xof != insts[k].alg->xof.xof, T("%s distinct oneshot", id));
        CHECK(c->xof.ctx_init != insts[k].alg->xof.ctx_init, T("%s distinct init", id));
        /* cSHAKE does carry the customization entry point that SHAKE lacks. */
        CHECK(c->xof.ctx_init_params != NULL, T("%s has params", id));
    }
}



int main(void)
{
    /* Unbuffered so that a crash inside a kernel still leaves the section and
     * check lines that were reached in the log. */
    setvbuf(stdout, NULL, _IONBF, 0);
    printf("hacl_keccak foundation tests\n");
    fill_msg(kb, sizeof kb);
    test_shake_oneshot();
    test_shake_streaming();
    test_shake_squeeze();
    test_shake_vs_cshake();
    test_shake_context();
    test_shake_registry();

    printf("checks=%d fails=%d\n", checks, fails);
    if (fails == 0) {
        printf("TEST_HACL_KECCAK_OK\n");
        return 0;
    }
    printf("TEST_HACL_KECCAK_FAIL=%d\n", fails);
    return 1;
}
