/*
 * Foundation wrapper tests: HACL* stream/AEAD half (ChaCha20, Poly1305,
 * ChaCha20-Poly1305).
 *
 * What is under test is src/foundation/wrappers/hacl/cf_hacl_stream.c and
 * src/foundation/wrappers/hacl/cf_hacl_aead.c -- the validation layer -- and,
 * through them, the imported HACL* kernels Hacl_Chacha20.c,
 * Hacl_MAC_Poly1305.c and Hacl_AEAD_Chacha20Poly1305.c. The wrappers allocate
 * nothing and keep no state, so the whole suite runs on static buffers. The
 * hash/MAC/KDF half of the component is covered by test_hacl_hash.c.
 *
 * Expectation sources, kept separate so nothing is checked against itself:
 *   1. RFC 7539 (Informational, May 2015), sections 2.3.2, 2.4.2, 2.5.2, 2.8.2
 *      and appendices A.2, A.3, A.4, A.5: the published ChaCha20 block,
 *      encryption, Poly1305, one-time-key and AEAD vectors.
 *   2. RFC 8439 (Informational, June 2018), sections 2.5.2 and 2.8.2 and
 *      appendix A.5: the same vectors in their current form, plus the three
 *      intermediate tables only RFC 8439 prints -- the Poly1305 one-time key of
 *      the AEAD example (AEAD_OTK), its keystream (AEAD_KS), the padded AEAD
 *      construction buffer (AEAD_MACDATA, 2.8.2) and the matching A.5 tables
 *      (A5_OTK, A5_MACDATA). Those let the AEAD glue be pinned against
 *      published bytes instead of against the wrapper's own output.
 *   3. Round-trip and equivalence properties of the API itself (streaming must
 *      match one-shot, combined must match detached, decrypt must invert
 *      encrypt). These are labelled as such below: they check the wrapper, not
 *      the algorithm, and they are always anchored to a vector from 1 or 2.
 *
 * The arrays in the middle of this file were extracted mechanically from the
 * downloaded RFC text (see .scratch/hacl2/gen.py, which slices the hex tables
 * out of ref/rfc7539.txt and ref/rfc8439.txt); nothing in this suite recomputes
 * an expected value, and the extraction was cross-checked by an independent
 * transcription of the RFC algorithms (.scratch/hacl2/verify.py), not by the
 * code under test. Provenance is recorded per vector block.
 *
 * The one piece of spec text implemented here is mac_table(), the padding rule
 * of RFC 8439 2.8.1: it only assembles published byte arrays into the order the
 * RFC documents, it contains no ChaCha20 or Poly1305 arithmetic, and its own
 * output is checked against the published AEAD_MACDATA table before it is used.
 *
 * Local suite only: it runs on the host that built it. It is not a differential
 * test against another implementation and not a constant-time audit. Monocypher
 * is the planned differential oracle (owner decision D-3: test oracle only,
 * never production); it is not linked here. See "Differential oracle to add" at
 * the end of this file for the exact calls.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "crypto.h"
#include "cf_hacl.h"

static int fails;
static int checks;

#define CHECK(cond, tag)                                     \
    do {                                                     \
        checks++;                                            \
        if (!(cond)) { fails++; printf("FAIL %s\n", tag); }  \
    } while (0)

/* Status comparison with the two values printed; the bulk of the suite. */
#define CHECKRC(got, want, tag)                              \
    do {                                                     \
        int rc_ = (got);                                     \
                                                             \
        checks++;                                            \
        if (rc_ != (want)) {                                 \
            fails++;                                         \
            printf("FAIL %s: rc %d != %d\n", (tag), rc_, (want)); \
        }                                                    \
    } while (0)

#define CHECKMEM(got, want, len, tag)                        \
    do {                                                     \
        checks++;                                            \
        if (memcmp((got), (want), (len)) != 0) {             \
            fails++;                                         \
            printf("FAIL %s: bytes differ\n", (tag));        \
        }                                                    \
    } while (0)

/* One line per section; loops stay off the console. */
#define SECTION(name) printf("SECTION %s\n", name)

#define CC20_KEY_LEN 32u
#define CC20_NONCE_LEN 12u
#define CC20_BLOCK 64u
#define AEAD_TAG_LEN 16u

/* Working buffers. The longest published vector is 375 bytes (RFC 7539 A.2 #2),
 * the longest synthetic message is LONG_N. Every buffer is padded so an
 * out-of-bounds write by the code under test shows up as a guard violation
 * instead of silent corruption. */
#define LONG_N 4096u
#define PAD_N 64u

/* A length above CF_HACL_MAX_LEN, i.e. above the uint32_t byte counters the
 * KaRaMeL kernels take. Only expressible where size_t is wider than uint32_t;
 * the checks that use it are compiled out otherwise. No buffer of this size
 * ever exists: the wrapper must reject the request before it touches memory. */
#if SIZE_MAX > 0xffffffffUL
#define HAVE_HUGE_LEN 1
#define HUGE_LEN ((size_t)0x100000000ULL)
#else
#define HAVE_HUGE_LEN 0
#define HUGE_LEN CF_HACL_MAX_LEN
#endif

static uint8_t o[LONG_N + PAD_N];
static uint8_t p[LONG_N + PAD_N];
static uint8_t q[LONG_N + PAD_N];
static uint8_t r[LONG_N + PAD_N];
static uint8_t zeros[LONG_N + PAD_N];

#define BUF_N (LONG_N + PAD_N)

static void fill_pattern(uint8_t *b, size_t n)
{
    size_t i;

    for (i = 0; i < n; i++) b[i] = (uint8_t)(i * 7u + 11u);
}

static void mark(uint8_t *b, size_t n, uint8_t v)
{
    memset(b, v, n);
}

/* Clear the rest of a working buffer, so the region past the length a call is
 * given reads as zero: that is what CHECKTAIL looks at, and a stale byte from an
 * earlier section would either trip it or hide a real run-over. Only valid on a
 * whole buffer, never on a pointer into one. */
#define wipe(buf) (memset((buf), 0, sizeof(buf)))

static int all_zero(const uint8_t *b, size_t n)
{
    size_t i;

    for (i = 0; i < n; i++)
        if (b[i] != 0u) return 0;
    return 1;
}

/* The working buffers are LONG_N+PAD_N wide and the preparers leave the region
 * past the requested length zeroed, so that tail is a run-over detector: a
 * wrapper that writes more than it was asked to trips this check. A test that
 * wants a non-zero canary instead of zero paints exactly one byte past its
 * output and checks that byte, not CHECKTAIL. */
#define CHECKTAIL(buf, n, tag) CHECK(all_zero((buf) + (n), PAD_N), tag)

static int all_val(const uint8_t *b, size_t n, uint8_t v)
{
    size_t i;

    for (i = 0; i < n; i++)
        if (b[i] != v) return 0;
    return 1;
}

/* RFC 8439 2.8.1: pad16(x) is empty when x is already block aligned. */
static size_t mac_table(uint8_t *dst, const uint8_t *ad, size_t ad_len,
                        const uint8_t *ct, size_t ct_len)
{
    size_t n = 0;
    size_t i;

    memcpy(dst + n, ad, ad_len);
    n += ad_len;
    while (n % 16u != 0u) dst[n++] = 0u;
    memcpy(dst + n, ct, ct_len);
    n += ct_len;
    while (n % 16u != 0u) dst[n++] = 0u;
    for (i = 0; i < 8u; i++) dst[n++] = (uint8_t)((uint64_t)ad_len >> (8u * i));
    for (i = 0; i < 8u; i++) dst[n++] = (uint8_t)((uint64_t)ct_len >> (8u * i));
    return n;
}

/* ------------------------------------------------------------------------ */
/* Vectors, extracted mechanically from the RFC text (see the header note)   */
/* ------------------------------------------------------------------------ */

