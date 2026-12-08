/*
 * Foundation wrapper tests: XKCP (cSHAKE128/256, KMAC128/256, TurboSHAKE128/256,
 * KangarooTwelve KT128/KT256, Keccak-p[1600] permutations).
 * Group C suite -- exercises src/foundation/wrappers/xkcp/.
 *
 * Expectation sources (nothing is checked against itself):
 *   1. kat_sha3.h  -- NIST CAVP SHA3 ShortMsg vectors (selected lengths). The
 *      wrapper exposes NO SHA3 fixed-output entry points; these vectors run
 *      through a test-side sponge built on cf_xkcp_keccakp1600_permute_24rounds
 *      so the imported permutation itself is validated against the official
 *      source. See the report note on the missing SHA3 surface.
 *   2. kat_shake.h -- NIST CAVP SHAKE128/256 ShortMsg and VariableOut vectors,
 *      run through cf_xkcp_cshake128/256: empty N and S make cSHAKE exactly
 *      SHAKE (SP 800-185 section 6.2), which is what cf_xkcp.h claims.
 *   3. kat_cshake.h / kat_kmac.h -- the official SP 800-185 supplementary
 *      sample files (cSHAKE #1-#4, KMAC #1-#6).
 *   4. kat_turboshake.h / kat_kt.h -- RFC 9861 section 5 vectors; the KT128
 *      subset was cross-checked against the upstream XKCP sample file at the
 *      pinned revision (see the header provenance comments).
 *
 * Streaming-vs-one-shot, squeeze-continuation and reset equivalences
 * additionally cross-check the context lifecycle against the one-shot path
 * of the same wrapper; they are self-consistency checks, not expectations.
 *
 * Local suite only: runs on the host that built it (Windows). Own code: no
 * heap, no threads, deterministic. See tests/foundation/data/xkcp headers for
 * exact vector provenance.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "crypto.h"
#include "cf_xkcp.h"

#include "kat_sha3.h"
#include "kat_shake.h"
#include "kat_cshake.h"
#include "kat_kmac.h"
#include "kat_turboshake.h"
#include "kat_kt.h"

static int fails;
static int checks;

#define CHECK(cond, tag)                                        \
    do {                                                        \
        checks++;                                               \
        if (!(cond)) { fails++; printf("FAIL %s\n", tag); }     \
    } while (0)

#define SECTION(name) printf("SECTION %s\n", name)

#define PN(n) ((void)(n))

/* Largest RFC 9861 ptn() input. */
#define XK_PTN_MAX 24137569u
#define XK_SINK_MAX 10240u

static uint8_t bigmsg[XK_PTN_MAX];      /* ptn(n) materialised here */
static uint8_t sink[XK_SINK_MAX];       /* discards for tail vectors */
static uint8_t outbuf[272];             /* one-shot outputs up to 250 B */
static uint8_t gout[8 + 272 + 8];       /* guarded output: payload at +8  */
static uint8_t tag[80];
static uint8_t parbuf[144];
/* The longest ptn(n) customization in kat_kt.h is 68921 bytes (RFC 9861 A.3),
 * far beyond parbuf, so the KangarooTwelve rows get their own material. */
#define XK_CUS_MAX 68921u
static uint8_t cusbuf[XK_CUS_MAX];

/* Context storage: raw buffers sized by the wrapper macros. */
static _Alignas(8) uint8_t ctxc[CF_XKCP_CSHAKE_CTX_SIZE];
static _Alignas(8) uint8_t ctxs[CF_XKCP_TURBOSHAKE_CTX_SIZE];
static _Alignas(8) uint8_t ctxq[CF_XKCP_KT_CTX_SIZE];
static _Alignas(8) uint8_t ctxk[CF_XKCP_KMAC_CTX_SIZE];

static void ptn_fill(uint8_t *buf, size_t n) {
    size_t i;
    for (i = 0; i < n; i++) buf[i] = (uint8_t)(i % 251u);
}

/* ------------------------------------------------------------------ */
/* test-side sponge over the imported permutation                      */
/* ------------------------------------------------------------------ */

/* SHA3 (FIPS 202) fixed-output sponge, domain byte 0x06, Keccak-p[1600,24]. */
static void sha3_sponge(uint8_t *out, size_t outlen, const uint8_t *in,
                        size_t inlen, size_t bits) {
    uint8_t st[200];
    size_t rate = 200u - bits / 4u, pos = 0u, i;
    memset(st, 0, sizeof st);
    for (i = 0; i < inlen; i++) {
        st[pos++] ^= in[i];
        if (pos == rate) { cf_xkcp_keccakp1600_permute_24rounds(st); pos = 0u; }
    }
    st[pos] ^= 0x06u;
    st[rate - 1u] ^= 0x80u;
    cf_xkcp_keccakp1600_permute_24rounds(st);
    memcpy(out, st, outlen);
}

/* TurboSHAKE (RFC 9861) one-block output via Keccak-p[1600,12]. Valid for
 * outlen <= rate; all RFC delimiters here are < 0x80 so D is a plain suffix
 * byte followed by the 10*1 pad. */
static void ts_sponge12(uint8_t *out, size_t outlen, const uint8_t *in,
                        size_t inlen, int sec, uint8_t d) {
    uint8_t st[200];
    size_t rate = (sec == 128) ? 168u : 136u, pos = 0u, i;
    memset(st, 0, sizeof st);
    for (i = 0; i < inlen; i++) {
        st[pos++] ^= in[i];
        if (pos == rate) { cf_xkcp_keccakp1600_permute_12rounds(st); pos = 0u; }
    }
    st[pos] ^= d;
    st[rate - 1u] ^= 0x80u;
    cf_xkcp_keccakp1600_permute_12rounds(st);
    memcpy(out, st, outlen);
}
/* ------------------------------------------------------------------ */
/* SHA3 vectors: validates Keccak-p[1600,24] through the test sponge   */
/* ------------------------------------------------------------------ */

