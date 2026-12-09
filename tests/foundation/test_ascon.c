/*
 * Foundation wrapper tests: Ascon-AEAD128 (NIST SP 800-232), combined form.
 *
 * What is under test is src/foundation/wrappers/ascon/cf_ascon.c -- the
 * validation layer -- and, through it, the imported reference kernel. The
 * wrapper allocates nothing and keeps no state, so the whole suite runs on
 * static buffers.
 *
 * Expectation sources, kept deliberately separate so nothing is checked
 * against itself:
 *   1. kat_ascon_aead128.h -- the 1089 vectors of the upstream KAT file
 *      LWC_AEAD_KAT_128_128.txt (crypto_aead/asconaead128/, same pinned
 *      revision as the imported code), i.e. independent third-party answers.
 *   2. the vector pattern rule of the NIST generator tests/genkat_aead.c:
 *      key[i] = 0x00+i, nonce[i] = 0x10+i, pt[i] = 0x20+i, ad[i] = 0x30+i.
 *      One 64-byte table holds all four spans, so the round-trip checks never
 *      copy a secret-dependent buffer.
 *   3. long / boundary messages that the 0..32-byte KAT file cannot reach:
 *      their expected values were derived in the scratch directory by compiling
 *      the same oracle against eleven independent upstream variants (ref,
 *      opt64, opt64_lowsize, opt32, opt32_lowsize, bi32, bi32_lowsize,
 *      bi32_lowreg, opt8, opt8_lowsize, bi8) and requiring byte-identical
 *      output from all of them. They are cross-variant corroboration, not
 *      an independent published vector set.
 *
 * Local suite only: it runs on the host that built it. It is not a
 * differential test against another implementation and it is not a constant
 * time audit.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "crypto.h"
#include "cf_ascon.h"
#include "kat_ascon_aead128.h"

static int fails;
static int checks;

#define CHECK(cond, tag)                                  \
    do {                                                  \
        checks++;                                         \
        if (!(cond)) { fails++; printf("FAIL %s\n", tag); } \
    } while (0)

/* Report one line per section, keeping 1089-vector loops off the console. */
#define SECTION(name) printf("SECTION %s\n", name)

/* The generator pattern: key = pat+0, nonce = pat+16, pt = pat+32, ad = pat+48.
 * 128 bytes so that the widest span used below (ad, up to 33 bytes from offset
 * 0x30) stays inside the table; pat[i] = i keeps every documented rule intact
 * for i < 224, far beyond anything this suite reads. */
static uint8_t pat[128];

/* Working buffers: the longest test message is 4096 bytes plus a tag. */
#define BIG 4096u
#define BIGBUF (BIG + 64u)
static uint8_t bigout[BIGBUF];
static uint8_t bigback[BIGBUF];
static uint8_t bigpt[BIGBUF];
static uint8_t bigad[BIGBUF];
static uint8_t outbuf[KAT_ASCON_AEAD128_MAX_IN + CF_ASCON_AEAD128_TAG_SIZE];
static uint8_t decbuf[KAT_ASCON_AEAD128_MAX_IN + CF_ASCON_AEAD128_TAG_SIZE];

static const uint8_t *const kKey = pat + KAT_ASCON_AEAD128_KEY_OFF;
static const uint8_t *const kNonce = pat + KAT_ASCON_AEAD128_NONCE_OFF;
static const uint8_t *const kPt = pat + KAT_ASCON_AEAD128_PT_OFF;
static const uint8_t *const kAd = pat + KAT_ASCON_AEAD128_AD_OFF;

static void fill_pattern(void) {
    size_t i;
    for (i = 0; i < sizeof pat; i++) pat[i] = (uint8_t)i;
}

/* One byte of a KAT ct row at byte offset n, or -1 on a bad hex digit.
 * Rows are ct||tag in hex, zero padded past ptlen+16. */