/* ---- RFC 7539 2.3.2: ChaCha20 block function, counter 1 ---- */
static const uint8_t V_BLOCK_KEY[32] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b,
    0x0c, 0x0d, 0x0e, 0x0f, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
    0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f,
};
static const uint8_t V_BLOCK_NONCE[12] = {
    0x00, 0x00, 0x00, 0x09, 0x00, 0x00, 0x00, 0x4a, 0x00, 0x00, 0x00, 0x00,
};
static const uint8_t V_BLOCK_STREAM[64] = {
    0x10, 0xf1, 0xe7, 0xe4, 0xd1, 0x3b, 0x59, 0x15, 0x50, 0x0f, 0xdd, 0x1f,
    0xa3, 0x20, 0x71, 0xc4, 0xc7, 0xd1, 0xf4, 0xc7, 0x33, 0xc0, 0x68, 0x03,
    0x04, 0x22, 0xaa, 0x9a, 0xc3, 0xd4, 0x6c, 0x4e, 0xd2, 0x82, 0x64, 0x46,
    0x07, 0x9f, 0xaa, 0x09, 0x14, 0xc2, 0xd7, 0x05, 0xd9, 0x8b, 0x02, 0xa2,
    0xb5, 0x12, 0x9c, 0xd1, 0xde, 0x16, 0x4e, 0xb9, 0xcb, 0xd0, 0x83, 0xe8,
    0xa2, 0x50, 0x3c, 0x4e,
};
/* ---- RFC 7539 2.4.2: ChaCha20, sunscreen, counter 1 ---- */
static const uint8_t V_SUN_KEY[32] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b,
    0x0c, 0x0d, 0x0e, 0x0f, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
    0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f,
};
static const uint8_t V_SUN_NONCE[12] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x4a, 0x00, 0x00, 0x00, 0x00,
};
static const uint8_t V_SUN_PT[114] = {
    0x4c, 0x61, 0x64, 0x69, 0x65, 0x73, 0x20, 0x61, 0x6e, 0x64, 0x20, 0x47,
    0x65, 0x6e, 0x74, 0x6c, 0x65, 0x6d, 0x65, 0x6e, 0x20, 0x6f, 0x66, 0x20,
    0x74, 0x68, 0x65, 0x20, 0x63, 0x6c, 0x61, 0x73, 0x73, 0x20, 0x6f, 0x66,
    0x20, 0x27, 0x39, 0x39, 0x3a, 0x20, 0x49, 0x66, 0x20, 0x49, 0x20, 0x63,
    0x6f, 0x75, 0x6c, 0x64, 0x20, 0x6f, 0x66, 0x66, 0x65, 0x72, 0x20, 0x79,
    0x6f, 0x75, 0x20, 0x6f, 0x6e, 0x6c, 0x79, 0x20, 0x6f, 0x6e, 0x65, 0x20,
    0x74, 0x69, 0x70, 0x20, 0x66, 0x6f, 0x72, 0x20, 0x74, 0x68, 0x65, 0x20,
    0x66, 0x75, 0x74, 0x75, 0x72, 0x65, 0x2c, 0x20, 0x73, 0x75, 0x6e, 0x73,
    0x63, 0x72, 0x65, 0x65, 0x6e, 0x20, 0x77, 0x6f, 0x75, 0x6c, 0x64, 0x20,
    0x62, 0x65, 0x20, 0x69, 0x74, 0x2e,
};
static const uint8_t V_SUN_CT[114] = {
    0x6e, 0x2e, 0x35, 0x9a, 0x25, 0x68, 0xf9, 0x80, 0x41, 0xba, 0x07, 0x28,
    0xdd, 0x0d, 0x69, 0x81, 0xe9, 0x7e, 0x7a, 0xec, 0x1d, 0x43, 0x60, 0xc2,
    0x0a, 0x27, 0xaf, 0xcc, 0xfd, 0x9f, 0xae, 0x0b, 0xf9, 0x1b, 0x65, 0xc5,
    0x52, 0x47, 0x33, 0xab, 0x8f, 0x59, 0x3d, 0xab, 0xcd, 0x62, 0xb3, 0x57,
    0x16, 0x39, 0xd6, 0x24, 0xe6, 0x51, 0x52, 0xab, 0x8f, 0x53, 0x0c, 0x35,
    0x9f, 0x08, 0x61, 0xd8, 0x07, 0xca, 0x0d, 0xbf, 0x50, 0x0d, 0x6a, 0x61,
    0x56, 0xa3, 0x8e, 0x08, 0x8a, 0x22, 0xb6, 0x5e, 0x52, 0xbc, 0x51, 0x4d,
    0x16, 0xcc, 0xf8, 0x06, 0x81, 0x8c, 0xe9, 0x1a, 0xb7, 0x79, 0x37, 0x36,
    0x5a, 0xf9, 0x0b, 0xbf, 0x74, 0xa3, 0x5b, 0xe6, 0xb4, 0x0b, 0x8e, 0xed,
    0xf2, 0x78, 0x5e, 0x42, 0x87, 0x4d,
};
static const uint8_t V_SUN_KS[114] = {
    0x22, 0x4f, 0x51, 0xf3, 0x40, 0x1b, 0xd9, 0xe1, 0x2f, 0xde, 0x27, 0x6f,
    0xb8, 0x63, 0x1d, 0xed, 0x8c, 0x13, 0x1f, 0x82, 0x3d, 0x2c, 0x06, 0xe2,
    0x7e, 0x4f, 0xca, 0xec, 0x9e, 0xf3, 0xcf, 0x78, 0x8a, 0x3b, 0x0a, 0xa3,
    0x72, 0x60, 0x0a, 0x92, 0xb5, 0x79, 0x74, 0xcd, 0xed, 0x2b, 0x93, 0x34,
    0x79, 0x4c, 0xba, 0x40, 0xc6, 0x3e, 0x34, 0xcd, 0xea, 0x21, 0x2c, 0x4c,
    0xf0, 0x7d, 0x41, 0xb7, 0x69, 0xa6, 0x74, 0x9f, 0x3f, 0x63, 0x0f, 0x41,
    0x22, 0xca, 0xfe, 0x28, 0xec, 0x4d, 0xc4, 0x7e, 0x26, 0xd4, 0x34, 0x6d,
    0x70, 0xb9, 0x8c, 0x73, 0xf3, 0xe9, 0xc5, 0x3a, 0xc4, 0x0c, 0x59, 0x45,
    0x39, 0x8b, 0x6e, 0xda, 0x1a, 0x83, 0x2c, 0x89, 0xc1, 0x67, 0xea, 0xcd,
    0x90, 0x1d, 0x7e, 0x2b, 0xf3, 0x63,
};
/* ---- RFC 7539 A.2: ChaCha20 encryption vectors #1..#3 ---- */
#define A21_CTR 0u
static const uint8_t A21_KEY[32] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
static const uint8_t A21_NONCE[12] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
static const uint8_t A21_PT[64] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00,
};
static const uint8_t A21_CT[64] = {
    0x76, 0xb8, 0xe0, 0xad, 0xa0, 0xf1, 0x3d, 0x90, 0x40, 0x5d, 0x6a, 0xe5,
    0x53, 0x86, 0xbd, 0x28, 0xbd, 0xd2, 0x19, 0xb8, 0xa0, 0x8d, 0xed, 0x1a,
    0xa8, 0x36, 0xef, 0xcc, 0x8b, 0x77, 0x0d, 0xc7, 0xda, 0x41, 0x59, 0x7c,
    0x51, 0x57, 0x48, 0x8d, 0x77, 0x24, 0xe0, 0x3f, 0xb8, 0xd8, 0x4a, 0x37,
    0x6a, 0x43, 0xb8, 0xf4, 0x15, 0x18, 0xa1, 0x1c, 0xc3, 0x87, 0xb6, 0x69,
    0xb2, 0xee, 0x65, 0x86,
};
#define A22_CTR 1u
static const uint8_t A22_KEY[32] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01,
};
static const uint8_t A22_NONCE[12] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02,
};
static const uint8_t A22_PT[375] = {
    0x41, 0x6e, 0x79, 0x20, 0x73, 0x75, 0x62, 0x6d, 0x69, 0x73, 0x73, 0x69,
    0x6f, 0x6e, 0x20, 0x74, 0x6f, 0x20, 0x74, 0x68, 0x65, 0x20, 0x49, 0x45,
    0x54, 0x46, 0x20, 0x69, 0x6e, 0x74, 0x65, 0x6e, 0x64, 0x65, 0x64, 0x20,
    0x62, 0x79, 0x20, 0x74, 0x68, 0x65, 0x20, 0x43, 0x6f, 0x6e, 0x74, 0x72,
    0x69, 0x62, 0x75, 0x74, 0x6f, 0x72, 0x20, 0x66, 0x6f, 0x72, 0x20, 0x70,
    0x75, 0x62, 0x6c, 0x69, 0x63, 0x61, 0x74, 0x69, 0x6f, 0x6e, 0x20, 0x61,
    0x73, 0x20, 0x61, 0x6c, 0x6c, 0x20, 0x6f, 0x72, 0x20, 0x70, 0x61, 0x72,
    0x74, 0x20, 0x6f, 0x66, 0x20, 0x61, 0x6e, 0x20, 0x49, 0x45, 0x54, 0x46,
    0x20, 0x49, 0x6e, 0x74, 0x65, 0x72, 0x6e, 0x65, 0x74, 0x2d, 0x44, 0x72,
    0x61, 0x66, 0x74, 0x20, 0x6f, 0x72, 0x20, 0x52, 0x46, 0x43, 0x20, 0x61,
    0x6e, 0x64, 0x20, 0x61, 0x6e, 0x79, 0x20, 0x73, 0x74, 0x61, 0x74, 0x65,
    0x6d, 0x65, 0x6e, 0x74, 0x20, 0x6d, 0x61, 0x64, 0x65, 0x20, 0x77, 0x69,
    0x74, 0x68, 0x69, 0x6e, 0x20, 0x74, 0x68, 0x65, 0x20, 0x63, 0x6f, 0x6e,
    0x74, 0x65, 0x78, 0x74, 0x20, 0x6f, 0x66, 0x20, 0x61, 0x6e, 0x20, 0x49,
    0x45, 0x54, 0x46, 0x20, 0x61, 0x63, 0x74, 0x69, 0x76, 0x69, 0x74, 0x79,
    0x20, 0x69, 0x73, 0x20, 0x63, 0x6f, 0x6e, 0x73, 0x69, 0x64, 0x65, 0x72,
    0x65, 0x64, 0x20, 0x61, 0x6e, 0x20, 0x22, 0x49, 0x45, 0x54, 0x46, 0x20,
    0x43, 0x6f, 0x6e, 0x74, 0x72, 0x69, 0x62, 0x75, 0x74, 0x69, 0x6f, 0x6e,
    0x22, 0x2e, 0x20, 0x53, 0x75, 0x63, 0x68, 0x20, 0x73, 0x74, 0x61, 0x74,
    0x65, 0x6d, 0x65, 0x6e, 0x74, 0x73, 0x20, 0x69, 0x6e, 0x63, 0x6c, 0x75,
    0x64, 0x65, 0x20, 0x6f, 0x72, 0x61, 0x6c, 0x20, 0x73, 0x74, 0x61, 0x74,
    0x65, 0x6d, 0x65, 0x6e, 0x74, 0x73, 0x20, 0x69, 0x6e, 0x20, 0x49, 0x45,
    0x54, 0x46, 0x20, 0x73, 0x65, 0x73, 0x73, 0x69, 0x6f, 0x6e, 0x73, 0x2c,
    0x20, 0x61, 0x73, 0x20, 0x77, 0x65, 0x6c, 0x6c, 0x20, 0x61, 0x73, 0x20,
    0x77, 0x72, 0x69, 0x74, 0x74, 0x65, 0x6e, 0x20, 0x61, 0x6e, 0x64, 0x20,
    0x65, 0x6c, 0x65, 0x63, 0x74, 0x72, 0x6f, 0x6e, 0x69, 0x63, 0x20, 0x63,
    0x6f, 0x6d, 0x6d, 0x75, 0x6e, 0x69, 0x63, 0x61, 0x74, 0x69, 0x6f, 0x6e,
    0x73, 0x20, 0x6d, 0x61, 0x64, 0x65, 0x20, 0x61, 0x74, 0x20, 0x61, 0x6e,
    0x79, 0x20, 0x74, 0x69, 0x6d, 0x65, 0x20, 0x6f, 0x72, 0x20, 0x70, 0x6c,
    0x61, 0x63, 0x65, 0x2c, 0x20, 0x77, 0x68, 0x69, 0x63, 0x68, 0x20, 0x61,
    0x72, 0x65, 0x20, 0x61, 0x64, 0x64, 0x72, 0x65, 0x73, 0x73, 0x65, 0x64,
    0x20, 0x74, 0x6f,
};
static const uint8_t A22_CT[375] = {
    0xa3, 0xfb, 0xf0, 0x7d, 0xf3, 0xfa, 0x2f, 0xde, 0x4f, 0x37, 0x6c, 0xa2,
    0x3e, 0x82, 0x73, 0x70, 0x41, 0x60, 0x5d, 0x9f, 0x4f, 0x4f, 0x57, 0xbd,
    0x8c, 0xff, 0x2c, 0x1d, 0x4b, 0x79, 0x55, 0xec, 0x2a, 0x97, 0x94, 0x8b,
    0xd3, 0x72, 0x29, 0x15, 0xc8, 0xf3, 0xd3, 0x37, 0xf7, 0xd3, 0x70, 0x05,
    0x0e, 0x9e, 0x96, 0xd6, 0x47, 0xb7, 0xc3, 0x9f, 0x56, 0xe0, 0x31, 0xca,
    0x5e, 0xb6, 0x25, 0x0d, 0x40, 0x42, 0xe0, 0x27, 0x85, 0xec, 0xec, 0xfa,
    0x4b, 0x4b, 0xb5, 0xe8, 0xea, 0xd0, 0x44, 0x0e, 0x20, 0xb6, 0xe8, 0xdb,
    0x09, 0xd8, 0x81, 0xa7, 0xc6, 0x13, 0x2f, 0x42, 0x0e, 0x52, 0x79, 0x50,
    0x42, 0xbd, 0xfa, 0x77, 0x73, 0xd8, 0xa9, 0x05, 0x14, 0x47, 0xb3, 0x29,
    0x1c, 0xe1, 0x41, 0x1c, 0x68, 0x04, 0x65, 0x55, 0x2a, 0xa6, 0xc4, 0x05,
    0xb7, 0x76, 0x4d, 0x5e, 0x87, 0xbe, 0xa8, 0x5a, 0xd0, 0x0f, 0x84, 0x49,
    0xed, 0x8f, 0x72, 0xd0, 0xd6, 0x62, 0xab, 0x05, 0x26, 0x91, 0xca, 0x66,
    0x42, 0x4b, 0xc8, 0x6d, 0x2d, 0xf8, 0x0e, 0xa4, 0x1f, 0x43, 0xab, 0xf9,
    0x37, 0xd3, 0x25, 0x9d, 0xc4, 0xb2, 0xd0, 0xdf, 0xb4, 0x8a, 0x6c, 0x91,
    0x39, 0xdd, 0xd7, 0xf7, 0x69, 0x66, 0xe9, 0x28, 0xe6, 0x35, 0x55, 0x3b,
    0xa7, 0x6c, 0x5c, 0x87, 0x9d, 0x7b, 0x35, 0xd4, 0x9e, 0xb2, 0xe6, 0x2b,
    0x08, 0x71, 0xcd, 0xac, 0x63, 0x89, 0x39, 0xe2, 0x5e, 0x8a, 0x1e, 0x0e,
    0xf9, 0xd5, 0x28, 0x0f, 0xa8, 0xca, 0x32, 0x8b, 0x35, 0x1c, 0x3c, 0x76,
    0x59, 0x89, 0xcb, 0xcf, 0x3d, 0xaa, 0x8b, 0x6c, 0xcc, 0x3a, 0xaf, 0x9f,
    0x39, 0x79, 0xc9, 0x2b, 0x37, 0x20, 0xfc, 0x88, 0xdc, 0x95, 0xed, 0x84,
    0xa1, 0xbe, 0x05, 0x9c, 0x64, 0x99, 0xb9, 0xfd, 0xa2, 0x36, 0xe7, 0xe8,
    0x18, 0xb0, 0x4b, 0x0b, 0xc3, 0x9c, 0x1e, 0x87, 0x6b, 0x19, 0x3b, 0xfe,
    0x55, 0x69, 0x75, 0x3f, 0x88, 0x12, 0x8c, 0xc0, 0x8a, 0xaa, 0x9b, 0x63,
    0xd1, 0xa1, 0x6f, 0x80, 0xef, 0x25, 0x54, 0xd7, 0x18, 0x9c, 0x41, 0x1f,
    0x58, 0x69, 0xca, 0x52, 0xc5, 0xb8, 0x3f, 0xa3, 0x6f, 0xf2, 0x16, 0xb9,
    0xc1, 0xd3, 0x00, 0x62, 0xbe, 0xbc, 0xfd, 0x2d, 0xc5, 0xbc, 0xe0, 0x91,
    0x19, 0x34, 0xfd, 0xa7, 0x9a, 0x86, 0xf6, 0xe6, 0x98, 0xce, 0xd7, 0x59,
    0xc3, 0xff, 0x9b, 0x64, 0x77, 0x33, 0x8f, 0x3d, 0xa4, 0xf9, 0xcd, 0x85,
    0x14, 0xea, 0x99, 0x82, 0xcc, 0xaf, 0xb3, 0x41, 0xb2, 0x38, 0x4d, 0xd9,
    0x02, 0xf3, 0xd1, 0xab, 0x7a, 0xc6, 0x1d, 0xd2, 0x9c, 0x6f, 0x21, 0xba,
    0x5b, 0x86, 0x2f, 0x37, 0x30, 0xe3, 0x7c, 0xfd, 0xc4, 0xfd, 0x80, 0x6c,
    0x22, 0xf2, 0x21,
};
#define A23_CTR 42u
static const uint8_t A23_KEY[32] = {
    0x1c, 0x92, 0x40, 0xa5, 0xeb, 0x55, 0xd3, 0x8a, 0xf3, 0x33, 0x88, 0x86,
    0x04, 0xf6, 0xb5, 0xf0, 0x47, 0x39, 0x17, 0xc1, 0x40, 0x2b, 0x80, 0x09,
    0x9d, 0xca, 0x5c, 0xbc, 0x20, 0x70, 0x75, 0xc0,
};
static const uint8_t A23_NONCE[12] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02,
};
static const uint8_t A23_PT[127] = {
    0x27, 0x54, 0x77, 0x61, 0x73, 0x20, 0x62, 0x72, 0x69, 0x6c, 0x6c, 0x69,
    0x67, 0x2c, 0x20, 0x61, 0x6e, 0x64, 0x20, 0x74, 0x68, 0x65, 0x20, 0x73,
    0x6c, 0x69, 0x74, 0x68, 0x79, 0x20, 0x74, 0x6f, 0x76, 0x65, 0x73, 0x0a,
    0x44, 0x69, 0x64, 0x20, 0x67, 0x79, 0x72, 0x65, 0x20, 0x61, 0x6e, 0x64,
    0x20, 0x67, 0x69, 0x6d, 0x62, 0x6c, 0x65, 0x20, 0x69, 0x6e, 0x20, 0x74,
    0x68, 0x65, 0x20, 0x77, 0x61, 0x62, 0x65, 0x3a, 0x0a, 0x41, 0x6c, 0x6c,
    0x20, 0x6d, 0x69, 0x6d, 0x73, 0x79, 0x20, 0x77, 0x65, 0x72, 0x65, 0x20,
    0x74, 0x68, 0x65, 0x20, 0x62, 0x6f, 0x72, 0x6f, 0x67, 0x6f, 0x76, 0x65,
    0x73, 0x2c, 0x0a, 0x41, 0x6e, 0x64, 0x20, 0x74, 0x68, 0x65, 0x20, 0x6d,
    0x6f, 0x6d, 0x65, 0x20, 0x72, 0x61, 0x74, 0x68, 0x73, 0x20, 0x6f, 0x75,
    0x74, 0x67, 0x72, 0x61, 0x62, 0x65, 0x2e,
};
static const uint8_t A23_CT[127] = {
    0x62, 0xe6, 0x34, 0x7f, 0x95, 0xed, 0x87, 0xa4, 0x5f, 0xfa, 0xe7, 0x42,
    0x6f, 0x27, 0xa1, 0xdf, 0x5f, 0xb6, 0x91, 0x10, 0x04, 0x4c, 0x0d, 0x73,
    0x11, 0x8e, 0xff, 0xa9, 0x5b, 0x01, 0xe5, 0xcf, 0x16, 0x6d, 0x3d, 0xf2,
    0xd7, 0x21, 0xca, 0xf9, 0xb2, 0x1e, 0x5f, 0xb1, 0x4c, 0x61, 0x68, 0x71,
    0xfd, 0x84, 0xc5, 0x4f, 0x9d, 0x65, 0xb2, 0x83, 0x19, 0x6c, 0x7f, 0xe4,
    0xf6, 0x05, 0x53, 0xeb, 0xf3, 0x9c, 0x64, 0x02, 0xc4, 0x22, 0x34, 0xe3,
    0x2a, 0x35, 0x6b, 0x3e, 0x76, 0x43, 0x12, 0xa6, 0x1a, 0x55, 0x32, 0x05,
    0x57, 0x16, 0xea, 0xd6, 0x96, 0x25, 0x68, 0xf8, 0x7d, 0x3f, 0x3f, 0x77,
    0x04, 0xc6, 0xa8, 0xd1, 0xbc, 0xd1, 0xbf, 0x4d, 0x50, 0xd6, 0x15, 0x4b,
    0x6d, 0xa7, 0x31, 0xb1, 0x87, 0xb5, 0x8d, 0xfd, 0x72, 0x8a, 0xfa, 0x36,
    0x75, 0x7a, 0x79, 0x7a, 0xc1, 0x88, 0xd1,
};
/* ---- RFC 7539 2.5.2 + A.3: Poly1305 vectors ---- */
static const uint8_t P1305_252_KEY[32] = {
    0x85, 0xd6, 0xbe, 0x78, 0x57, 0x55, 0x6d, 0x33, 0x7f, 0x44, 0x52, 0xfe,
    0x42, 0xd5, 0x06, 0xa8, 0x01, 0x03, 0x80, 0x8a, 0xfb, 0x0d, 0xb2, 0xfd,
    0x4a, 0xbf, 0xf6, 0xaf, 0x41, 0x49, 0xf5, 0x1b,
};
static const uint8_t P1305_252_MSG[34] = {
    0x43, 0x72, 0x79, 0x70, 0x74, 0x6f, 0x67, 0x72, 0x61, 0x70, 0x68, 0x69,
    0x63, 0x20, 0x46, 0x6f, 0x72, 0x75, 0x6d, 0x20, 0x52, 0x65, 0x73, 0x65,
    0x61, 0x72, 0x63, 0x68, 0x20, 0x47, 0x72, 0x6f, 0x75, 0x70,
};
static const uint8_t P1305_252_TAG[16] = {
    0xa8, 0x06, 0x1d, 0xc1, 0x30, 0x51, 0x36, 0xc6, 0xc2, 0x2b, 0x8b, 0xaf,
    0x0c, 0x01, 0x27, 0xa9,
};
static const uint8_t A31_KEY[32] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
static const uint8_t A31_MSG[64] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00,
};
static const uint8_t A31_TAG[16] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00,
};
static const uint8_t A32_KEY[32] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x36, 0xe5, 0xf6, 0xb5, 0xc5, 0xe0, 0x60, 0x70,
    0xf0, 0xef, 0xca, 0x96, 0x22, 0x7a, 0x86, 0x3e,
};
static const uint8_t A32_MSG[375] = {
    0x41, 0x6e, 0x79, 0x20, 0x73, 0x75, 0x62, 0x6d, 0x69, 0x73, 0x73, 0x69,
    0x6f, 0x6e, 0x20, 0x74, 0x6f, 0x20, 0x74, 0x68, 0x65, 0x20, 0x49, 0x45,
    0x54, 0x46, 0x20, 0x69, 0x6e, 0x74, 0x65, 0x6e, 0x64, 0x65, 0x64, 0x20,
    0x62, 0x79, 0x20, 0x74, 0x68, 0x65, 0x20, 0x43, 0x6f, 0x6e, 0x74, 0x72,
    0x69, 0x62, 0x75, 0x74, 0x6f, 0x72, 0x20, 0x66, 0x6f, 0x72, 0x20, 0x70,
    0x75, 0x62, 0x6c, 0x69, 0x63, 0x61, 0x74, 0x69, 0x6f, 0x6e, 0x20, 0x61,
    0x73, 0x20, 0x61, 0x6c, 0x6c, 0x20, 0x6f, 0x72, 0x20, 0x70, 0x61, 0x72,
    0x74, 0x20, 0x6f, 0x66, 0x20, 0x61, 0x6e, 0x20, 0x49, 0x45, 0x54, 0x46,
    0x20, 0x49, 0x6e, 0x74, 0x65, 0x72, 0x6e, 0x65, 0x74, 0x2d, 0x44, 0x72,
    0x61, 0x66, 0x74, 0x20, 0x6f, 0x72, 0x20, 0x52, 0x46, 0x43, 0x20, 0x61,
    0x6e, 0x64, 0x20, 0x61, 0x6e, 0x79, 0x20, 0x73, 0x74, 0x61, 0x74, 0x65,
    0x6d, 0x65, 0x6e, 0x74, 0x20, 0x6d, 0x61, 0x64, 0x65, 0x20, 0x77, 0x69,
    0x74, 0x68, 0x69, 0x6e, 0x20, 0x74, 0x68, 0x65, 0x20, 0x63, 0x6f, 0x6e,
    0x74, 0x65, 0x78, 0x74, 0x20, 0x6f, 0x66, 0x20, 0x61, 0x6e, 0x20, 0x49,
    0x45, 0x54, 0x46, 0x20, 0x61, 0x63, 0x74, 0x69, 0x76, 0x69, 0x74, 0x79,
    0x20, 0x69, 0x73, 0x20, 0x63, 0x6f, 0x6e, 0x73, 0x69, 0x64, 0x65, 0x72,
    0x65, 0x64, 0x20, 0x61, 0x6e, 0x20, 0x22, 0x49, 0x45, 0x54, 0x46, 0x20,
    0x43, 0x6f, 0x6e, 0x74, 0x72, 0x69, 0x62, 0x75, 0x74, 0x69, 0x6f, 0x6e,
    0x22, 0x2e, 0x20, 0x53, 0x75, 0x63, 0x68, 0x20, 0x73, 0x74, 0x61, 0x74,
    0x65, 0x6d, 0x65, 0x6e, 0x74, 0x73, 0x20, 0x69, 0x6e, 0x63, 0x6c, 0x75,
    0x64, 0x65, 0x20, 0x6f, 0x72, 0x61, 0x6c, 0x20, 0x73, 0x74, 0x61, 0x74,
    0x65, 0x6d, 0x65, 0x6e, 0x74, 0x73, 0x20, 0x69, 0x6e, 0x20, 0x49, 0x45,
    0x54, 0x46, 0x20, 0x73, 0x65, 0x73, 0x73, 0x69, 0x6f, 0x6e, 0x73, 0x2c,
    0x20, 0x61, 0x73, 0x20, 0x77, 0x65, 0x6c, 0x6c, 0x20, 0x61, 0x73, 0x20,
    0x77, 0x72, 0x69, 0x74, 0x74, 0x65, 0x6e, 0x20, 0x61, 0x6e, 0x64, 0x20,
    0x65, 0x6c, 0x65, 0x63, 0x74, 0x72, 0x6f, 0x6e, 0x69, 0x63, 0x20, 0x63,
    0x6f, 0x6d, 0x6d, 0x75, 0x6e, 0x69, 0x63, 0x61, 0x74, 0x69, 0x6f, 0x6e,
    0x73, 0x20, 0x6d, 0x61, 0x64, 0x65, 0x20, 0x61, 0x74, 0x20, 0x61, 0x6e,
    0x79, 0x20, 0x74, 0x69, 0x6d, 0x65, 0x20, 0x6f, 0x72, 0x20, 0x70, 0x6c,
    0x61, 0x63, 0x65, 0x2c, 0x20, 0x77, 0x68, 0x69, 0x63, 0x68, 0x20, 0x61,
    0x72, 0x65, 0x20, 0x61, 0x64, 0x64, 0x72, 0x65, 0x73, 0x73, 0x65, 0x64,
    0x20, 0x74, 0x6f,
};
static const uint8_t A32_TAG[16] = {
    0x36, 0xe5, 0xf6, 0xb5, 0xc5, 0xe0, 0x60, 0x70, 0xf0, 0xef, 0xca, 0x96,
    0x22, 0x7a, 0x86, 0x3e,
};
static const uint8_t A33_KEY[32] = {
    0x36, 0xe5, 0xf6, 0xb5, 0xc5, 0xe0, 0x60, 0x70, 0xf0, 0xef, 0xca, 0x96,
    0x22, 0x7a, 0x86, 0x3e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
static const uint8_t A33_MSG[375] = {
    0x41, 0x6e, 0x79, 0x20, 0x73, 0x75, 0x62, 0x6d, 0x69, 0x73, 0x73, 0x69,
    0x6f, 0x6e, 0x20, 0x74, 0x6f, 0x20, 0x74, 0x68, 0x65, 0x20, 0x49, 0x45,
    0x54, 0x46, 0x20, 0x69, 0x6e, 0x74, 0x65, 0x6e, 0x64, 0x65, 0x64, 0x20,
    0x62, 0x79, 0x20, 0x74, 0x68, 0x65, 0x20, 0x43, 0x6f, 0x6e, 0x74, 0x72,
    0x69, 0x62, 0x75, 0x74, 0x6f, 0x72, 0x20, 0x66, 0x6f, 0x72, 0x20, 0x70,
    0x75, 0x62, 0x6c, 0x69, 0x63, 0x61, 0x74, 0x69, 0x6f, 0x6e, 0x20, 0x61,
    0x73, 0x20, 0x61, 0x6c, 0x6c, 0x20, 0x6f, 0x72, 0x20, 0x70, 0x61, 0x72,
    0x74, 0x20, 0x6f, 0x66, 0x20, 0x61, 0x6e, 0x20, 0x49, 0x45, 0x54, 0x46,
    0x20, 0x49, 0x6e, 0x74, 0x65, 0x72, 0x6e, 0x65, 0x74, 0x2d, 0x44, 0x72,
    0x61, 0x66, 0x74, 0x20, 0x6f, 0x72, 0x20, 0x52, 0x46, 0x43, 0x20, 0x61,
    0x6e, 0x64, 0x20, 0x61, 0x6e, 0x79, 0x20, 0x73, 0x74, 0x61, 0x74, 0x65,
    0x6d, 0x65, 0x6e, 0x74, 0x20, 0x6d, 0x61, 0x64, 0x65, 0x20, 0x77, 0x69,
    0x74, 0x68, 0x69, 0x6e, 0x20, 0x74, 0x68, 0x65, 0x20, 0x63, 0x6f, 0x6e,
    0x74, 0x65, 0x78, 0x74, 0x20, 0x6f, 0x66, 0x20, 0x61, 0x6e, 0x20, 0x49,
    0x45, 0x54, 0x46, 0x20, 0x61, 0x63, 0x74, 0x69, 0x76, 0x69, 0x74, 0x79,
    0x20, 0x69, 0x73, 0x20, 0x63, 0x6f, 0x6e, 0x73, 0x69, 0x64, 0x65, 0x72,
    0x65, 0x64, 0x20, 0x61, 0x6e, 0x20, 0x22, 0x49, 0x45, 0x54, 0x46, 0x20,
    0x43, 0x6f, 0x6e, 0x74, 0x72, 0x69, 0x62, 0x75, 0x74, 0x69, 0x6f, 0x6e,
    0x22, 0x2e, 0x20, 0x53, 0x75, 0x63, 0x68, 0x20, 0x73, 0x74, 0x61, 0x74,
    0x65, 0x6d, 0x65, 0x6e, 0x74, 0x73, 0x20, 0x69, 0x6e, 0x63, 0x6c, 0x75,
    0x64, 0x65, 0x20, 0x6f, 0x72, 0x61, 0x6c, 0x20, 0x73, 0x74, 0x61, 0x74,
    0x65, 0x6d, 0x65, 0x6e, 0x74, 0x73, 0x20, 0x69, 0x6e, 0x20, 0x49, 0x45,
    0x54, 0x46, 0x20, 0x73, 0x65, 0x73, 0x73, 0x69, 0x6f, 0x6e, 0x73, 0x2c,
    0x20, 0x61, 0x73, 0x20, 0x77, 0x65, 0x6c, 0x6c, 0x20, 0x61, 0x73, 0x20,
    0x77, 0x72, 0x69, 0x74, 0x74, 0x65, 0x6e, 0x20, 0x61, 0x6e, 0x64, 0x20,
    0x65, 0x6c, 0x65, 0x63, 0x74, 0x72, 0x6f, 0x6e, 0x69, 0x63, 0x20, 0x63,
    0x6f, 0x6d, 0x6d, 0x75, 0x6e, 0x69, 0x63, 0x61, 0x74, 0x69, 0x6f, 0x6e,
    0x73, 0x20, 0x6d, 0x61, 0x64, 0x65, 0x20, 0x61, 0x74, 0x20, 0x61, 0x6e,
    0x79, 0x20, 0x74, 0x69, 0x6d, 0x65, 0x20, 0x6f, 0x72, 0x20, 0x70, 0x6c,
    0x61, 0x63, 0x65, 0x2c, 0x20, 0x77, 0x68, 0x69, 0x63, 0x68, 0x20, 0x61,
    0x72, 0x65, 0x20, 0x61, 0x64, 0x64, 0x72, 0x65, 0x73, 0x73, 0x65, 0x64,
    0x20, 0x74, 0x6f,
};
static const uint8_t A33_TAG[16] = {
    0xf3, 0x47, 0x7e, 0x7c, 0xd9, 0x54, 0x17, 0xaf, 0x89, 0xa6, 0xb8, 0x79,
    0x4c, 0x31, 0x0c, 0xf0,
};
static const uint8_t A34_KEY[32] = {
    0x1c, 0x92, 0x40, 0xa5, 0xeb, 0x55, 0xd3, 0x8a, 0xf3, 0x33, 0x88, 0x86,
    0x04, 0xf6, 0xb5, 0xf0, 0x47, 0x39, 0x17, 0xc1, 0x40, 0x2b, 0x80, 0x09,
    0x9d, 0xca, 0x5c, 0xbc, 0x20, 0x70, 0x75, 0xc0,
};
static const uint8_t A34_MSG[127] = {
    0x27, 0x54, 0x77, 0x61, 0x73, 0x20, 0x62, 0x72, 0x69, 0x6c, 0x6c, 0x69,
    0x67, 0x2c, 0x20, 0x61, 0x6e, 0x64, 0x20, 0x74, 0x68, 0x65, 0x20, 0x73,
    0x6c, 0x69, 0x74, 0x68, 0x79, 0x20, 0x74, 0x6f, 0x76, 0x65, 0x73, 0x0a,
    0x44, 0x69, 0x64, 0x20, 0x67, 0x79, 0x72, 0x65, 0x20, 0x61, 0x6e, 0x64,
    0x20, 0x67, 0x69, 0x6d, 0x62, 0x6c, 0x65, 0x20, 0x69, 0x6e, 0x20, 0x74,
    0x68, 0x65, 0x20, 0x77, 0x61, 0x62, 0x65, 0x3a, 0x0a, 0x41, 0x6c, 0x6c,
    0x20, 0x6d, 0x69, 0x6d, 0x73, 0x79, 0x20, 0x77, 0x65, 0x72, 0x65, 0x20,
    0x74, 0x68, 0x65, 0x20, 0x62, 0x6f, 0x72, 0x6f, 0x67, 0x6f, 0x76, 0x65,
    0x73, 0x2c, 0x0a, 0x41, 0x6e, 0x64, 0x20, 0x74, 0x68, 0x65, 0x20, 0x6d,
    0x6f, 0x6d, 0x65, 0x20, 0x72, 0x61, 0x74, 0x68, 0x73, 0x20, 0x6f, 0x75,
    0x74, 0x67, 0x72, 0x61, 0x62, 0x65, 0x2e,
};
static const uint8_t A34_TAG[16] = {
    0x45, 0x41, 0x66, 0x9a, 0x7e, 0xaa, 0xee, 0x61, 0xe7, 0x08, 0xdc, 0x7c,
    0xbc, 0xc5, 0xeb, 0x62,
};
static const uint8_t A35_KEY[32] = {
    0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
static const uint8_t A35_MSG[16] = {
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff,
};
static const uint8_t A35_TAG[16] = {
    0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00,
};
static const uint8_t A36_KEY[32] = {
    0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
};
static const uint8_t A36_MSG[16] = {
    0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00,
};
static const uint8_t A36_TAG[16] = {
    0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00,
};
static const uint8_t A37_KEY[32] = {
    0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
static const uint8_t A37_MSG[48] = {
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xf0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x11, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
static const uint8_t A37_TAG[16] = {
    0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00,
};
static const uint8_t A38_KEY[32] = {
    0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
static const uint8_t A38_MSG[48] = {
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xfb, 0xfe, 0xfe, 0xfe, 0xfe, 0xfe, 0xfe, 0xfe,
    0xfe, 0xfe, 0xfe, 0xfe, 0xfe, 0xfe, 0xfe, 0xfe, 0x01, 0x01, 0x01, 0x01,
    0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
};
static const uint8_t A38_TAG[16] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00,
};
static const uint8_t A39_KEY[32] = {
    0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
static const uint8_t A39_MSG[16] = {
    0xfd, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff,
};
static const uint8_t A39_TAG[16] = {
    0xfa, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff,
};
static const uint8_t A310_KEY[32] = {
    0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
static const uint8_t A310_MSG[64] = {
    0xe3, 0x35, 0x94, 0xd7, 0x50, 0x5e, 0x43, 0xb9, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x33, 0x94, 0xd7, 0x50, 0x5e, 0x43, 0x79, 0xcd,
    0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00,
};
static const uint8_t A310_TAG[16] = {
    0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x55, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00,
};
static const uint8_t A311_KEY[32] = {
    0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
static const uint8_t A311_MSG[48] = {
    0xe3, 0x35, 0x94, 0xd7, 0x50, 0x5e, 0x43, 0xb9, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x33, 0x94, 0xd7, 0x50, 0x5e, 0x43, 0x79, 0xcd,
    0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
static const uint8_t A311_TAG[16] = {
    0x13, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00,
};
/* ---- RFC 7539 A.4: Poly1305 key generation from ChaCha20 ---- */
static const uint8_t A41_KEY[32] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
static const uint8_t A41_NONCE[12] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
static const uint8_t A41_OTK[32] = {
    0x76, 0xb8, 0xe0, 0xad, 0xa0, 0xf1, 0x3d, 0x90, 0x40, 0x5d, 0x6a, 0xe5,
    0x53, 0x86, 0xbd, 0x28, 0xbd, 0xd2, 0x19, 0xb8, 0xa0, 0x8d, 0xed, 0x1a,
    0xa8, 0x36, 0xef, 0xcc, 0x8b, 0x77, 0x0d, 0xc7,
};
static const uint8_t A42_KEY[32] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01,
};
static const uint8_t A42_NONCE[12] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02,
};
static const uint8_t A42_OTK[32] = {
    0xec, 0xfa, 0x25, 0x4f, 0x84, 0x5f, 0x64, 0x74, 0x73, 0xd3, 0xcb, 0x14,
    0x0d, 0xa9, 0xe8, 0x76, 0x06, 0xcb, 0x33, 0x06, 0x6c, 0x44, 0x7b, 0x87,
    0xbc, 0x26, 0x66, 0xdd, 0xe3, 0xfb, 0xb7, 0x39,
};
static const uint8_t A43_KEY[32] = {
    0x1c, 0x92, 0x40, 0xa5, 0xeb, 0x55, 0xd3, 0x8a, 0xf3, 0x33, 0x88, 0x86,
    0x04, 0xf6, 0xb5, 0xf0, 0x47, 0x39, 0x17, 0xc1, 0x40, 0x2b, 0x80, 0x09,
    0x9d, 0xca, 0x5c, 0xbc, 0x20, 0x70, 0x75, 0xc0,
};
static const uint8_t A43_NONCE[12] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02,
};
static const uint8_t A43_OTK[32] = {
    0x96, 0x5e, 0x3b, 0xc6, 0xf9, 0xec, 0x7e, 0xd9, 0x56, 0x08, 0x08, 0xf4,
    0xd2, 0x29, 0xf9, 0x4b, 0x13, 0x7f, 0xf2, 0x75, 0xca, 0x9b, 0x3f, 0xcb,
    0xdd, 0x59, 0xde, 0xaa, 0xd2, 0x33, 0x10, 0xae,
};
/* ---- RFC 7539 2.8.2 / RFC 8439 2.8.2: ChaCha20-Poly1305 AEAD ---- */
static const uint8_t AEAD_PT[114] = {
    0x4c, 0x61, 0x64, 0x69, 0x65, 0x73, 0x20, 0x61, 0x6e, 0x64, 0x20, 0x47,
    0x65, 0x6e, 0x74, 0x6c, 0x65, 0x6d, 0x65, 0x6e, 0x20, 0x6f, 0x66, 0x20,
    0x74, 0x68, 0x65, 0x20, 0x63, 0x6c, 0x61, 0x73, 0x73, 0x20, 0x6f, 0x66,
    0x20, 0x27, 0x39, 0x39, 0x3a, 0x20, 0x49, 0x66, 0x20, 0x49, 0x20, 0x63,
    0x6f, 0x75, 0x6c, 0x64, 0x20, 0x6f, 0x66, 0x66, 0x65, 0x72, 0x20, 0x79,
    0x6f, 0x75, 0x20, 0x6f, 0x6e, 0x6c, 0x79, 0x20, 0x6f, 0x6e, 0x65, 0x20,
    0x74, 0x69, 0x70, 0x20, 0x66, 0x6f, 0x72, 0x20, 0x74, 0x68, 0x65, 0x20,
    0x66, 0x75, 0x74, 0x75, 0x72, 0x65, 0x2c, 0x20, 0x73, 0x75, 0x6e, 0x73,
    0x63, 0x72, 0x65, 0x65, 0x6e, 0x20, 0x77, 0x6f, 0x75, 0x6c, 0x64, 0x20,
    0x62, 0x65, 0x20, 0x69, 0x74, 0x2e,
};
static const uint8_t AEAD_AD[12] = {
    0x50, 0x51, 0x52, 0x53, 0xc0, 0xc1, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7,
};
static const uint8_t AEAD_KEY[32] = {
    0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8a, 0x8b,
    0x8c, 0x8d, 0x8e, 0x8f, 0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97,
    0x98, 0x99, 0x9a, 0x9b, 0x9c, 0x9d, 0x9e, 0x9f,
};
static const uint8_t AEAD_NONCE[12] = {
    0x07, 0x00, 0x00, 0x00, 0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47,
};
static const uint8_t AEAD_CT[114] = {
    0xd3, 0x1a, 0x8d, 0x34, 0x64, 0x8e, 0x60, 0xdb, 0x7b, 0x86, 0xaf, 0xbc,
    0x53, 0xef, 0x7e, 0xc2, 0xa4, 0xad, 0xed, 0x51, 0x29, 0x6e, 0x08, 0xfe,
    0xa9, 0xe2, 0xb5, 0xa7, 0x36, 0xee, 0x62, 0xd6, 0x3d, 0xbe, 0xa4, 0x5e,
    0x8c, 0xa9, 0x67, 0x12, 0x82, 0xfa, 0xfb, 0x69, 0xda, 0x92, 0x72, 0x8b,
    0x1a, 0x71, 0xde, 0x0a, 0x9e, 0x06, 0x0b, 0x29, 0x05, 0xd6, 0xa5, 0xb6,
    0x7e, 0xcd, 0x3b, 0x36, 0x92, 0xdd, 0xbd, 0x7f, 0x2d, 0x77, 0x8b, 0x8c,
    0x98, 0x03, 0xae, 0xe3, 0x28, 0x09, 0x1b, 0x58, 0xfa, 0xb3, 0x24, 0xe4,
    0xfa, 0xd6, 0x75, 0x94, 0x55, 0x85, 0x80, 0x8b, 0x48, 0x31, 0xd7, 0xbc,
    0x3f, 0xf4, 0xde, 0xf0, 0x8e, 0x4b, 0x7a, 0x9d, 0xe5, 0x76, 0xd2, 0x65,
    0x86, 0xce, 0xc6, 0x4b, 0x61, 0x16,
};
static const uint8_t AEAD_TAG[16] = {
    0x1a, 0xe1, 0x0b, 0x59, 0x4f, 0x09, 0xe2, 0x6a, 0x7e, 0x90, 0x2e, 0xcb,
    0xd0, 0x60, 0x06, 0x91,
};
static const uint8_t AEAD_OTK[32] = {
    0x7b, 0xac, 0x2b, 0x25, 0x2d, 0xb4, 0x47, 0xaf, 0x09, 0xb6, 0x7a, 0x55,
    0xa4, 0xe9, 0x55, 0x84, 0x0a, 0xe1, 0xd6, 0x73, 0x10, 0x75, 0xd9, 0xeb,
    0x2a, 0x93, 0x75, 0x78, 0x3e, 0xd5, 0x53, 0xff,
};
static const uint8_t AEAD_KS[114] = {
    0x9f, 0x7b, 0xe9, 0x5d, 0x01, 0xfd, 0x40, 0xba, 0x15, 0xe2, 0x8f, 0xfb,
    0x36, 0x81, 0x0a, 0xae, 0xc1, 0xc0, 0x88, 0x3f, 0x09, 0x01, 0x6e, 0xde,
    0xdd, 0x8a, 0xd0, 0x87, 0x55, 0x82, 0x03, 0xa5, 0x4e, 0x9e, 0xcb, 0x38,
    0xac, 0x8e, 0x5e, 0x2b, 0xb8, 0xda, 0xb2, 0x0f, 0xfa, 0xdb, 0x52, 0xe8,
    0x75, 0x04, 0xb2, 0x6e, 0xbe, 0x69, 0x6d, 0x4f, 0x60, 0xa4, 0x85, 0xcf,
    0x11, 0xb8, 0x1b, 0x59, 0xfc, 0xb1, 0xc4, 0x5f, 0x42, 0x19, 0xee, 0xac,
    0xec, 0x6a, 0xde, 0xc3, 0x4e, 0x66, 0x69, 0x78, 0x8e, 0xdb, 0x41, 0xc4,
    0x9c, 0xa3, 0x01, 0xe1, 0x27, 0xe0, 0xac, 0xab, 0x3b, 0x44, 0xb9, 0xcf,
    0x5c, 0x86, 0xbb, 0x95, 0xe0, 0x6b, 0x0d, 0xf2, 0x90, 0x1a, 0xb6, 0x45,
    0xe4, 0xab, 0xe6, 0x22, 0x15, 0x38,
};
static const uint8_t AEAD_MACDATA[160] = {
    0x50, 0x51, 0x52, 0x53, 0xc0, 0xc1, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7,
    0x00, 0x00, 0x00, 0x00, 0xd3, 0x1a, 0x8d, 0x34, 0x64, 0x8e, 0x60, 0xdb,
    0x7b, 0x86, 0xaf, 0xbc, 0x53, 0xef, 0x7e, 0xc2, 0xa4, 0xad, 0xed, 0x51,
    0x29, 0x6e, 0x08, 0xfe, 0xa9, 0xe2, 0xb5, 0xa7, 0x36, 0xee, 0x62, 0xd6,
    0x3d, 0xbe, 0xa4, 0x5e, 0x8c, 0xa9, 0x67, 0x12, 0x82, 0xfa, 0xfb, 0x69,
    0xda, 0x92, 0x72, 0x8b, 0x1a, 0x71, 0xde, 0x0a, 0x9e, 0x06, 0x0b, 0x29,
    0x05, 0xd6, 0xa5, 0xb6, 0x7e, 0xcd, 0x3b, 0x36, 0x92, 0xdd, 0xbd, 0x7f,
    0x2d, 0x77, 0x8b, 0x8c, 0x98, 0x03, 0xae, 0xe3, 0x28, 0x09, 0x1b, 0x58,
    0xfa, 0xb3, 0x24, 0xe4, 0xfa, 0xd6, 0x75, 0x94, 0x55, 0x85, 0x80, 0x8b,
    0x48, 0x31, 0xd7, 0xbc, 0x3f, 0xf4, 0xde, 0xf0, 0x8e, 0x4b, 0x7a, 0x9d,
    0xe5, 0x76, 0xd2, 0x65, 0x86, 0xce, 0xc6, 0x4b, 0x61, 0x16, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x0c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x72, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00,
};
/* ---- RFC 7539 A.5 + RFC 8439 A.5: AEAD decryption vector ---- */
static const uint8_t A5_KEY[32] = {
    0x1c, 0x92, 0x40, 0xa5, 0xeb, 0x55, 0xd3, 0x8a, 0xf3, 0x33, 0x88, 0x86,
    0x04, 0xf6, 0xb5, 0xf0, 0x47, 0x39, 0x17, 0xc1, 0x40, 0x2b, 0x80, 0x09,
    0x9d, 0xca, 0x5c, 0xbc, 0x20, 0x70, 0x75, 0xc0,
};
static const uint8_t A5_CT[265] = {
    0x64, 0xa0, 0x86, 0x15, 0x75, 0x86, 0x1a, 0xf4, 0x60, 0xf0, 0x62, 0xc7,
    0x9b, 0xe6, 0x43, 0xbd, 0x5e, 0x80, 0x5c, 0xfd, 0x34, 0x5c, 0xf3, 0x89,
    0xf1, 0x08, 0x67, 0x0a, 0xc7, 0x6c, 0x8c, 0xb2, 0x4c, 0x6c, 0xfc, 0x18,
    0x75, 0x5d, 0x43, 0xee, 0xa0, 0x9e, 0xe9, 0x4e, 0x38, 0x2d, 0x26, 0xb0,
    0xbd, 0xb7, 0xb7, 0x3c, 0x32, 0x1b, 0x01, 0x00, 0xd4, 0xf0, 0x3b, 0x7f,
    0x35, 0x58, 0x94, 0xcf, 0x33, 0x2f, 0x83, 0x0e, 0x71, 0x0b, 0x97, 0xce,
    0x98, 0xc8, 0xa8, 0x4a, 0xbd, 0x0b, 0x94, 0x81, 0x14, 0xad, 0x17, 0x6e,
    0x00, 0x8d, 0x33, 0xbd, 0x60, 0xf9, 0x82, 0xb1, 0xff, 0x37, 0xc8, 0x55,
    0x97, 0x97, 0xa0, 0x6e, 0xf4, 0xf0, 0xef, 0x61, 0xc1, 0x86, 0x32, 0x4e,
    0x2b, 0x35, 0x06, 0x38, 0x36, 0x06, 0x90, 0x7b, 0x6a, 0x7c, 0x02, 0xb0,
    0xf9, 0xf6, 0x15, 0x7b, 0x53, 0xc8, 0x67, 0xe4, 0xb9, 0x16, 0x6c, 0x76,
    0x7b, 0x80, 0x4d, 0x46, 0xa5, 0x9b, 0x52, 0x16, 0xcd, 0xe7, 0xa4, 0xe9,
    0x90, 0x40, 0xc5, 0xa4, 0x04, 0x33, 0x22, 0x5e, 0xe2, 0x82, 0xa1, 0xb0,
    0xa0, 0x6c, 0x52, 0x3e, 0xaf, 0x45, 0x34, 0xd7, 0xf8, 0x3f, 0xa1, 0x15,
    0x5b, 0x00, 0x47, 0x71, 0x8c, 0xbc, 0x54, 0x6a, 0x0d, 0x07, 0x2b, 0x04,
    0xb3, 0x56, 0x4e, 0xea, 0x1b, 0x42, 0x22, 0x73, 0xf5, 0x48, 0x27, 0x1a,
    0x0b, 0xb2, 0x31, 0x60, 0x53, 0xfa, 0x76, 0x99, 0x19, 0x55, 0xeb, 0xd6,
    0x31, 0x59, 0x43, 0x4e, 0xce, 0xbb, 0x4e, 0x46, 0x6d, 0xae, 0x5a, 0x10,
    0x73, 0xa6, 0x72, 0x76, 0x27, 0x09, 0x7a, 0x10, 0x49, 0xe6, 0x17, 0xd9,
    0x1d, 0x36, 0x10, 0x94, 0xfa, 0x68, 0xf0, 0xff, 0x77, 0x98, 0x71, 0x30,
    0x30, 0x5b, 0xea, 0xba, 0x2e, 0xda, 0x04, 0xdf, 0x99, 0x7b, 0x71, 0x4d,
    0x6c, 0x6f, 0x2c, 0x29, 0xa6, 0xad, 0x5c, 0xb4, 0x02, 0x2b, 0x02, 0x70,
    0x9b,
};
static const uint8_t A5_NONCE[12] = {
    0x00, 0x00, 0x00, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08,
};
static const uint8_t A5_AD[12] = {
    0xf3, 0x33, 0x88, 0x86, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x4e, 0x91,
};
static const uint8_t A5_TAG[16] = {
    0xee, 0xad, 0x9d, 0x67, 0x89, 0x0c, 0xbb, 0x22, 0x39, 0x23, 0x36, 0xfe,
    0xa1, 0x85, 0x1f, 0x38,
};
static const uint8_t A5_PT[265] = {
    0x49, 0x6e, 0x74, 0x65, 0x72, 0x6e, 0x65, 0x74, 0x2d, 0x44, 0x72, 0x61,
    0x66, 0x74, 0x73, 0x20, 0x61, 0x72, 0x65, 0x20, 0x64, 0x72, 0x61, 0x66,
    0x74, 0x20, 0x64, 0x6f, 0x63, 0x75, 0x6d, 0x65, 0x6e, 0x74, 0x73, 0x20,
    0x76, 0x61, 0x6c, 0x69, 0x64, 0x20, 0x66, 0x6f, 0x72, 0x20, 0x61, 0x20,
    0x6d, 0x61, 0x78, 0x69, 0x6d, 0x75, 0x6d, 0x20, 0x6f, 0x66, 0x20, 0x73,
    0x69, 0x78, 0x20, 0x6d, 0x6f, 0x6e, 0x74, 0x68, 0x73, 0x20, 0x61, 0x6e,
    0x64, 0x20, 0x6d, 0x61, 0x79, 0x20, 0x62, 0x65, 0x20, 0x75, 0x70, 0x64,
    0x61, 0x74, 0x65, 0x64, 0x2c, 0x20, 0x72, 0x65, 0x70, 0x6c, 0x61, 0x63,
    0x65, 0x64, 0x2c, 0x20, 0x6f, 0x72, 0x20, 0x6f, 0x62, 0x73, 0x6f, 0x6c,
    0x65, 0x74, 0x65, 0x64, 0x20, 0x62, 0x79, 0x20, 0x6f, 0x74, 0x68, 0x65,
    0x72, 0x20, 0x64, 0x6f, 0x63, 0x75, 0x6d, 0x65, 0x6e, 0x74, 0x73, 0x20,
    0x61, 0x74, 0x20, 0x61, 0x6e, 0x79, 0x20, 0x74, 0x69, 0x6d, 0x65, 0x2e,
    0x20, 0x49, 0x74, 0x20, 0x69, 0x73, 0x20, 0x69, 0x6e, 0x61, 0x70, 0x70,
    0x72, 0x6f, 0x70, 0x72, 0x69, 0x61, 0x74, 0x65, 0x20, 0x74, 0x6f, 0x20,
    0x75, 0x73, 0x65, 0x20, 0x49, 0x6e, 0x74, 0x65, 0x72, 0x6e, 0x65, 0x74,
    0x2d, 0x44, 0x72, 0x61, 0x66, 0x74, 0x73, 0x20, 0x61, 0x73, 0x20, 0x72,
    0x65, 0x66, 0x65, 0x72, 0x65, 0x6e, 0x63, 0x65, 0x20, 0x6d, 0x61, 0x74,
    0x65, 0x72, 0x69, 0x61, 0x6c, 0x20, 0x6f, 0x72, 0x20, 0x74, 0x6f, 0x20,
    0x63, 0x69, 0x74, 0x65, 0x20, 0x74, 0x68, 0x65, 0x6d, 0x20, 0x6f, 0x74,
    0x68, 0x65, 0x72, 0x20, 0x74, 0x68, 0x61, 0x6e, 0x20, 0x61, 0x73, 0x20,
    0x2f, 0xe2, 0x80, 0x9c, 0x77, 0x6f, 0x72, 0x6b, 0x20, 0x69, 0x6e, 0x20,
    0x70, 0x72, 0x6f, 0x67, 0x72, 0x65, 0x73, 0x73, 0x2e, 0x2f, 0xe2, 0x80,
    0x9d,
};
static const uint8_t A5_OTK[32] = {
    0xbd, 0xf0, 0x4a, 0xa9, 0x5c, 0xe4, 0xde, 0x89, 0x95, 0xb1, 0x4b, 0xb6,
    0xa1, 0x8f, 0xec, 0xaf, 0x26, 0x47, 0x8f, 0x50, 0xc0, 0x54, 0xf5, 0x63,
    0xdb, 0xc0, 0xa2, 0x1e, 0x26, 0x15, 0x72, 0xaa,
};
static const uint8_t A5_MACDATA[304] = {
    0xf3, 0x33, 0x88, 0x86, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x4e, 0x91,
    0x00, 0x00, 0x00, 0x00, 0x64, 0xa0, 0x86, 0x15, 0x75, 0x86, 0x1a, 0xf4,
    0x60, 0xf0, 0x62, 0xc7, 0x9b, 0xe6, 0x43, 0xbd, 0x5e, 0x80, 0x5c, 0xfd,
    0x34, 0x5c, 0xf3, 0x89, 0xf1, 0x08, 0x67, 0x0a, 0xc7, 0x6c, 0x8c, 0xb2,
    0x4c, 0x6c, 0xfc, 0x18, 0x75, 0x5d, 0x43, 0xee, 0xa0, 0x9e, 0xe9, 0x4e,
    0x38, 0x2d, 0x26, 0xb0, 0xbd, 0xb7, 0xb7, 0x3c, 0x32, 0x1b, 0x01, 0x00,
    0xd4, 0xf0, 0x3b, 0x7f, 0x35, 0x58, 0x94, 0xcf, 0x33, 0x2f, 0x83, 0x0e,
    0x71, 0x0b, 0x97, 0xce, 0x98, 0xc8, 0xa8, 0x4a, 0xbd, 0x0b, 0x94, 0x81,
    0x14, 0xad, 0x17, 0x6e, 0x00, 0x8d, 0x33, 0xbd, 0x60, 0xf9, 0x82, 0xb1,
    0xff, 0x37, 0xc8, 0x55, 0x97, 0x97, 0xa0, 0x6e, 0xf4, 0xf0, 0xef, 0x61,
    0xc1, 0x86, 0x32, 0x4e, 0x2b, 0x35, 0x06, 0x38, 0x36, 0x06, 0x90, 0x7b,
    0x6a, 0x7c, 0x02, 0xb0, 0xf9, 0xf6, 0x15, 0x7b, 0x53, 0xc8, 0x67, 0xe4,
    0xb9, 0x16, 0x6c, 0x76, 0x7b, 0x80, 0x4d, 0x46, 0xa5, 0x9b, 0x52, 0x16,
    0xcd, 0xe7, 0xa4, 0xe9, 0x90, 0x40, 0xc5, 0xa4, 0x04, 0x33, 0x22, 0x5e,
    0xe2, 0x82, 0xa1, 0xb0, 0xa0, 0x6c, 0x52, 0x3e, 0xaf, 0x45, 0x34, 0xd7,
    0xf8, 0x3f, 0xa1, 0x15, 0x5b, 0x00, 0x47, 0x71, 0x8c, 0xbc, 0x54, 0x6a,
    0x0d, 0x07, 0x2b, 0x04, 0xb3, 0x56, 0x4e, 0xea, 0x1b, 0x42, 0x22, 0x73,
    0xf5, 0x48, 0x27, 0x1a, 0x0b, 0xb2, 0x31, 0x60, 0x53, 0xfa, 0x76, 0x99,
    0x19, 0x55, 0xeb, 0xd6, 0x31, 0x59, 0x43, 0x4e, 0xce, 0xbb, 0x4e, 0x46,
    0x6d, 0xae, 0x5a, 0x10, 0x73, 0xa6, 0x72, 0x76, 0x27, 0x09, 0x7a, 0x10,
    0x49, 0xe6, 0x17, 0xd9, 0x1d, 0x36, 0x10, 0x94, 0xfa, 0x68, 0xf0, 0xff,
    0x77, 0x98, 0x71, 0x30, 0x30, 0x5b, 0xea, 0xba, 0x2e, 0xda, 0x04, 0xdf,
    0x99, 0x7b, 0x71, 0x4d, 0x6c, 0x6f, 0x2c, 0x29, 0xa6, 0xad, 0x5c, 0xb4,
    0x02, 0x2b, 0x02, 0x70, 0x9b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x0c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x09, 0x01, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00,
};

/* ------------------------------------------------------------------------ */
/* Context storage. The structs are the caller-owned objects (D-13); the union  */
/* is a raw buffer that only has to meet the documented size and alignment, so   */
/* the suite also proves the API is usable through void* with no struct type.    */
/* ------------------------------------------------------------------------ */

static cf_hacl_chacha20_ctx ctx_live;
static cf_hacl_chacha20_ctx ctx_clone;

union ctx_store {
    cf_hacl_chacha20_ctx aligned; /* size and alignment witness */
    uint8_t bytes[CF_HACL_CHACHA20_CTX_SIZE];
};

static union ctx_store store;

/* ------------------------------------------------------------------------ */
/* ChaCha20: published vectors, one-shot                                     */
/* ------------------------------------------------------------------------ */

static void test_cc20_vectors(void)
{
    const uint8_t *keys[3] = { A21_KEY, A22_KEY, A23_KEY };
    const uint8_t *nonces[3] = { A21_NONCE, A22_NONCE, A23_NONCE };
    const uint8_t *pts[3] = { A21_PT, A22_PT, A23_PT };
    const uint8_t *cts[3] = { A21_CT, A22_CT, A23_CT };
    const size_t lens[3] = { sizeof A21_PT, sizeof A22_PT, sizeof A23_PT };
    const uint64_t ctrs[3] = { A21_CTR, A22_CTR, A23_CTR };
    const uint8_t *gkeys[3] = { A41_KEY, A42_KEY, A43_KEY };
    const uint8_t *gnonces[3] = { A41_NONCE, A42_NONCE, A43_NONCE };
    const uint8_t *otks[3] = { A41_OTK, A42_OTK, A43_OTK };
    size_t i;
    char tag[40];

    SECTION("cc20 vectors");

    /* RFC 7539 2.3.2: the serialized block at counter 1 is the keystream of 64
     * zero bytes, i.e. the block function pinned through the cipher API. */
    wipe(o);
    CHECKRC(cf_hacl_chacha20_xor(o, o, 64u, V_BLOCK_KEY, V_BLOCK_NONCE, 1u),
            CRYPTO_OK, "cc20 2.3.2 rc");
    CHECKMEM(o, V_BLOCK_STREAM, 64u, "cc20 2.3.2 block");
    CHECKTAIL(o, 64u, "cc20 2.3.2 tail");

    /* RFC 7539 2.4.2: 114 bytes at counter 1 -- encrypt, decrypt, keystream. */
    CHECKRC(cf_hacl_chacha20_xor(o, V_SUN_PT, sizeof V_SUN_PT, V_SUN_KEY,
                                 V_SUN_NONCE, 1u), CRYPTO_OK, "cc20 2.4.2 enc");
    CHECKMEM(o, V_SUN_CT, sizeof V_SUN_CT, "cc20 2.4.2 ct");
    CHECKRC(cf_hacl_chacha20_xor(o, V_SUN_CT, sizeof V_SUN_CT, V_SUN_KEY,
                                 V_SUN_NONCE, 1u), CRYPTO_OK, "cc20 2.4.2 dec");
    CHECKMEM(o, V_SUN_PT, sizeof V_SUN_PT, "cc20 2.4.2 pt");
    mark(o, sizeof V_SUN_KS, 0u);
    CHECKRC(cf_hacl_chacha20_xor(o, o, sizeof V_SUN_KS, V_SUN_KEY, V_SUN_NONCE,
                                 1u), CRYPTO_OK, "cc20 2.4.2 ks rc");
    CHECKMEM(o, V_SUN_KS, sizeof V_SUN_KS, "cc20 2.4.2 ks");

    /* RFC 7539 A.2 #1..#3, counters 0, 1 and 42. #2 is 375 bytes (5 full
     * blocks plus 35) and #3 is 127 bytes (one byte short of 2 blocks), so both
     * end inside a block -- the case the streaming resume has to reproduce. */
    for (i = 0u; i < 3u; i++) {
        sprintf(tag, "cc20 A.2 #%u enc", (unsigned)(i + 1u));
        wipe(o);
        CHECKRC(cf_hacl_chacha20_xor(o, pts[i], lens[i], keys[i], nonces[i],
                                     ctrs[i]), CRYPTO_OK, tag);
        CHECKMEM(o, cts[i], lens[i], tag);
        CHECKTAIL(o, lens[i], tag);
        sprintf(tag, "cc20 A.2 #%u dec", (unsigned)(i + 1u));
        CHECKRC(cf_hacl_chacha20_xor(o, cts[i], lens[i], keys[i], nonces[i],
                                     ctrs[i]), CRYPTO_OK, tag);
        CHECKMEM(o, pts[i], lens[i], tag);
    }

    /* RFC 7539 A.4 / RFC 8439 2.6.2: the Poly1305 one-time key is the first 32
     * bytes of keystream block 0. Asking for 64 bytes must not change them. */
    for (i = 0u; i < 3u; i++) {
        mark(o, 32u, 0xa5u);
        CHECKRC(cf_hacl_chacha20_xor(o, zeros, 32u, gkeys[i], gnonces[i], 0u),
                CRYPTO_OK, "cc20 A.4 rc");
        CHECKMEM(o, otks[i], 32u, "cc20 A.4 otk");
        sprintf(tag, "cc20 A.4 #%u block", (unsigned)(i + 1u));
        mark(o, 64u, 0xa5u);
        CHECKRC(cf_hacl_chacha20_xor(o, zeros, 64u, gkeys[i], gnonces[i], 0u),
                CRYPTO_OK, tag);
        CHECKMEM(o, otks[i], 32u, tag);
    }
}

/* ------------------------------------------------------------------------ */
/* ChaCha20: streaming equivalence                                           */
/* ------------------------------------------------------------------------ */

/* Feed the plaintext in chunks of the given sizes. The output must equal the
 * published ciphertext byte for byte: a chunk that stops inside a block has to
 * leave the next call inside the same block, which is exactly what the
 * intra-block offset in the context is for. */
static void stream_runs(const uint8_t *key, const uint8_t *nonce,
                        uint64_t counter, const uint8_t *pt, const uint8_t *ct,
                        size_t len, const size_t *chunks, size_t nchunks,
                        const char *tag)
{
    size_t i = 0, pos = 0;
    int rc;

    rc = cf_hacl_chacha20_ctx_init(&ctx_live, key, nonce, counter);
    if (rc != CRYPTO_OK) { CHECKRC(rc, CRYPTO_OK, tag); return; }
    while (pos < len) {
        size_t take = chunks[i % nchunks];

        if (take > len - pos) take = len - pos;
        rc = cf_hacl_chacha20_ctx_xor(&ctx_live, o + pos, pt + pos, take);
        if (rc != CRYPTO_OK) { CHECKRC(rc, CRYPTO_OK, tag); break; }
        pos += take;
        i++;
    }
    CHECKRC(rc, CRYPTO_OK, tag);
    CHECK(pos == len, tag);
    CHECKMEM(o, ct, len, tag);
    cf_hacl_chacha20_ctx_clear(&ctx_live);
}

static void test_cc20_streaming(void)
{
    static const size_t one = 1u;
    static const size_t odd[] = { 1u, 2u, 3u, 5u, 7u, 11u, 13u, 17u, 19u, 23u,
                                  29u, 31u, 37u, 41u, 43u, 47u, 53u, 59u, 61u,
                                  63u, 64u, 65u };
    static const size_t blocks[] = { 64u, 64u, 64u, 64u, 64u, 64u, 64u, 64u,
                                     64u, 64u, 64u, 64u, 64u };
    static const size_t parts[] = { 13u, 51u, 2u, 47u, 14u }; /* sum 127 */
    size_t i;
    char tag[40];

    SECTION("cc20 streaming");

    stream_runs(V_SUN_KEY, V_SUN_NONCE, 1u, V_SUN_PT, V_SUN_CT,
                sizeof V_SUN_CT, &one, 1u,
                "cc20 stream 2.4.2 byte-at-a-time");
    stream_runs(A22_KEY, A22_NONCE, A22_CTR, A22_PT, A22_CT, sizeof A22_CT, &one,
                1u, "cc20 stream A.2 #2 byte-at-a-time");
    stream_runs(A23_KEY, A23_NONCE, A23_CTR, A23_PT, A23_CT, sizeof A23_CT,
                &one, 1u, "cc20 stream A.2 #3 byte-at-a-time");

    /* every two-way split of the 114-byte vector: 113 of them, 54 of which cut
     * a keystream block in two. */
    for (i = 1u; i < sizeof V_SUN_CT; i++) {
        size_t split[2];

        split[0] = i;
        split[1] = sizeof V_SUN_CT - i;
        sprintf(tag, "cc20 stream split %u", (unsigned)i);
        stream_runs(V_SUN_KEY, V_SUN_NONCE, 1u, V_SUN_PT, V_SUN_CT,
                    sizeof V_SUN_CT, split, 2u, tag);
    }

    /* ragged chunks, and exact block boundaries (the case where the offset must
     * stay at zero and no block may be regenerated twice). */
    stream_runs(A22_KEY, A22_NONCE, A22_CTR, A22_PT, A22_CT, sizeof A22_CT, odd,
                sizeof odd / sizeof odd[0], "cc20 stream ragged 375");
    stream_runs(A21_KEY, A21_NONCE, A21_CTR, A21_PT, A21_CT, sizeof A21_CT,
                blocks, sizeof blocks / sizeof blocks[0],
                "cc20 stream block-aligned");

    /* decryption direction through a five-way split */
    {
        size_t pos = 0;

        CHECKRC(cf_hacl_chacha20_ctx_init(&ctx_live, A23_KEY, A23_NONCE,
                                          A23_CTR), CRYPTO_OK,
                "cc20 stream a23 init");
        for (i = 0u; i < sizeof parts / sizeof parts[0]; i++) {
            CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, o + pos, A23_CT + pos,
                                             parts[i]), CRYPTO_OK,
                    "cc20 stream a23 chunk");
            pos += parts[i];
        }
        CHECK(pos == sizeof A23_CT, "cc20 stream a23 len");
        CHECKMEM(o, A23_PT, sizeof A23_PT, "cc20 stream a23 decrypt");
        cf_hacl_chacha20_ctx_clear(&ctx_live);
    }

    /* zero-length calls must not disturb the stream position */
    CHECKRC(cf_hacl_chacha20_ctx_init(&ctx_live, V_SUN_KEY, V_SUN_NONCE, 1u),
            CRYPTO_OK, "cc20 stream zero init");
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, o, V_SUN_PT, 0u), CRYPTO_OK,
            "cc20 stream zero 1");
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, o, NULL, 0u), CRYPTO_OK,
            "cc20 stream zero null in");
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, o, V_SUN_PT, 40u), CRYPTO_OK,
            "cc20 stream 40");
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, o, V_SUN_PT, 0u), CRYPTO_OK,
            "cc20 stream zero 2");
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, o + 40u, V_SUN_PT + 40u,
                                     sizeof V_SUN_PT - 40u), CRYPTO_OK,
            "cc20 stream rest");
    CHECKMEM(o, V_SUN_CT, sizeof V_SUN_CT, "cc20 stream empty calls");
    cf_hacl_chacha20_ctx_clear(&ctx_live);

    /* in-place streaming, including a call that starts mid-block */
    memcpy(o, V_SUN_PT, sizeof V_SUN_PT);
    CHECKRC(cf_hacl_chacha20_ctx_init(&ctx_live, V_SUN_KEY, V_SUN_NONCE, 1u),
            CRYPTO_OK, "cc20 inplace init");
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, o, o, 30u), CRYPTO_OK,
            "cc20 inplace 30");
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, o + 30u, o + 30u, 4u),
            CRYPTO_OK, "cc20 inplace 4");
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, o + 34u, o + 34u,
                                     sizeof V_SUN_PT - 34u), CRYPTO_OK,
            "cc20 inplace rest");
    CHECKMEM(o, V_SUN_CT, sizeof V_SUN_CT, "cc20 inplace stream");
    cf_hacl_chacha20_ctx_clear(&ctx_live);

    /* clone: the context holds no pointer, so a mid-stream copy continues the
     * same keystream (CRYPTO_CAP_CLONE). */
    CHECKRC(cf_hacl_chacha20_ctx_init(&ctx_live, V_SUN_KEY, V_SUN_NONCE, 1u),
            CRYPTO_OK, "cc20 clone init");
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, o, V_SUN_PT, 50u), CRYPTO_OK,
            "cc20 clone head");
    memcpy(&ctx_clone, &ctx_live, sizeof ctx_clone);
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, p, V_SUN_PT + 50u,
                                     sizeof V_SUN_PT - 50u), CRYPTO_OK,
            "cc20 clone a");
    CHECKMEM(p, V_SUN_CT + 50u, sizeof V_SUN_CT - 50u, "cc20 clone a ct");
    /* the clone must be independent: ctx_live has run on to byte 114, so the
     * clone's next byte is still stream byte 50, not stream byte 114. */
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_clone, q, V_SUN_PT + 50u, 1u),
            CRYPTO_OK, "cc20 clone b head");
    CHECKMEM(q, V_SUN_CT + 50u, 1u, "cc20 clone independent");
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_clone, q + 1u, V_SUN_PT + 51u,
                                     sizeof V_SUN_PT - 51u), CRYPTO_OK,
            "cc20 clone b rest");
    CHECKMEM(q, V_SUN_CT + 50u, sizeof V_SUN_CT - 50u, "cc20 clone b ct");
    cf_hacl_chacha20_ctx_clear(&ctx_live);
    cf_hacl_chacha20_ctx_clear(&ctx_clone);
}

