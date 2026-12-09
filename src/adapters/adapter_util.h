/*
 * Shared inline helpers for the post-quantum adapters.
 *
 * Deliberately independent of the Foundation layer (src/foundation/common/)
 * so that Foundation never becomes a build dependency of the PQ kernels.
 */
#ifndef ADAPTER_UTIL_H
#define ADAPTER_UTIL_H

#include <stddef.h>
#include <stdint.h>

static inline int ad_spans_overlap(const uint8_t *a, size_t alen,
                                   const uint8_t *b, size_t blen) {
    uintptr_t x, y;
    if (a == NULL || b == NULL) return 0;
    if (alen == 0 || blen == 0) return 0;
    x = (uintptr_t)a;
    y = (uintptr_t)b;
    return x < y ? (y - x) < alen : (x - y) < blen;
}

static inline void ad_zero_all(uint8_t *p, size_t n) {
    volatile uint8_t *v = (volatile uint8_t *)p;
    size_t i;
    for (i = 0; i < n; i++) v[i] = 0;
}

#endif /* ADAPTER_UTIL_H */
