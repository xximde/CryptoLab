/*
 * Foundation internal utilities -- implementation (own code, allocation-free,
 * no global state).
 */
#include <stdint.h>

#include "cf_util.h"

void cf_scrub(void *p, size_t n) {
    volatile uint8_t *v = (volatile uint8_t *)p;
    size_t i;
    if (v == NULL) return;
    for (i = 0; i < n; i++) v[i] = 0;
}

uint32_t cf_ct_eq(const uint8_t *a, const uint8_t *b, size_t n) {
    uint8_t diff = 0;
    size_t i;
    if (a == NULL || b == NULL) return 0;
    for (i = 0; i < n; i++) diff = (uint8_t)(diff | (uint8_t)(a[i] ^ b[i]));
    /* (diff - 1) >> 31 of the zero-extended value is 1 exactly when diff is 0,
     * without branching on the accumulated secret difference. */
    return (uint32_t)((((uint32_t)diff) - 1u) >> 31);
}

void cf_ct_cpy(uint8_t *dst, const uint8_t *src, size_t n, uint8_t mask) {
    size_t i;
    uint8_t keep = (uint8_t)~mask;
    if (dst == NULL || src == NULL) return;
    for (i = 0; i < n; i++)
        dst[i] = (uint8_t)((dst[i] & keep) | (src[i] & mask));
}

/*
 * Byte composition is done arithmetically rather than with a memcpy into an
 * integer: memcpy would make the result depend on the host byte order, and the
 * Foundation layer has to produce identical digests on a big-endian target.
 * Reading the bytes individually is both alignment-safe and endianness-safe,
 * which is the pattern the imported reference code is held to as well.
 */
uint16_t cf_load16_le(const uint8_t *p) {
    return (uint16_t)((uint16_t)p[0] | (uint16_t)((uint16_t)p[1] << 8));
}

uint32_t cf_load32_le(const uint8_t *p) {
    return ((uint32_t)p[0]) | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

uint64_t cf_load64_le(const uint8_t *p) {
    return ((uint64_t)cf_load32_le(p)) | ((uint64_t)cf_load32_le(p + 4) << 32);
}

uint16_t cf_load16_be(const uint8_t *p) {
    return (uint16_t)((uint16_t)((uint16_t)p[0] << 8) | (uint16_t)p[1]);
}

uint32_t cf_load32_be(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | ((uint32_t)p[3]);
}

uint64_t cf_load64_be(const uint8_t *p) {
    return ((uint64_t)cf_load32_be(p) << 32) | (uint64_t)cf_load32_be(p + 4);
}

void cf_store16_le(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

void cf_store32_le(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

void cf_store64_le(uint8_t *p, uint64_t v) {
    cf_store32_le(p, (uint32_t)v);
    cf_store32_le(p + 4, (uint32_t)(v >> 32));
}

void cf_store16_be(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)v;
}

void cf_store32_be(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

void cf_store64_be(uint8_t *p, uint64_t v) {
    cf_store32_be(p, (uint32_t)(v >> 32));
    cf_store32_be(p + 4, (uint32_t)v);
}

int cf_add_overflow_u64(uint64_t a, uint64_t b, uint64_t *out) {
    if (a > UINT64_MAX - b) return 1;
    if (out != NULL) *out = a + b;
    return 0;
}

int cf_mul_overflow_u64(uint64_t a, uint64_t b, uint64_t *out) {
    if (a != 0 && b > UINT64_MAX / a) return 1;
    if (out != NULL) *out = a * b;
    return 0;
}

int cf_size_to_u32(size_t v, uint32_t *out) {
    if (v > (size_t)UINT32_MAX) return 1;
    if (out != NULL) *out = (uint32_t)v;
    return 0;
}

int cf_spans_overlap(const void *a, size_t alen, const void *b, size_t blen) {
    uintptr_t x, y;
    if (a == NULL || b == NULL) return 0;
    if (alen == 0 || blen == 0) return 0;
    x = (uintptr_t)a;
    y = (uintptr_t)b;
    return x < y ? (y - x) < alen : (x - y) < blen;
}

int cf_check_input(const void *in, size_t len) {
    if (len == 0) return 0;
    return in != NULL ? 0 : -1;
}

int cf_check_bounds(size_t len, size_t min_len, size_t max_len) {
    if (len < min_len || len > max_len) return -1;
    return 0;
}