static int kat_byte(const char *row, size_t n) {
    uint8_t hi, lo;
    if (row[2 * n] >= '0' && row[2 * n] <= '9') hi = (uint8_t)(row[2 * n] - '0');
    else if (row[2 * n] >= 'A' && row[2 * n] <= 'F') hi = (uint8_t)(row[2 * n] - 'A' + 10);
    else return -1;
    if (row[2 * n + 1] >= '0' && row[2 * n + 1] <= '9') lo = (uint8_t)(row[2 * n + 1] - '0');
    else if (row[2 * n + 1] >= 'A' && row[2 * n + 1] <= 'F') lo = (uint8_t)(row[2 * n + 1] - 'A' + 10);
    else return -1;
    return (int)(((size_t)hi << 4u) | (size_t)lo);
}

static void hex_upper(char *dst, const uint8_t *src, size_t n) {
    static const char digits[] = "0123456789ABCDEF";
    size_t i;
    for (i = 0; i < n; i++) {
        dst[2 * i] = digits[src[i] >> 4u];
        dst[2 * i + 1] = digits[src[i] & 0x0Fu];
    }
    dst[2 * n] = '\0';
}

static int is_zero(const uint8_t *p, size_t n) {
    size_t i;
    for (i = 0; i < n; i++) if (p[i] != 0u) return 0;
    return 1;
}

/* true when the whole span still holds the fill byte: nothing was written */
static int is_full(const uint8_t *p, size_t n, uint8_t byte) {
    size_t i;
    for (i = 0; i < n; i++) if (p[i] != byte) return 0;
    return 1;
}

/*
 * ---------------------------------------------------------------------------
 * 1. Known answers: every vector of the upstream KAT file, combined form.
 * ---------------------------------------------------------------------------
 */
static void test_kat(void) {
    size_t i;
    int enc_bad = 0, dec_bad = 0, inplace_bad = 0, verify_bad = 0, tag_bad = 0;
    size_t written = 0;

    SECTION("kat");
    for (i = 0; i < KAT_ASCON_AEAD128_COUNT; i++) {
        size_t ptlen = kat_ascon_ptlen[i], adlen = kat_ascon_adlen[i];
        size_t total = ptlen + CF_ASCON_AEAD128_TAG_SIZE;
        uint8_t exp_ct[KAT_ASCON_AEAD128_MAX_IN + CF_ASCON_AEAD128_TAG_SIZE];
        int rc;
        size_t j;

        if (total > sizeof outbuf) { tag_bad++; continue; }
        for (j = 0; j < total; j++) {
            int v = kat_byte(kat_ascon_ct[i], j);
            if (v < 0) { tag_bad++; break; }
            exp_ct[j] = (uint8_t)v;
        }
        if (j != total) continue;

        /* encrypt must reproduce ct||tag exactly */
        memset(outbuf, 0xA5, sizeof outbuf);
        rc = cf_ascon_aead128_encrypt_combined(outbuf, sizeof outbuf, &written,
                                               kPt, ptlen, kNonce,
                                               CF_ASCON_AEAD128_NONCE_SIZE,
                                               kAd, adlen, kKey,
                                               CF_ASCON_AEAD128_KEY_SIZE);
        if (rc != CRYPTO_OK || written != total ||
            memcmp(outbuf, exp_ct, total) != 0) {
            enc_bad++;
            continue;
        }

        /* decrypt must return the pattern plaintext, nothing more */
        memset(decbuf, 0x5A, sizeof decbuf);
        rc = cf_ascon_aead128_decrypt_combined(decbuf, ptlen, &written, outbuf,
                                               total, kNonce,
                                               CF_ASCON_AEAD128_NONCE_SIZE,
                                               kAd, adlen, kKey,
                                               CF_ASCON_AEAD128_KEY_SIZE);
        if (rc != CRYPTO_OK || written != ptlen ||
            memcmp(decbuf, kPt, ptlen) != 0) {
            dec_bad++;
            continue;
        }

        /* in-place decrypt: out == ct is the documented aliasing case */
        memcpy(bigback, outbuf, total);
        rc = cf_ascon_aead128_decrypt_combined(bigback, ptlen, &written, bigback,
                                               total, kNonce,
                                               CF_ASCON_AEAD128_NONCE_SIZE,
                                               kAd, adlen, kKey,
                                               CF_ASCON_AEAD128_KEY_SIZE);
        if (rc != CRYPTO_OK || written != ptlen ||
            memcmp(bigback, kPt, ptlen) != 0) {
            inplace_bad++;
            continue;
        }

        /* flipping the last tag byte must fail and leave no plaintext behind */
        bigback[total - 1] ^= 0x01u;
        rc = cf_ascon_aead128_decrypt_combined(decbuf, sizeof decbuf, &written,
                                               bigback, total, kNonce,
                                               CF_ASCON_AEAD128_NONCE_SIZE,
                                               kAd, adlen, kKey,
                                               CF_ASCON_AEAD128_KEY_SIZE);
        if (rc != CRYPTO_ERR_VERIFY || written != 0 ||
            !is_zero(decbuf, ptlen)) {
            verify_bad++;
        }
    }
    CHECK(tag_bad == 0, "kat vector shape fits the buffers");
    CHECK(enc_bad == 0, "kat encrypt matches the upstream KAT file");
    CHECK(dec_bad == 0, "kat decrypt recovers the plaintext");
    CHECK(inplace_bad == 0, "kat in-place decrypt");
    CHECK(verify_bad == 0, "kat tampered tag rejected with scrubbed output");
    printf("INFO kat vectors covered: %d, ptlen 0..%d, adlen 0..%d\n",
           KAT_ASCON_AEAD128_COUNT, KAT_ASCON_AEAD128_MAX_IN,
           KAT_ASCON_AEAD128_MAX_IN);
}