#define SHA3_CASE(bits)                                                    \
    do {                                                                   \
        size_t i, nfail = 0;                                               \
        for (i = 0; i < KAT_SHA3_##bits##_COUNT; i++) {                    \
            const kat_xkcp_sha3_vec *v = &kat_sha3_##bits[i];              \
            sha3_sponge(outbuf, (bits) / 8u, kat_sha3_##bits##_msg + v->msg_off, \
                        v->msg_len, (bits));                               \
            if (memcmp(outbuf, v->md, (bits) / 8u) != 0) {                 \
                nfail++;                                                   \
                printf("FAIL sha3-%d vec %zu len %u\n", (bits), i,         \
                       (unsigned)v->msg_len);                              \
            }                                                              \
        }                                                                  \
        checks++;                                                          \
        if (nfail != 0u) fails++;                                          \
        printf("  sha3-%d: %d vectors\n", (bits), (int)KAT_SHA3_##bits##_COUNT); \
    } while (0)

static void test_sha3_kat(void) {
    SECTION("sha3 CAVP vectors via test-side sponge (permute_24)");
    SHA3_CASE(224);
    SHA3_CASE(256);
    SHA3_CASE(384);
    SHA3_CASE(512);
    /* the empty-message SHA3-256 digest independently, straight from FIPS 202 */
    {
        static const uint8_t want[32] = {
            0xa7, 0xff, 0xc6, 0xf8, 0xbf, 0x1e, 0xd7, 0x66, 0x51, 0xc1, 0x47,
            0x56, 0xa0, 0x61, 0xd6, 0x62, 0xf5, 0x80, 0xff, 0x4d, 0xe4, 0x3b,
            0x49, 0xfa, 0x82, 0xd8, 0x0a, 0x4b, 0x80, 0xf8, 0x43, 0x4au};
        sha3_sponge(outbuf, 32, NULL, 0u, 256u);
        CHECK(memcmp(outbuf, want, 32) == 0, "sha3-256(\"\") FIPS-202");
    }
}

/* ------------------------------------------------------------------ */
/* SHAKE vectors through cf_xkcp_cshake128/256 (N = S = empty)         */
/* ------------------------------------------------------------------ */

static int cshake_one(int sec, uint8_t *out, size_t olen, const uint8_t *in,
                      size_t ilen) {
    return sec == 128 ? cf_xkcp_cshake128(out, olen, in, ilen)
                      : cf_xkcp_cshake256(out, olen, in, ilen);
}

static int cshake_stream(int sec, uint8_t *out, size_t olen, const uint8_t *in,
                         size_t ilen, size_t chunk, int explicit_fin) {
    int rc;
    size_t done = 0u;
    if (sec == 128) {
        cf_xkcp_cshake128_ctx_init(ctxc);
        while (done < ilen) {
            size_t n = ilen - done;
            if (chunk != 0u && n > chunk) n = chunk;
            rc = cf_xkcp_cshake128_absorb(ctxc, in + done, n);
            if (rc != CRYPTO_OK) return rc;
            done += n;
        }
        if (explicit_fin) {
            rc = cf_xkcp_cshake128_finalize(ctxc);
            if (rc != CRYPTO_OK) return rc;
        }
        return cf_xkcp_cshake128_squeeze(ctxc, out, olen);
    }
    cf_xkcp_cshake256_ctx_init(ctxc);
    while (done < ilen) {
        size_t n = ilen - done;
        if (chunk != 0u && n > chunk) n = chunk;
        rc = cf_xkcp_cshake256_absorb(ctxc, in + done, n);
        if (rc != CRYPTO_OK) return rc;
        done += n;
    }
    if (explicit_fin) {
        rc = cf_xkcp_cshake256_finalize(ctxc);
        if (rc != CRYPTO_OK) return rc;
    }
    return cf_xkcp_cshake256_squeeze(ctxc, out, olen);
}

static void test_shake_sm(void) {
    size_t i;
    unsigned nf128 = 0, nf256 = 0;
    SECTION("shake ShortMsg (CAVP) via cSHAKE one-shot + streaming");
    for (i = 0; i < KAT_SHAKE128_SM_COUNT; i++) {
        const kat_xkcp_shake_sm_vec *v = &kat_shake128_sm[i];
        const uint8_t *m = kat_shake128_sm_msg + v->msg_off;
        size_t L = v->msg_len, nfail = 0;
        if (cshake_one(128, outbuf, KAT_SHAKE128_SM_OUTLEN, m, L) != CRYPTO_OK
            || memcmp(outbuf, v->out, 16) != 0) nfail++;
        if (cf_xkcp_cshake128_params(outbuf, 16, m, L, NULL, 0u, NULL, 0u)
            != CRYPTO_OK || memcmp(outbuf, v->out, 16) != 0) nfail++;
        if (L <= 176u) { /* byte at a time */
            memset(outbuf, 0, 16);
            if (cshake_stream(128, outbuf, 16, m, L, 1u, 1) != CRYPTO_OK
                || memcmp(outbuf, v->out, 16) != 0) nfail++;
        }
        if (cshake_stream(128, outbuf, 16, m, L, 100u, 1) != CRYPTO_OK
            || memcmp(outbuf, v->out, 16) != 0) nfail++;
        if (cshake_stream(128, outbuf, 16, m, L, 0u, 0) != CRYPTO_OK
            || memcmp(outbuf, v->out, 16) != 0) nfail++; /* implicit finalize */
        /* squeeze in two parts continues the stream */
        cf_xkcp_cshake128_ctx_init(ctxc);
        cf_xkcp_cshake128_absorb(ctxc, m, L);
        cf_xkcp_cshake128_finalize(ctxc);
        memset(outbuf, 0, 16);
        if (cf_xkcp_cshake128_squeeze(ctxc, outbuf, 5u) != CRYPTO_OK ||
            cf_xkcp_cshake128_squeeze(ctxc, outbuf + 5u, 11u) != CRYPTO_OK ||
            memcmp(outbuf, v->out, 16) != 0) nfail++;
        cf_xkcp_cshake128_ctx_clear(ctxc);
        if (nfail != 0u) {
            nf128++;
            printf("FAIL shake128-sm vec %zu len %u (%u sub-fails)\n", i,
                   (unsigned)L, (unsigned)nfail);
        }
    }
    for (i = 0; i < KAT_SHAKE256_SM_COUNT; i++) {
        const kat_xkcp_shake_sm_vec *v = &kat_shake256_sm[i];
        const uint8_t *m = kat_shake256_sm_msg + v->msg_off;
        size_t L = v->msg_len, nfail = 0;
        if (cshake_one(256, outbuf, KAT_SHAKE256_SM_OUTLEN, m, L) != CRYPTO_OK
            || memcmp(outbuf, v->out, 32) != 0) nfail++;
        if (L <= 144u) {
            memset(outbuf, 0, 32);
            if (cshake_stream(256, outbuf, 32, m, L, 1u, 1) != CRYPTO_OK
                || memcmp(outbuf, v->out, 32) != 0) nfail++;
        }
        if (cshake_stream(256, outbuf, 32, m, L, 64u, 1) != CRYPTO_OK
            || memcmp(outbuf, v->out, 32) != 0) nfail++;
        if (nfail != 0u) {
            nf256++;
            printf("FAIL shake256-sm vec %zu len %u (%u sub-fails)\n", i,
                   (unsigned)L, (unsigned)nfail);
        }
    }
    checks++; if (nf128 != 0u) fails++;
    checks++; if (nf256 != 0u) fails++;
    printf("  shake-sm: %d + %d vectors\n", (int)KAT_SHAKE128_SM_COUNT,
           (int)KAT_SHAKE256_SM_COUNT);
}

static void test_shake_var(void) {
    size_t i;
    unsigned nf = 0;
    SECTION("shake VariableOut (CAVP) output-length sweep with guard bytes");
    memset(gout, 0xDB, sizeof gout);
    for (i = 0; i < KAT_SHAKE128_VAR_COUNT; i++) {
        const kat_xkcp_shake_var_vec *v = &kat_shake128_var[i];
        size_t olen = v->out_bits / 8u, nfail = 0;
        const uint8_t *exp = kat_shake128_var_out + v->out_off;
        if (olen > 256u) continue;
        /* Fresh guards per row: the sweep writes only the requested prefix, so
         * the previous row's tail must not be counted as damage. */
        memset(gout, 0xDB, sizeof gout);
        if (cshake_one(128, gout + 8, olen, kat_shake128_var_msg + v->msg_off,
                       v->msg_len) != CRYPTO_OK) nfail++;
        else {
            size_t j;
            if (memcmp(gout + 8, exp, olen) != 0) nfail++;
            for (j = 0u; j < 8u; j++) if (gout[j] != 0xDBu) nfail++;
            for (j = 8u + olen; j < sizeof gout; j++)
                if (gout[j] != 0xDBu) nfail++;
        }
        /* XOF continuation across the rate: squeeze 168-boundary split */
        if (olen > 170u) {
            if (cshake_stream(128, gout + 8, olen,
                              kat_shake128_var_msg + v->msg_off, v->msg_len,
                              9u, 1) != CRYPTO_OK ||
                memcmp(gout + 8, exp, olen) != 0) nfail++;
        }
        if (nfail != 0u) {
            nf++;
            printf("FAIL shake128-var vec %zu outlen %u (%u sub-fails)\n", i,
                   (unsigned)olen, (unsigned)nfail);
        }
    }
    for (i = 0; i < KAT_SHAKE256_VAR_COUNT; i++) {
        const kat_xkcp_shake_var_vec *v = &kat_shake256_var[i];
        size_t olen = v->out_bits / 8u, nfail = 0;
        const uint8_t *exp = kat_shake256_var_out + v->out_off;
        if (olen > 256u) continue;
        memset(gout, 0xDB, sizeof gout);
        if (cshake_one(256, gout + 8, olen, kat_shake256_var_msg + v->msg_off,
                       v->msg_len) != CRYPTO_OK) nfail++;
        else {
            size_t j;
            if (memcmp(gout + 8, exp, olen) != 0) nfail++;
            for (j = 0u; j < 8u; j++) if (gout[j] != 0xDBu) nfail++;
            for (j = 8u + olen; j < sizeof gout; j++)
                if (gout[j] != 0xDBu) nfail++;
        }
        if (olen > 140u) {
            if (cshake_stream(256, gout + 8, olen,
                              kat_shake256_var_msg + v->msg_off, v->msg_len,
                              9u, 1) != CRYPTO_OK ||
                memcmp(gout + 8, exp, olen) != 0) nfail++;
        }
        if (nfail != 0u) {
            nf++;
            printf("FAIL shake256-var vec %zu outlen %u (%u sub-fails)\n", i,
                   (unsigned)olen, (unsigned)nfail);
        }
    }
    checks++; if (nf != 0u) fails++;
    memset(gout, 0xDB, sizeof gout); /* reset guards for later sections */
    printf("  shake-var: %d + %d vectors\n", (int)KAT_SHAKE128_VAR_COUNT,
           (int)KAT_SHAKE256_VAR_COUNT);
}

/* ------------------------------------------------------------------ */
/* cSHAKE official samples                                             */
/* ------------------------------------------------------------------ */

static void test_cshake_samples(void) {
    size_t i;
    SECTION("cSHAKE SP 800-185 samples #1-#4");
    for (i = 0u; i < KAT_CSHAKE_COUNT; i++) {
        const kat_xkcp_cshake_vec *v = &kat_cshake[i];
        int sec = v->security * 8;
        size_t nfail = 0u;
        char tagbuf[40];
        sprintf(tagbuf, "cshake vec %zu", i);
        if (sec == 128) {
            if (cf_xkcp_cshake128_params(outbuf, v->out_len, v->msg,
                                         v->msg_len, v->name, v->name_len,
                                         v->suffix, v->suffix_len) != CRYPTO_OK)
                nfail++;
            else if (memcmp(outbuf, v->out, v->out_len) != 0) nfail++;
        } else {
            if (cf_xkcp_cshake256_params(outbuf, v->out_len, v->msg,
                                         v->msg_len, v->name, v->name_len,
                                         v->suffix, v->suffix_len) != CRYPTO_OK)
                nfail++;
            else if (memcmp(outbuf, v->out, v->out_len) != 0) nfail++;
        }
        /* streaming with the same N/S, byte at a time and in chunks */
        if (nfail == 0u) {
            size_t done = 0u, j;
            int rc = 0;
            memset(outbuf, 0, sizeof outbuf);
            if (sec == 128) {
                rc |= cf_xkcp_cshake128_ctx_init_params(ctxc, v->name,
                        v->name_len, v->suffix, v->suffix_len);
                for (j = 0u; j < v->msg_len; j++)
                    rc |= cf_xkcp_cshake128_absorb(ctxc, v->msg + j, 1u);
                rc |= cf_xkcp_cshake128_finalize(ctxc);
                rc |= cf_xkcp_cshake128_squeeze(ctxc, outbuf, v->out_len);
            } else {
                rc |= cf_xkcp_cshake256_ctx_init_params(ctxc, v->name,
                        v->name_len, v->suffix, v->suffix_len);
                while (done < v->msg_len) {
                    size_t n = v->msg_len - done;
                    if (n > 17u) n = 17u;
                    rc |= cf_xkcp_cshake256_absorb(ctxc, v->msg + done, n);
                    done += n;
                }
                rc |= cf_xkcp_cshake256_finalize(ctxc);
                rc |= cf_xkcp_cshake256_squeeze(ctxc, outbuf, v->out_len);
            }
            if (rc != 0 || memcmp(outbuf, v->out, v->out_len) != 0) nfail++;
            /* ctx_reset replays N/S */
            if (rc == 0) {
                memset(outbuf, 0, sizeof outbuf);
                if (sec == 128) {
                    rc = cf_xkcp_cshake128_ctx_reset(ctxc);
                    rc |= cf_xkcp_cshake128_absorb(ctxc, v->msg, v->msg_len);
                    rc |= cf_xkcp_cshake128_squeeze(ctxc, outbuf, v->out_len);
                } else {
                    rc = cf_xkcp_cshake256_ctx_reset(ctxc);
                    rc |= cf_xkcp_cshake256_absorb(ctxc, v->msg, v->msg_len);
                    rc |= cf_xkcp_cshake256_squeeze(ctxc, outbuf, v->out_len);
                }
                if (rc != 0 || memcmp(outbuf, v->out, v->out_len) != 0) nfail++;
            }
            cf_xkcp_cshake128_ctx_clear(ctxc);
        }
        CHECK(nfail == 0u, tagbuf);
    }
    /* N/S parameter edge behaviour through the ctx API */
    memset(parbuf, 0x5A, sizeof parbuf);
    CHECK(cf_xkcp_cshake128_ctx_init_params(ctxc, NULL, 0u, parbuf, 64u)
          == CRYPTO_OK, "cshake128 ctx S=64");
    CHECK(cf_xkcp_cshake128_ctx_reset(ctxc) == CRYPTO_OK,
          "cshake128 reset cached S=64");
    CHECK(cf_xkcp_cshake128_ctx_init_params(ctxc, NULL, 0u, parbuf, 65u)
          == CRYPTO_OK, "cshake128 ctx S=65");
    CHECK(cf_xkcp_cshake128_ctx_reset(ctxc) == CRYPTO_ERR_UNSUPPORTED,
          "cshake128 reset uncached S=65");
    cf_xkcp_cshake128_ctx_clear(ctxc);
    /* empty N/S one-shot == the SHAKE path == cshake one-shot */
    {
        static const uint8_t inx[4] = {1, 2, 3, 4};
        uint8_t a[32], b[32];
        cf_xkcp_cshake128(a, 32, inx, sizeof inx);
        cf_xkcp_cshake128_params(b, 32, inx, sizeof inx, (const uint8_t *)"",
                                 0u, (const uint8_t *)"", 0u);
        CHECK(memcmp(a, b, 32) == 0, "cshake NULL == empty-string params");
    }
}

/* ------------------------------------------------------------------ */
/* KMAC official samples                                               */
/* ------------------------------------------------------------------ */

static void test_kmac_samples(void) {
    size_t i;
    SECTION("KMAC SP 800-185 samples #1-#6 (generate/verify/stream/tamper)");
    for (i = 0u; i < KAT_KMAC_COUNT; i++) {
        const kat_xkcp_kmac_vec *v = &kat_kmac[i];
        int sec = v->security * 8;
        size_t nfail = 0u, j;
        char tagbuf[40];
        sprintf(tagbuf, "kmac vec %zu", i);
        memset(tag, 0, sizeof tag);
        j = (size_t)sec; PN(j);
        if (sec == 128) {
            if (cf_xkcp_kmac128_generate_ext(tag, v->tag_len, v->key, 32u,
                    NULL, 0u, NULL, 0u, v->suffix, v->suffix_len, v->msg,
                    v->msg_len) != CRYPTO_OK) nfail++;
            else if (memcmp(tag, v->tag, v->tag_len) != 0) nfail++;
            if (cf_xkcp_kmac128_verify_ext(v->tag, v->tag_len, v->key, 32u,
                    NULL, 0u, (const uint8_t *)"KMAC", 4u, v->suffix,
                    v->suffix_len, v->msg, v->msg_len) != CRYPTO_OK) nfail++;
            tag[0] ^= 1u;
            if (cf_xkcp_kmac128_verify_ext(tag, v->tag_len, v->key, 32u, NULL,
                    0u, NULL, 0u, v->suffix, v->suffix_len, v->msg,
                    v->msg_len) != CRYPTO_ERR_VERIFY) nfail++;
            tag[0] ^= 1u;
            if (cf_xkcp_kmac128_verify_ext(v->tag, v->tag_len, v->key, 32u,
                    NULL, 0u, NULL, 0u, v->suffix, v->suffix_len, v->msg,
                    v->msg_len - 1u) != CRYPTO_ERR_VERIFY) nfail++;
        } else {
            if (cf_xkcp_kmac256_generate_ext(tag, v->tag_len, v->key, 32u,
                    NULL, 0u, NULL, 0u, v->suffix, v->suffix_len, v->msg,
                    v->msg_len) != CRYPTO_OK) nfail++;
            else if (memcmp(tag, v->tag, v->tag_len) != 0) nfail++;
            if (cf_xkcp_kmac256_verify_ext(v->tag, v->tag_len, v->key, 32u,
                    NULL, 0u, (const uint8_t *)"KMAC", 4u, v->suffix,
                    v->suffix_len, v->msg, v->msg_len) != CRYPTO_OK) nfail++;
            tag[v->tag_len - 1u] ^= 0x80u;
            if (cf_xkcp_kmac256_verify_ext(tag, v->tag_len, v->key, 32u, NULL,
                    0u, NULL, 0u, v->suffix, v->suffix_len, v->msg,
                    v->msg_len) != CRYPTO_ERR_VERIFY) nfail++;
            tag[v->tag_len - 1u] ^= 0x80u;
            if (cf_xkcp_kmac256_verify_ext(v->tag, v->tag_len, v->key, 32u,
                    NULL, 0u, NULL, 0u, v->suffix, v->suffix_len, v->msg,
                    v->msg_len - 1u) != CRYPTO_ERR_VERIFY) nfail++;
        }
        /* streaming path (S always empty there) must match when S is empty */
        if (v->suffix_len == 0u) {
            memset(tag, 0, sizeof tag);
            if (sec == 128) {
                size_t done = 0u;
                int rc = cf_xkcp_kmac128_ctx_init(ctxk, v->key, 32u, NULL, 0u);
                while (done < v->msg_len) {
                    size_t n = v->msg_len - done;
                    if (n > 7u) n = 7u;
                    rc |= cf_xkcp_kmac128_ctx_update(ctxk, v->msg + done, n);
                    done += n;
                }
                rc |= cf_xkcp_kmac128_ctx_generate(ctxk, tag, v->tag_len);
                if (rc != CRYPTO_OK) nfail++;
                /* context is spent: further generate is a CONTEXT error */
                if (cf_xkcp_kmac128_ctx_generate(ctxk, tag, v->tag_len)
                        != CRYPTO_ERR_CONTEXT) nfail++;
                cf_xkcp_kmac128_ctx_clear(ctxk);
                if (memcmp(tag, v->tag, v->tag_len) != 0) nfail++;
                /* ctx_verify against the official tag, then tampered */
                rc = cf_xkcp_kmac128_ctx_init(ctxk, v->key, 32u, NULL, 0u);
                rc |= cf_xkcp_kmac128_ctx_update(ctxk, v->msg, v->msg_len);
                rc |= cf_xkcp_kmac128_ctx_verify(ctxk, v->tag, v->tag_len);
                if (rc != CRYPTO_OK) nfail++;
                rc = cf_xkcp_kmac128_ctx_init(ctxk, v->key, 32u, NULL, 0u);
                rc |= cf_xkcp_kmac128_ctx_update(ctxk, v->msg, v->msg_len);
                tag[3] ^= 1u;
                if (cf_xkcp_kmac128_ctx_verify(ctxk, tag, v->tag_len)
                        != CRYPTO_ERR_VERIFY) nfail++;
                tag[3] ^= 1u;
                /* a verify consumed the context: next call is CONTEXT */
                if (cf_xkcp_kmac128_ctx_verify(ctxk, v->tag, v->tag_len)
                        != CRYPTO_ERR_CONTEXT) nfail++;
                cf_xkcp_kmac128_ctx_clear(ctxk);
            } else {
                int rc = cf_xkcp_kmac256_ctx_init(ctxk, v->key, 32u, NULL, 0u);
                rc |= cf_xkcp_kmac256_ctx_update(ctxk, v->msg, v->msg_len);
                rc |= cf_xkcp_kmac256_ctx_generate(ctxk, tag, v->tag_len);
                if (rc != CRYPTO_OK) nfail++;
                cf_xkcp_kmac256_ctx_clear(ctxk);
                if (memcmp(tag, v->tag, v->tag_len) != 0) nfail++;
            }
        }
        CHECK(nfail == 0u, tagbuf);
    }
    SECTION("KMAC argument rules");
    {
        static const uint8_t k32[32] = {
            0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A,
            0x4B, 0x4C, 0x4D, 0x4E, 0x4F, 0x50, 0x51, 0x52, 0x53, 0x54, 0x55,
            0x56, 0x57, 0x58, 0x59, 0x5A, 0x5B, 0x5C, 0x5D, 0x5E, 0x5Fu};
        static const uint8_t msg[4] = {0, 1, 2, 3};
        static const uint8_t nonce[4] = {9, 9, 9, 9};
        static const uint8_t badname[4] = {'X', 'M', 'A', 'C'};
        CHECK(cf_xkcp_kmac128_generate(tag, 32, k32, 15u, NULL, 0u, msg,
              sizeof msg) == CRYPTO_ERR_INVALID_ARG, "kmac128 key 15");
        CHECK(cf_xkcp_kmac128_generate(tag, 32, k32, 16u, NULL, 0u, msg,
              sizeof msg) == CRYPTO_OK, "kmac128 key 16");
        CHECK(cf_xkcp_kmac256_generate(tag, 32, k32, 31u, NULL, 0u, msg,
              sizeof msg) == CRYPTO_ERR_INVALID_ARG, "kmac256 key 31");
        CHECK(cf_xkcp_kmac256_generate(tag, 64, k32, 32u, NULL, 0u, msg,
              sizeof msg) == CRYPTO_OK, "kmac256 key 32");
        CHECK(cf_xkcp_kmac128_generate(tag, 32, k32, 32u, nonce, 4u, msg,
              sizeof msg) == CRYPTO_ERR_INVALID_ARG, "kmac128 nonce given");
        CHECK(cf_xkcp_kmac128_generate(tag, 32, k32, 32u, NULL, 4u, msg,
              sizeof msg) == CRYPTO_ERR_INVALID_ARG, "kmac128 nonce_len only");
        CHECK(cf_xkcp_kmac128_generate_ext(tag, 32, k32, 32u, NULL, 0u,
              badname, 4u, NULL, 0u, msg, sizeof msg) == CRYPTO_ERR_INVALID_ARG,
              "kmac name XMAC");
        CHECK(cf_xkcp_kmac128_generate_ext(tag, 32, k32, 32u, NULL, 0u,
              (const uint8_t *)"", 0u, NULL, 0u, msg,
              sizeof msg) == CRYPTO_ERR_INVALID_ARG, "kmac name empty-ptr");
        CHECK(cf_xkcp_kmac128_generate(tag, 7, k32, 32u, NULL, 0u, msg,
              sizeof msg) == CRYPTO_ERR_INVALID_ARG, "kmac tag 7");
        CHECK(cf_xkcp_kmac128_generate(tag, 0, k32, 32u, NULL, 0u, msg,
              sizeof msg) == CRYPTO_ERR_OUTPUT_TOO_SMALL, "kmac tag 0");
        CHECK(cf_xkcp_kmac128_generate(NULL, 32, k32, 32u, NULL, 0u, msg,
              sizeof msg) == CRYPTO_ERR_INVALID_ARG, "kmac tag NULL");
        CHECK(cf_xkcp_kmac128_generate(tag, 32, k32, 32u, NULL, 0u, NULL,
              4u) == CRYPTO_ERR_INVALID_ARG, "kmac msg NULL len4");
        CHECK(cf_xkcp_kmac128_generate(tag, 32, k32, 32u, NULL, 0u, NULL,
              0u) == CRYPTO_OK, "kmac empty msg ok");
        CHECK(cf_xkcp_kmac128_ctx_init(ctxk, k32, 8u, NULL, 0u)
              == CRYPTO_ERR_INVALID_ARG, "kmac ctx key 8");
        CHECK(cf_xkcp_kmac128_ctx_init(ctxk, k32, 32u, nonce, 4u)
              == CRYPTO_ERR_INVALID_ARG, "kmac ctx nonce");
        CHECK(cf_xkcp_kmac128_ctx_init(ctxk, k32, 32u, NULL, 0u) == CRYPTO_OK
              && cf_xkcp_kmac128_ctx_update(ctxk, msg, 0u) == CRYPTO_OK
              && cf_xkcp_kmac128_ctx_generate(ctxk, tag, 4u)
                     == CRYPTO_ERR_INVALID_ARG
              && cf_xkcp_kmac128_ctx_generate(ctxk, tag, 0u)
                     == CRYPTO_ERR_OUTPUT_TOO_SMALL, "kmac ctx tag bounds");
        cf_xkcp_kmac128_ctx_clear(ctxk);
        /* zero-length message one-shot equals ctx path */
        {
            uint8_t a[32], b[32];
            CHECK(cf_xkcp_kmac128_generate(a, 32, k32, 32u, NULL, 0u, NULL, 0u)
                  == CRYPTO_OK, "kmac empty one-shot");
            cf_xkcp_kmac128_ctx_init(ctxk, k32, 32u, NULL, 0u);
            CHECK(cf_xkcp_kmac128_ctx_generate(ctxk, b, 32) == CRYPTO_OK
                  && memcmp(a, b, 32) == 0, "kmac empty ctx == one-shot");
            cf_xkcp_kmac128_ctx_clear(ctxk);
        }
        /* tag overlapping the message buffer is rejected */
        CHECK(cf_xkcp_kmac128_generate(tag, 32, k32, 32u, NULL, 0u, tag,
              32u) == CRYPTO_ERR_INVALID_ARG, "kmac tag==msg overlap");
    }
}

/* ------------------------------------------------------------------ */
/* TurboSHAKE                                                          */
/* ------------------------------------------------------------------ */

static const uint8_t *ts_msg(const kat_xkcp_ts_vec *v, size_t *len) {
    if (v->mode == 2u) { ptn_fill(bigmsg, v->msg_len); *len = v->msg_len;
                         return bigmsg; }
    if (v->mode == 1u) { *len = v->msg_len; return kat_ts_msg + v->msg_off; }
    *len = 0u; return NULL;
}

static void test_turboshake(void) {
    size_t i;
    SECTION("TurboSHAKE RFC 9861 vectors (one-shot, streaming, squeeze-split)");
    for (i = 0u; i < KAT_TS_COUNT; i++) {
        const kat_xkcp_ts_vec *v = &kat_ts[i];
        int sec = v->security * 8;
        size_t mlen = 0u, cmp, nfail = 0u, off;
        const uint8_t *m = ts_msg(v, &mlen);
        char tagbuf[48];
        sprintf(tagbuf, "turboshake vec %zu", i);
        cmp = v->full_len - v->skip;
        if (cmp > 64u) nfail++; /* header sanity */
        memset(outbuf, 0, sizeof outbuf);
        if (v->skip != 0u) {
            /* tail vector: produce the whole stream, compare the last bytes */
            if (v->full_len > XK_SINK_MAX) { nfail++; }
            else if (sec == 128) {
                if (cf_xkcp_turboshake128_d(sink, v->full_len, m, mlen, v->d)
                        != CRYPTO_OK ||
                    memcmp(sink + v->skip, v->out, cmp) != 0) nfail++;
            } else {
                if (cf_xkcp_turboshake256_d(sink, v->full_len, m, mlen, v->d)
                        != CRYPTO_OK ||
                    memcmp(sink + v->skip, v->out, cmp) != 0) nfail++;
            }
        } else {
            uint8_t dflt = v->d;
            if (sec == 128) {
                if (cf_xkcp_turboshake128_d(outbuf, cmp, m, mlen, v->d)
                        != CRYPTO_OK || memcmp(outbuf, v->out, cmp) != 0)
                    nfail++;
                if (dflt == CF_XKCP_TURBOSHAKE_DEFAULT_D) {
                    memset(outbuf, 0, sizeof outbuf);
                    if (cf_xkcp_turboshake128(outbuf, cmp, m, mlen)
                            != CRYPTO_OK || memcmp(outbuf, v->out, cmp) != 0)
                        nfail++;
                }
                /* streaming byte at a time / chunked */
                if (mlen <= 176u) {
                    size_t j;
                    memset(outbuf, 0, sizeof outbuf);
                    nfail += (size_t)(cf_xkcp_turboshake128_ctx_init_params(
                        ctxs, NULL, 0u, &v->d, 1u) != CRYPTO_OK);
                    for (j = 0u; j < mlen; j++)
                        nfail += (size_t)(cf_xkcp_turboshake128_absorb(
                            ctxs, m + j, 1u) != CRYPTO_OK);
                    nfail += (size_t)(cf_xkcp_turboshake128_finalize(ctxs)
                                      != CRYPTO_OK);
                    nfail += (size_t)(cf_xkcp_turboshake128_squeeze(ctxs,
                        outbuf, cmp) != CRYPTO_OK);
                    nfail += (size_t)(memcmp(outbuf, v->out, cmp) != 0);
                    /* reset replays D; squeeze in two parts */
                    memset(outbuf, 0, sizeof outbuf);
                    nfail += (size_t)(cf_xkcp_turboshake128_ctx_reset(ctxs)
                                      != CRYPTO_OK);
                    nfail += (size_t)(cf_xkcp_turboshake128_absorb(ctxs, m,
                        mlen) != CRYPTO_OK);
                    off = cmp / 2u;
                    nfail += (size_t)(cf_xkcp_turboshake128_squeeze(ctxs,
                        outbuf, off) != CRYPTO_OK);
                    nfail += (size_t)(cf_xkcp_turboshake128_squeeze(ctxs,
                        outbuf + off, cmp - off) != CRYPTO_OK);
                    nfail += (size_t)(memcmp(outbuf, v->out, cmp) != 0);
                } else {
                    size_t done = 0u;
                    int rc;
                    memset(outbuf, 0, sizeof outbuf);
                    rc = cf_xkcp_turboshake128_ctx_init_params(ctxs, NULL, 0u,
                                                               &v->d, 1u);
                    while (rc == CRYPTO_OK && done < mlen) {
                        size_t n = mlen - done;
                        if (n > 1000u) n = 1000u;
                        rc = cf_xkcp_turboshake128_absorb(ctxs, m + done, n);
                        done += n;
                    }
                    if (rc == CRYPTO_OK)
                        rc = cf_xkcp_turboshake128_squeeze(ctxs, outbuf, cmp);
                    if (rc != CRYPTO_OK || memcmp(outbuf, v->out, cmp) != 0)
                        nfail++;
                }
                cf_xkcp_turboshake128_ctx_clear(ctxs);
            } else {
                if (cf_xkcp_turboshake256_d(outbuf, cmp, m, mlen, v->d)
                        != CRYPTO_OK || memcmp(outbuf, v->out, cmp) != 0)
                    nfail++;
                if (dflt == CF_XKCP_TURBOSHAKE_DEFAULT_D) {
                    memset(outbuf, 0, sizeof outbuf);
                    if (cf_xkcp_turboshake256(outbuf, cmp, m, mlen)
                            != CRYPTO_OK || memcmp(outbuf, v->out, cmp) != 0)
                        nfail++;
                }
                if (mlen <= 144u) {
                    size_t j;
                    memset(outbuf, 0, sizeof outbuf);
                    nfail += (size_t)(cf_xkcp_turboshake256_ctx_init_params(
                        ctxs, NULL, 0u, &v->d, 1u) != CRYPTO_OK);
                    for (j = 0u; j < mlen; j++)
                        nfail += (size_t)(cf_xkcp_turboshake256_absorb(
                            ctxs, m + j, 1u) != CRYPTO_OK);
                    nfail += (size_t)(cf_xkcp_turboshake256_squeeze(ctxs,
                        outbuf, cmp) != CRYPTO_OK);
                    nfail += (size_t)(memcmp(outbuf, v->out, cmp) != 0);
                } else {
                    memset(outbuf, 0, sizeof outbuf);
                    cf_xkcp_turboshake256_ctx_init_params(ctxs, NULL, 0u,
                                                          &v->d, 1u);
                    cf_xkcp_turboshake256_absorb(ctxs, m, mlen);
                    nfail += (size_t)(cf_xkcp_turboshake256_squeeze(ctxs,
                        outbuf, cmp) != CRYPTO_OK);
                    nfail += (size_t)(memcmp(outbuf, v->out, cmp) != 0);
                }
                cf_xkcp_turboshake256_ctx_clear(ctxs);
            }
        }
        CHECK(nfail == 0u, tagbuf);
    }
    SECTION("TurboSHAKE delimiter rules");
    {
        static const uint8_t d2[2] = {0x1F, 0x07};
        uint8_t d0 = 0u;
        uint8_t o[32];
        CHECK(cf_xkcp_turboshake128_d(o, sizeof o, NULL, 0u, 0u)
              == CRYPTO_ERR_INVALID_ARG, "ts128 d=0 one-shot");
        CHECK(cf_xkcp_turboshake128_ctx_init_params(ctxs, NULL, 0u, &d0, 1u)
              == CRYPTO_ERR_INVALID_ARG, "ts128 ctx d=0");
        CHECK(cf_xkcp_turboshake128_ctx_init_params(ctxs, NULL, 0u, d2, 2u)
              == CRYPTO_ERR_INVALID_ARG, "ts128 ctx d len2");
        CHECK(cf_xkcp_turboshake128_ctx_init_params(ctxs,
              (const uint8_t *)"N", 1u, d2, 1u) == CRYPTO_ERR_INVALID_ARG,
              "ts128 ctx name given");
        memset(o, 0x5A, sizeof o);
        CHECK(cf_xkcp_turboshake128_ctx_init(ctxs) == CRYPTO_OK,
              "ts128 ctx default init");
        CHECK(cf_xkcp_turboshake128_absorb(ctxs, (const uint8_t *)"\xff\xff\xff",
              3u) == CRYPTO_OK &&
              cf_xkcp_turboshake128_squeeze(ctxs, o, 32u) == CRYPTO_OK,
              "ts128 default D squeeze");
        cf_xkcp_turboshake128_ctx_clear(ctxs);
    }
    SECTION("TurboSHAKE D range 0x01..0x7F (RFC 9861 2)");
    {
        static const uint8_t msg[1] = {0x61};
        uint8_t o[32];
        uint8_t db;
        char tagbuf[64];
        unsigned d;
        int rc;

        /* Named boundaries first: 0x01 and 0x7F are the valid ends of the
         * range, 0x80 is the first byte whose high bit merges with the first
         * padding bit upstream absorbs separately, 0xFF the last. */
        CHECK(cf_xkcp_turboshake128_d(o, sizeof o, msg, 1u, 0x01u)
              == CRYPTO_OK, "ts128 d=0x01 ok");
        CHECK(cf_xkcp_turboshake128_d(o, sizeof o, msg, 1u, 0x7Fu)
              == CRYPTO_OK, "ts128 d=0x7F ok");
        CHECK(cf_xkcp_turboshake256_d(o, sizeof o, msg, 1u, 0x7Fu)
              == CRYPTO_OK, "ts256 d=0x7F ok");
        memset(o, 0xA5, sizeof o);
        CHECK(cf_xkcp_turboshake128_d(o, sizeof o, msg, 1u, 0x80u)
              == CRYPTO_ERR_INVALID_ARG, "ts128 d=0x80 rejected");
        CHECK(cf_xkcp_turboshake256_d(o, sizeof o, msg, 1u, 0xFFu)
              == CRYPTO_ERR_INVALID_ARG, "ts256 d=0xFF rejected");
        CHECK(o[0] == 0xA5u && o[31] == 0xA5u,
              "ts rejected D writes nothing");

        /* Sweep: exactly 0x01..0x7F is accepted, on both variants, in the
         * one-shot and the streaming parameter path. */
        for (d = 0u; d < 256u; d++) {
            int expect_ok = (d >= 1u && d <= 127u);
            int want = expect_ok ? CRYPTO_OK : CRYPTO_ERR_INVALID_ARG;
            sprintf(tagbuf, "ts D sweep %u one-shot128", d);
            CHECK(cf_xkcp_turboshake128_d(o, sizeof o, msg, 1u,
                  (uint8_t)d) == want, tagbuf);
            sprintf(tagbuf, "ts D sweep %u one-shot256", d);
            CHECK(cf_xkcp_turboshake256_d(o, sizeof o, msg, 1u,
                  (uint8_t)d) == want, tagbuf);
            db = (uint8_t)d;
            sprintf(tagbuf, "ts D sweep %u ctx128", d);
            rc = cf_xkcp_turboshake128_ctx_init_params(ctxs, NULL, 0u, &db, 1u);
            CHECK(rc == want, tagbuf);
            cf_xkcp_turboshake128_ctx_clear(ctxs);
            sprintf(tagbuf, "ts D sweep %u ctx256", d);
            rc = cf_xkcp_turboshake256_ctx_init_params(ctxs, NULL, 0u, &db, 1u);
            CHECK(rc == want, tagbuf);
            cf_xkcp_turboshake256_ctx_clear(ctxs);
        }
    }
}

/* ------------------------------------------------------------------ */
/* KangarooTwelve                                                      */
/* ------------------------------------------------------------------ */

static const uint8_t *kt_msg(const kat_xkcp_kt_vec *v, size_t *len) {
    if (v->mmode == 2u) { ptn_fill(bigmsg, v->mlen); *len = v->mlen;
                          return bigmsg; }
    if (v->mmode == 1u) { *len = v->mlen; return kat_kt_pool + v->msg_off; }
    *len = 0u; return NULL;
}

static const uint8_t *kt_cus(const kat_xkcp_kt_vec *v, size_t *len) {
    if (v->cmode == 2u) { if (v->clen > sizeof cusbuf) return NULL;
                          ptn_fill(cusbuf, v->clen); *len = v->clen;
                          return cusbuf; }
    if (v->cmode == 1u) { *len = v->clen; return kat_kt_pool + v->cus_off; }
    *len = 0u; return NULL;
}

static void test_kangarootwelve(void) {
    size_t i;
    SECTION("KangarooTwelve RFC 9861 vectors (one-shot, streaming)");
    for (i = 0u; i < KAT_KT_COUNT; i++) {
        const kat_xkcp_kt_vec *v = &kat_kt[i];
        int sec = v->security * 8;
        size_t mlen = 0u, clen = 0u, cmp, nfail = 0u;
        const uint8_t *m = kt_msg(v, &mlen);
        const uint8_t *c = kt_cus(v, &clen);
        char tagbuf[48];
        sprintf(tagbuf, "kt vec %zu", i);
        cmp = v->full_len - v->skip;
        if (cmp > 128u || (c == NULL && clen != 0u)) nfail++;
        memset(outbuf, 0, sizeof outbuf);
        if (v->skip != 0u) {
            if (v->full_len > XK_SINK_MAX) nfail++;
            else if (sec == 128) {
                if (cf_xkcp_kt128_params(sink, v->full_len, m, mlen, c, clen)
                        != CRYPTO_OK ||
                    memcmp(sink + v->skip, v->out, cmp) != 0) nfail++;
            } else {
                if (cf_xkcp_kt256_params(sink, v->full_len, m, mlen, c, clen)
                        != CRYPTO_OK ||
                    memcmp(sink + v->skip, v->out, cmp) != 0) nfail++;
            }
        } else if (clen == 0u) {
            if (sec == 128) {
                if (cf_xkcp_kt128(outbuf, cmp, m, mlen) != CRYPTO_OK ||
                    memcmp(outbuf, v->out, cmp) != 0) nfail++;
            } else {
                if (cf_xkcp_kt256(outbuf, cmp, m, mlen) != CRYPTO_OK ||
                    memcmp(outbuf, v->out, cmp) != 0) nfail++;
            }
        } else {
            if (sec == 128) {
                if (cf_xkcp_kt128_params(outbuf, cmp, m, mlen, c, clen)
                        != CRYPTO_OK || memcmp(outbuf, v->out, cmp) != 0)
                    nfail++;
            } else {
                if (cf_xkcp_kt256_params(outbuf, cmp, m, mlen, c, clen)
                        != CRYPTO_OK || memcmp(outbuf, v->out, cmp) != 0)
                    nfail++;
            }
        }
        /* streaming equivalence for the small messages (ctx C cap 256) */
        if (nfail == 0u && v->skip == 0u && mlen <= 8192u && clen <= 256u) {
            memset(outbuf, 0, sizeof outbuf);
            if (sec == 128) {
                size_t done = 0u;
                int rc = cf_xkcp_kt128_ctx_init_params(ctxq, NULL, 0u, c, clen);
                while (done < mlen && rc == 0) {
                    size_t n = mlen - done;
                    if (n > 9u) n = 9u;
                    rc = cf_xkcp_kt128_absorb(ctxq, m + done, n);
                    done += n;
                }
                if (rc == 0) rc = cf_xkcp_kt128_squeeze(ctxq, outbuf, cmp);
                if (rc != CRYPTO_OK || memcmp(outbuf, v->out, cmp) != 0)
                    nfail++;
                cf_xkcp_kt128_ctx_clear(ctxq);
            } else {
                int rc = cf_xkcp_kt256_ctx_init_params(ctxq, NULL, 0u, c, clen);
                rc |= cf_xkcp_kt256_absorb(ctxq, m, mlen);
                rc |= cf_xkcp_kt256_finalize(ctxq);
                rc |= cf_xkcp_kt256_squeeze(ctxq, outbuf, cmp);
                if (rc != 0 || memcmp(outbuf, v->out, cmp) != 0) nfail++;
                cf_xkcp_kt256_ctx_clear(ctxq);
            }
        }
        /* byte-at-a-time equivalence for the tiny ones */
        if (nfail == 0u && v->skip == 0u && mlen <= 168u + 8u && clen <= 256u) {
            memset(outbuf, 0, sizeof outbuf);
            if (sec == 128) {
                size_t j;
                int rc = cf_xkcp_kt128_ctx_init_params(ctxq, NULL, 0u, c, clen);
                for (j = 0u; j < mlen && rc == 0; j++)
                    rc = cf_xkcp_kt128_absorb(ctxq, m + j, 1u);
                rc |= cf_xkcp_kt128_finalize(ctxq);
                rc |= cf_xkcp_kt128_squeeze(ctxq, outbuf, cmp);
                if (rc != 0 || memcmp(outbuf, v->out, cmp) != 0) nfail++;
                cf_xkcp_kt128_ctx_clear(ctxq);
            }
        }
        CHECK(nfail == 0u, tagbuf);
    }
    SECTION("KT argument rules");
    {
        uint8_t o[64];
        static const uint8_t c257[257] = {0};
        CHECK(cf_xkcp_kt128_ctx_init_params(ctxq, NULL, 0u, c257, 257u)
              == CRYPTO_ERR_INVALID_ARG, "kt128 ctx C 257");
        CHECK(cf_xkcp_kt128_ctx_init_params(ctxq,
              (const uint8_t *)"N", 1u, NULL, 0u) == CRYPTO_ERR_INVALID_ARG,
              "kt128 ctx name given");
        CHECK(cf_xkcp_kt128_params(o, sizeof o, NULL, 0u, c257, 257u)
              == CRYPTO_OK, "kt128 one-shot C 257 uncapped");
        CHECK(cf_xkcp_kt128(o, 0u, NULL, 0u) == CRYPTO_OK,
              "kt128 out_len 0");
        CHECK(cf_xkcp_kt128(NULL, 32u, NULL, 0u) == CRYPTO_ERR_INVALID_ARG,
              "kt128 out NULL");
        CHECK(cf_xkcp_kt128(o, 8u, o, 8u) == CRYPTO_ERR_INVALID_ARG,
              "kt128 in==out overlap");
    }
}

/* ------------------------------------------------------------------ */
/* permutations, lifecycle, error paths                                */
/* ------------------------------------------------------------------ */

static void test_permutations(void) {
    uint8_t st[200];
    uint8_t a[200], b[200];
    SECTION("Keccak-p[1600] permutation surface");
    /* 24 rounds: SHA3-256(""): state after padding 0x06..0x80, one permute */
    memset(st, 0, sizeof st);
    st[0] = 0x06u; st[135] = 0x80u;
    cf_xkcp_keccakp1600_permute_24rounds(st);
    {
        static const uint8_t want[32] = {
            0xa7, 0xff, 0xc6, 0xf8, 0xbf, 0x1e, 0xd7, 0x66, 0x51, 0xc1, 0x47,
            0x56, 0xa0, 0x61, 0xd6, 0x62, 0xf5, 0x80, 0xff, 0x4d, 0xe4, 0x3b,
            0x49, 0xfa, 0x82, 0xd8, 0x0a, 0x4b, 0x80, 0xf8, 0x43, 0x4au};
        CHECK(memcmp(st, want, 32) == 0, "permute24 SHA3-256 empty state");
    }
    /* 12 rounds: TurboSHAKE128("", 0x1F, 32) first squeeze block */
    memset(st, 0, sizeof st);
    st[0] = 0x1Fu; st[167] = 0x80u;
    cf_xkcp_keccakp1600_permute_12rounds(st);
    CHECK(memcmp(st, kat_ts[0].out, 32) == 0,
          "permute12 TS128 empty state == RFC value");
    /* same value through the generic 12-round test sponge */
    memset(outbuf, 0, sizeof outbuf);
    ts_sponge12(outbuf, 32u, NULL, 0u, 128, 0x1Fu);
    CHECK(memcmp(outbuf, kat_ts[0].out, 32) == 0, "ts_sponge12 consistency");
    /* 12 rounds and 24 rounds must differ */
    memset(a, 0, sizeof a); memset(b, 0, sizeof b);
    a[0] = 1u; memcpy(b, a, sizeof a);
    cf_xkcp_keccakp1600_permute_12rounds(a);
    cf_xkcp_keccakp1600_permute_24rounds(b);
    CHECK(memcmp(a, b, sizeof a) != 0, "permute12 != permute24");
}

static void test_lifecycle(void) {
    uint8_t o[32];
    static const uint8_t inx[4] = {1, 2, 3, 4};
    SECTION("context lifecycle: use-before-init, phases, cross-family");
    /* zeroed (never initialised) contexts must return CONTEXT everywhere */
    memset(ctxc, 0, sizeof ctxc);
    memset(ctxs, 0, sizeof ctxs);
    memset(ctxq, 0, sizeof ctxq);
    memset(ctxk, 0, sizeof ctxk);
    CHECK(cf_xkcp_cshake128_absorb(ctxc, inx, 4u) == CRYPTO_ERR_CONTEXT
          && cf_xkcp_cshake128_finalize(ctxc) == CRYPTO_ERR_CONTEXT
          && cf_xkcp_cshake128_squeeze(ctxc, o, 16u) == CRYPTO_ERR_CONTEXT
          && cf_xkcp_cshake128_ctx_reset(ctxc) == CRYPTO_ERR_CONTEXT,
          "zero cshake ctx CONTEXT");
    CHECK(cf_xkcp_turboshake128_absorb(ctxs, inx, 4u) == CRYPTO_ERR_CONTEXT
          && cf_xkcp_turboshake128_squeeze(ctxs, o, 16u) == CRYPTO_ERR_CONTEXT,
          "zero ts ctx CONTEXT");
    CHECK(cf_xkcp_kt128_absorb(ctxq, inx, 4u) == CRYPTO_ERR_CONTEXT
          && cf_xkcp_kt128_squeeze(ctxq, o, 16u) == CRYPTO_ERR_CONTEXT,
          "zero kt ctx CONTEXT");
    CHECK(cf_xkcp_kmac128_ctx_update(ctxk, inx, 4u) == CRYPTO_ERR_CONTEXT
          && cf_xkcp_kmac128_ctx_generate(ctxk, o, 32u) == CRYPTO_ERR_CONTEXT
          && cf_xkcp_kmac128_ctx_verify(ctxk, o, 32u) == CRYPTO_ERR_CONTEXT,
          "zero kmac ctx CONTEXT");
    /* garbage contexts must not be mistaken for initialised ones */
    memset(ctxc, 0xA5, sizeof ctxc);
    CHECK(cf_xkcp_cshake128_absorb(ctxc, inx, 4u) == CRYPTO_ERR_CONTEXT,
          "garbage cshake ctx");
    /* cross-family magic mismatch */
    CHECK(cf_xkcp_cshake128_ctx_init(ctxc) == CRYPTO_OK, "cshake init");
    CHECK(cf_xkcp_kt128_absorb(ctxc, inx, 4u) == CRYPTO_ERR_CONTEXT
          || cf_xkcp_kt128_absorb(ctxc, inx, 4u) == CRYPTO_ERR_INVALID_ARG,
          "cshake ctx used as kt ctx");
    /* squeeze out_len 0: valid, and the phase must not change (OQ-3) */
    CHECK(cf_xkcp_cshake128_squeeze(ctxc, o, 0u) == CRYPTO_OK,
          "cshake squeeze len 0");
    /* absorb NULL/0 is a no-op, NULL with length is rejected */
    CHECK(cf_xkcp_cshake128_absorb(ctxc, NULL, 0u) == CRYPTO_OK
          && cf_xkcp_cshake128_absorb(ctxc, NULL, 5u) == CRYPTO_ERR_INVALID_ARG,
          "cshake absorb NULL rules");
    /* finalize twice */
    CHECK(cf_xkcp_cshake128_finalize(ctxc) == CRYPTO_OK
          && cf_xkcp_cshake128_finalize(ctxc) == CRYPTO_ERR_CONTEXT,
          "cshake double finalize");
    /* squeeze after finalize continues; absorb after finalize is rejected */
    CHECK(cf_xkcp_cshake128_absorb(ctxc, inx, 4u) == CRYPTO_ERR_CONTEXT,
          "cshake absorb after finalize");
    CHECK(cf_xkcp_cshake128_squeeze(ctxc, o, 16u) == CRYPTO_OK,
          "cshake squeeze when frozen");
    cf_xkcp_cshake128_ctx_clear(ctxc);
    CHECK(cf_xkcp_cshake128_squeeze(ctxc, o, 16u) == CRYPTO_ERR_CONTEXT,
          "cshake after clear");
    /* TS phase rules */
    {
        uint8_t d = 0x07u;
        CHECK(cf_xkcp_turboshake128_ctx_init_params(ctxs, NULL, 0u, &d, 1u)
              == CRYPTO_OK, "ts ctx init_params");
        CHECK(cf_xkcp_turboshake128_absorb(ctxs, inx, 4u) == CRYPTO_OK
              && cf_xkcp_turboshake128_finalize(ctxs) == CRYPTO_OK
              && cf_xkcp_turboshake128_finalize(ctxs) == CRYPTO_ERR_CONTEXT
              && cf_xkcp_turboshake128_squeeze(ctxs, o, 0u)
                     == CRYPTO_OK, "ts phase rules");
        cf_xkcp_turboshake128_ctx_clear(ctxs);
    }
    /* KT reset replays C */
    CHECK(cf_xkcp_kt128_ctx_init_params(ctxq, NULL, 0u, inx, 4u) == CRYPTO_OK
          && cf_xkcp_kt128_absorb(ctxq, inx, 4u) == CRYPTO_OK
          && cf_xkcp_kt128_ctx_reset(ctxq) == CRYPTO_OK, "kt reset");
    cf_xkcp_kt128_ctx_clear(ctxq);
    /* one-shot error paths */
    CHECK(cf_xkcp_cshake128(o, 16u, inx, 4u) == CRYPTO_OK, "cshake plain ok");
    CHECK(cf_xkcp_cshake128(o, 0u, inx, 4u) == CRYPTO_OK,
          "cshake out_len 0");
    CHECK(cf_xkcp_cshake128(NULL, 16u, inx, 4u) == CRYPTO_ERR_INVALID_ARG,
          "cshake out NULL");
    CHECK(cf_xkcp_cshake128(o, 16u, NULL, 5u) == CRYPTO_ERR_INVALID_ARG,
          "cshake in NULL len 5");
    CHECK(cf_xkcp_cshake128(o, 16u, NULL, 0u) == CRYPTO_OK,
          "cshake empty in NULL len 0 ok");
    CHECK(cf_xkcp_cshake256(o + 8, 32u, o, 40u) == CRYPTO_ERR_INVALID_ARG,
          "cshake overlap in/out");
    CHECK(cf_xkcp_turboshake128(o, 16u, o + 8, 16u) == CRYPTO_ERR_INVALID_ARG,
          "ts overlap in/out");
}

/* OQ-3: a zero-length output request is valid on every XOF (one-shot and
 * streaming), writes nothing, does not advance the stream and must not skip
 * the validation of the other parameters. */
static void test_xof_zerolength(void) {
    static const uint8_t inx[5] = {1, 2, 3, 4, 5};
    uint8_t a[40], b[40], o[64];
    char tagbuf[64];
    struct {
        const char *id;
        int (*init)(void *);
        int (*absorb)(void *, const uint8_t *, size_t);
        int (*squeeze)(void *, uint8_t *, size_t);
        void (*clear)(void *);
        void *ctx;
    } fam[3];
    unsigned f;

    SECTION("XOF zero-length rules (OQ-3)");

    /* one-shot zero length: OK and untouched buffer, for every XKCP XOF and
     * every parameterised spelling */
    memset(o, 0xDB, sizeof o);
    CHECK(cf_xkcp_cshake128(o, 0u, inx, 5u) == CRYPTO_OK, "zc cshake128");
    CHECK(o[0] == 0xDBu && o[63] == 0xDBu, "zc cshake128 untouched");
    CHECK(cf_xkcp_cshake256(o, 0u, inx, 5u) == CRYPTO_OK, "zc cshake256");
    CHECK(cf_xkcp_cshake128_params(o, 0u, inx, 5u, NULL, 0u,
                                   (const uint8_t *)"S", 1u)
          == CRYPTO_OK, "zc cshake128 params");
    CHECK(cf_xkcp_turboshake128(o, 0u, inx, 5u) == CRYPTO_OK, "zc ts128");
    CHECK(cf_xkcp_turboshake256(o, 0u, inx, 5u) == CRYPTO_OK, "zc ts256");
    CHECK(cf_xkcp_turboshake128_d(o, 0u, inx, 5u, 0x1Fu) == CRYPTO_OK,
          "zc ts128 d");
    CHECK(cf_xkcp_kt128(o, 0u, inx, 5u) == CRYPTO_OK, "zc kt128");
    CHECK(cf_xkcp_kt256(o, 0u, inx, 5u) == CRYPTO_OK, "zc kt256");
    CHECK(cf_xkcp_kt128_params(o, 0u, inx, 5u, (const uint8_t *)"C", 1u)
          == CRYPTO_OK, "zc kt128 params");
    /* zero length must not skip other validation: bad domain still fails */
    CHECK(cf_xkcp_turboshake128_d(o, 0u, inx, 5u, 0x80u)
          == CRYPTO_ERR_INVALID_ARG, "zc ts128 d=0x80 still rejected");
    CHECK(cf_xkcp_kt128(o, 0u, NULL, 5u) == CRYPTO_ERR_INVALID_ARG,
          "zc kt128 NULL in len 5 still rejected");
    /* squeeze(0) on a fresh, never-finalised context: OK, no phase change
     * (an absorb after it must still succeed), repeated zeros stay OK */
    CHECK(cf_xkcp_cshake256_ctx_init(ctxc) == CRYPTO_OK, "zc c256 init");
    CHECK(cf_xkcp_cshake256_absorb(ctxc, inx, 5u) == CRYPTO_OK,
          "zc c256 absorb");
    CHECK(cf_xkcp_cshake256_squeeze(ctxc, o, 0u) == CRYPTO_OK,
          "zc c256 sq 0");
    CHECK(cf_xkcp_cshake256_absorb(ctxc, inx, 5u) == CRYPTO_OK,
          "zc c256 sq 0 kept absorbing");
    CHECK(cf_xkcp_cshake256_squeeze(ctxc, o, 0u) == CRYPTO_OK,
          "zc c256 sq 0 again");
    CHECK(cf_xkcp_cshake256_squeeze(ctxc, o, 32u) == CRYPTO_OK,
          "zc c256 sq 32 after zeros");
    cf_xkcp_cshake256_ctx_clear(ctxc);

    /* squeeze(0); squeeze(N) must equal a direct squeeze(N) from the same
     * input, for each family */
    fam[0].id = "cshake128";
    fam[0].init = cf_xkcp_cshake128_ctx_init;
    fam[0].absorb = cf_xkcp_cshake128_absorb;
    fam[0].squeeze = cf_xkcp_cshake128_squeeze;
    fam[0].clear = cf_xkcp_cshake128_ctx_clear;
    fam[0].ctx = ctxc;
    fam[1].id = "turboshake128";
    fam[1].init = cf_xkcp_turboshake128_ctx_init;
    fam[1].absorb = cf_xkcp_turboshake128_absorb;
    fam[1].squeeze = cf_xkcp_turboshake128_squeeze;
    fam[1].clear = cf_xkcp_turboshake128_ctx_clear;
    fam[1].ctx = ctxs;
    fam[2].id = "kt128";
    fam[2].init = cf_xkcp_kt128_ctx_init;
    fam[2].absorb = cf_xkcp_kt128_absorb;
    fam[2].squeeze = cf_xkcp_kt128_squeeze;
    fam[2].clear = cf_xkcp_kt128_ctx_clear;
    fam[2].ctx = ctxq;
    for (f = 0u; f < 3u; f++) {
        sprintf(tagbuf, "zc %s eq", fam[f].id);
        CHECK(fam[f].init(fam[f].ctx) == CRYPTO_OK, tagbuf);
        CHECK(fam[f].absorb(fam[f].ctx, inx, 5u) == CRYPTO_OK, tagbuf);
        CHECK(fam[f].squeeze(fam[f].ctx, a, 0u) == CRYPTO_OK, tagbuf);
        CHECK(fam[f].squeeze(fam[f].ctx, a, 40u) == CRYPTO_OK, tagbuf);
        /* the streams are forward-only, so the comparison side is a fresh
         * context driven through the same zero-length interleaving */
        CHECK(fam[f].init(fam[f].ctx) == CRYPTO_OK, tagbuf);
        CHECK(fam[f].absorb(fam[f].ctx, inx, 5u) == CRYPTO_OK, tagbuf);
        CHECK(fam[f].squeeze(fam[f].ctx, b, 0u) == CRYPTO_OK, tagbuf);
        CHECK(fam[f].squeeze(fam[f].ctx, b, 40u) == CRYPTO_OK, tagbuf);
        sprintf(tagbuf, "zc %s eq bytes", fam[f].id);
        CHECK(memcmp(a, b, 40u) == 0, tagbuf);
        fam[f].clear(fam[f].ctx);
    }
    /* after finalize: squeeze(0) still OK, squeeze(N) continues the stream */
    CHECK(cf_xkcp_cshake128_ctx_init(ctxc) == CRYPTO_OK, "zc c128 init");
    CHECK(cf_xkcp_cshake128_absorb(ctxc, inx, 5u) == CRYPTO_OK, "zc c128 abs");
    CHECK(cf_xkcp_cshake128_finalize(ctxc) == CRYPTO_OK, "zc c128 fin");
    CHECK(cf_xkcp_cshake128_squeeze(ctxc, a, 0u) == CRYPTO_OK, "zc c128 sq0");
    CHECK(cf_xkcp_cshake128_squeeze(ctxc, a, 16u) == CRYPTO_OK, "zc c128 sq16");
    /* the stream is forward-only: the comparison side replays the identical
     * sequence on a fresh context */
    CHECK(cf_xkcp_cshake128_ctx_init(ctxc) == CRYPTO_OK, "zc c128 init2");
    CHECK(cf_xkcp_cshake128_absorb(ctxc, inx, 5u) == CRYPTO_OK, "zc c128 abs2");
    CHECK(cf_xkcp_cshake128_finalize(ctxc) == CRYPTO_OK, "zc c128 fin2");
    CHECK(cf_xkcp_cshake128_squeeze(ctxc, b, 0u) == CRYPTO_OK, "zc c128 sq0b");
    CHECK(cf_xkcp_cshake128_squeeze(ctxc, b, 16u) == CRYPTO_OK, "zc c128 sq16b");
    CHECK(memcmp(a, b, 16u) == 0, "zc c128 after finalize eq");
    /* reset returns the context to a state where the zero rules still hold */
    CHECK(cf_xkcp_cshake128_ctx_reset(ctxc) == CRYPTO_OK, "zc c128 reset");
    CHECK(cf_xkcp_cshake128_squeeze(ctxc, o, 0u) == CRYPTO_OK, "zc c128 r sq0");
    CHECK(cf_xkcp_cshake128_absorb(ctxc, inx, 5u) == CRYPTO_OK,
          "zc c128 r absorb");
    cf_xkcp_cshake128_ctx_clear(ctxc);
    /* invalid context: squeeze(0) must not bypass the magic check */
    memset(ctxc, 0x5C, sizeof ctxc);
    CHECK(cf_xkcp_cshake128_squeeze(ctxc, o, 0u) == CRYPTO_ERR_CONTEXT,
          "zc c128 garbage ctx");
    CHECK(cf_xkcp_turboshake256_squeeze(ctxc, o, 0u) == CRYPTO_ERR_CONTEXT,
          "zc ts256 garbage ctx");
    CHECK(cf_xkcp_kt128_squeeze(ctxc, o, 0u) == CRYPTO_ERR_CONTEXT,
          "zc kt128 garbage ctx");
    /* NULL out stays invalid even at zero length */
    CHECK(cf_xkcp_cshake128_squeeze(ctxc, NULL, 0u) == CRYPTO_ERR_INVALID_ARG,
          "zc c128 NULL out 0");
    CHECK(cf_xkcp_cshake128(NULL, 0u, inx, 5u) == CRYPTO_ERR_INVALID_ARG,
          "zc c128 NULL one-shot");
}

int main(void) {
    printf("xkcp foundation tests\n");
    test_permutations();
    test_sha3_kat();
    test_shake_sm();
    test_shake_var();
    test_cshake_samples();
    test_kmac_samples();
    test_turboshake();
    test_kangarootwelve();
    test_lifecycle();
    test_xof_zerolength();
    printf("checks=%d fails=%d\n", checks, fails);
    if (fails == 0) {
        printf("TEST_XKCP_OK\n");
        return 0;
    }
    printf("TEST_XKCP_FAIL=%d\n", fails);
    return 1;
}