/* ------------------------------------------------------------------------ */
/* ChaCha20: context state machine                                           */
/* ------------------------------------------------------------------------ */

static void test_cc20_context(void)
{
    cf_hacl_chacha20_ctx *c = &store.aligned;
    void *raw = (void *)&store.bytes[0];

    SECTION("cc20 context");

    _Static_assert(CF_HACL_CHACHA20_CTX_SIZE == 64u, "ctx size contract");
    _Static_assert(CF_HACL_CHACHA20_CTX_ALIGN == 8u, "ctx align contract");
    _Static_assert(sizeof store.bytes == CF_HACL_CHACHA20_CTX_SIZE,
                   "raw storage is exactly the contract size");

    /* Caller-owned storage that was never initialised: the in-band magic has to
     * catch it before a kernel runs over uninitialized key material. */
    memset(store.bytes, 0, sizeof store.bytes);
    CHECKRC(cf_hacl_chacha20_ctx_xor(raw, o, p, 16u), CRYPTO_ERR_CONTEXT,
            "cc20 use before init");
    CHECKRC(cf_hacl_chacha20_ctx_xor(NULL, o, p, 16u), CRYPTO_ERR_INVALID_ARG,
            "cc20 null ctx");
    CHECKRC(cf_hacl_chacha20_ctx_init(NULL, V_SUN_KEY, V_SUN_NONCE, 0u),
            CRYPTO_ERR_INVALID_ARG, "cc20 init null ctx");
    CHECKRC(cf_hacl_chacha20_ctx_init(raw, NULL, V_SUN_NONCE, 0u),
            CRYPTO_ERR_INVALID_ARG, "cc20 init null key");
    CHECKRC(cf_hacl_chacha20_ctx_init(raw, V_SUN_KEY, NULL, 0u),
            CRYPTO_ERR_INVALID_ARG, "cc20 init null nonce");
    CHECKRC(cf_hacl_chacha20_ctx_init(raw, V_SUN_KEY, V_SUN_NONCE,
                                      CF_HACL_CHACHA20_BLOCKS),
            CRYPTO_ERR_INVALID_ARG, "cc20 init ctr 2^32");

    /* a context initialised by another algorithm in the same component */
    c->magic = CF_HACL_SHA2_MAGIC;
    CHECKRC(cf_hacl_chacha20_ctx_xor(raw, o, p, 16u), CRYPTO_ERR_CONTEXT,
            "cc20 foreign magic");

    /* the raw buffer path, used through void* only */
    CHECKRC(cf_hacl_chacha20_ctx_init(raw, V_SUN_KEY, V_SUN_NONCE, 1u),
            CRYPTO_OK, "cc20 raw init");
    CHECKRC(cf_hacl_chacha20_ctx_xor(raw, o, V_SUN_CT, 10u), CRYPTO_OK,
            "cc20 raw xor");
    CHECKMEM(o, V_SUN_PT, 10u, "cc20 raw decrypt");
    cf_hacl_chacha20_ctx_clear(raw);
    CHECKRC(cf_hacl_chacha20_ctx_xor(raw, o, p, 16u), CRYPTO_ERR_CONTEXT,
            "cc20 clear then reuse");
    CHECK(c->magic == 0u, "cc20 clear zeroes magic");
    CHECK(all_zero(c->key, sizeof c->key), "cc20 clear scrubs key");
    CHECK(all_zero(c->nonce, sizeof c->nonce), "cc20 clear scrubs nonce");
    CHECK(all_zero(c->pad_, sizeof c->pad_), "cc20 clear scrubs pad");

    /* corrupt state is a context error, and it must be caught before the
     * kernel sees the key material */
    CHECKRC(cf_hacl_chacha20_ctx_init(&ctx_live, V_SUN_KEY, V_SUN_NONCE, 1u),
            CRYPTO_OK, "cc20 corrupt init");
    ctx_live.pad_[0] = CC20_BLOCK;
    mark(o, 16u, 0xa5u);
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, o, p, 16u), CRYPTO_ERR_CONTEXT,
            "cc20 corrupt offset");
    /* the state check precedes every write, so the output keeps what the caller
     * had there -- unlike the length-bound paths, which scrub (see below). */
    CHECK(all_val(o, 16u, 0xa5u), "cc20 corrupt wrote nothing");
    ctx_live.pad_[0] = 0u;
    ctx_live.pad_[1] = 1u;
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, o, p, 16u), CRYPTO_ERR_CONTEXT,
            "cc20 corrupt pad 1");
    ctx_live.pad_[1] = 0u;
    ctx_live.pad_[2] = 0x80u;
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, o, p, 16u), CRYPTO_ERR_CONTEXT,
            "cc20 corrupt pad 2");
    ctx_live.pad_[2] = 0u;
    ctx_live.pad_[3] = 1u;
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, o, p, 16u), CRYPTO_ERR_CONTEXT,
            "cc20 corrupt pad 3");
    ctx_live.pad_[3] = 0u;
    ctx_live.blocks = (uint64_t)1 << 40;
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, o, p, 16u), CRYPTO_ERR_CONTEXT,
            "cc20 corrupt blocks");
    /* blocks == 2^32 is the legitimate exhausted state, not a corrupt one: it
     * must be reported as an argument error, with a zero-length call still OK */
    ctx_live.blocks = CF_HACL_CHACHA20_BLOCKS;
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, o, p, 1u),
            CRYPTO_ERR_INVALID_ARG, "cc20 exhausted blocks");
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, o, p, 0u), CRYPTO_OK,
            "cc20 exhausted zero len");
    cf_hacl_chacha20_ctx_clear(&ctx_live);

    /* a cleared context must hold no key material at all */
    cf_hacl_chacha20_ctx_clear(NULL);
    CHECK(1, "cc20 clear null harmless");
}