/*
 * ---------------------------------------------------------------------------
 * 2. Argument validation: sizes, NULL spans, capacities, overflow.
 * ---------------------------------------------------------------------------
 */
static void test_args(void) {
    uint8_t out[64];
    size_t written = 0xDEAD;
    int rc;

    SECTION("args");

    /* exact sizes only: no variable key, nonce or tag length */
    rc = cf_ascon_aead128_encrypt_combined(out, sizeof out, &written, kPt, 8,
                                           kNonce, 15, kAd, 0, kKey, 16);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "encrypt short nonce rejected");
    rc = cf_ascon_aead128_encrypt_combined(out, sizeof out, &written, kPt, 8,
                                           kNonce, 17, kAd, 0, kKey, 16);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "encrypt long nonce rejected");
    rc = cf_ascon_aead128_encrypt_combined(out, sizeof out, &written, kPt, 8,
                                           kNonce, 16, kAd, 0, kKey, 15);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "encrypt short key rejected");
    rc = cf_ascon_aead128_encrypt_combined(out, sizeof out, &written, kPt, 8,
                                           kNonce, 16, kAd, 0, kKey, 32);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "encrypt long key rejected");
    CHECK(written == 0, "failed call writes nothing");

    rc = cf_ascon_aead128_decrypt_combined(out, sizeof out, &written, out, 24,
                                           kNonce, 15, kAd, 0, kKey, 16);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "decrypt short nonce rejected");
    rc = cf_ascon_aead128_decrypt_combined(out, sizeof out, &written, out, 24,
                                           kNonce, 16, kAd, 0, kKey, 17);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "decrypt bad key length rejected");

    /* mandatory vs optional pointers */
    rc = cf_ascon_aead128_encrypt_combined(NULL, sizeof out, &written, kPt, 8,
                                           kNonce, 16, kAd, 0, kKey, 16);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "encrypt NULL output rejected");
    rc = cf_ascon_aead128_encrypt_combined(out, sizeof out, &written, kPt, 8,
                                           NULL, 16, kAd, 0, kKey, 16);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "encrypt NULL nonce rejected");
    rc = cf_ascon_aead128_encrypt_combined(out, sizeof out, &written, kPt, 8,
                                           kNonce, 16, kAd, 0, NULL, 16);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "encrypt NULL key rejected");
    rc = cf_ascon_aead128_encrypt_combined(out, sizeof out, &written, NULL, 8,
                                           kNonce, 16, kAd, 0, kKey, 16);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "encrypt NULL plaintext with length rejected");
    rc = cf_ascon_aead128_encrypt_combined(out, sizeof out, &written, kPt, 8,
                                           kNonce, 16, NULL, 4, kKey, 16);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "encrypt NULL ad with length rejected");
    rc = cf_ascon_aead128_decrypt_combined(out, sizeof out, &written, NULL, 24,
                                           kNonce, 16, kAd, 0, kKey, 16);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "decrypt NULL ciphertext rejected");

    /* NULL is legal when the span is empty */
    memset(out, 0, sizeof out);
    rc = cf_ascon_aead128_encrypt_combined(out, sizeof out, &written, NULL, 0,
                                           kNonce, 16, NULL, 0, kKey, 16);
    CHECK(rc == CRYPTO_OK && written == CF_ASCON_AEAD128_TAG_SIZE,
          "encrypt accepts NULL pt and ad at zero length");
    rc = cf_ascon_aead128_decrypt_combined(out, sizeof out, &written, out, 16,
                                           kNonce, 16, NULL, 0, kKey, 16);
    CHECK(rc == CRYPTO_OK && written == 0, "empty-message round trip");

    /* a combined buffer smaller than a tag is a structural error, not a
     * verification result */
    rc = cf_ascon_aead128_decrypt_combined(out, sizeof out, &written, out, 15,
                                           kNonce, 16, kAd, 0, kKey, 16);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "decrypt 15-byte combined input rejected");
    rc = cf_ascon_aead128_decrypt_combined(out, sizeof out, &written, out, 0,
                                           kNonce, 16, kAd, 0, kKey, 16);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "decrypt empty input rejected");

    /* output capacity */
    memset(out, 0x3C, sizeof out);
    written = 0xDEAD;
    rc = cf_ascon_aead128_encrypt_combined(out, 8 + CF_ASCON_AEAD128_TAG_SIZE - 1,
                                           &written, kPt, 8, kNonce, 16, kAd, 0,
                                           kKey, 16);
    CHECK(rc == CRYPTO_ERR_OUTPUT_TOO_SMALL && written == 0 &&
          is_full(out, sizeof out, 0x3Cu),
          "encrypt too small reports capacity error and writes nothing");
    rc = cf_ascon_aead128_encrypt_combined(out, 0, &written, kPt, 8, kNonce, 16,
                                           kAd, 0, kKey, 16);
    CHECK(rc == CRYPTO_ERR_OUTPUT_TOO_SMALL, "encrypt zero capacity rejected");
    rc = cf_ascon_aead128_decrypt_combined(out, 8 - 1, &written, out, 24, kNonce,
                                           16, kAd, 0, kKey, 16);
    CHECK(rc == CRYPTO_ERR_OUTPUT_TOO_SMALL, "decrypt too small rejected");

    /* length arithmetic: pt_len + tag must not wrap into a valid request.
     * written is NULL here because SIZE_MAX makes the input span overlap the
     * counter's own address, which the alias guard catches before the overflow
     * check (correct per contract: the pointer is left untouched). Passing NULL
     * isolates the pure overflow arithmetic. */
    rc = cf_ascon_aead128_encrypt_combined(out, sizeof out, NULL, kPt,
                                           SIZE_MAX, kNonce, 16, kAd, 0, kKey, 16);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG,
          "encrypt length overflow rejected");

    /* counter alias: a span that overlaps written must refuse without
     * zeroing the caller's counter (the contract promises the pointer is left
     * untouched for an aliased counter). */
    written = 0xDEAD;
    rc = cf_ascon_aead128_encrypt_combined(out, sizeof out, &written, kPt,
                                           SIZE_MAX, kNonce, 16, kAd, 0, kKey, 16);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG && written == 0xDEAD,
          "encrypt counter alias preserved");
}

