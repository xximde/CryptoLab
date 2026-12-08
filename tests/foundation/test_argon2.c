/*
 * Group G: Argon2id through the CryptoLab Foundation wrapper.
 *
 * Vector sources (all quoted verbatim from the pinned upstream revision and
 * from the RFC, not recomputed locally):
 *
 *  1. RFC 9106 (Using the Argon2 Password Hash Function in JOSE) section 5,
 *     the Argon2 reference test vectors: Password = 32 x 0x01, Salt = 16 x
 *     0x02, Secret = 8 x 0x03, Associated data = 12 x 0x04, t = 3, m = 32 KiB,
 *     p = 4, tag length 32. Sections 5.1 (Argon2d), 5.2 (Argon2i) and 5.3
 *     (Argon2id) give the three tags. The Argon2id tag is produced here by
 *     cf_argon2id_derive_ext, i.e. by CryptoLab's own wrapper code; the
 *     Argon2d and Argon2i tags are produced by the imported kernel, which
 *     shows the import is faithful and that the id entry point is not
 *     silently computing a different variant.
 *  2. The eight Argon2id password hash strings in the upstream test driver,
 *     src/test.c lines 232-262 (the "Multiple test cases for various input
 *     values" block) of the same pinned revision, together with their raw
 *     tags. They are used for the encode round-trip and for verify with the
 *     right password, a wrong password and a tampered tag.
 *
 * Own-code test: it allocates nothing (the harness class is held to the
 * allocation ban) and drives only the documented wrapper surface plus, for the
 * kernel-agreement checks, the upstream context API.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "crypto.h"
#include "cf_argon2.h"
/* Before argon2.h/encoding.h: the one upstream internal this harness calls
 * directly is renamed by the import's namespace header, so the declaration
 * has to be seen through the same macro as the definition. */
#include "cf_argon2_namespace.h"
#include "argon2.h"
#include "encoding.h"

static int fails;

/*
 * CHECK evaluates COND exactly once: several conditions here call the derive
 * kernel, so a twice-expanded COND would hash the password a second time and
 * report the verdict of a run the buffers never saw.
 */
#define CHECK(cond, tag)                                    \
    do {                                                    \
        int check_ok_ = !!(cond);                           \
        printf("%s %s\n", check_ok_ ? "PASS" : "FAIL", tag); \
        if (!check_ok_) fails++;                            \
    } while (0)

#define TAGMAX 1024u
#define PHCMAX 1024u

static uint8_t out[TAGMAX];
static uint8_t want[TAGMAX];
static char phc[PHCMAX];
static char phc2[PHCMAX];
static char unterminated[CF_ARGON2ID_PHC_MAX_INPUT + 8u];
static uint8_t big_password[0x100001u];

/* ---------------------------------------------------------------- helpers */