/* ------------------------------------------------------------------------ */
/* ChaCha20: bounds and argument matrix                                      */
/* ------------------------------------------------------------------------ */

static void test_cc20_bounds(void)
{
    const uint64_t top = CF_HACL_CHACHA20_BLOCKS; /* 2^32 blocks = 2^38 bytes */

    SECTION("cc20 bounds");

    /* the counter is a 32-bit block index: 2^32 and above cannot be expressed */
    wipe(o);
    mark(o, 64u, 0xa5u);
    CHECKRC(cf_hacl_chacha20_xor(o, p, 16u, V_SUN_KEY, V_SUN_NONCE, top),
            CRYPTO_ERR_INVALID_ARG, "cc20 ctr 2^32");
    CHECKRC(cf_hacl_chacha20_xor(o, p, 16u, V_SUN_KEY, V_SUN_NONCE, top + 1u),
            CRYPTO_ERR_INVALID_ARG, "cc20 ctr 2^32+1");
    CHECKRC(cf_hacl_chacha20_xor(o, p, 16u, V_SUN_KEY, V_SUN_NONCE,
                                 (uint64_t)UINT64_MAX), CRYPTO_ERR_INVALID_ARG,
            "cc20 ctr huge");
    /* the counter bound is checked before the kernel runs, so the 16 bytes this
     * call would have written stay exactly as the caller had them; a refusal
     * that zeroized them would itself be the write the contract forbids. */
    CHECK(all_val(o, 16u, 0xa5u), "cc20 bad ctr left the buffer alone");
    CHECK(all_val(o + 16u, 48u, 0xa5u), "cc20 bad ctr past output");

    /* the last block of the space is usable, the 65th byte past it is not */
    fill_pattern(p, 256u);
    CHECKRC(cf_hacl_chacha20_xor(o, p, 64u, V_SUN_KEY, V_SUN_NONCE, top - 1u),
            CRYPTO_OK, "cc20 last block");
    CHECKTAIL(o, 64u, "cc20 last block tail");
    memcpy(r, o, 64u);
    mark(o + 64u, 16u, 0xa5u);
    CHECKRC(cf_hacl_chacha20_xor(o, p, 65u, V_SUN_KEY, V_SUN_NONCE, top - 1u),
            CRYPTO_ERR_INVALID_ARG, "cc20 one past last block");
    /* the bound is checked before anything is produced, so the ciphertext from
     * the accepted call above is still there byte for byte */
    CHECKMEM(o, r, 64u, "cc20 past last left the ciphertext");
    /* in_len was 65, so byte 64 is inside the span this call was asked to
     * write; the canary there proves the refusal stopped before the kernel. */
    CHECK(all_val(o + 64u, 1u, 0xa5u), "cc20 past last byte untouched");
    CHECK(all_val(o + 65u, 15u, 0xa5u), "cc20 past last tail untouched");
    CHECKRC(cf_hacl_chacha20_xor(o, p, 128u, V_SUN_KEY, V_SUN_NONCE, top - 2u),
            CRYPTO_OK, "cc20 last two blocks");
    memcpy(q, o, 128u);
    CHECKRC(cf_hacl_chacha20_xor(o, p, 129u, V_SUN_KEY, V_SUN_NONCE, top - 2u),
            CRYPTO_ERR_INVALID_ARG, "cc20 past last two blocks");
    CHECKMEM(o, q, 128u, "cc20 past two left the ciphertext");
    /* the two-block call must be the same keystream as the single last block
     * taken from the block before it: the counter arithmetic is additive */
    CHECKRC(cf_hacl_chacha20_xor(o, p, 64u, V_SUN_KEY, V_SUN_NONCE, top - 1u),
            CRYPTO_OK, "cc20 last block again");
    CHECKMEM(o, r, 64u, "cc20 last block stable");

    /* streaming to the very end of the block space, with a stop inside the
     * final block */
    CHECKRC(cf_hacl_chacha20_ctx_init(&ctx_live, V_SUN_KEY, V_SUN_NONCE,
                                      top - 1u), CRYPTO_OK, "cc20 tail init");
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, o, p, 10u), CRYPTO_OK,
            "cc20 tail 10");
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, o + 10u, p + 10u, 54u),
            CRYPTO_OK, "cc20 tail 54");
    mark(o + 64u, 1u, 0xa5u);
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, o + 64u, p + 64u, 1u),
            CRYPTO_ERR_INVALID_ARG, "cc20 tail exhausted");
    CHECK(all_val(o + 64u, 1u, 0xa5u), "cc20 tail rejection left the byte");
    CHECK(ctx_live.blocks == top, "cc20 tail blocks at 2^32");
    CHECK(ctx_live.pad_[0] == 0u, "cc20 tail pad at zero");
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, o, p, 0u), CRYPTO_OK,
            "cc20 tail zero len");
    CHECKRC(cf_hacl_chacha20_ctx_init(&ctx_live, V_SUN_KEY, V_SUN_NONCE,
                                      top - 1u), CRYPTO_OK, "cc20 tail reinit");
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, q, p, 64u), CRYPTO_OK,
            "cc20 tail full");
    CHECKMEM(q, r, 64u, "cc20 tail equals one-shot");
    cf_hacl_chacha20_ctx_clear(&ctx_live);

    /* the same across a block boundary one short of the end, split so that the
     * resume path is the one that hits the limit */
    CHECKRC(cf_hacl_chacha20_ctx_init(&ctx_live, V_SUN_KEY, V_SUN_NONCE,
                                      top - 2u), CRYPTO_OK, "cc20 tail2 init");
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, o, p, 100u), CRYPTO_OK,
            "cc20 tail2 100");
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, o + 100u, p + 100u, 27u),
            CRYPTO_OK, "cc20 tail2 27");
    /* 100 bytes leave the stream at block top-1 offset 36; the 27-byte call
     * resumes that block and stops 1 byte before its end, so the resume path is
     * the one that reaches the limit. */
    CHECK(ctx_live.blocks == top - 1u, "cc20 tail2 blocks at 2^32-1");
    CHECK(ctx_live.pad_[0] == 63u, "cc20 tail2 pad 63");
    mark(o + 127u, 2u, 0xa5u);
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, o + 127u, p + 127u, 2u),
            CRYPTO_ERR_INVALID_ARG, "cc20 tail2 past end");
    CHECK(all_val(o + 127u, 2u, 0xa5u), "cc20 tail2 rejection left the bytes");
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, o, p, 1u), CRYPTO_OK,
            "cc20 tail2 last byte");
    CHECK(ctx_live.blocks == top, "cc20 tail2 blocks exhausted");
    CHECK(ctx_live.pad_[0] == 0u, "cc20 tail2 pad at end");
    cf_hacl_chacha20_ctx_clear(&ctx_live);

    /* argument matrix: pointer and length rules are caught before any write */
    CHECKRC(cf_hacl_chacha20_xor(NULL, p, 16u, V_SUN_KEY, V_SUN_NONCE, 0u),
            CRYPTO_ERR_INVALID_ARG, "cc20 null out");
    CHECKRC(cf_hacl_chacha20_xor(o, NULL, 16u, V_SUN_KEY, V_SUN_NONCE, 0u),
            CRYPTO_ERR_INVALID_ARG, "cc20 null in");
    CHECKRC(cf_hacl_chacha20_xor(o, p, 16u, NULL, V_SUN_NONCE, 0u),
            CRYPTO_ERR_INVALID_ARG, "cc20 null key");
    CHECKRC(cf_hacl_chacha20_xor(o, p, 16u, V_SUN_KEY, NULL, 0u),
            CRYPTO_ERR_INVALID_ARG, "cc20 null nonce");
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, o, NULL, 16u),
            CRYPTO_ERR_CONTEXT, "cc20 cleared ctx state first");
    CHECKRC(cf_hacl_chacha20_xor(o, NULL, 0u, V_SUN_KEY, V_SUN_NONCE, 0u),
            CRYPTO_OK, "cc20 empty null in");
    CHECKRC(cf_hacl_chacha20_xor(NULL, NULL, 0u, V_SUN_KEY, V_SUN_NONCE, 0u),
            CRYPTO_OK, "cc20 empty null out");
    CHECKRC(cf_hacl_chacha20_xor(o, p, 0u, V_SUN_KEY, V_SUN_NONCE, 0u),
            CRYPTO_OK, "cc20 empty len");

