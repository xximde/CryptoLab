# CryptoLab — repository rules for agents

## Contract scope: the allocation rule (owner decision D-0, closed 2026-12-05)

**"No dynamic allocation" binds CryptoLab's own components only:**

- `src/crypto.c` — the public wrapper and the immutable registry,
- `src/adapters/` — the per-kernel validation layer,
- `src/random.c` — the OS RNG bridge,
- `src/foundation/common/` and `src/foundation/wrappers/` — the Foundation
  helpers and the per-upstream validation layer,
- `tests/` — the test harness.

**Imported upstream code (`src/kernels/**`, and
`src/foundation/upstream/**` now that the Foundation layer is landing) may
allocate internally.**
The ban is not a property of the transitive closure of the library, and must
never be argued, planned, audited or gated as if it were. Earlier drafts of the
project documentation stated "no dynamic allocation (including inside the
kernels)"; that wording was wrong and has been corrected in `README.md`,
`include/crypto.h` and `tests/check_noalloc.py`.

What the caller-facing guarantee actually is: the API never allocates a
caller-visible buffer, never grows one, and never asks the caller to free
anything — regardless of what a kernel does internally.

## Rules that were NOT rescoped

These still apply to every shipped library object, own and imported alike, and
are enforced by the gates:

- no threads / thread primitives (`test_threads.c` in the harness is the
  deliberate exception — harness objects are checked against allocation only);
- no `abort()` / `exit()` / `signal()` / `setjmp()`;
- no `dlopen()` / `LoadLibrary()` / dynamic loading;
- no mutable global state (`tests/check_globals.py`, library objects only);
- no TLS, no hidden contexts, no mandatory init/deinit;
- exactly two exported symbols: `crypto_get_alg`, `crypto_get_algorithms`
  (`tests/check_exports.py`);
- C17 with `CMAKE_C_EXTENSIONS OFF` for CryptoLab's own code; imported
  upstream is governed by D-8 as revised below;
- byte-identical upstream extraction, pinned by
  `src/kernels/EXTRACTION_MANIFEST.json` (SHA-256, verified by
  `tests/verify_sha256.py`), local edits tracked separately in
  `PATCH_MANIFEST`.

## D-8, revised by the owner on 2026-12-05 (portability)

The earlier formulation — "only portable reference C may be imported" — was
rejected by the unchanged D-8 scanner, which reads files as bytes and therefore
treats an inert platform branch and a live one identically. The revised rule is:

- CryptoLab's own code is strict C17 (`CMAKE_C_EXTENSIONS OFF`,
  `-pedantic-errors`). Nothing changed there.
- Every algorithm in the registry must have a **portable scalar
  implementation**, and that implementation is the one the build produces.
- Imported upstream **may keep** its native compiler extensions, its
  assembler barriers (for example xxHash's `__asm__("" : "+r" (var))`
  optimizer barrier) and its platform headers.
- Hardware-dependent **computational** backends and runtime CPU dispatch are
  disabled in the active build configuration; disabling them is a build
  requirement, not a licence to ignore them.
- Compiler **auto-vectorisation within the target architecture** is allowed, so
  "no vector instruction appears in the objects" is not a valid gate.
- Security, constant-time, allocation and global-state requirements are not
  relaxed by any of the above.
- Keep the original upstream sources wherever this is possible.

Consequences for the gates, which is how `tests/verify_foundation.py` is being
adapted (stage 2):

- A text-level rejection of a source file is no longer a verdict on D-8. The
  gate must evaluate the **actually active configuration** — the preprocessed
  view of each imported file under the compile definitions the build really
  used — so an inactive `#if defined(__AVX2__)` backend is not a violation and
  an active one is.
- Manifests must not become an uncontrolled exemption channel. A component
  cannot declare itself portable; the gate derives the flags from the build
  system and fails when a file has no attributable compile command, when a
  dispatch-bearing source is part of the target, or when the preprocessed
  output still contains a hardware-dependent computation or a CPU query.
- Object-level inspection stays as a **secondary** check, for the dispatch
  question (`__builtin_cpu_*`, `__ifunc`, `.symver`, target attributes) and for
  instruction sets beyond the target baseline, precisely because
  auto-vectorisation is permitted.
- Every one of these rules needs a negative control in
  `tests/test_infra_negative.py` / `verify_foundation.py --selftest`: a live
  intrinsic branch must still FAIL, and a branch disabled by the build must
  PASS, so neither direction can regress silently.

