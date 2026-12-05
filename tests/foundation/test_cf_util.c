/*
 * Foundation common utilities: unit tests for the primitives every wrapper
 * relies on (constant-time compare/select, endian-safe load/store, checked
 * arithmetic, size conversion, overlap and bounds validation).
 *
 * Own-code tests: they run in every configuration and allocate nothing.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "cf_util.h"

static int fails;

/*
 * CHECK evaluates COND exactly once: the conditions carry side effects (an
 * RNG call consumes an injected fault), so a twice-expanded COND is wrong.
 */
#define CHECK(cond, tag) \
    do {\
        int check_ok_ = !!(cond);\
        printf("%s %s\n", check_ok_ ? "PASS" : "FAIL", tag);\
        if (!check_ok_) fails++;\
    } while (0)

static void test_ct_eq(void) {
    uint8_t a[33], b[33];
    size_t i;
    int ok = 1;
    for (i = 0; i < sizeof a; i++) { a[i] = (uint8_t)i; b[i] = (uint8_t)i; }
    CHECK(cf_ct_eq(a, b, sizeof a) == 1u, "ct_eq identical");
    CHECK(cf_ct_eq(a, a, 0) == 1u, "ct_eq zero length equal");
    for (i = 0; i < sizeof a; i++) {
        b[i] = (uint8_t)(b[i] ^ 0x80u);
        if (cf_ct_eq(a, b, sizeof a) != 0u) ok = 0;
        if (i > 0 && cf_ct_eq(a, b, i) != 1u) ok = 0;
        b[i] = (uint8_t)(b[i] ^ 0x80u);
    }
    CHECK(ok, "ct_eq finds every single-byte difference and no prefix one");
    CHECK(cf_ct_eq(NULL, b, 4) == 0u, "ct_eq NULL rejected");
}

static void test_ct_cpy(void) {
    uint8_t dst[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    const uint8_t src[8] = {9, 10, 11, 12, 13, 14, 15, 16};
    cf_ct_cpy(dst, src, sizeof dst, 0x00);
    CHECK(dst[0] == 1 && dst[7] == 8, "ct_cpy mask 0 keeps destination");
    cf_ct_cpy(dst, src, sizeof dst, 0xff);
    CHECK(memcmp(dst, src, sizeof dst) == 0, "ct_cpy mask ff copies source");
    cf_ct_cpy(dst, src, 0, 0xff);
    CHECK(memcmp(dst, src, sizeof dst) == 0, "ct_cpy zero length is a no-op");
}

static void test_load_store(void) {
    uint8_t le[8], be[8];
    uint64_t v = 0x0123456789abcdefULL;
    cf_store64_le(le, v);
    cf_store64_be(be, v);
    CHECK(le[0] == 0xef && le[7] == 0x01, "store64_le byte order");
    CHECK(be[0] == 0x01 && be[7] == 0xef, "store64_be byte order");
    CHECK(cf_load64_le(le) == v, "load64_le round trip");
    CHECK(cf_load64_be(be) == v, "load64_be round trip");
    CHECK(cf_load32_le(le) == 0x89abcdefu, "load32_le low half");
    CHECK(cf_load32_be(be) == 0x01234567u, "load32_be high half");
    CHECK(cf_load16_le(le) == 0xcdefu, "load16_le low half");
    CHECK(cf_load16_be(be) == 0x0123u, "load16_be high half");
    cf_store32_le(le, 0xdeadbeefu);
    CHECK(cf_load32_le(le) == 0xdeadbeefu, "store32_le/load32_le round trip");
    cf_store32_be(be, 0xdeadbeefu);
    CHECK(be[0] == 0xde && be[3] == 0xef, "store32_be byte order");
    cf_store16_le(le, 0x1234u);
    CHECK(le[0] == 0x34 && le[1] == 0x12, "store16_le byte order");
    cf_store16_be(be, 0x1234u);
    CHECK(be[0] == 0x12 && be[1] == 0x34, "store16_be byte order");
}

static void test_arith(void) {
    uint64_t out = 0;
    CHECK(cf_add_overflow_u64(5, 7, &out) == 0 && out == 12, "add no overflow");
    CHECK(cf_add_overflow_u64(UINT64_MAX, 1, &out) == 1, "add overflow caught");
    CHECK(out == 12, "add overflow leaves output untouched");
    CHECK(cf_mul_overflow_u64(0x100000000ULL, 0x100000000ULL, &out) == 1,
          "mul overflow caught");
    CHECK(cf_mul_overflow_u64(0, UINT64_MAX, &out) == 0 && out == 0,
          "mul by zero never overflows");
    CHECK(cf_mul_overflow_u64(1000, 1000, &out) == 0 && out == 1000000,
          "mul no overflow");
}

static void test_sizes(void) {
    uint32_t u32 = 7;
    CHECK(cf_size_to_u32(4096, &u32) == 0 && u32 == 4096, "size fits u32");
    CHECK(cf_size_to_u32((size_t)UINT32_MAX + (size_t)1, &u32) == 1,
          "size above u32 rejected");
}

static void test_overlap(void) {
    uint8_t buf[64] = {0};
    CHECK(cf_spans_overlap(buf, 16, buf + 8, 16) == 1, "partial overlap found");
    CHECK(cf_spans_overlap(buf, 16, buf, 16) == 1, "identical span overlaps");
    CHECK(cf_spans_overlap(buf, 16, buf + 16, 16) == 0, "adjacent spans clean");
    CHECK(cf_spans_overlap(buf + 16, 16, buf, 16) == 0, "adjacent reversed");
    CHECK(cf_spans_overlap(buf, 16, buf + 32, 16) == 0, "disjoint spans clean");
    CHECK(cf_spans_overlap(buf, 0, buf, 16) == 0, "zero length never overlaps");
    CHECK(cf_spans_overlap(NULL, 8, buf, 8) == 0, "NULL span never overlaps");
}

static void test_bounds(void) {
    uint8_t data[4] = {1, 2, 3, 4};
    CHECK(cf_check_input(data, 4) == 0, "input accepted");
    CHECK(cf_check_input(NULL, 0) == 0, "NULL input with zero length accepted");
    CHECK(cf_check_input(NULL, 1) == -1, "NULL input with length rejected");
    CHECK(cf_check_bounds(32, 16, 64) == 0, "length inside range");
    CHECK(cf_check_bounds(15, 16, 64) == -1, "length below range");
    CHECK(cf_check_bounds(65, 16, 64) == -1, "length above range");
}

int main(void) {
    test_ct_eq();
    test_ct_cpy();
    test_load_store();
    test_arith();
    test_sizes();
    test_overlap();
    test_bounds();
    printf(fails ? "CF_UTIL_FAIL=%d\n" : "CF_UTIL_ALL_PASS\n", fails);
    return fails != 0;
}