#if HAVE_HUGE_LEN
    /* A length above the uint32_t the kernel takes is rejected, not truncated.
     * The buffers involved are the ordinary working ones: a wrapper that
     * silently truncated would call the kernel with 0 bytes and return OK, and
     * one that used the length unconverted would be caught by its own bounds
     * check, so neither case needs 4 GiB of memory to be detected. */
    mark(o, 64u, 0xa5u);
    CHECKRC(cf_hacl_chacha20_xor(o, p, HUGE_LEN, V_SUN_KEY, V_SUN_NONCE, 0u),
            CRYPTO_ERR_INVALID_ARG, "cc20 len over uint32");
    CHECK(all_val(o, 64u, 0xa5u), "cc20 len over uint32 untouched");
    CHECKRC(cf_hacl_chacha20_ctx_init(&ctx_live, V_SUN_KEY, V_SUN_NONCE, 0u),
            CRYPTO_OK, "cc20 huge init");
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, o, p, HUGE_LEN + 63u),
            CRYPTO_ERR_INVALID_ARG, "cc20 ctx len over uint32");
    CHECK(all_val(o, 64u, 0xa5u), "cc20 ctx len over uint32 untouched");
    cf_hacl_chacha20_ctx_clear(&ctx_live);
#endif
}

/* ------------------------------------------------------------------------ */
/* Poly1305                                                                  */
/* ------------------------------------------------------------------------ */

static void test_poly1305(void)
{
    const uint8_t *keys[12] = { P1305_252_KEY, A31_KEY, A32_KEY, A33_KEY,
                                A34_KEY, A35_KEY, A36_KEY, A37_KEY, A38_KEY,
                                A39_KEY, A310_KEY, A311_KEY };
    const uint8_t *msgs[12] = { P1305_252_MSG, A31_MSG, A32_MSG, A33_MSG,
                                A34_MSG, A35_MSG, A36_MSG, A37_MSG, A38_MSG,
                                A39_MSG, A310_MSG, A311_MSG };
    const uint8_t *tags[12] = { P1305_252_TAG, A31_TAG, A32_TAG, A33_TAG,
                                A34_TAG, A35_TAG, A36_TAG, A37_TAG, A38_TAG,
                                A39_TAG, A310_TAG, A311_TAG };
    const size_t lens[12] = { sizeof P1305_252_MSG, sizeof A31_MSG,
                              sizeof A32_MSG, sizeof A33_MSG, sizeof A34_MSG,
                              sizeof A35_MSG, sizeof A36_MSG, sizeof A37_MSG,
                              sizeof A38_MSG, sizeof A39_MSG, sizeof A310_MSG,
                              sizeof A311_MSG };
    size_t i;
    char tag[40];

    SECTION("poly1305 vectors");

    /* RFC 8439 2.5.2 and A.3 #1..#11 */
    for (i = 0u; i < 12u; i++) {
        wipe(o);
        mark(o, 16u, 0xa5u);
        sprintf(tag, "poly vec %u generate", (unsigned)i);
        CHECKRC(cf_hacl_poly1305_generate(o, 16u, keys[i], 32u, NULL, 0u,
                                          msgs[i], lens[i]), CRYPTO_OK, tag);
        CHECKMEM(o, tags[i], 16u, tag);
        CHECKTAIL(o, 16u, tag);
        sprintf(tag, "poly vec %u verify", (unsigned)i);
        CHECKRC(cf_hacl_poly1305_verify(tags[i], 16u, keys[i], 32u, NULL, 0u,
                                        msgs[i], lens[i]), CRYPTO_OK, tag);
        /* tag bit flip */
        memcpy(q, tags[i], 16u);
        q[8] ^= 0x01u;
        sprintf(tag, "poly vec %u bad tag", (unsigned)i);
        CHECKRC(cf_hacl_poly1305_verify(q, 16u, keys[i], 32u, NULL, 0u,
                                        msgs[i], lens[i]), CRYPTO_ERR_VERIFY,
                tag);
        /* key bit flip: byte 1 of the key is bit 8 of r, a bit the 2.5.1 clamp
         * leaves set, so every one of these tags moves with it. */
        memcpy(q, keys[i], 32u);
        q[1] ^= 0x01u;
        sprintf(tag, "poly vec %u bad key", (unsigned)i);
        CHECKRC(cf_hacl_poly1305_verify(tags[i], 16u, q, 32u, NULL, 0u,
                                        msgs[i], lens[i]), CRYPTO_ERR_VERIFY,
                tag);
        /* bits 0 and 1 of key bytes 4, 8 and 12 are cleared when r is formed
         * (RFC 8439 2.5.1), so a key that differs only there must still
         * authenticate: the clamp is part of the algorithm, not an option. */
        memcpy(q, keys[i], 32u);
        q[4] ^= 0x01u;
        sprintf(tag, "poly vec %u clamped key bit", (unsigned)i);
        CHECKRC(cf_hacl_poly1305_verify(tags[i], 16u, q, 32u, NULL, 0u,
                                        msgs[i], lens[i]), CRYPTO_OK, tag);
        /* r is the first half of the key, and RFC 8439 A.3 #1 and #2 publish an
         * all-zero one: with r = 0 the accumulator never leaves 0 and the tag is
         * s for every message, so a message mutation there proves nothing. The
         * message-independence is asserted as the expected value instead. */
        if (all_zero(keys[i], 16u) == 0) {
            memcpy(q, msgs[i], lens[i]);
            q[0] ^= 0x01u;
            sprintf(tag, "poly vec %u bad msg", (unsigned)i);
            CHECKRC(cf_hacl_poly1305_verify(tags[i], 16u, keys[i], 32u, NULL, 0u,
                                           q, lens[i]), CRYPTO_ERR_VERIFY, tag);
            /* Dropping the last byte changes the final block, and with it the
             * 0x01 padding byte, whenever that block is partial. For a
             * block-aligned message the published tags do not all move (A.3 #8
             * is one of them), so the claim is made only where the padding rule
             * guarantees it. */
            if ((lens[i] % 16u) != 0u) {
                sprintf(tag, "poly vec %u short msg", (unsigned)i);
                CHECKRC(cf_hacl_poly1305_verify(tags[i], 16u, keys[i], 32u, NULL,
                                                0u, msgs[i], lens[i] - 1u),
                        CRYPTO_ERR_VERIFY, tag);
            }
        } else {
            mark(q, 48u, 0x5au);
            sprintf(tag, "poly vec %u zero r ignores msg", (unsigned)i);
            CHECKRC(cf_hacl_poly1305_verify(tags[i], 16u, keys[i], 32u, NULL, 0u,
                                           q, 48u), CRYPTO_OK, tag);
            sprintf(tag, "poly vec %u zero r ignores empty", (unsigned)i);
            CHECKRC(cf_hacl_poly1305_verify(tags[i], 16u, keys[i], 32u, NULL, 0u,
                                           NULL, 0u), CRYPTO_OK, tag);
            sprintf(tag, "poly vec %u zero r tag is s", (unsigned)i);
            CHECKMEM(tags[i], keys[i] + 16u, 16u, tag);
        }
    }

    /* RFC 8439 2.5.1: for an empty message the accumulator stays 0 and the tag
     * is s, the second half of the one-time key. Anchored to the published
     * 2.5.2 key, so it is a spec property and not a recomputation. */
    CHECKRC(cf_hacl_poly1305_generate(o, 16u, P1305_252_KEY, 32u, NULL, 0u,
                                      NULL, 0u), CRYPTO_OK, "poly empty rc");
    CHECKMEM(o, P1305_252_KEY + 16u, 16u, "poly empty tag is s");

    SECTION("poly1305 arguments");
    CHECKRC(cf_hacl_poly1305_generate(NULL, 16u, P1305_252_KEY, 32u, NULL, 0u,
                                      P1305_252_MSG, sizeof P1305_252_MSG),
            CRYPTO_ERR_INVALID_ARG, "poly null tag");
    mark(o, 16u, 0xa5u);
    CHECKRC(cf_hacl_poly1305_generate(o, 15u, P1305_252_KEY, 32u, NULL, 0u,
                                      P1305_252_MSG, sizeof P1305_252_MSG),
            CRYPTO_ERR_OUTPUT_TOO_SMALL, "poly tag too small");
    /* A refusal raised before the kernel keeps the caller's bytes: scrubbing
     * here would be the write include/crypto.h promises does not happen. */
    CHECK(all_val(o, 15u, 0xa5u), "poly too small left the buffer alone");
    mark(o, 24u, 0xa5u);
    CHECKRC(cf_hacl_poly1305_generate(o, 17u, P1305_252_KEY, 32u, NULL, 0u,
                                      P1305_252_MSG, sizeof P1305_252_MSG),
            CRYPTO_ERR_INVALID_ARG, "poly tag too long");
    CHECK(all_val(o, 16u, 0xa5u), "poly tag too long left the buffer alone");
    CHECK(all_val(o + 16u, 8u, 0xa5u), "poly tag too long tail");
    CHECKRC(cf_hacl_poly1305_generate(o, 16u, NULL, 32u, NULL, 0u,
                                      P1305_252_MSG, sizeof P1305_252_MSG),
            CRYPTO_ERR_INVALID_ARG, "poly null key");
    CHECKRC(cf_hacl_poly1305_generate(o, 16u, P1305_252_KEY, 31u, NULL, 0u,
                                      P1305_252_MSG, sizeof P1305_252_MSG),
            CRYPTO_ERR_INVALID_ARG, "poly key 31");
    CHECKRC(cf_hacl_poly1305_generate(o, 16u, P1305_252_KEY, 33u, NULL, 0u,
                                      P1305_252_MSG, sizeof P1305_252_MSG),
            CRYPTO_ERR_INVALID_ARG, "poly key 33");
    CHECKRC(cf_hacl_poly1305_generate(o, 16u, P1305_252_KEY, 0u, NULL, 0u,
                                      P1305_252_MSG, sizeof P1305_252_MSG),
            CRYPTO_ERR_INVALID_ARG, "poly key 0");
    /* Poly1305 has no nonce: the one-time key already folds it in, and taking a
     * nonce here would invite reuse of the (key, nonce) pair. */
    CHECKRC(cf_hacl_poly1305_generate(o, 16u, P1305_252_KEY, 32u, p, 0u,
                                      P1305_252_MSG, sizeof P1305_252_MSG),
            CRYPTO_ERR_INVALID_ARG, "poly nonce pointer");
    CHECKRC(cf_hacl_poly1305_generate(o, 16u, P1305_252_KEY, 32u, NULL, 12u,
                                      P1305_252_MSG, sizeof P1305_252_MSG),
            CRYPTO_ERR_INVALID_ARG, "poly nonce length");
    CHECKRC(cf_hacl_poly1305_generate(o, 16u, P1305_252_KEY, 32u, NULL, 0u,
                                      NULL, 16u), CRYPTO_ERR_INVALID_ARG,
            "poly null msg");
    CHECKRC(cf_hacl_poly1305_generate(o, 16u, P1305_252_KEY, 32u, NULL, 0u,
                                      NULL, 0u), CRYPTO_OK, "poly empty msg ok");
    CHECKRC(cf_hacl_poly1305_verify(NULL, 16u, P1305_252_KEY, 32u, NULL, 0u,
                                    P1305_252_MSG, sizeof P1305_252_MSG),
            CRYPTO_ERR_INVALID_ARG, "poly verify null tag");
    CHECKRC(cf_hacl_poly1305_verify(P1305_252_TAG, 15u, P1305_252_KEY, 32u,
                                    NULL, 0u, P1305_252_MSG,
                                    sizeof P1305_252_MSG),
            CRYPTO_ERR_INVALID_ARG, "poly verify short tag");
    CHECKRC(cf_hacl_poly1305_verify(P1305_252_TAG, 0u, P1305_252_KEY, 32u,
                                    NULL, 0u, P1305_252_MSG,
                                    sizeof P1305_252_MSG),
            CRYPTO_ERR_INVALID_ARG, "poly verify zero tag len");
    CHECKRC(cf_hacl_poly1305_verify(P1305_252_TAG, 16u, P1305_252_KEY, 32u,
                                    NULL, 0u, NULL, 0u), CRYPTO_ERR_VERIFY,
            "poly verify empty msg");

#if HAVE_HUGE_LEN
    mark(o, 16u, 0xa5u);
    CHECKRC(cf_hacl_poly1305_generate(o, 16u, P1305_252_KEY, 32u, NULL, 0u,
                                      p, HUGE_LEN), CRYPTO_ERR_INVALID_ARG,
            "poly len over uint32");
    CHECK(all_val(o, 16u, 0xa5u), "poly over limit left the buffer alone");
    /* msg_len == CF_HACL_MAX_LEN is the accepted side of that bound, so probing
     * it would need a 4 GiB message; the arithmetic that has to hold there is
     * the uint32_t block count inside the kernel, covered by the long-run tests
     * below rather than by a call that cannot be given real memory. */
#endif
}