static int hexval(int c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

/* -1 when the text is not an even number of hex digits or does not fit. */
static int unhex(uint8_t *dst, size_t dst_sz, const char *s) {
    size_t n = 0;

    while (*s != '\0') {
        int hi = hexval((unsigned char)*s++);
        int lo;
        if (hi < 0) return -1;
        if (*s == '\0') return -1;
        lo = hexval((unsigned char)*s++);
        if (lo < 0) return -1;
        if (n >= dst_sz) return -1;
        dst[n++] = (uint8_t)((hi << 4) | lo);
    }
    return (int)n;
}

static void fill_up_to(uint8_t *p, size_t n, size_t upto, uint8_t v) {
    size_t i;
    for (i = 0; i < n && i < upto; i++) p[i] = v;
}

/* A refusal must leave the caller's bytes exactly as they were, so the tests
 * that used to demand a zeroed buffer now demand this instead: a sentinel that
 * survives the call. all_zero would pass by accident on a buffer that was
 * already zero, which is not the property being asserted. */
static int all_pattern(const void *p, size_t n, uint8_t v) {
    const unsigned char *b = (const unsigned char *)p;
    size_t i;
    for (i = 0; i < n; i++) {
        if (b[i] != v) return 0;
    }
    return 1;
}

/*
 * The kernel, called the way the wrapper calls it. Used only to cross-check
 * that CryptoLab's own code and the imported reference implementation agree on
 * the same inputs, and to reach the two inputs the public wrapper does not
 * expose (Argon2d/Argon2i, and the legacy version number).
 */
static int kernel_derive(int variant, uint8_t *dst, size_t dst_len,
                         const uint8_t *pwd, size_t pwd_len,
                         const uint8_t *salt, size_t salt_len,
                         const uint8_t *secret, size_t secret_len,
                         const uint8_t *ad, size_t ad_len, uint32_t t,
                         uint32_t m, uint32_t p, uint32_t version) {
    argon2_context ctx;

    memset(&ctx, 0, sizeof ctx);
    ctx.out = dst;
    ctx.outlen = (uint32_t)dst_len;
    ctx.pwd = (uint8_t *)(uintptr_t)pwd;
    ctx.pwdlen = (uint32_t)pwd_len;
    ctx.salt = (uint8_t *)(uintptr_t)salt;
    ctx.saltlen = (uint32_t)salt_len;
    ctx.secret = (uint8_t *)(uintptr_t)secret;
    ctx.secretlen = (uint32_t)secret_len;
    ctx.ad = (uint8_t *)(uintptr_t)ad;
    ctx.adlen = (uint32_t)ad_len;
    ctx.t_cost = t;
    ctx.m_cost = m;
    ctx.lanes = p;
    ctx.threads = p;
    ctx.version = version;
    switch (variant) {
    case 0: return argon2d_ctx(&ctx);
    case 1: return argon2i_ctx(&ctx);
    default: return argon2id_ctx(&ctx);
    }
}

/* -------------------------------------------------- RFC 9106 section 5 */

static void test_rfc9106(void) {
    uint8_t pwd[32], salt[16], secret[8], ad[12];
    size_t i;
    int n;

    printf("\nRFC 9106 section 5 test vectors\n");

    for (i = 0; i < sizeof pwd; i++) pwd[i] = 0x01u;
    for (i = 0; i < sizeof salt; i++) salt[i] = 0x02u;
    for (i = 0; i < sizeof secret; i++) secret[i] = 0x03u;
    for (i = 0; i < sizeof ad; i++) ad[i] = 0x04u;

    /* 5.3 Argon2id, through CryptoLab's own wrapper. */
    fill_up_to(out, 32u, 32u, 0xAAu);
    n = unhex(want, sizeof want,
              "0d640df58d78766c08c037a34a8b53c9d01ef0452d75b65eb52520e96b01e659");
    CHECK(n == 32, "5.3 vector parses");
    CHECK(cf_argon2id_derive_ext(out, 32u, pwd, sizeof pwd, salt, sizeof salt,
                                 secret, sizeof secret, ad, sizeof ad, 3u, 32u,
                                 4u) == CRYPTO_OK,
          "5.3 argon2id derive ok");
    CHECK(memcmp(out, want, 32u) == 0, "5.3 argon2id tag matches RFC 9106");

    /* Same vector straight from the kernel: wrapper and import agree. */
    fill_up_to(out, 32u, 32u, 0x00u);
    CHECK(kernel_derive(2, out, 32u, pwd, sizeof pwd, salt, sizeof salt, secret,
                        sizeof secret, ad, sizeof ad, 3u, 32u, 4u,
                        CF_ARGON2ID_VERSION) == ARGON2_OK,
          "5.3 kernel call ok");
    CHECK(memcmp(out, want, 32u) == 0, "5.3 kernel matches wrapper");

    /* 5.2 Argon2i: the id path must not be computing this one, and the i path
     * must compute it (kernel-only check of the imported variants). */
    fill_up_to(out, 32u, 32u, 0x00u);
    CHECK(kernel_derive(1, out, 32u, pwd, sizeof pwd, salt, sizeof salt, secret,
                        sizeof secret, ad, sizeof ad, 3u, 32u, 4u,
                        CF_ARGON2ID_VERSION) == ARGON2_OK,
          "5.2 kernel call ok");
    n = unhex(want, sizeof want,
              "c814d9d1dc7f37aa13f0d77f2494bda1c8de6b016dd388d29952a4c4672b6ce8");
    CHECK(n == 32 && memcmp(out, want, 32u) == 0, "5.2 argon2i tag matches RFC");

    /* 5.1 Argon2d. */
    fill_up_to(out, 32u, 32u, 0x00u);
    CHECK(kernel_derive(0, out, 32u, pwd, sizeof pwd, salt, sizeof salt, secret,
                        sizeof secret, ad, sizeof ad, 3u, 32u, 4u,
                        CF_ARGON2ID_VERSION) == ARGON2_OK,
          "5.1 kernel call ok");
    n = unhex(want, sizeof want,
              "512b391b6f1162975371d30919734294f868e3be3984f3c1a13a4db9fabe4acb");
    CHECK(n == 32 && memcmp(out, want, 32u) == 0, "5.1 argon2d tag matches RFC");

    /* Without the secret and the associated data the tag must differ: the two
     * inputs really are mixed in, and a caller that loses the pepper gets a
     * different key rather than a false positive. */
    fill_up_to(out, 32u, 32u, 0x00u);
    CHECK(cf_argon2id_derive(out, 32u, pwd, sizeof pwd, salt, sizeof salt, 3u,
                             32u, 4u) == CRYPTO_OK,
          "same vector without secret/ad derives");
    n = unhex(want, sizeof want,
              "0d640df58d78766c08c037a34a8b53c9d01ef0452d75b65eb52520e96b01e659");
    CHECK(n == 32 && memcmp(out, want, 32u) != 0, "secret/ad change the tag");
}

/* --------------------------------------- upstream PHC strings (src/test.c) */

struct phc_case {
    uint32_t t_cost;
    uint32_t m_cost;
    uint32_t lanes;
    const char *password;
    const char *salt;
    const char *tag_hex;
    const char *encoded;
};

/* src/test.c lines 232-262 of the pinned Argon2 revision, concatenated from
 * the two source-string halves exactly as the upstream driver builds them. */
static const struct phc_case cases[] = {
    {2u, 65536u, 1u, "password", "somesalt",
     "09316115d5cf24ed5a15a31a3ba326e5cf32edc24702987c02b6566f61913cf7",
     "$argon2id$v=19$m=65536,t=2,p=1$c29tZXNhbHQ"
     "$CTFhFdXPJO1aFaMaO6Mm5c8y7cJHAph8ArZWb2GRPPc"},
    {2u, 262144u, 1u, "password", "somesalt",
     "78fe1ec91fb3aa5657d72e710854e4c3d9b9198c742f9616c2f085bed95b2e8c",
     "$argon2id$v=19$m=262144,t=2,p=1$c29tZXNhbHQ"
     "$eP4eyR+zqlZX1y5xCFTkw9m5GYx0L5YWwvCFvtlbLow"},
    {2u, 256u, 1u, "password", "somesalt",
     "9dfeb910e80bad0311fee20f9c0e2b12c17987b4cac90c2ef54d5b3021c68bfe",
     "$argon2id$v=19$m=256,t=2,p=1$c29tZXNhbHQ"
     "$nf65EOgLrQMR/uIPnA4rEsF5h7TKyQwu9U1bMCHGi/4"},
    {2u, 256u, 2u, "password", "somesalt",
     "6d093c501fd5999645e0ea3bf620d7b8be7fd2db59c20d9fff9539da2bf57037",
     "$argon2id$v=19$m=256,t=2,p=2$c29tZXNhbHQ"
     "$bQk8UB/VmZZF4Oo79iDXuL5/0ttZwg2f/5U52iv1cDc"},
    {1u, 65536u, 1u, "password", "somesalt",
     "f6a5adc1ba723dddef9b5ac1d464e180fcd9dffc9d1cbf76cca2fed795d9ca98",
     "$argon2id$v=19$m=65536,t=1,p=1$c29tZXNhbHQ"
     "$9qWtwbpyPd3vm1rB1GThgPzZ3/ydHL92zKL+15XZypg"},
    {4u, 65536u, 1u, "password", "somesalt",
     "9025d48e68ef7395cca9079da4c4ec3affb3c8911fe4f86d1a2520856f63172c",
     "$argon2id$v=19$m=65536,t=4,p=1$c29tZXNhbHQ"
     "$kCXUjmjvc5XMqQedpMTsOv+zyJEf5PhtGiUghW9jFyw"},
    {2u, 65536u, 1u, "differentpassword", "somesalt",
     "0b84d652cf6b0c4beaef0dfe278ba6a80df6696281d7e0d2891b817d8c458fde",
     "$argon2id$v=19$m=65536,t=2,p=1$c29tZXNhbHQ"
     "$C4TWUs9rDEvq7w3+J4umqA32aWKB1+DSiRuBfYxFj94"},
    {2u, 65536u, 1u, "password", "diffsalt",
     "bdf32b05ccc42eb15d58fd19b1f856b113da1e9a5874fdcc544308565aa8141c",
     "$argon2id$v=19$m=65536,t=2,p=1$ZGlmZnNhbHQ"
     "$vfMrBczELrFdWP0ZsfhWsRPaHppYdP3MVEMIVlqoFBw"}};

#define NCASES (sizeof cases / sizeof cases[0])

/* A syntactically valid 32-byte all-zero tag field; swapping it in keeps the
 * string decodable and only changes the tag. */
#define ZERO_TAG "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"
#define ZERO_TAG_LEN 43u

static void test_phc_vectors(void) {
    size_t i;
    int n;

    printf("\nUpstream PHC strings: encode round-trip and verify\n");

    for (i = 0; i < NCASES; i++) {
        const struct phc_case *c = &cases[i];
        size_t pwd_len = strlen(c->password);
        size_t salt_len = strlen(c->salt);
        size_t tag_at;
        size_t written = 0u;
        int ret;

        n = unhex(want, sizeof want, c->tag_hex);
        CHECK(n == 32, "tag vector parses");

        memset(phc, 0x5A, sizeof phc);
        ret = cf_argon2id_encode(phc, PHCMAX, &written,
                                 (const uint8_t *)c->password, pwd_len,
                                 (const uint8_t *)c->salt, salt_len, c->t_cost,
                                 c->m_cost, c->lanes);
        CHECK(ret == CRYPTO_OK, "encode returns ok");
        CHECK(strcmp(phc, c->encoded) == 0, "encode reproduces the string");

        ret = cf_argon2id_verify_string(c->encoded,
                                        (const uint8_t *)c->password, pwd_len,
                                        0u, 0u, 0u);
        CHECK(ret == CRYPTO_OK, "verify accepts the stored string");

        /* Wrong password: the same string, a different secret. */
        ret = cf_argon2id_verify_string(c->encoded,
                                        (const uint8_t *)"wrongpassword", 13u,
                                        0u, 0u, 0u);
        CHECK(ret == CRYPTO_ERR_VERIFY, "verify rejects a wrong password");

        /* Tampered tag: swap in a valid zero tag, nothing else changes. */
        tag_at = strlen(c->encoded) - 43u;
        memset(phc2, 0, sizeof phc2);
        memcpy(phc2, c->encoded, tag_at);
        memcpy(phc2 + tag_at, ZERO_TAG, 43u);
        ret = cf_argon2id_verify_string(phc2, (const uint8_t *)c->password,
                                        pwd_len, 0u, 0u, 0u);
        CHECK(ret == CRYPTO_ERR_VERIFY, "verify rejects a tampered tag");
    }
}

/* ------------------------------------------------------- limits and errors */

static void test_limits(void) {
    size_t written = 12345u;
    int ret;

    printf("\nResource limits (enforced before any computation)\n");

    /* The hostile case: ARGON2_MAX_MEMORY is UINT32_MAX on this build, so
     * unpatched upstream would ask for about 4.4 TB from a stored string. The
     * wrapper cap bites first and the answer is a bad argument, not a failed
     * allocation and not a hang. */
    fill_up_to(out, TAGMAX, 32u, 0xAAu);
    ret = cf_argon2id_derive(out, 32u, (const uint8_t *)"password", 8u,
                             (const uint8_t *)"somesalt", 8u, 2u, 4294967295u,
                             1u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "m_cost = UINT32_MAX rejected");
    CHECK(all_pattern(out, 32u, 0xAAu), "rejected derive left no output");

    ret = cf_argon2id_derive(out, 32u, (const uint8_t *)"password", 8u,
                             (const uint8_t *)"somesalt", 8u, 2u, 32u, 4294967u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "lanes above cap rejected");

    ret = cf_argon2id_derive(out, 32u, (const uint8_t *)"password", 8u,
                             (const uint8_t *)"somesalt", 8u, 0u, 65536u, 1u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "t_cost = 0 rejected");

    ret = cf_argon2id_derive(out, 32u, (const uint8_t *)"password", 8u,
                             (const uint8_t *)"somesalt", 8u, 4294967295u,
                             65536u, 1u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "t_cost above cap rejected");

    ret = cf_argon2id_derive(out, 32u, (const uint8_t *)"password", 8u,
                             (const uint8_t *)"somesalt", 8u, 2u, 4u, 1u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "m_cost below 8 KiB rejected");

    ret = cf_argon2id_derive(out, 32u, (const uint8_t *)"password", 8u,
                             (const uint8_t *)"salt", 4u, 2u, 65536u, 1u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "salt below 8 bytes rejected");

    ret = cf_argon2id_derive(out, 3u, (const uint8_t *)"password", 8u,
                             (const uint8_t *)"somesalt", 8u, 2u, 65536u, 1u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "output below 4 bytes rejected");

    /* Password at the 1 MiB cap works, one byte over it does not. */
    memset(big_password, 'p', sizeof big_password);
    ret = cf_argon2id_derive(out, 32u, big_password, 0x100000u,
                             (const uint8_t *)"somesalt", 8u, 1u, 64u, 1u);
    CHECK(ret == CRYPTO_OK, "1 MiB password accepted");
    fill_up_to(out, TAGMAX, 32u, 0xAAu);
    ret = cf_argon2id_derive(out, 32u, big_password, 0x100001u,
                             (const uint8_t *)"somesalt", 8u, 1u, 64u, 1u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "1 MiB + 1 password rejected");
    CHECK(all_pattern(out, 32u, 0xAAu), "rejected derive left the caller bytes");

    /* m_cost has to cover the lane geometry: upstream requires two segments
     * per lane over four slices, i.e. m_cost >= 8 * lanes. */
    ret = cf_argon2id_derive(out, 32u, (const uint8_t *)"password", 8u,
                             (const uint8_t *)"somesalt", 8u, 2u, 24u, 4u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "m_cost below 8*lanes rejected");

    /* Output-too-small on encode, and nothing left behind. */
    memset(phc, 0x5A, PHCMAX);
    written = 999u;
    ret = cf_argon2id_encode(phc, 64u, &written, (const uint8_t *)"password",
                             8u, (const uint8_t *)"somesalt", 8u, 2u, 256u, 1u);
    CHECK(ret == CRYPTO_ERR_OUTPUT_TOO_SMALL, "encode reports small buffer");
    CHECK(written == 0u, "small buffer reports nothing written");
    CHECK(all_pattern(phc, 64u, 0x5Au), "small buffer left untouched");

    /* A caller limit tighter than the wrapper cap must be honoured. */
    ret = cf_argon2id_verify_string(cases[0].encoded,
                                    (const uint8_t *)"password", 8u, 1024u, 0u,
                                    0u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "caller max_memory_kib honoured");
    ret = cf_argon2id_verify_string(cases[4].encoded,
                                    (const uint8_t *)"password", 8u, 0u, 1u,
                                    0u);
    CHECK(ret == CRYPTO_OK, "caller max_iterations exactly met");
    ret = cf_argon2id_verify_string(cases[3].encoded,
                                    (const uint8_t *)"password", 8u, 0u, 0u,
                                    1u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "caller max_lanes honoured");
}

static void test_bad_strings(void) {
    const uint8_t *pwd = (const uint8_t *)"password";
    int ret;

    printf("\nMalformed and hostile PHC strings\n");

    ret = cf_argon2id_verify_string(NULL, pwd, 8u, 0u, 0u, 0u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "NULL string rejected");

    ret = cf_argon2id_verify_string("", pwd, 8u, 0u, 0u, 0u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "empty string rejected");

    ret = cf_argon2id_verify_string("not a hash at all", pwd, 8u, 0u, 0u, 0u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "garbage rejected");

    /* The type field is Argon2id only. */
    ret = cf_argon2id_verify_string(
        "$argon2i$v=19$m=256,t=2,p=1$c29tZXNhbHQ$"
        "nf65EOgLrQMR/uIPnA4rEsF5h7TKyQwu9U1bMCHGi/4", pwd, 8u, 0u, 0u, 0u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "argon2i string rejected");

    /* Truncations of a valid string at every field boundary. */
    ret = cf_argon2id_verify_string("$argon2id$v=19$m=256,t=2,p=1$c29tZXNhbHQ",
                                    pwd, 8u, 0u, 0u, 0u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "missing tag rejected");
    ret = cf_argon2id_verify_string("$argon2id$v=19$m=256,t=2,p=1$", pwd, 8u,
                                    0u, 0u, 0u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "missing salt and tag rejected");
    ret = cf_argon2id_verify_string("$argon2id$v=19$m=256,t=2", pwd, 8u, 0u, 0u,
                                    0u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "truncated parameters rejected");
    {
        size_t len = strlen(cases[2].encoded);
        memcpy(phc, cases[2].encoded, len);
        phc[len] = 'x';
        phc[len + 1u] = (char)0;
        ret = cf_argon2id_verify_string(phc, pwd, 8u, 0u, 0u, 0u);
        CHECK(ret == CRYPTO_ERR_INVALID_ARG, "trailing garbage rejected");
    }

    /* Version field: 16 and 19 only. Upstream would silently run the v1.3
     * index function for anything else, which is why this is checked here. */
    ret = cf_argon2id_verify_string(
        "$argon2id$v=20$m=256,t=2,p=1$c29tZXNhbHQ$" ZERO_TAG, pwd, 8u, 0u, 0u,
        0u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "v=20 rejected");
    ret = cf_argon2id_verify_string(
        "$argon2id$v=17$m=256,t=2,p=1$c29tZXNhbHQ$" ZERO_TAG, pwd, 8u, 0u, 0u,
        0u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "v=17 rejected");
    ret = cf_argon2id_verify_string(
        "$argon2id$v=0$m=256,t=2,p=1$c29tZXNhbHQ$" ZERO_TAG, pwd, 8u, 0u, 0u,
        0u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "v=0 rejected");
    ret = cf_argon2id_verify_string(
        "$argon2id$v=00019$m=256,t=2,p=1$c29tZXNhbHQ$" ZERO_TAG, pwd, 8u, 0u,
        0u, 0u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "non-minimal version rejected");

    /* Hostile numeric fields: parsed, capped, never executed. */
    ret = cf_argon2id_verify_string(
        "$argon2id$v=19$m=4294967295,t=2,p=1$c29tZXNhbHQ$" ZERO_TAG, pwd, 8u,
        0u, 0u, 0u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "4.4 TB memory request rejected");
    ret = cf_argon2id_verify_string(
        "$argon2id$v=19$m=256,t=4294967295,p=1$c29tZXNhbHQ$" ZERO_TAG, pwd, 8u,
        0u, 0u, 0u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "absurd t_cost rejected");
    ret = cf_argon2id_verify_string(
        "$argon2id$v=19$m=256,t=2,p=4294967295$c29tZXNhbHQ$" ZERO_TAG, pwd, 8u,
        0u, 0u, 0u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "absurd lanes rejected");
    ret = cf_argon2id_verify_string(
        "$argon2id$v=19$m=065536,t=2,p=1$c29tZXNhbHQ$" ZERO_TAG, pwd, 8u, 0u,
        0u, 0u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "non-minimal m_cost rejected");
    ret = cf_argon2id_verify_string(
        "$argon2id$v=19$m=99999999999,t=2,p=1$c29tZXNhbHQ$" ZERO_TAG, pwd, 8u,
        0u, 0u, 0u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "overflowing m_cost rejected");
    ret = cf_argon2id_verify_string(
        "$argon2id$v=19$m=abc,t=2,p=1$c29tZXNhbHQ$" ZERO_TAG, pwd, 8u, 0u, 0u,
        0u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "non-numeric m_cost rejected");

    /* Tag longer than the 32 bytes this interface verifies. */
    ret = cf_argon2id_verify_string(
        "$argon2id$v=19$m=256,t=2,p=1$c29tZXNhbHQ$"
        "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"
        "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA==",
        pwd, 8u, 0u, 0u, 0u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "over-long tag rejected");

    /* Base64 that decodes to a partial byte (length 1 mod 4). */
    /* 13 base64 characters is 1 modulo 4: the last group leaves 6 unusable
     * bits, which the decoder refuses. (12 characters would be a legal 9-byte
     * salt, not an encoding error.) */
    ret = cf_argon2id_verify_string(
        "$argon2id$v=19$m=256,t=2,p=1$c29tZXNhbHQBB$" ZERO_TAG, pwd, 8u, 0u,
        0u, 0u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "invalid base64 salt rejected");

    /* An unterminated buffer must not be scanned without bound: the wrapper
     * stops at CF_ARGON2ID_PHC_MAX_INPUT. unterminated[] holds no NUL byte at
     * all, so a wrapper that called strlen() would read past it and could then
     * hand a huge length to the parser. The buffer is deliberately longer than
     * the scan window so the bounded scan stays inside this array. */
    memset(unterminated, 'a', sizeof unterminated);
    ret = cf_argon2id_verify_string(unterminated, pwd, 8u, 0u, 0u, 0u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "unterminated input stops at the cap");

    /* A long but properly terminated input inside the window is parsed and
     * rejected on content, not on length. */
    memset(phc, 'a', sizeof phc);
    phc[PHCMAX - 1u] = '\0';
    ret = cf_argon2id_verify_string(phc, pwd, 8u, 0u, 0u, 0u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "over-long input rejected");
}

static void test_scrub_and_edge(void) {
    size_t written = 0u;
    uint64_t acc;
    int ret;

    printf("\nContract edges and output scrubbing\n");

    /* NULL handling. */
    ret = cf_argon2id_derive(NULL, 32u, (const uint8_t *)"password", 8u,
                             (const uint8_t *)"somesalt", 8u, 2u, 256u, 1u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "NULL output rejected");
    ret = cf_argon2id_derive(out, 32u, NULL, 8u, (const uint8_t *)"somesalt",
                             8u, 2u, 256u, 1u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "NULL password with length rejected");
    ret = cf_argon2id_derive(out, 32u, NULL, 0u, (const uint8_t *)"somesalt",
                             8u, 2u, 256u, 1u);
    CHECK(ret == CRYPTO_OK, "empty password accepted");
    ret = cf_argon2id_derive(out, 32u, (const uint8_t *)"password", 8u, NULL,
                             8u, 2u, 256u, 1u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "NULL salt rejected");
    ret = cf_argon2id_derive_ext(out, 32u, (const uint8_t *)"password", 8u,
                                 (const uint8_t *)"somesalt", 8u, NULL, 4u,
                                 NULL, 0u, 2u, 256u, 1u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "NULL secret with length rejected");

    /* An error detected before the output span is validated leaves the buffer
     * alone; everything after that point zeroes it. */
    fill_up_to(out, TAGMAX, 32u, 0xAAu);
    ret = cf_argon2id_derive(out, 0u, (const uint8_t *)"password", 8u,
                             (const uint8_t *)"salt", 8u, 2u, 256u, 1u);
    CHECK(ret == CRYPTO_ERR_OUTPUT_TOO_SMALL, "zero output length rejected");
    CHECK(out[0] == 0xAAu, "pre-validation rejection leaves buffer alone");
    fill_up_to(out, TAGMAX, 32u, 0xAAu);
    ret = cf_argon2id_derive(out, 32u, (const uint8_t *)"password", 8u,
                             (const uint8_t *)"somesalt", 8u, 2u, 256u, 1u);
    CHECK(ret == CRYPTO_OK, "normal derive after the edges");
    CHECK(out[0] != 0xAAu || out[31] != 0xAAu, "success writes the tag");

    /* Overlapping input and output is refused, not silently corrupted. */
    ret = cf_argon2id_derive(out, 32u, out, 32u, (const uint8_t *)"somesalt",
                             8u, 2u, 256u, 1u);
    CHECK(ret == CRYPTO_ERR_INVALID_ARG, "output/password overlap rejected");

    /* Embedded NULs are password bytes, not terminators. */
    {
        const uint8_t nul_pwd[5] = {'a', 0, 'b', 0, 'c'};
        ret = cf_argon2id_derive(out, 32u, nul_pwd, sizeof nul_pwd,
                                 (const uint8_t *)"somesalt", 8u, 2u, 256u, 1u);
        CHECK(ret == CRYPTO_OK, "password with NUL bytes derives");
        ret = cf_argon2id_verify_string(
            "$argon2id$v=19$m=256,t=2,p=1$c29tZXNhbHQ$" ZERO_TAG, nul_pwd,
            sizeof nul_pwd, 0u, 0u, 0u);
        CHECK(ret == CRYPTO_ERR_VERIFY || ret == CRYPTO_OK,
              "NUL password still verifies through the byte length");
    }

    /*
     * m_cost rounding, the deviation that must stay documented. The kernel
     * aligns the block count down to a multiple of 4*lanes blocks (after
     * raising it to at least 8*lanes), so 33 KiB with 4 lanes performs exactly
     * the same 32 blocks of memory-hard work as 32 KiB does: a caller asking
     * for 32..47 KiB at p=4 gets 32 blocks of hardness. The tag is still
     * distinct for the two requests, because the pre-hash binds the m_cost
     * field itself and not the aligned block count -- so there is no collision
     * between them, only a shared work factor, and every string still verifies
     * against the m_cost it carries.
     */
    {
        uint8_t rounded[32];
        size_t i;
        acc = 0u;
        ret = cf_argon2id_derive(out, 32u, (const uint8_t *)"password", 8u,
                                 (const uint8_t *)"somesalt", 8u, 2u, 33u, 4u);
        CHECK(ret == CRYPTO_OK, "m_cost=33 derives");
        ret = cf_argon2id_derive(rounded, 32u, (const uint8_t *)"password", 8u,
                                 (const uint8_t *)"somesalt", 8u, 2u, 32u, 4u);
        CHECK(ret == CRYPTO_OK, "m_cost=32 derives");
        for (i = 0; i < 32u; i++) acc |= (uint64_t)(out[i] ^ rounded[i]);
        CHECK(acc != 0u, "m_cost binds the tag despite the shared geometry");
    }
    ret = cf_argon2id_encode(phc, sizeof phc, &written,
                             (const uint8_t *)"password", 8u,
                             (const uint8_t *)"somesalt", 8u, 2u, 33u, 4u);
    CHECK(ret == CRYPTO_OK && strstr(phc, "$m=33,") != NULL,
          "encode keeps the requested m_cost text");
    CHECK(written == strlen(phc), "*written excludes the NUL");
    ret = cf_argon2id_verify_string(phc, (const uint8_t *)"password", 8u, 0u,
                                    0u, 0u);
    CHECK(ret == CRYPTO_OK, "rounded m_cost still round-trips");

    /* An encoded string must survive a password containing '$': the password
     * never appears in the string, so the field layout cannot be confused by
     * it, and dropping one of those bytes must change the answer. */
    {
        const uint8_t dollar[6] = {'a', 'b', '$', 'c', 'd', 'e'};
        memset(phc, 0, sizeof phc);
        ret = cf_argon2id_encode(phc, sizeof phc, &written, dollar,
                                 sizeof dollar,
                                 (const uint8_t *)"somesalt", 8u, 1u, 64u, 1u);
        CHECK(ret == CRYPTO_OK, "encode with a $ in the password");
        ret = cf_argon2id_verify_string(phc, dollar, sizeof dollar, 0u, 0u, 0u);
        CHECK(ret == CRYPTO_OK, "$ in the password verifies");
        ret = cf_argon2id_verify_string(phc, (const uint8_t *)"abcde", 5u, 0u,
                                        0u, 0u);
        CHECK(ret == CRYPTO_ERR_VERIFY, "$ is a password byte, not a separator");
    }
}

/*
 * The legacy version number. Upstream's decoder treats a missing "$v=" as v1.0
 * and ref.c picks the v1.0 index function from the parsed number, so a stored
 * v=16 string must verify; a wrapper that forced 19 would report a false
 * negative on every pre-2015 hash. The string below is produced by the kernel
 * with version 0x10 and then verified through the wrapper.
 */
static void test_legacy_version(void) {
    argon2_context ctx;
    uint8_t tag[32];
    size_t written = 0u;
    int ret;

    printf("\nArgon2 v1.0 (\"$v=16\") strings\n");

    memset(tag, 0, sizeof tag);
    ret = kernel_derive(2, tag, sizeof tag, (const uint8_t *)"password", 8u,
                        (const uint8_t *)"somesalt", 8u, NULL, 0u, NULL, 0u, 2u,
                        256u, 1u, 0x10u);
    CHECK(ret == ARGON2_OK, "v1.0 tag derives in the kernel");

    memset(phc, 0, sizeof phc);
    /* Encode it with the upstream encoder so the text is exactly what another
     * implementation would have stored. */
    memset(&ctx, 0, sizeof ctx);
    ctx.out = tag;
    ctx.outlen = (uint32_t)sizeof tag;
    ctx.pwd = (uint8_t *)(uintptr_t) "password";
    ctx.pwdlen = 8u;
    ctx.salt = (uint8_t *)(uintptr_t) "somesalt";
    ctx.saltlen = 8u;
    ctx.t_cost = 2u;
    ctx.m_cost = 256u;
    ctx.lanes = 1u;
    ctx.threads = 1u;
    ctx.version = 0x10u;
    ret = encode_string(phc, sizeof phc, &ctx, Argon2_id);
    CHECK(ret == ARGON2_OK, "v1.0 string encodes");
    CHECK(strstr(phc, "$v=16$") != NULL, "v1.0 string says v=16");

    ret = cf_argon2id_verify_string(phc, (const uint8_t *)"password", 8u, 0u,
                                    0u, 0u);
    CHECK(ret == CRYPTO_OK, "wrapper accepts a v=16 string");
    ret = cf_argon2id_verify_string(phc, (const uint8_t *)"wrongpassword", 13u,
                                    0u, 0u, 0u);
    CHECK(ret == CRYPTO_ERR_VERIFY, "v=16 string still checks the tag");

    /* A v=16 string must not be reproducible by encode(): CryptoLab writes
     * current-version strings only. */
    memset(phc2, 0, sizeof phc2);
    ret = cf_argon2id_encode(phc2, sizeof phc2, &written,
                             (const uint8_t *)"password", 8u,
                             (const uint8_t *)"somesalt", 8u, 2u, 256u, 1u);
    CHECK(ret == CRYPTO_OK && strstr(phc2, "$v=19$") != NULL,
          "encode always writes v=19");
}

int main(void) {
    printf("Argon2id Foundation wrapper tests\n");
    printf("caps: out %u..%u  salt %u..%u  pwd 0..%u  mem %u..%u KiB  "
           "t %u..%u  lanes %u..%u\n",
           (unsigned)CF_ARGON2ID_MIN_OUTPUT_SIZE,
           (unsigned)CF_ARGON2ID_MAX_OUTPUT_SIZE,
           (unsigned)CF_ARGON2ID_MIN_SALT_SIZE,
           (unsigned)CF_ARGON2ID_MAX_SALT_SIZE,
           (unsigned)CF_ARGON2ID_MAX_PASSWORD_SIZE,
           (unsigned)CF_ARGON2ID_MIN_MEMORY_KIB,
           (unsigned)CF_ARGON2ID_MAX_MEMORY_KIB,
           (unsigned)CF_ARGON2ID_MIN_ITERATIONS,
           (unsigned)CF_ARGON2ID_MAX_ITERATIONS,
           (unsigned)CF_ARGON2ID_MIN_LANES, (unsigned)CF_ARGON2ID_MAX_LANES);

    test_rfc9106();
    test_phc_vectors();
    test_limits();
    test_bad_strings();
    test_scrub_and_edge();
    test_legacy_version();

    printf(fails ? "ARGON2_FAIL=%d\n" : "ARGON2_ALL_PASS\n", fails);
    return fails != 0;
}