/*
 * ---------------------------------------------------------------------------
 * 3. Overlap contract: in-place is allowed, everything else that could make
 *    the kernel read bytes it already overwrote is refused.
 * ---------------------------------------------------------------------------
 */
static void test_overlap(void) {
    uint8_t buf[128];
    uint8_t ref[128];
    size_t written = 0, clen = 0;
    int rc;

    SECTION("overlap");
    memset(buf, 0x77, sizeof buf);
    memset(ref, 0, sizeof ref);

    /* clean out-of-place reference for the same message */
    rc = cf_ascon_aead128_encrypt_combined(ref, sizeof ref, &written, buf, 32,
                                           kNonce, 16, kAd, 8, kKey, 16);
    CHECK(rc == CRYPTO_OK && written == 48, "out-of-place baseline encrypt");
    clen = written;

    /* exact aliasing: the same pointer for in and out */
    written = 0;
    rc = cf_ascon_aead128_encrypt_combined(buf, sizeof buf, &written, buf, 32,
                                           kNonce, 16, kAd, 8, kKey, 16);
    CHECK(rc == CRYPTO_OK && memcmp(buf, ref, written) == 0,
          "encrypt in-place equals out-of-place");
    CHECK(written == 32 + CF_ASCON_AEAD128_TAG_SIZE && written == clen,
          "in-place length");

    /* in-place decrypt of the same buffer recovers what went in, i.e. the
     * 0x77 fill, not the generator pattern */
    rc = cf_ascon_aead128_decrypt_combined(buf, sizeof buf, &written, buf, clen,
                                           kNonce, 16, kAd, 8, kKey, 16);
    CHECK(rc == CRYPTO_OK && written == 32 && is_full(buf, 32, 0x77u),
          "decrypt in-place recovers plaintext");

    /* partial overlap in every input slot */
    rc = cf_ascon_aead128_encrypt_combined(buf + 16, 64, &written, buf, 32,
                                           kNonce, 16, kAd, 8, kKey, 16);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "encrypt partial pt overlap rejected");
    rc = cf_ascon_aead128_encrypt_combined(buf + 16, 64, &written, buf, 8,
                                           kNonce, 16, buf + 32, 8, kKey, 16);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "encrypt partial ad overlap rejected");
    rc = cf_ascon_aead128_encrypt_combined(buf, 64, &written, buf + 48, 8,
                                           buf, 16, buf + 24, 8, kKey, 16);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "encrypt nonce overlap rejected");
    rc = cf_ascon_aead128_encrypt_combined(buf, 64, &written, buf + 48, 8,
                                           kNonce, 16, kAd, 8, buf, 16);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "encrypt key overlap rejected");
    rc = cf_ascon_aead128_decrypt_combined(buf + 16, 64, &written, buf, 48,
                                           kNonce, 16, kAd, 8, kKey, 16);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "decrypt partial ct overlap rejected");
    rc = cf_ascon_aead128_decrypt_combined(buf, 64, &written, buf + 48, 48,
                                           kNonce, 16, buf, 8, kKey, 16);
    CHECK(rc == CRYPTO_ERR_INVALID_ARG, "decrypt partial ad overlap rejected");

    /* adjacent, non-overlapping spans are fine */
    rc = cf_ascon_aead128_encrypt_combined(buf + 64, 48, &written, buf, 32,
                                           kNonce, 16, buf + 32, 8, kKey, 16);
    CHECK(rc == CRYPTO_OK, "adjacent spans accepted");
}

