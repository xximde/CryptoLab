/*
 * align.h -- CryptoLab's own replacement for upstream lib/common/align.h
 * (Group C, XKCP import).
 *
 * Why this file exists: the upstream header picks its alignment keyword with
 *   #if defined(_MSC_VER) ... #else __attribute__((aligned(x)))
 * and tests/verify_foundation.py rejects any imported file that mentions
 * _MSC_VER as non-portable (D-8: hardware/host-specific macro). The upstream
 * file is therefore not imported at all. Instead this C17 shim is placed first
 * on the include path, so the "#include "align.h"" lines in KeccakSponge.h,
 * SP800-185.h, TurboSHAKE.h and KangarooTwelve.h resolve here.
 *
 * Nothing in the imported subset actually applies ALIGN() to a declaration
 * (checked: no use of ALIGN in the 16 imported files), so this shim exists only
 * to satisfy the include. _Alignas is the standard spelling; no compiler
 * extension, no host test.
 */
#ifndef CF_XKCP_ALIGN_H
#define CF_XKCP_ALIGN_H

/* Upstream include guard token, defined so that an upstream file that tests it
 * cannot pull a second, different definition of ALIGN in the same TU. */
#define _align_h_

#define ALIGN(x) _Alignas(x)

#endif /* CF_XKCP_ALIGN_H */
