/*
 * config.h -- CryptoLab's own XKCP build configuration (Group C).
 *
 * This is deliberately NOT the upstream lib/config.h. It is a CryptoLab-authored
 * file that lives in the wrapper directory so that the gates classify it as
 * strict "own" code (allocation-free, global-free, warning-free C17), and it is
 * found first on the include path because src/foundation/wrappers/xkcp is
 * ahead of src/foundation/upstream/xkcp for this component's targets.
 *
 * It enables exactly one permutation: the portable KeccakP-1600 reference
 * implementation imported under src/foundation/upstream/xkcp. Nothing else may
 * be switched on -- the wider upstream config.h selects assembly and intrinsic
 * variants, which owner decision D-8 forbids.
 */
#ifndef CF_XKCP_CONFIG_H
#define CF_XKCP_CONFIG_H

#define XKCP_has_KeccakP1600 1

/* Explicitly absent, documented rather than implicit. The imported subset tests
 * exactly these five names (grep over the 16 imported files):
 *   XKCP_has_KeccakP1600        -- enabled above
 *   XKCP_has_KeccakP1600times2  -- multi-block permutations not imported
 *   XKCP_has_KeccakP1600times4  -- (their upstream variants are assembly or
 *   XKCP_has_KeccakP1600times8  --  intrinsics, forbidden by D-8)
 *   XKCP_has_Sponge_Keccak_width1600 -- defined by KeccakSponge.h itself, not here
 * Upstream generates its config.h with make; no config.h exists in the
 * extracted tree, so this file replaces it. */

/* Never define KeccakReference and never define DEBUG: in the portable
 * reference permutation both would switch on static mutable round constants,
 * abort() and printf (see the report). This header is the place that fact is
 * pinned; the CMake target additionally passes -U for both names. */

#endif /* CF_XKCP_CONFIG_H */