/*
 * ---------------------------------------------------------------------------
 * 4. Authentication failure paths and the plaintext-hygiene guarantee.
 * ---------------------------------------------------------------------------
 */
static void test_verify(void) {
    uint8_t combined[128], plain[112];
    uint8_t wrong[16];
    const size_t ptlen = 40, adlen = 24, clen = 40 + 16;
    size_t written = 0, i, j;
    int rc, ok = 1;

    SECTION("verify");

    rc = cf_ascon_aead128_encrypt_combined(combined, sizeof combined, &written,
                                           kPt, ptlen, kNonce, 16, kAd, adlen,
                                           kKey, 16);
    CHECK(rc == CRYPTO_OK && written == clen, "verify setup encrypt");
    memcpy(wrong, kKey, 16);
    wrong[0] ^= 0x01u;

    /* every single tag byte must be covered by the comparison */
    for (i = 0; i < CF_ASCON_AEAD128_TAG_SIZE; i++) {
        combined[ptlen + i] ^= 0x80u;
        memset(plain, 0xC3, sizeof plain);
        rc = cf_ascon_aead128_decrypt_combined(plain, sizeof plain, &written,
                                               combined, clen, kNonce, 16, kAd,
                                               adlen, kKey, 16);
        if (rc != CRYPTO_ERR_VERIFY || written != 0 || !is_zero(plain, ptlen)) ok = 0;
        combined[ptlen + i] ^= 0x80u;
    }
    CHECK(ok, "every tag byte flip rejected and plaintext scrubbed");

    /* and every ciphertext byte position */
    ok = 1;
    for (i = 0; i < ptlen; i++) {
        combined[i] ^= 0x01u;
        memset(plain, 0xC3, sizeof plain);
        rc = cf_ascon_aead128_decrypt_combined(plain, sizeof plain, &written,
                                               combined, clen, kNonce, 16, kAd,
                                               adlen, kKey, 16);
        if (rc != CRYPTO_ERR_VERIFY || written != 0 || !is_zero(plain, ptlen)) ok = 0;
        combined[i] ^= 0x01u;
    }
    CHECK(ok, "every ciphertext byte flip rejected and plaintext scrubbed");

    memset(plain, 0xC3, sizeof plain);
    rc = cf_ascon_aead128_decrypt_combined(plain, sizeof plain, &written, combined,
                                           clen, kNonce, 16, kAd, adlen - 1, kKey, 16);
    CHECK(rc == CRYPTO_ERR_VERIFY && written == 0 && is_zero(plain, ptlen),
          "shortened ad rejected");
    rc = cf_ascon_aead128_decrypt_combined(plain, sizeof plain, &written, combined,
                                           clen, kNonce, 16, kAd, adlen + 1, kKey, 16);
    CHECK(rc == CRYPTO_ERR_VERIFY && is_zero(plain, ptlen), "extended ad rejected");
    rc = cf_ascon_aead128_decrypt_combined(plain, sizeof plain, &written, combined,
                                           clen, kNonce, 16, kAd, adlen, wrong, 16);
    CHECK(rc == CRYPTO_ERR_VERIFY && is_zero(plain, ptlen), "wrong key rejected");

    /* a truncated combined buffer still authenticates as a whole: dropping
     * trailing bytes changes the message, it is not a parse shortcut */
    ok = 1;
    for (j = 1; j < 8; j++) {
        memset(plain, 0xC3, sizeof plain);
        rc = cf_ascon_aead128_decrypt_combined(plain, sizeof plain, &written,
                                               combined, clen - j, kNonce, 16,
                                               kAd, adlen, kKey, 16);
        if (rc != CRYPTO_ERR_VERIFY || !is_zero(plain, ptlen - j)) ok = 0;
    }
    CHECK(ok, "truncated combined input rejected as a verification failure");

    /* an empty plaintext message is still authenticated */
    rc = cf_ascon_aead128_encrypt_combined(combined, sizeof combined, &written,
                                           kPt, 0, kNonce, 16, kAd, 0, kKey, 16);
    CHECK(rc == CRYPTO_OK && written == 16, "empty message produces a tag");
    combined[0] ^= 0x10u;
    rc = cf_ascon_aead128_decrypt_combined(plain, sizeof plain, &written, combined,
                                           16, kNonce, 16, NULL, 0, kKey, 16);
    CHECK(rc == CRYPTO_ERR_VERIFY && written == 0, "empty message tag checked");

    /* a successful decrypt must write exactly pt_len and stop there */
    rc = cf_ascon_aead128_encrypt_combined(combined, sizeof combined, &written,
                                           kPt, ptlen, kNonce, 16, kAd, adlen,
                                           kKey, 16);
    memset(plain, 0xC3, sizeof plain);
    rc = cf_ascon_aead128_decrypt_combined(plain, sizeof plain, &written, combined,
                                           clen, kNonce, 16, kAd, adlen, kKey, 16);
    CHECK(rc == CRYPTO_OK && written == ptlen && memcmp(plain, kPt, ptlen) == 0 &&
          plain[ptlen] == 0xC3u, "good tag decrypts and writes exactly pt_len");
}