Implemented as `tests/check_portability.py` (registered in CTest as
`check_portability`, its control suite as `check_portability_selftest`; both
labelled `infra;tier0`, and `CMAKE_EXPORT_COMPILE_COMMANDS` is ON in every
configuration so the gate always has the real flag record). As built, the
baseline for "beyond the target architecture" is **x86-64 including SSE2**, so
baseline assembler text and unprefixed `_mm_*` intrinsics are not text-level
violations while `_mm256_/_mm512_`-width names, target attributes, CPU queries
and non-baseline mnemonics in the objects are; empty-template optimizer barriers
in any spelling (`__asm__`, `__asm__ volatile`, `__asm__ __volatile__`) are
permitted and counted.

**Closed by the owner on 2026-12-06** (refinement of D-5 and D-8, recorded in
`audits/OWNER-DECISIONS-RD-2026-12-05.md`): sntrup1277's byte-identical
`cryptoint` headers keep their original x86-64 **scalar** inline assembler, and
that assembler is permitted as-is. The kernels are not edited, are not rewritten
in C, and are not pushed onto the `__FILC__` fallback. The permission is a
per-region classification in `tests/check_portability.py`, pinned by
`tests/PQ_KERNEL_ASM_ALLOWANCE.json` (file SHA-256 + per-region template digest
+ multiplicity + scalar-shape rule), which `tests/gen_kernel_allowance.py`
re-derives from a real build tree instead of from anyone's transcription, never a
directory waiver: an unpinned region, a changed kernel byte, or a SIMD-shaped
region all still FAIL. Regenerating the pin with a wider set is an owner decision,
not a way to silence a failing gate. The ban
on hardware-dependent computational backends and runtime CPU dispatch is
unchanged. `tests/check_kernel_integrity.py` independently compares all of
`src/kernels/` against baseline commit `1efa11b` and FAILS on any deviation.

## Gate behaviour

`tests/check_noalloc.py` classifies objects by **source path** (the build
layout mirrors the source tree under `<target>.dir`), because the path is what
the contract binds:

| class | how detected | allocation rules | runtime rules |
|---|---|---|---|
| own | anything not matched below | enforced | enforced |
| upstream | `**/src/kernels/**` and `**/src/foundation/upstream/**`, except `OWN_KERNEL_GLUE` | **permitted** (reported as `NOTE`) | enforced |
| harness | `**/tests/**` and objects of `test_*` targets | enforced | not applicable |
| unattributable | an object passed as a direct file argument | enforced | enforced |

`src/foundation/common/` and `src/foundation/wrappers/` match no upstream root,
so they land in the strict "own" class automatically. The `src/foundation/`
root itself is deliberately **not** an upstream root: widening it would exempt
CryptoLab's own Foundation code from the allocation ban.

Attribution is path-first on purpose: an unknown or renamed target must fall
into the strictest class, never into the lenient harness class, so a build
change cannot silently weaken a rule. Objects are enumerated from every build
target directory for the same reason.

An empty object set, an unknown format, or a truncated object is still a hard
FAIL. `tests/test_infra_negative.py` carries negative controls for exactly this
scoping; extend it whenever the classification changes.

## Consequences for upstream selection (Foundation research)

Because kernel allocation is permitted, these are **not** reasons to reject or
downgrade an upstream candidate anymore:

- heap allocation inside a kernel or a streaming/incremental context,
- upstream allocators reached through KaRaMeL hooks
  (`KRML_HOST_MALLOC` / `KRML_HOST_CALLOC` / `KRML_HOST_FREE` /
  `KRML_ALIGNED_MALLOC` / `KRML_ALIGNED_FREE`) — no `-D` neutralisation of
  those hooks is required,
- "slicing" an upstream source tree purely to remove its allocation paths,
- a mandatory caller-supplied-workspace API shape or size-query functions whose
  only purpose was to keep an upstream allocation-free.

Still blocking, on their own merits: threads/mutexes, `abort()`/`exit()`,
mutable globals, TLS, mandatory initialization (`sodium_init()`), and any
license or byte-identity problem. See
`F:\proj\pq\CRYPTOLAB_FOUNDATION_RESEARCH_2026-12-05.md` §2.4 (D-0 closed) and
§6.11 for the full re-evaluation.

## Working rules

- Never modify code under `src/kernels/**` without an approved patch manifest.
- Commits are allowed and expected (owner decision RD-12): one logical commit
  per change, starting with the Foundation baseline commit. **Automatic push is
  forbidden**, and so are destructive Git operations (`reset --hard`,
  `clean -fd`, `checkout --`, force-push). Ask the owner before pushing.
- The owner decisions RD-1…RD-14 are approved; they are recorded in
  `audits/OWNER-DECISIONS-RD-2026-12-05.md` and must not be re-litigated. Only
  D-0…D-7 and D-9…D-13 remain as they were.
- When a new architectural conflict appears, stop that part of the work and
  bring the options to the owner instead of choosing silently.
