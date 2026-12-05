/*
 * cf_blake3_dispatch_portable.c -- own portable dispatch replacement for the
 * dropped upstream c/blake3_dispatch.c (Group D).
 *
 * Why a replacement and not the upstream file: c/blake3_dispatch.c performs
 * runtime CPUID detection (inline asm / __cpuid) and caches the result in
 * the mutable global g_cpu_features. That violates the no-mutable-globals
 * rule and decision D-8 (portable reference C only, no runtime CPU
 * dispatch), so the file is NOT imported. The pinned blake3.c still calls
 * five indirection points; they resolve here, unconditionally, to the
 * portable compression kernels from c/blake3_portable.c:
 *
 *   blake3_compress_in_place  -> blake3_compress_in_place_portable
 *   blake3_compress_xof       -> blake3_compress_xof_portable
 *   blake3_xof_many           -> loop of compress_xof (exactly the
 *                                portable fallback tail of upstream
 *                                dispatch.c, including the outblocks==0
 *                                early return)
 *   blake3_hash_many          -> blake3_hash_many_portable
 *   blake3_simd_degree        -> 1 (dispatch.c's portable answer, the value
 *                                returned when no SIMD path is compiled in)
 *
 * Additional belt-and-braces for the SIMD-free guarantee, supplied as
 * compile definitions on the blake3 targets: -DBLAKE3_NO_SSE2
 * -DBLAKE3_NO_SSE41 -DBLAKE3_NO_AVX2 -DBLAKE3_NO_AVX512 -DBLAKE3_USE_NEON=0
 * remove every SIMD declaration from blake3_impl.h, so no SIMD symbol is
 * even referenced. BLAKE3_USE_TBB is not defined: the threaded helper in
 * blake3.c compiles out and use_tbb is always false.
 *
 * This file lives in src/foundation/wrappers/ and is therefore classified
 * STRICT "own": allocation-free, global-free, warning-clean C17.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "cf_blake3_namespace.h"
#include "blake3.h"

/* Mirrors of the c/blake3_impl.h declarations for the portable kernels.
 * Written here (instead of including the header) so this translation unit
 * compiles under the strict own-code flags; the identifiers are renamed by
 * cf_blake3_namespace.h exactly as in the upstream translation units. */
void blake3_compress_in_place_portable(uint32_t cv[8],
                                       const uint8_t block[BLAKE3_BLOCK_LEN],
                                       uint8_t block_len, uint64_t counter,
                                       uint8_t flags);

void blake3_compress_xof_portable(const uint32_t cv[8],
                                  const uint8_t block[BLAKE3_BLOCK_LEN],
                                  uint8_t block_len, uint64_t counter,
                                  uint8_t flags, uint8_t out[64]);

void blake3_hash_many_portable(const uint8_t *const *inputs, size_t num_inputs,
                               size_t blocks, const uint32_t key[8],
                               uint64_t counter, bool increment_counter,
                               uint8_t flags, uint8_t flags_start,
                               uint8_t flags_end, uint8_t *out);

void blake3_compress_in_place(uint32_t cv[8],
                              const uint8_t block[BLAKE3_BLOCK_LEN],
                              uint8_t block_len, uint64_t counter,
                              uint8_t flags) {
    blake3_compress_in_place_portable(cv, block, block_len, counter, flags);
}

void blake3_compress_xof(const uint32_t cv[8],
                         const uint8_t block[BLAKE3_BLOCK_LEN],
                         uint8_t block_len, uint64_t counter, uint8_t flags,
                         uint8_t out[64]) {
    blake3_compress_xof_portable(cv, block, block_len, counter, flags, out);
}

void blake3_xof_many(const uint32_t cv[8],
                     const uint8_t block[BLAKE3_BLOCK_LEN], uint8_t block_len,
                     uint64_t counter, uint8_t flags, uint8_t out[64],
                     size_t outblocks) {
    size_t i;
    /* Same guard as upstream dispatch.c's portable path: zero blocks write
     * nothing (the SIMD variants would always emit at least one). */
    for (i = 0; i < outblocks; i++) {
        blake3_compress_xof_portable(cv, block, block_len,
                                     counter + (uint64_t)i, flags,
                                     out + 64u * i);
    }
}

void blake3_hash_many(const uint8_t *const *inputs, size_t num_inputs,
                      size_t blocks, const uint32_t key[8], uint64_t counter,
                      bool increment_counter, uint8_t flags,
                      uint8_t flags_start, uint8_t flags_end, uint8_t *out) {
    blake3_hash_many_portable(inputs, num_inputs, blocks, key, counter,
                              increment_counter, flags, flags_start,
                              flags_end, out);
}

size_t blake3_simd_degree(void) { return 1; }