/*
 * ---------------------------------------------------------------------------
 * 5. Long and boundary messages, cross-variant corroborated (see header).
 * ---------------------------------------------------------------------------
 */
static void test_long(void) {
    /* { ptlen, adlen, tag hex of ct||tag, FNV-1a-64 of ct||tag } */
    static const struct {
        size_t ptlen, adlen;
        const char *tag;
        uint64_t digest;
    } cases[] = {
        {33, 0, "E69EF74AE05D7C317D7CE6D7FE5E5CE9", 0x810675F4456A852Du},
        {48, 17, "543CAEC463F7A0096A02D64E56B7D1DA", 0xEEE73D31C99FD2A6u},
        {255, 48, "E4A8808C30F194DE4877320A16D8B2AD", 0x3E61DD07251A050Cu},
        {4096, 0, "3642D4D04E2E69173E5CAC571AB6062A", 0xFB88EEDCCD0BC327u},
        {0, 4096, "3A86FD582CF0E11FB0D79B89DAEBF5E9", 0x2327F9B54F51A936u},
        {4095, 2048, "E302E509D7A8C25591F9922975ABD9F8", 0x2A4C0784DDBD7E02u},
        {16, 16, "3ABFC0D209E8F4844C90814D13F32C59", 0xC46EEF5D008A3103u},
        {17, 33, "6CDA26F44F1C83FDA511E861861C1EF5", 0xF58179D21057213Du},
    };
    size_t i, j;
    int ok_tag = 1, ok_digest = 1, ok_roundtrip = 1;

    SECTION("long");
    /* the pat table only spans 128 bytes; extend the same rule by hand so the
     * multi-block cases follow key = 0x00+i / nonce = 0x10+i / pt = 0x20+i /
     * ad = 0x30+i exactly as the generator that made the KAT file does */
    for (j = 0; j < BIGBUF; j++) {
        bigpt[j] = (uint8_t)(0x20u + j);
        bigad[j] = (uint8_t)(0x30u + j);
    }

    for (i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        uint64_t h = 1469598103934665603ULL;
        char taghex[2 * CF_ASCON_AEAD128_TAG_SIZE + 1];
        size_t total = cases[i].ptlen + CF_ASCON_AEAD128_TAG_SIZE;
        size_t written = 0;
        int rc;
        const uint8_t *pt = cases[i].ptlen ? bigpt : NULL;
        const uint8_t *ad = cases[i].adlen ? bigad : NULL;

        rc = cf_ascon_aead128_encrypt_combined(bigout, sizeof bigout, &written, pt,
                                               cases[i].ptlen, kNonce, 16, ad,
                                               cases[i].adlen, kKey, 16);
        if (rc != CRYPTO_OK || written != total) { ok_tag = 0; continue; }

        hex_upper(taghex, bigout + cases[i].ptlen, CF_ASCON_AEAD128_TAG_SIZE);
        if (strcmp(taghex, cases[i].tag) != 0) ok_tag = 0;

        for (j = 0; j < total; j++) { h ^= bigout[j]; h *= 1099511628211ULL; }
        if (h != cases[i].digest) ok_digest = 0;

        rc = cf_ascon_aead128_decrypt_combined(bigback, sizeof bigback, &written,
                                               bigout, total, kNonce, 16, ad,
                                               cases[i].adlen, kKey, 16);
        if (rc != CRYPTO_OK || written != cases[i].ptlen ||
            (cases[i].ptlen != 0 && memcmp(bigback, bigpt, cases[i].ptlen) != 0)) {
            ok_roundtrip = 0;
        }
    }
    CHECK(ok_tag, "long-message tags match the cross-variant oracle");
    CHECK(ok_digest, "long-message ct||tag digests match");
    CHECK(ok_roundtrip, "long-message round trip");
    printf("INFO long cases: %u (4095/4096-byte messages, multi-block rate "
           "absorption)\n", (unsigned)(sizeof cases / sizeof cases[0]));
}