/* ------------------------------------------------------------------------ */
/* ChaCha20-Poly1305: published vectors                                      */
/* ------------------------------------------------------------------------ */

static void test_aead_vectors(void)
{
    size_t n;

    SECTION("aead 2.8.2");

    /* RFC 7539 2.8.2 = RFC 8439 2.8.2: 114-byte plaintext, 12-byte AAD. */
    wipe(o);
    mark(o, sizeof AEAD_CT + AEAD_TAG_LEN, 0xa5u);
    wipe(p);
    mark(p, AEAD_TAG_LEN, 0xa5u);
    CHECKRC(cf_hacl_chacha20poly1305_encrypt_detached(o, p, AEAD_PT,
                                                      sizeof AEAD_PT, AEAD_NONCE,
                                                      sizeof AEAD_NONCE, AEAD_AD,
                                                      sizeof AEAD_AD, AEAD_KEY,
                                                      sizeof AEAD_KEY),
            CRYPTO_OK, "aead 2.8.2 enc detached");
    CHECKMEM(o, AEAD_CT, sizeof AEAD_CT, "aead 2.8.2 ct");
    CHECKMEM(p, AEAD_TAG, AEAD_TAG_LEN, "aead 2.8.2 tag");
    /* the detached form must not touch a byte of the ct buffer past the
     * plaintext: the tag lives in p, so the canary there stays put. */
    CHECK(all_val(o + sizeof AEAD_CT, AEAD_TAG_LEN, 0xa5u),
          "aead 2.8.2 ct canary");
    CHECK(all_zero(o + sizeof AEAD_CT + AEAD_TAG_LEN, PAD_N),
          "aead 2.8.2 ct tail");

    mark(q, sizeof AEAD_PT, 0xa5u);
    CHECKRC(cf_hacl_chacha20poly1305_decrypt_detached(q, AEAD_CT,
                                                      sizeof AEAD_CT, AEAD_TAG,
                                                      AEAD_TAG_LEN, AEAD_NONCE,
                                                      sizeof AEAD_NONCE, AEAD_AD,
                                                      sizeof AEAD_AD, AEAD_KEY,
                                                      sizeof AEAD_KEY),
            CRYPTO_OK, "aead 2.8.2 dec detached");
    CHECKMEM(q, AEAD_PT, sizeof AEAD_PT, "aead 2.8.2 dec pt");

    wipe(o);
    mark(o, sizeof AEAD_CT + AEAD_TAG_LEN, 0xa5u);
    CHECKRC(cf_hacl_chacha20poly1305_encrypt_combined(o,
                                                      sizeof AEAD_CT + AEAD_TAG_LEN,
                                                      &n, AEAD_PT, sizeof AEAD_PT,
                                                      AEAD_NONCE,
                                                      sizeof AEAD_NONCE, AEAD_AD,
                                                      sizeof AEAD_AD, AEAD_KEY,
                                                      sizeof AEAD_KEY),
            CRYPTO_OK, "aead 2.8.2 enc combined");
    CHECK(n == sizeof AEAD_CT + AEAD_TAG_LEN, "aead 2.8.2 written");
    CHECKTAIL(o, sizeof AEAD_CT + AEAD_TAG_LEN, "aead 2.8.2 combined tail");
    CHECKMEM(o + sizeof AEAD_CT, AEAD_TAG, AEAD_TAG_LEN,
             "aead 2.8.2 combined tag");

    mark(q, sizeof AEAD_PT, 0xa5u);
    CHECKRC(cf_hacl_chacha20poly1305_decrypt_combined(q,
                                                      sizeof AEAD_PT, &n, o,
                                                      sizeof AEAD_CT + AEAD_TAG_LEN,
                                                      AEAD_NONCE,
                                                      sizeof AEAD_NONCE, AEAD_AD,
                                                      sizeof AEAD_AD, AEAD_KEY,
                                                      sizeof AEAD_KEY),
            CRYPTO_OK, "aead 2.8.2 dec combined");
    CHECK(n == sizeof AEAD_PT, "aead 2.8.2 dec written");
    CHECKMEM(q, AEAD_PT, sizeof AEAD_PT, "aead 2.8.2 dec combined pt");

    /* RFC 8439 prints the two intermediate tables of this example, which pins
     * the construction itself: block 0 of the keystream is the Poly1305
     * one-time key, and the padded AEAD buffer is what the MAC runs over. */
    mark(q, 64u, 0u);
    CHECKRC(cf_hacl_chacha20_xor(q, q, 64u, AEAD_KEY, AEAD_NONCE, 0u),
            CRYPTO_OK, "aead 2.8.2 otk rc");
    CHECKMEM(q, AEAD_OTK, 32u, "aead 2.8.2 otk published");
    n = mac_table(o, AEAD_AD, sizeof AEAD_AD, AEAD_CT, sizeof AEAD_CT);
    CHECK(n == sizeof AEAD_MACDATA, "aead 2.8.2 table len");
    CHECKMEM(o, AEAD_MACDATA, sizeof AEAD_MACDATA, "aead 2.8.2 table published");
    mark(p, AEAD_TAG_LEN, 0xa5u);
    CHECKRC(cf_hacl_poly1305_generate(p, AEAD_TAG_LEN, AEAD_OTK, 32u, NULL, 0u,
                                      AEAD_MACDATA, sizeof AEAD_MACDATA),
            CRYPTO_OK, "aead 2.8.2 table mac rc");
    CHECKMEM(p, AEAD_TAG, AEAD_TAG_LEN, "aead 2.8.2 table mac tag");

    /* the message keystream of 2.8.2 is published too, and it starts at block
     * 1: that is the AEAD counter choice, checked against published bytes. */
    mark(o, sizeof AEAD_KS, 0u);
    CHECKRC(cf_hacl_chacha20_xor(o, o, sizeof AEAD_KS, AEAD_KEY, AEAD_NONCE, 1u),
            CRYPTO_OK, "aead 2.8.2 ks rc");
    CHECKMEM(o, AEAD_KS, sizeof AEAD_KS, "aead 2.8.2 ks published");
    memcpy(o, AEAD_PT, sizeof AEAD_PT);
    CHECKRC(cf_hacl_chacha20_xor(o, o, sizeof AEAD_PT, AEAD_KEY, AEAD_NONCE, 1u),
            CRYPTO_OK, "aead 2.8.2 ks xor rc");
    CHECKMEM(o, AEAD_CT, sizeof AEAD_CT, "aead 2.8.2 ks gives ct");

    SECTION("aead A.5");

    /* RFC 7539 A.5 / RFC 8439 A.5 is published as a DECRYPTION: ciphertext,
     * nonce, AAD and tag are the inputs and the plaintext is the answer. */
    wipe(o);
    mark(o, sizeof A5_PT, 0xa5u);
    CHECKRC(cf_hacl_chacha20poly1305_decrypt_detached(o, A5_CT, sizeof A5_CT,
                                                      A5_TAG, AEAD_TAG_LEN,
                                                      A5_NONCE, sizeof A5_NONCE,
                                                      A5_AD, sizeof A5_AD,
                                                      A5_KEY, sizeof A5_KEY),
            CRYPTO_OK, "aead A.5 dec detached");
    CHECKMEM(o, A5_PT, sizeof A5_PT, "aead A.5 dec pt");
    CHECKTAIL(o, sizeof A5_PT, "aead A.5 dec tail");

    mark(o, sizeof A5_CT + AEAD_TAG_LEN, 0xa5u);
    CHECKRC(cf_hacl_chacha20poly1305_encrypt_detached(o, o + sizeof A5_CT, A5_PT,
                                                      sizeof A5_PT, A5_NONCE,
                                                      sizeof A5_NONCE, A5_AD,
                                                      sizeof A5_AD, A5_KEY,
                                                      sizeof A5_KEY),
            CRYPTO_OK, "aead A.5 enc adjacent");
    CHECKMEM(o, A5_CT, sizeof A5_CT, "aead A.5 ct");
    CHECKMEM(o + sizeof A5_CT, A5_TAG, AEAD_TAG_LEN, "aead A.5 tag");

    n = mac_table(o, A5_AD, sizeof A5_AD, A5_CT, sizeof A5_CT);
    CHECK(n == sizeof A5_MACDATA, "aead A.5 table len");
    CHECKMEM(o, A5_MACDATA, sizeof A5_MACDATA, "aead A.5 table published");
    mark(p, AEAD_TAG_LEN, 0xa5u);
    CHECKRC(cf_hacl_poly1305_generate(p, AEAD_TAG_LEN, A5_OTK, 32u, NULL, 0u,
                                      A5_MACDATA, sizeof A5_MACDATA),
            CRYPTO_OK, "aead A.5 mac rc");
    CHECKMEM(p, A5_TAG, AEAD_TAG_LEN, "aead A.5 mac tag");
    mark(q, 64u, 0u);
    CHECKRC(cf_hacl_chacha20_xor(q, q, 64u, A5_KEY, A5_NONCE, 0u), CRYPTO_OK,
            "aead A.5 otk rc");
    CHECKMEM(q, A5_OTK, 32u, "aead A.5 otk published");
}

/* ------------------------------------------------------------------------ */
/* ChaCha20-Poly1305: authentication failures, round trips, arguments         */
/* ------------------------------------------------------------------------ */

