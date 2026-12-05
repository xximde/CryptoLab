/*
 * Foundation internal utilities (own code).
 *
 * CryptoLab's own layer must stay allocation-free, global-free and strict
 * C17, so the pieces every Foundation wrapper needs live here instead of
 * being re-implemented per algorithm. The post-quantum adapters keep their
 * own private helpers: Foundation must not become a dependency of the
 * existing PQ kernels, so the small overlap here is deliberate.
 */
#ifndef CF_UTIL_H
#define CF_UTIL_H

#include <stddef.h>
#include <stdint.h>

/*
 * Scrub n bytes of secret state to zero. Volatile byte stores: memset_s is
 * not available on this toolchain and the optimizer may elide plain memset.
 */
void cf_scrub(void *p, size_t n);

/*
 * Constant-time equality of two spans: 1 when all n bytes match, 0 otherwise.
 * Both spans are read over their whole length and the result is computed
 * without a data-dependent branch. n == 0 compares equal.
 */
uint32_t cf_ct_eq(const uint8_t *a, const uint8_t *b, size_t n);

/*
 * Conditional copy: dst[i] = mask ? src[i] : dst[i], branchless. mask must be
 * 0x00 or 0xff (as produced by cf_ct_eq-derived selectors).
 */
void cf_ct_cpy(uint8_t *dst, const uint8_t *src, size_t n, uint8_t mask);

/*
 * Byte-order-safe load/store. memcpy-based: no unaligned access and no
 * strict-aliasing violation, which is what keeps these headers clean under
 * -pedantic-errors on every platform. Output is little-endian unless the
 * name says be.
 */
uint16_t cf_load16_le(const uint8_t *p);
uint32_t cf_load32_le(const uint8_t *p);
uint64_t cf_load64_le(const uint8_t *p);
uint16_t cf_load16_be(const uint8_t *p);
uint32_t cf_load32_be(const uint8_t *p);
uint64_t cf_load64_be(const uint8_t *p);
void cf_store16_le(uint8_t *p, uint16_t v);
void cf_store32_le(uint8_t *p, uint32_t v);
void cf_store64_le(uint8_t *p, uint64_t v);
void cf_store16_be(uint8_t *p, uint16_t v);
void cf_store32_be(uint8_t *p, uint32_t v);
void cf_store64_be(uint8_t *p, uint64_t v);

/*
 * Checked arithmetic: 0 on success, 1 on overflow, *out is only written on
 * success.
 */
int cf_add_overflow_u64(uint64_t a, uint64_t b, uint64_t *out);
int cf_mul_overflow_u64(uint64_t a, uint64_t b, uint64_t *out);

/*
 * Size conversion without silent truncation: upstream APIs that take
 * uint32_t lengths must reject rather than wrap. Returns 0 on success.
 */
int cf_size_to_u32(size_t v, uint32_t *out);

/*
 * Span overlap test using integer addresses. Relational comparison of
 * pointers to unrelated objects is undefined (C17 6.5.8p5), so the addresses
 * are compared as uintptr_t, exactly as the PQ adapters do.
 */
int cf_spans_overlap(const void *a, size_t alen, const void *b, size_t blen);

/*
 * Argument validation helpers shared by the wrappers.
 *   cf_check_input  -- 0 when the input span is usable: either len == 0 (in
 *                      may then be NULL) or in != NULL.
 *   cf_check_bounds -- 0 when len is inside [min_len, max_len].
 * Both return -1 for a violation; the caller maps that to its public status.
 */
int cf_check_input(const void *in, size_t len);
int cf_check_bounds(size_t len, size_t min_len, size_t max_len);

#endif /* CF_UTIL_H */