/*
 * ---------------------------------------------------------------------------
 * 6. Determinism: the same call twice, and ad/NULL equivalence.
 * ---------------------------------------------------------------------------
 */
static void test_determinism(void) {
    uint8_t a[96], b[96];
    size_t wa = 0, wb = 0;
    int rc;

    SECTION("determinism");
    rc = cf_ascon_aead128_encrypt_combined(a, sizeof a, &wa, kPt, 32, kNonce, 16,
                                           kAd, 32, kKey, 16);
    rc |= cf_ascon_aead128_encrypt_combined(b, sizeof b, &wb, kPt, 32, kNonce, 16,
                                            kAd, 32, kKey, 16);
    CHECK(rc == CRYPTO_OK && wa == wb && memcmp(a, b, wa) == 0,
          "repeated encrypt is byte-identical");

    memset(b, 0, sizeof b);
    rc = cf_ascon_aead128_encrypt_combined(b, sizeof b, &wb, kPt, 32, kNonce, 16,
                                           NULL, 0, kKey, 16);
    CHECK(rc == CRYPTO_OK && memcmp(a, b, 48) != 0,
          "empty ad differs from 32 bytes of ad");

    /* NULL vs a pointer to discarded bytes at ad_len == 0 */
    memset(b, 0xFF, sizeof b);
    rc = cf_ascon_aead128_encrypt_combined(b, sizeof b, &wb, kPt, 32, kNonce, 16,
                                           a, 0, kKey, 16);
    rc |= cf_ascon_aead128_encrypt_combined(a, sizeof a, &wa, kPt, 32, kNonce, 16,
                                            NULL, 0, kKey, 16);
    CHECK(rc == CRYPTO_OK && wa == wb && memcmp(a, b, wa) == 0,
          "zero-length ad contents are ignored");

    /* a different nonce must change the answer: rebuild the reference first,
     * the buffers above were reused */
    rc = cf_ascon_aead128_encrypt_combined(a, sizeof a, &wa, kPt, 32, kNonce, 16,
                                           kAd, 32, kKey, 16);
    memset(b, 0, sizeof b);
    rc |= cf_ascon_aead128_encrypt_combined(b, sizeof b, &wb, kPt, 32, kAd, 16,
                                            kAd, 32, kKey, 16);
    CHECK(rc == CRYPTO_OK && wa == wb && memcmp(a, b, wa) != 0,
          "nonce affects the output");
}

int main(void) {
    fill_pattern();
    test_kat();
    test_args();
    test_overlap();
    test_verify();
    test_long();
    test_determinism();
    printf("checks=%d fails=%d\n", checks, fails);
    printf(fails ? "TEST_ASCON_FAIL=%d\n" : "TEST_ASCON_OK\n", fails);
    return fails != 0;
}