static void test_aead_negatives(void)
{
    uint8_t nonce[CC20_NONCE_LEN], key[CC20_KEY_LEN], tail[24];
    static const size_t pts[9] = { 0u, 1u, 15u, 16u, 17u, 64u, 113u, 114u,
                                    115u };
    static const size_t ads[9] = { 0u, 1u, 15u, 16u, 17u, 32u, 33u, 64u, 114u };
    size_t n, i;

    SECTION("aead verify");

    memcpy(nonce, AEAD_NONCE, sizeof nonce);
    memcpy(key, AEAD_KEY, sizeof key);

    /* wrong nonce */
    nonce[0] ^= 0x01u;
    mark(o, sizeof AEAD_PT, 0xa5u);
    CHECKRC(cf_hacl_chacha20poly1305_decrypt_detached(o, AEAD_CT,
                                                      sizeof AEAD_CT, AEAD_TAG,
                                                      AEAD_TAG_LEN, nonce,
                                                      sizeof nonce, AEAD_AD,
                                                      sizeof AEAD_AD, key,
                                                      sizeof key),
            CRYPTO_ERR_VERIFY, "aead wrong nonce");
    CHECK(all_zero(o, sizeof AEAD_PT), "aead wrong nonce scrubbed");
    nonce[0] ^= 0x01u;

    /* wrong key */
    key[31] ^= 0x80u;
    mark(o, sizeof AEAD_PT, 0xa5u);
    CHECKRC(cf_hacl_chacha20poly1305_decrypt_detached(o, AEAD_CT,
                                                      sizeof AEAD_CT, AEAD_TAG,
                                                      AEAD_TAG_LEN, nonce,
                                                      sizeof nonce, AEAD_AD,
                                                      sizeof AEAD_AD, key,
                                                      sizeof key),
            CRYPTO_ERR_VERIFY, "aead wrong key");
    CHECK(all_zero(o, sizeof AEAD_PT), "aead wrong key scrubbed");
    key[31] ^= 0x80u;

    /* truncated AAD */
    mark(o, sizeof AEAD_PT, 0xa5u);
    CHECKRC(cf_hacl_chacha20poly1305_decrypt_detached(o, AEAD_CT,
                                                      sizeof AEAD_CT, AEAD_TAG,
                                                      AEAD_TAG_LEN, nonce,
                                                      sizeof nonce, AEAD_AD,
                                                      sizeof AEAD_AD - 1u, key,
                                                      sizeof key),
            CRYPTO_ERR_VERIFY, "aead short ad");
    CHECK(all_zero(o, sizeof AEAD_PT), "aead short ad scrubbed");

    /* no AAD at all */
    mark(o, sizeof AEAD_PT, 0xa5u);
    CHECKRC(cf_hacl_chacha20poly1305_decrypt_detached(o, AEAD_CT,
                                                      sizeof AEAD_CT, AEAD_TAG,
                                                      AEAD_TAG_LEN, nonce,
                                                      sizeof nonce, NULL, 0u,
                                                      key, sizeof key),
            CRYPTO_ERR_VERIFY, "aead no ad");
    CHECK(all_zero(o, sizeof AEAD_PT), "aead no ad scrubbed");

    /* one extra AAD byte: the length field in the mac table changes */
    memset(tail, 0, sizeof tail);
    memcpy(tail, AEAD_AD, sizeof AEAD_AD);
    mark(o, sizeof AEAD_PT, 0xa5u);
    CHECKRC(cf_hacl_chacha20poly1305_decrypt_detached(o, AEAD_CT,
                                                      sizeof AEAD_CT, AEAD_TAG,
                                                      AEAD_TAG_LEN, nonce,
                                                      sizeof nonce, tail,
                                                      sizeof AEAD_AD + 1u, key,
                                                      sizeof key),
            CRYPTO_ERR_VERIFY, "aead long ad");
    CHECK(all_zero(o, sizeof AEAD_PT), "aead long ad scrubbed");

    /* ciphertext bit flip */
    memcpy(q, AEAD_CT, sizeof AEAD_CT);
    q[70] ^= 0x01u;
    mark(o, sizeof AEAD_PT, 0xa5u);
    CHECKRC(cf_hacl_chacha20poly1305_decrypt_detached(o, q, sizeof AEAD_CT,
                                                      AEAD_TAG, AEAD_TAG_LEN,
                                                      nonce, sizeof nonce,
                                                      AEAD_AD, sizeof AEAD_AD,
                                                      key, sizeof key),
            CRYPTO_ERR_VERIFY, "aead ct flip");
    CHECK(all_zero(o, sizeof AEAD_PT), "aead ct flip scrubbed");

    /* every single-bit tag flip must be detected (128 checks) */
    for (i = 0u; i < 128u; i++) {
        memcpy(tail, AEAD_TAG, AEAD_TAG_LEN);
        tail[i / 8u] ^= (uint8_t)(1u << (i % 8u));
        mark(o, sizeof AEAD_PT, 0xa5u);
        CHECKRC(cf_hacl_chacha20poly1305_decrypt_detached(o, AEAD_CT,
                                                          sizeof AEAD_CT, tail,
                                                          AEAD_TAG_LEN, nonce,
                                                          sizeof nonce, AEAD_AD,
                                                          sizeof AEAD_AD, key,
                                                          sizeof key),
                CRYPTO_ERR_VERIFY, "aead tag bit flip");
    }

    /* the same through the combined form, in place */
    memcpy(o, AEAD_CT, sizeof AEAD_CT);
    memcpy(o + sizeof AEAD_CT, AEAD_TAG, AEAD_TAG_LEN);
    o[sizeof AEAD_CT + 3u] ^= 0x01u;
    CHECKRC(cf_hacl_chacha20poly1305_decrypt_combined(o, sizeof AEAD_PT, &n, o,
                                                      sizeof AEAD_CT + AEAD_TAG_LEN,
                                                      nonce, sizeof nonce,
                                                      AEAD_AD, sizeof AEAD_AD,
                                                      key, sizeof key),
            CRYPTO_ERR_VERIFY, "aead combined flip");
    CHECK(all_zero(o, sizeof AEAD_PT), "aead combined flip scrubbed");

    /* a combined blob shorter than the tag is an argument error, not a
     * verification failure, and it is reported before the key is touched */
    mark(o, 16u, 0xa5u);
    CHECKRC(cf_hacl_chacha20poly1305_decrypt_combined(o, 1u, &n, AEAD_CT, 15u,
                                                      nonce, sizeof nonce,
                                                      AEAD_AD, sizeof AEAD_AD,
                                                      key, sizeof key),
            CRYPTO_ERR_INVALID_ARG, "aead combined short ct");

    SECTION("aead roundtrip");

    /* Detached and combined must agree, and both must invert, for a grid of
     * lengths that straddles the 16-byte padding blocks of the mac table and
     * the 64-byte blocks of the keystream. Property checks, not vectors. */
    fill_pattern(p, 256u);
    fill_pattern(q, 256u);
    for (i = 0u; i < 9u; i++) {
        size_t pt_len = pts[i], ad_len = ads[i];

        wipe(o);
        wipe(r);
        mark(o, pt_len + 16u, 0xa5u);
        mark(r, pt_len + 16u + 1u, 0x5au);
        CHECKRC(cf_hacl_chacha20poly1305_encrypt_detached(o, p + 256u, p,
                                                          pt_len, AEAD_NONCE,
                                                          sizeof AEAD_NONCE, q,
                                                          ad_len, AEAD_KEY,
                                                          sizeof AEAD_KEY),
                CRYPTO_OK, "aead grid enc");
        CHECKRC(cf_hacl_chacha20poly1305_encrypt_combined(r,
                                                          pt_len + AEAD_TAG_LEN,
                                                          &n, p, pt_len,
                                                          AEAD_NONCE,
                                                          sizeof AEAD_NONCE, q,
                                                          ad_len, AEAD_KEY,
                                                          sizeof AEAD_KEY),
                CRYPTO_OK, "aead grid enc combined");
        CHECK(n == pt_len + AEAD_TAG_LEN, "aead grid written");
        CHECKMEM(r, o, pt_len, "aead grid ct agree");
        CHECKMEM(r + pt_len, p + 256u, AEAD_TAG_LEN, "aead grid tag agree");
        CHECK(all_val(r + pt_len + AEAD_TAG_LEN, 1u, 0x5au),
              "aead grid canary");
        CHECK(all_zero(r + pt_len + AEAD_TAG_LEN + 1u, PAD_N - 1u),
              "aead grid tail");
        /* combined blob decrypted into a scratch region */
        mark(o + 200u, pt_len, 0xa5u);
        CHECKRC(cf_hacl_chacha20poly1305_decrypt_combined(o + 200u, pt_len, &n,
                                                          r,
                                                          pt_len + AEAD_TAG_LEN,
                                                          AEAD_NONCE,
                                                          sizeof AEAD_NONCE, q,
                                                          ad_len, AEAD_KEY,
                                                          sizeof AEAD_KEY),
                CRYPTO_OK, "aead grid dec combined");
        CHECK(n == pt_len, "aead grid dec written");
        CHECKMEM(o + 200u, p, pt_len, "aead grid dec pt");
        /* detached blob decrypted from the two spans, adjacent tag */
        mark(o + 400u, pt_len, 0xa5u);
        CHECKRC(cf_hacl_chacha20poly1305_decrypt_detached(o + 400u, r, pt_len,
                                                          r + pt_len,
                                                          AEAD_TAG_LEN,
                                                          AEAD_NONCE,
                                                          sizeof AEAD_NONCE, q,
                                                          ad_len, AEAD_KEY,
                                                          sizeof AEAD_KEY),
                CRYPTO_OK, "aead grid dec detached");
        CHECKMEM(o + 400u, p, pt_len, "aead grid dec detached pt");
    }

    /* in-place combined encrypt then decrypt over a 300-byte buffer */
    fill_pattern(o, 300u);
    fill_pattern(p, 300u);
    CHECKRC(cf_hacl_chacha20poly1305_encrypt_combined(o, 300u + AEAD_TAG_LEN,
                                                      &n, o, 300u, AEAD_NONCE,
                                                      sizeof AEAD_NONCE, NULL,
                                                      0u, AEAD_KEY,
                                                      sizeof AEAD_KEY),
            CRYPTO_OK, "aead inplace enc");
    CHECK(n == 300u + AEAD_TAG_LEN, "aead inplace enc written");
    CHECKRC(cf_hacl_chacha20poly1305_decrypt_combined(o, 300u + AEAD_TAG_LEN,
                                                      &n, o,
                                                      300u + AEAD_TAG_LEN,
                                                      AEAD_NONCE,
                                                      sizeof AEAD_NONCE, NULL,
                                                      0u, AEAD_KEY,
                                                      sizeof AEAD_KEY),
            CRYPTO_OK, "aead inplace dec");
    CHECK(n == 300u, "aead inplace dec written");
    CHECKMEM(o, p, 300u, "aead inplace roundtrip");

    SECTION("aead arguments");
    CHECKRC(cf_hacl_chacha20poly1305_encrypt_detached(NULL, p, AEAD_PT,
                                                      sizeof AEAD_PT, AEAD_NONCE,
                                                      sizeof AEAD_NONCE, AEAD_AD,
                                                      sizeof AEAD_AD, AEAD_KEY,
                                                      sizeof AEAD_KEY),
            CRYPTO_ERR_INVALID_ARG, "aead null ct");
    CHECKRC(cf_hacl_chacha20poly1305_encrypt_detached(o, NULL, AEAD_PT,
                                                     sizeof AEAD_PT, AEAD_NONCE,
                                                     sizeof AEAD_NONCE, AEAD_AD,
                                                     sizeof AEAD_AD, AEAD_KEY,
                                                     sizeof AEAD_KEY),
            CRYPTO_ERR_INVALID_ARG, "aead null tag");
    CHECKRC(cf_hacl_chacha20poly1305_encrypt_detached(o, p, AEAD_PT,
                                                      sizeof AEAD_PT, AEAD_NONCE,
                                                      11u, AEAD_AD,
                                                      sizeof AEAD_AD, AEAD_KEY,
                                                      sizeof AEAD_KEY),
            CRYPTO_ERR_INVALID_ARG, "aead nonce 11");
    CHECKRC(cf_hacl_chacha20poly1305_encrypt_detached(o, p, AEAD_PT,
                                                      sizeof AEAD_PT, AEAD_NONCE,
                                                      13u, AEAD_AD,
                                                      sizeof AEAD_AD, AEAD_KEY,
                                                      sizeof AEAD_KEY),
            CRYPTO_ERR_INVALID_ARG, "aead nonce 13");
    CHECKRC(cf_hacl_chacha20poly1305_encrypt_detached(o, p, AEAD_PT,
                                                      sizeof AEAD_PT, NULL, 0u,
                                                      AEAD_AD, sizeof AEAD_AD,
                                                      AEAD_KEY, sizeof AEAD_KEY),
            CRYPTO_ERR_INVALID_ARG, "aead null nonce");
    CHECKRC(cf_hacl_chacha20poly1305_encrypt_detached(o, p, AEAD_PT,
                                                      sizeof AEAD_PT, AEAD_NONCE,
                                                      sizeof AEAD_NONCE, AEAD_AD,
                                                      sizeof AEAD_AD, NULL, 32u),
            CRYPTO_ERR_INVALID_ARG, "aead null key");
    CHECKRC(cf_hacl_chacha20poly1305_encrypt_detached(o, p, AEAD_PT,
                                                      sizeof AEAD_PT, AEAD_NONCE,
                                                      sizeof AEAD_NONCE, AEAD_AD,
                                                      sizeof AEAD_AD, AEAD_KEY,
                                                      31u),
            CRYPTO_ERR_INVALID_ARG, "aead key 31");
    CHECKRC(cf_hacl_chacha20poly1305_encrypt_detached(o, p, AEAD_PT,
                                                      sizeof AEAD_PT, AEAD_NONCE,
                                                      sizeof AEAD_NONCE, NULL,
                                                      12u, AEAD_KEY,
                                                      sizeof AEAD_KEY),
            CRYPTO_ERR_INVALID_ARG, "aead null ad");
    CHECKRC(cf_hacl_chacha20poly1305_encrypt_detached(o, p, NULL, 12u,
                                                      AEAD_NONCE,
                                                      sizeof AEAD_NONCE, NULL,
                                                      0u, AEAD_KEY,
                                                      sizeof AEAD_KEY),
            CRYPTO_ERR_INVALID_ARG, "aead null pt");
    /* An empty plaintext may be handed a NULL ciphertext pointer: the wrapper
     * writes zero bytes there and the tag still comes out, because the MAC runs
     * over the ad alone. A non-NULL tag pointer is still required. */
    mark(p, AEAD_TAG_LEN, 0xa5u);
    CHECKRC(cf_hacl_chacha20poly1305_encrypt_detached(NULL, p, NULL, 0u,
                                                      AEAD_NONCE,
                                                      sizeof AEAD_NONCE, AEAD_AD,
                                                      sizeof AEAD_AD, AEAD_KEY,
                                                      sizeof AEAD_KEY),
            CRYPTO_OK, "aead empty ct null pointer");
    CHECKRC(cf_hacl_chacha20poly1305_encrypt_detached(o, p, NULL, 0u,
                                                      AEAD_NONCE,
                                                      sizeof AEAD_NONCE, AEAD_AD,
                                                      sizeof AEAD_AD, AEAD_KEY,
                                                      sizeof AEAD_KEY),
            CRYPTO_OK, "aead empty pt");
    n = mac_table(q, AEAD_AD, sizeof AEAD_AD, AEAD_CT, 0u);
    CHECK(n == 16u + 0u + 8u + 8u, "aead empty mac table len");
    CHECKRC(cf_hacl_poly1305_generate(r, AEAD_TAG_LEN, AEAD_OTK, 32u, NULL, 0u,
                                      q, n), CRYPTO_OK, "aead empty cross poly rc");
    CHECKMEM(r, p, AEAD_TAG_LEN, "aead empty cross poly tag");
    CHECKRC(cf_hacl_chacha20poly1305_decrypt_detached(o, NULL, 0u, p,
                                                      AEAD_TAG_LEN, AEAD_NONCE,
                                                      sizeof AEAD_NONCE, AEAD_AD,
                                                      sizeof AEAD_AD, AEAD_KEY,
                                                      sizeof AEAD_KEY),
            CRYPTO_OK, "aead empty pt decrypt");
    /* tag length rules in the decrypt direction */
    CHECKRC(cf_hacl_chacha20poly1305_decrypt_detached(o, AEAD_CT,
                                                      sizeof AEAD_CT, AEAD_TAG,
                                                      15u, AEAD_NONCE,
                                                      sizeof AEAD_NONCE, AEAD_AD,
                                                      sizeof AEAD_AD, AEAD_KEY,
                                                      sizeof AEAD_KEY),
            CRYPTO_ERR_INVALID_ARG, "aead tag 15");
    CHECKRC(cf_hacl_chacha20poly1305_decrypt_detached(o, AEAD_CT,
                                                      sizeof AEAD_CT, AEAD_TAG,
                                                      17u, AEAD_NONCE,
                                                      sizeof AEAD_NONCE, AEAD_AD,
                                                      sizeof AEAD_AD, AEAD_KEY,
                                                      sizeof AEAD_KEY),
            CRYPTO_ERR_INVALID_ARG, "aead tag 17");
    CHECKRC(cf_hacl_chacha20poly1305_decrypt_detached(o, NULL, 0u, NULL,
                                                      AEAD_TAG_LEN, AEAD_NONCE,
                                                      sizeof AEAD_NONCE, AEAD_AD,
                                                      sizeof AEAD_AD, AEAD_KEY,
                                                      sizeof AEAD_KEY),
            CRYPTO_ERR_INVALID_ARG, "aead null tag decrypt");
    /* combined capacity rules */
    mark(o, 64u, 0xa5u);
    CHECKRC(cf_hacl_chacha20poly1305_encrypt_combined(o, 31u, &n, AEAD_PT, 16u,
                                                      AEAD_NONCE,
                                                      sizeof AEAD_NONCE, AEAD_AD,
                                                      sizeof AEAD_AD, AEAD_KEY,
                                                      sizeof AEAD_KEY),
            CRYPTO_ERR_OUTPUT_TOO_SMALL, "aead combined too small");
    CHECK(all_val(o, 31u, 0xa5u), "aead combined too small left the buffer alone");
    CHECK(all_val(o + 31u, 33u, 0xa5u), "aead combined too small tail");
    CHECKRC(cf_hacl_chacha20poly1305_decrypt_combined(NULL, sizeof AEAD_PT, &n,
                                                      AEAD_CT,
                                                      sizeof AEAD_CT + 16u,
                                                      AEAD_NONCE,
                                                      sizeof AEAD_NONCE, AEAD_AD,
                                                      sizeof AEAD_AD, AEAD_KEY,
                                                      sizeof AEAD_KEY),
            CRYPTO_ERR_INVALID_ARG, "aead combined null out");
    mark(o, 16u, 0xa5u);
    CHECKRC(cf_hacl_chacha20poly1305_decrypt_combined(o, 10u, &n, AEAD_CT,
                                                      sizeof AEAD_CT + 16u,
                                                      AEAD_NONCE,
                                                      sizeof AEAD_NONCE, AEAD_AD,
                                                      sizeof AEAD_AD, AEAD_KEY,
                                                      sizeof AEAD_KEY),
            CRYPTO_ERR_OUTPUT_TOO_SMALL, "aead combined out small");
    CHECK(all_val(o, 10u, 0xa5u), "aead combined out small left the buffer alone");
    /* a NULL written pointer is allowed */
    CHECKRC(cf_hacl_chacha20poly1305_encrypt_combined(o,
                                                      sizeof AEAD_CT + 16u, NULL,
                                                      AEAD_PT, sizeof AEAD_PT,
                                                      AEAD_NONCE,
                                                      sizeof AEAD_NONCE, AEAD_AD,
                                                      sizeof AEAD_AD, AEAD_KEY,
                                                      sizeof AEAD_KEY),
            CRYPTO_OK, "aead null written");
    CHECKRC(cf_hacl_chacha20poly1305_decrypt_combined(o, sizeof AEAD_PT, NULL,
                                                      o,
                                                      sizeof AEAD_CT + 16u,
                                                      AEAD_NONCE,
                                                      sizeof AEAD_NONCE, AEAD_AD,
                                                      sizeof AEAD_AD, AEAD_KEY,
                                                      sizeof AEAD_KEY),
            CRYPTO_OK, "aead null written decrypt");

#if HAVE_HUGE_LEN
    mark(o, 64u, 0xa5u);
    CHECKRC(cf_hacl_chacha20poly1305_encrypt_detached(o, p, AEAD_PT, HUGE_LEN,
                                                      AEAD_NONCE,
                                                      sizeof AEAD_NONCE, NULL,
                                                      0u, AEAD_KEY,
                                                      sizeof AEAD_KEY),
            CRYPTO_ERR_INVALID_ARG, "aead pt over uint32");
    CHECK(all_val(o, 64u, 0xa5u), "aead pt over uint32 untouched");
    CHECKRC(cf_hacl_chacha20poly1305_encrypt_detached(o, p, AEAD_PT, 0u,
                                                      AEAD_NONCE,
                                                      sizeof AEAD_NONCE, AEAD_AD,
                                                      HUGE_LEN, AEAD_KEY,
                                                      sizeof AEAD_KEY),
            CRYPTO_ERR_INVALID_ARG, "aead ad over uint32");
    CHECKRC(cf_hacl_chacha20poly1305_encrypt_combined(o, 64u, &n, AEAD_PT,
                                                      HUGE_LEN, AEAD_NONCE,
                                                      sizeof AEAD_NONCE, NULL,
                                                      0u, AEAD_KEY,
                                                      sizeof AEAD_KEY),
            CRYPTO_ERR_INVALID_ARG, "aead combined pt over uint32");
    CHECKRC(cf_hacl_chacha20poly1305_decrypt_detached(o, AEAD_CT, HUGE_LEN,
                                                      AEAD_TAG, AEAD_TAG_LEN,
                                                      AEAD_NONCE,
                                                      sizeof AEAD_NONCE, AEAD_AD,
                                                      sizeof AEAD_AD, AEAD_KEY,
                                                      sizeof AEAD_KEY),
            CRYPTO_ERR_INVALID_ARG, "aead ct over uint32");
#endif
}

/* ------------------------------------------------------------------------ */
/* Overlap discipline                                                        */
/* ------------------------------------------------------------------------ */

static void test_overlap(void)
{
    size_t i, n;

    SECTION("overlap");

    fill_pattern(p, 256u);

    /* ChaCha20: a partial overlap is an argument error, an exact alias is the
     * documented in-place case. */
    mark(o, 256u, 0xa5u);
    CHECKRC(cf_hacl_chacha20_xor(o + 1u, o, 64u, V_SUN_KEY, V_SUN_NONCE, 0u),
            CRYPTO_ERR_INVALID_ARG, "cc20 out shifted");
    CHECKRC(cf_hacl_chacha20_xor(o, o + 1u, 64u, V_SUN_KEY, V_SUN_NONCE, 0u),
            CRYPTO_ERR_INVALID_ARG, "cc20 in shifted");
    CHECK(all_val(o, 64u, 0xa5u), "cc20 overlap untouched");
    CHECKRC(cf_hacl_chacha20_xor(o, p, 64u, V_SUN_KEY, V_SUN_NONCE, 0u),
            CRYPTO_OK, "cc20 separate");
    CHECKRC(cf_hacl_chacha20_xor(o, o, 64u, V_SUN_KEY, V_SUN_NONCE, 0u),
            CRYPTO_OK, "cc20 in place");
    CHECK(!all_zero(o, 64u), "cc20 in place wrote");

    /* adjacent spans are not an overlap */
    memcpy(o, p, 64u);
    CHECKRC(cf_hacl_chacha20_xor(o + 64u, o, 64u, V_SUN_KEY, V_SUN_NONCE, 0u),
            CRYPTO_OK, "cc20 adjacent");

    /* streaming: the same rule in the middle of a stream */
    CHECKRC(cf_hacl_chacha20_ctx_init(&ctx_live, V_SUN_KEY, V_SUN_NONCE, 1u),
            CRYPTO_OK, "cc20 ov init");
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, o, p, 20u), CRYPTO_OK,
            "cc20 ov first");
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, o + 19u, o + 20u, 10u),
            CRYPTO_ERR_INVALID_ARG, "cc20 ov partial");
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, o + 20u, o + 20u, 10u),
            CRYPTO_OK, "cc20 ov in place");
    /* the rejected call must not have moved the stream position */
    /* 20 bytes plus the accepted 10-byte in-place call: blocks is the absolute
     * index seeded by init(counter 1), the offset is the 30 bytes consumed. */
    CHECK(ctx_live.blocks == 1u, "cc20 ov blocks");
    CHECK(ctx_live.pad_[0] == 30u, "cc20 ov pad");
    cf_hacl_chacha20_ctx_clear(&ctx_live);

    /* AEAD: the tag span may not sit inside the data span */
    CHECKRC(cf_hacl_chacha20poly1305_encrypt_detached(o + 4u, o, AEAD_PT,
                                                      sizeof AEAD_PT, AEAD_NONCE,
                                                      sizeof AEAD_NONCE, AEAD_AD,
                                                      sizeof AEAD_AD, AEAD_KEY,
                                                      sizeof AEAD_KEY),
            CRYPTO_ERR_INVALID_ARG, "aead tag in ct");
    CHECKRC(cf_hacl_chacha20poly1305_encrypt_detached(o, o + 100u, AEAD_PT,
                                                      sizeof AEAD_PT, AEAD_NONCE,
                                                      sizeof AEAD_NONCE, AEAD_AD,
                                                      sizeof AEAD_AD, AEAD_KEY,
                                                      sizeof AEAD_KEY),
            CRYPTO_ERR_INVALID_ARG, "aead tag in ct tail");
    /* out partially overlapping in is refused, the exact alias is not */
    for (i = 0u; i < 4u; i++) {
        char tg[32];

        memcpy(o + 1u, p, sizeof AEAD_PT);
        sprintf(tg, "aead overlap off %u", (unsigned)i);
        CHECKRC(cf_hacl_chacha20poly1305_encrypt_detached(o + i, q, o + 1u,
                                                          sizeof AEAD_PT,
                                                          AEAD_NONCE,
                                                          sizeof AEAD_NONCE,
                                                          AEAD_AD, sizeof AEAD_AD,
                                                          AEAD_KEY,
                                                          sizeof AEAD_KEY),
                i == 1u ? CRYPTO_OK : CRYPTO_ERR_INVALID_ARG, tg);
    }

    /* combined: the tag lands past the input span, which is legal because the
     * kernel has consumed those bytes by then, and the exact alias is the
     * documented in-place case. An out span that overlaps in from the front is
     * refused, because the tag append would clobber plaintext the kernel still
     * has to read. */
    memcpy(o, p, sizeof AEAD_PT);
    CHECKRC(cf_hacl_chacha20poly1305_encrypt_combined(o,
                                                      sizeof AEAD_PT + AEAD_TAG_LEN,
                                                      &n, o, sizeof AEAD_PT,
                                                      AEAD_NONCE,
                                                      sizeof AEAD_NONCE, NULL,
                                                      0u, AEAD_KEY,
                                                      sizeof AEAD_KEY),
            CRYPTO_OK, "aead combined in place");
    CHECKRC(cf_hacl_chacha20poly1305_encrypt_combined(o + 1u,
                                                      sizeof AEAD_PT + AEAD_TAG_LEN,
                                                      &n, o, sizeof AEAD_PT,
                                                      AEAD_NONCE,
                                                      sizeof AEAD_NONCE, NULL,
                                                      0u, AEAD_KEY,
                                                      sizeof AEAD_KEY),
            CRYPTO_ERR_INVALID_ARG, "aead combined out overlap");

    /* ------------------------------------------------------------------ */
    /* Output versus key, nonce and AD                                     */
    /* ------------------------------------------------------------------ */
    /* The kernels write the data span first and read the key, the nonce and the
     * AD afterwards: ChaCha20Poly1305.c rebuilds the Poly1305 one-time key from
     * key and nonce and only then authenticates the AD, and chacha20_encrypt
     * regenerates the keystream from them block by block. An output that shares
     * a byte with one of them therefore encrypts under bytes the call itself
     * produced: a ciphertext matching the original inputs and a tag matching
     * the overwritten ones, which no decrypt with intact inputs accepts. Every
     * refusal is checked against the buffers too -- a rejection that happens
     * after the kernel ran would have destroyed the caller's key.
     *
     * The scratch buffers are wider than the material they hold so a regression
     * cannot turn these cases into a buffer overrun: an accepted bad call shows
     * up as a failed comparison, not as a crash. */
    {
        static uint8_t kb[256], nb[256], ab[256], adj[96];
        const size_t kl = 32u, nl = 12u, al = 12u, tl = AEAD_TAG_LEN;
        const size_t ptl = sizeof AEAD_PT;

        mark(kb, sizeof kb, 0x5cu);
        mark(nb, sizeof nb, 0x5cu);
        mark(ab, sizeof ab, 0x5cu);
        memcpy(kb, AEAD_KEY, kl);
        memcpy(nb, AEAD_NONCE, nl);
        memcpy(ab, AEAD_AD, al);
        fill_pattern(p, 256u);
        mark(o, 256u, 0xa5u);
        mark(q, 256u, 0xa5u);

        /* detached encrypt */
        CHECKRC(cf_hacl_chacha20poly1305_encrypt_detached(kb, q, p, ptl, nb, nl,
                                                          ab, al, kb, kl),
                CRYPTO_ERR_INVALID_ARG, "aead enc ct over key");
        CHECKMEM(kb, AEAD_KEY, kl, "aead enc key intact after ct/key refusal");
        CHECK(all_val(kb + kl, tl, 0x5cu),
              "aead enc refused call writes past the key span");
        CHECK(all_val(q, tl, 0xa5u), "aead enc tag intact after refusal");
        CHECKRC(cf_hacl_chacha20poly1305_encrypt_detached(kb + 16u, q, p, 16u,
                                                          nb, nl, ab, al, kb, kl),
                CRYPTO_ERR_INVALID_ARG, "aead enc ct over key tail");
        CHECKMEM(kb, AEAD_KEY, kl, "aead enc key intact after partial refusal");
        CHECKRC(cf_hacl_chacha20poly1305_encrypt_detached(nb, q, p, ptl, nb, nl,
                                                          ab, al, kb, kl),
                CRYPTO_ERR_INVALID_ARG, "aead enc ct over nonce");
        CHECKMEM(nb, AEAD_NONCE, nl, "aead enc nonce intact after refusal");
        CHECKRC(cf_hacl_chacha20poly1305_encrypt_detached(ab, q, p, ptl, nb, nl,
                                                          ab, al, kb, kl),
                CRYPTO_ERR_INVALID_ARG, "aead enc ct over ad");
        CHECKMEM(ab, AEAD_AD, al, "aead enc ad intact after refusal");

        /* the tag is an output in this direction, so it too stays clear of all
         * three inputs */
        CHECKRC(cf_hacl_chacha20poly1305_encrypt_detached(o, kb, p, ptl, nb, nl,
                                                          ab, al, kb, kl),
                CRYPTO_ERR_INVALID_ARG, "aead enc tag over key");
        CHECKRC(cf_hacl_chacha20poly1305_encrypt_detached(o, nb, p, ptl, nb, nl,
                                                          ab, al, kb, kl),
                CRYPTO_ERR_INVALID_ARG, "aead enc tag over nonce");
        CHECKRC(cf_hacl_chacha20poly1305_encrypt_detached(o, ab, p, ptl, nb, nl,
                                                          ab, al, kb, kl),
                CRYPTO_ERR_INVALID_ARG, "aead enc tag over ad");
        CHECK(all_val(o, ptl, 0xa5u),
              "aead enc tag alias refusals write no ciphertext");

        /* what stays allowed: two read-only inputs may share bytes, and a
         * writable span that merely ends where the key begins is not an
         * overlap. */
        CHECKRC(cf_hacl_chacha20poly1305_encrypt_detached(o, q, p, ptl, nb, nl,
                                                          p, al, kb, kl),
                CRYPTO_OK, "aead enc ad inside the plaintext accepted");
        CHECKMEM(kb, AEAD_KEY, kl, "aead enc read-only alias leaves the key alone");
        mark(o, 256u, 0xa5u);
        CHECKRC(cf_hacl_chacha20poly1305_encrypt_detached(adj + 32u, q, p, 32u,
                                                          nb, nl, ab, al, adj, kl),
                CRYPTO_OK, "aead enc ct adjacent to the key accepted");

        /* detached decrypt: pt is the writable span */
        memcpy(o, AEAD_CT, ptl);
        memcpy(q, AEAD_TAG, tl);
        CHECKRC(cf_hacl_chacha20poly1305_decrypt_detached(kb, o, ptl, q, tl, nb,
                                                          nl, ab, al, kb, kl),
                CRYPTO_ERR_INVALID_ARG, "aead dec pt over key");
        CHECKMEM(kb, AEAD_KEY, kl, "aead dec key intact after refusal");
        CHECKRC(cf_hacl_chacha20poly1305_decrypt_detached(nb, o, ptl, q, tl, nb,
                                                          nl, ab, al, kb, kl),
                CRYPTO_ERR_INVALID_ARG, "aead dec pt over nonce");
        CHECKMEM(nb, AEAD_NONCE, nl, "aead dec nonce intact after refusal");
        CHECKRC(cf_hacl_chacha20poly1305_decrypt_detached(ab, o, ptl, q, tl, nb,
                                                          nl, ab, al, kb, kl),
                CRYPTO_ERR_INVALID_ARG, "aead dec pt over ad");
        CHECKMEM(ab, AEAD_AD, al, "aead dec ad intact after refusal");
        CHECKMEM(o, AEAD_CT, ptl, "aead dec ciphertext intact after refusals");
        memcpy(p, AEAD_CT, ptl);
        CHECKRC(cf_hacl_chacha20poly1305_decrypt_detached(p, p, ptl, q, tl, nb,
                                                          nl, ab, al, kb, kl),
                CRYPTO_OK, "aead dec in place still accepted");
        CHECKMEM(p, AEAD_PT, ptl, "aead dec in place plaintext");

        /* combined encrypt: the whole output span, tag included */
        fill_pattern(p, 256u);
        CHECKRC(cf_hacl_chacha20poly1305_encrypt_combined(kb, ptl + tl, &n, p,
                                                          ptl, nb, nl, ab, al,
                                                          kb, kl),
                CRYPTO_ERR_INVALID_ARG, "aead enc combined out over key");
        CHECKMEM(kb, AEAD_KEY, kl, "aead enc combined key intact");
        CHECKRC(cf_hacl_chacha20poly1305_encrypt_combined(nb, ptl + tl, &n, p,
                                                          ptl, nb, nl, ab, al,
                                                          kb, kl),
                CRYPTO_ERR_INVALID_ARG, "aead enc combined out over nonce");
        CHECKRC(cf_hacl_chacha20poly1305_encrypt_combined(ab, ptl + tl, &n, p,
                                                          ptl, nb, nl, ab, al,
                                                          kb, kl),
                CRYPTO_ERR_INVALID_ARG, "aead enc combined out over ad");
        CHECKMEM(ab, AEAD_AD, al, "aead enc combined ad intact");

        /* combined decrypt, then the sanctioned in-place form */
        memcpy(o, AEAD_CT, ptl);
        memcpy(o + ptl, AEAD_TAG, tl);
        CHECKRC(cf_hacl_chacha20poly1305_decrypt_combined(kb, ptl, &n, o,
                                                          ptl + tl, nb, nl, ab,
                                                          al, kb, kl),
                CRYPTO_ERR_INVALID_ARG, "aead dec combined out over key");
        CHECKMEM(kb, AEAD_KEY, kl, "aead dec combined key intact");
        CHECKRC(cf_hacl_chacha20poly1305_decrypt_combined(nb, ptl, &n, o,
                                                          ptl + tl, nb, nl, ab,
                                                          al, kb, kl),
                CRYPTO_ERR_INVALID_ARG, "aead dec combined out over nonce");
        CHECKRC(cf_hacl_chacha20poly1305_decrypt_combined(ab, ptl, &n, o,
                                                          ptl + tl, nb, nl, ab,
                                                          al, kb, kl),
                CRYPTO_ERR_INVALID_ARG, "aead dec combined out over ad");
        CHECKMEM(o, AEAD_CT, ptl, "aead dec combined ciphertext intact after refusals");
        CHECKMEM(o + ptl, AEAD_TAG, tl,
                 "aead dec combined tag intact after refusals");
        CHECKRC(cf_hacl_chacha20poly1305_decrypt_combined(o, ptl, &n, o,
                                                          ptl + tl, nb, nl, ab,
                                                          al, kb, kl),
                CRYPTO_OK, "aead dec combined in place accepted");
        CHECKMEM(o, AEAD_PT, ptl, "aead dec combined in place plaintext");

        /* one-shot cipher: same rule, key and nonce regenerate the keystream */
        mark(o, 256u, 0xa5u);
        CHECKRC(cf_hacl_chacha20_xor(kb, p, 64u, kb, nb, 0u),
                CRYPTO_ERR_INVALID_ARG, "cc20 out over key");
        CHECKMEM(kb, AEAD_KEY, kl, "cc20 key intact after refusal");
        CHECK(all_val(kb + kl, kl, 0x5cu),
              "cc20 refused call writes nothing past the key");
        CHECKRC(cf_hacl_chacha20_xor(nb, p, 64u, kb, nb, 0u),
                CRYPTO_ERR_INVALID_ARG, "cc20 out over nonce");
        CHECKMEM(nb, AEAD_NONCE, nl, "cc20 nonce intact after refusal");
        memcpy(adj, AEAD_KEY, kl);
        CHECKRC(cf_hacl_chacha20_xor(adj + 32u, p, 64u, adj, nb, 0u), CRYPTO_OK,
                "cc20 out adjacent to the key accepted");

        /* streaming cipher: the context holds the key copy and the block
         * index, and both are read again for the next block, so neither the
         * output nor the input of ctx_xor may live inside it. */
        CHECKRC(cf_hacl_chacha20_ctx_init(&ctx_live, AEAD_KEY, AEAD_NONCE, 0u),
                CRYPTO_OK, "cc20 ctx alias init");
        CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, (uint8_t *)(void *)&ctx_live + 16u,
                                         p, 10u),
                CRYPTO_ERR_INVALID_ARG, "cc20 ctx output inside the context");
        CHECK(ctx_live.blocks == 0u && ctx_live.pad_[0] == 0u,
              "cc20 ctx state unmoved by the output refusal");
        /* The two checks above sit on the key copy, so cf_cc20_args() could
         * refuse them on its own. These spans are only the block counter and
         * the tail padding: nothing but the whole-context rule can catch
         * them, and the counter is what the next block is derived from. */
        {
            uint8_t before[sizeof ctx_live];
            memcpy(before, &ctx_live, sizeof before);
            CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live,
                                             (uint8_t *)(void *)&ctx_live + 8u,
                                             p, 4u),
                    CRYPTO_ERR_INVALID_ARG, "cc20 ctx output over the block counter");
            CHECK(memcmp(before, &ctx_live, sizeof before) == 0,
                  "cc20 ctx untouched by the block-counter output refusal");
            CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live,
                                             (uint8_t *)(void *)&ctx_live + 60u,
                                             p, 4u),
                    CRYPTO_ERR_INVALID_ARG, "cc20 ctx output over the context tail");
            CHECK(memcmp(before, &ctx_live, sizeof before) == 0,
                  "cc20 ctx untouched by the context-tail output refusal");
        }
        CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, o,
                                         (const uint8_t *)(const void *)&ctx_live + 16u,
                                         10u),
                CRYPTO_ERR_INVALID_ARG, "cc20 ctx input inside the context");
        CHECK(ctx_live.blocks == 0u && ctx_live.pad_[0] == 0u,
              "cc20 ctx state unmoved by the input refusal");
        CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, o, p, 10u), CRYPTO_OK,
                "cc20 ctx separate buffers still accepted");
        CHECK(ctx_live.pad_[0] == 10u, "cc20 ctx advanced by the accepted call");
        CHECKRC(cf_hacl_chacha20_ctx_init(&ctx_live,
                                          (uint8_t *)(void *)&ctx_live + 16u,
                                          AEAD_NONCE, 0u),
                CRYPTO_ERR_INVALID_ARG, "cc20 ctx init key inside the context");
        CHECK(ctx_live.magic == CF_HACL_CC20_MAGIC && ctx_live.pad_[0] == 10u,
              "cc20 ctx init refusal leaves the context alone");
        cf_hacl_chacha20_ctx_clear(&ctx_live);
    }
}

/* ------------------------------------------------------------------------ */
/* Long streams: block-boundary handling at scale                            */
/* ------------------------------------------------------------------------ */

static void test_long_streams(void)
{
    static const size_t parts[] = { 1u, 63u, 64u, 65u, 127u, 128u, 129u, 1000u,
                                     64u, 7u };
    size_t i, pos;

    SECTION("long streams");

    fill_pattern(p, BUF_N);
    /* one-shot reference for a 4 KiB stream at counter 42, then the same stream
     * fed in ragged chunks: 64 blocks, and the chunk sizes cross block
     * boundaries in both directions. */
    wipe(o);
    CHECKRC(cf_hacl_chacha20_xor(o, p, LONG_N, A23_KEY, A23_NONCE, A23_CTR),
            CRYPTO_OK, "long one-shot");
    CHECKTAIL(o, LONG_N, "long one-shot tail");
    CHECKRC(cf_hacl_chacha20_ctx_init(&ctx_live, A23_KEY, A23_NONCE, A23_CTR),
            CRYPTO_OK, "long init");
    pos = 0;
    i = 0;
    while (pos < LONG_N) {
        size_t take = parts[i % (sizeof parts / sizeof parts[0])];

        if (take > LONG_N - pos) take = LONG_N - pos;
        CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, q + pos, p + pos, take),
                CRYPTO_OK, "long chunk");
        pos += take;
        i++;
    }
    CHECK(pos == LONG_N, "long len");
    /* one pass over the chunk table is 1648 bytes, so 4 KiB takes 28 calls */
    CHECK(i == 28u, "long chunk count");
    CHECKMEM(q, o, LONG_N, "long stream equals one-shot");
    /* the stream now sits exactly on a block boundary (4096 = 64 blocks) */
    CHECK(ctx_live.blocks == A23_CTR + LONG_N / CC20_BLOCK, "long blocks");
    CHECK(ctx_live.pad_[0] == 0u, "long pad");
    /* a 65-byte call from here straddles two block indices; the resume must
     * match two independent one-shot calls at those indices. The input starts a
     * block before the boundary so that the whole 66-byte span stays inside p. */
    wipe(o);
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, o, p + (LONG_N - CC20_BLOCK),
                                     65u), CRYPTO_OK, "long straddle");
    CHECKRC(cf_hacl_chacha20_xor(r, p + (LONG_N - CC20_BLOCK), 64u, A23_KEY,
                                 A23_NONCE, A23_CTR + LONG_N / CC20_BLOCK),
            CRYPTO_OK, "long straddle b0");
    CHECKRC(cf_hacl_chacha20_xor(r + 64u, p + LONG_N, 2u, A23_KEY, A23_NONCE,
                                 A23_CTR + LONG_N / CC20_BLOCK + 1u),
            CRYPTO_OK, "long straddle b1");
    CHECKMEM(o, r, 65u, "long straddle matches block indices");
    CHECK(ctx_live.pad_[0] == 1u, "long straddle pad");
    /* and one more byte must continue the same block, not the next one */
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, o + 65u, p + LONG_N + 1u, 1u),
            CRYPTO_OK, "long straddle next");
    CHECKMEM(o + 65u, r + 65u, 1u, "long straddle next byte");
    cf_hacl_chacha20_ctx_clear(&ctx_live);

    /* byte-at-a-time across the last three blocks of the counter space */
    CHECKRC(cf_hacl_chacha20_ctx_init(&ctx_live, V_SUN_KEY, V_SUN_NONCE,
                                      CF_HACL_CHACHA20_BLOCKS - 3u), CRYPTO_OK,
            "long top init");
    for (i = 0u; i < 192u; i++) {
        int rc = cf_hacl_chacha20_ctx_xor(&ctx_live, r + i, p + i, 1u);

        if (rc != CRYPTO_OK) { CHECKRC(rc, CRYPTO_OK, "long top byte"); break; }
    }
    CHECK(i == 192u, "long top len");
    CHECKRC(cf_hacl_chacha20_ctx_xor(&ctx_live, r + 192u, p + 192u, 1u),
            CRYPTO_ERR_INVALID_ARG, "long top past end");
    CHECKRC(cf_hacl_chacha20_xor(o, p, 192u, V_SUN_KEY, V_SUN_NONCE,
                                 CF_HACL_CHACHA20_BLOCKS - 3u), CRYPTO_OK,
            "long top one-shot");
    CHECKMEM(r, o, 192u, "long top agrees with one-shot");
    cf_hacl_chacha20_ctx_clear(&ctx_live);
}

/* ------------------------------------------------------------------------ */

int main(void)
{
    /* Unbuffered so that a crash inside a kernel still leaves the section and
     * check lines that were reached in the log. */
    setvbuf(stdout, NULL, _IONBF, 0);
    printf("hacl_stream foundation tests\n");
    test_cc20_vectors();
    test_cc20_streaming();
    test_cc20_context();
    test_cc20_bounds();
    test_poly1305();
    test_aead_vectors();
    test_aead_negatives();
    test_overlap();
    test_long_streams();

    printf("checks=%d fails=%d\n", checks, fails);
    if (fails == 0) {
        printf("TEST_HACL_STREAM_OK\n");
        return 0;
    }
    printf("TEST_HACL_STREAM_FAIL=%d\n", fails);
    return 1;
}

/* ------------------------------------------------------------------------ */
/* Differential oracle to add (owner decision D-3: Monocypher as a test oracle,  */
/* never in the shipped library). There is no second implementation linked into   */
/* this repository today, so none of these cross-checks are in the suite. With    */
/* monocypher.c compiled into a separate test target, the additions would be:     */
/*                                                                            */
/*   ChaCha20 one-shot   crypto_stream_chacha20_ietf_xor(out, in, len, nonce)  */
/*     -- which has no counter argument -- so the counter has to be folded into  */
/*     the nonce the way Monocypher documents, or use                        */
/*     crypto_stream_chacha20_ietf_xor_ic(out, in, len, ic, nonce) and compare   */
/*     it with cf_hacl_chacha20_xor(out, in, len, key, nonce, ic) for every       */
/*     vector and every (counter, len) pair used above, key = V_SUN_KEY and      */
/*     the A.2/A.4/A.5 keys.                                                    */
/*   ChaCha20 streaming  the same xor_ic call repeated at ic + (consumed >> 6)   */
/*     with the first/last partial block handled by an offset into the block,     */
/*     compared against the whole chunked run (byte-at-a-time included) -- this   */
/*     is the differential check of the resume logic that matters most here.      */
/*   Poly1305            crypto_onetimeauth(tag, m, mlen, key) versus             */
/*     cf_hacl_poly1305_generate(tag, 16, key, 32, NULL, 0, m, mlen), and         */
/*     crypto_onetimeauth_verify() versus cf_hacl_poly1305_verify() (its -1      */
/*     maps to CRYPTO_ERR_VERIFY), over the 2.5.2 and A.3 vectors.               */
/*   AEAD                crypto_aead_chacha20poly1305_ietf_encrypt/decrypt        */
/*     versus cf_hacl_chacha20poly1305_encrypt_detached / _decrypt_detached      */
/*     (detached vs combined layout: Monocypher appends the tag, so the combined  */
/*     form maps directly and the detached form needs the tag pointer split),     */
/*     over the 2.8.2 and A.5 vectors plus the length grid above, and a check     */
/*     that a flipped tag bit gives -1 where CryptoLab gives CRYPTO_ERR_VERIFY.   */
/* ------------------------------------------------------------------------ */
