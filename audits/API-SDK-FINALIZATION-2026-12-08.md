# API and SDK finalization — registry composition and the CMake package

Date: 2026-12-08 (measurements taken 2026-12-07T18:00Z–19:2xZ on the Windows x64
host, GCC 16.2.0 / Clang 23.1.5, CMake 4.4.2, Ninja 1.13.2, system Python 3.14.4).
Scope: the build-time registry composition (`cmake/CryptoComposition.cmake`), the
installed CMake package (`find_package(CryptoLab)`), the gates that have to follow
the actual composition, and the DOCS-Web pages that state it. No cryptographic
kernel was modified; `src/kernels/**` is untouched in this work stream.

This document is the evidence record for the two owner directives that replaced
the monolithic `CRYPTO_FOUNDATION` switch:

1. independent options for all 12 registry families, default ON, with the eleven
   requirements attached to that decision;
2. liboqs used as an organizational reference only — three configuration levels
   (`CRYPTO_ENABLE_<FAMILY>`, `CRYPTO_ENABLE_<ALGORITHM>`,
   `CRYPTO_MINIMAL_BUILD` over registry string IDs), one single source of
   configuration, and impossible configurations as CMake errors rather than
   fallbacks.

## 1. What the configuration surface is

`cmake/CryptoComposition.cmake` holds `CRYPTO_ALG_RECORDS`: one string per
registry ID with its family, its component and its kernel — 62 records, 12
families (KEM 2, SIGN 2, RNG 1, HASH 10, XOF 9, MAC 13, KDF 4, PBKDF 1, CIPHER 5,
AEAD 7, FAST_HASH 5, CHECKSUM 3). Everything else is derived from that table:

- the cache knobs (one `CRYPTO_ENABLE_<FAMILY>`, one
  `CRYPTO_ENABLE_<ALGORITHM>` per ID, `CRYPTO_MINIMAL_BUILD`);
- the source lists of every target, so a family that serves nothing drops its
  wrappers, adapters and kernels from the build instead of being compiled and
  discarded;
- the internal dependency rule — a shared component stays in the build when any
  enabled entry needs it, including the entropy path that must survive
  `CRYPTO_ENABLE_RNG=OFF` (the public RNG entry and the internal bridge are
  different things, and the bridge is kept);
- the generated `crypto_composition.h` (C-side gate, `CRYPTO_ENABLE_ALG_*`
  macros plus the family index) and `crypto_composition.json` (gate-side record,
  `count`, `algorithms`, `family_index`, `components`, `foundation`);
- which optional test suites are added at all
  (`crypto_composition_suite_ok`), so the harness never runs a differential
  against code the configuration does not link.

There is no second list of algorithms anywhere: the C registry table, the object
lists, the test registration and the gates all read the same derivation. Public
API, the two exports (`crypto_get_alg`, `crypto_get_algorithms`), the header and
the ABI do not depend on the configuration.

Refusals are raised by the module itself, which is what makes the negative
catalogue below machine-checkable — every message comes from
`cmake/CryptoComposition.cmake`:

| site | condition |
|---|---|
| `:221` | a `CRYPTO_ENABLE_*` knob whose value is neither ON nor OFF |
| `:252` | `CRYPTO_MINIMAL_BUILD` names an ID that is not in the registry |
| `:259` | `CRYPTO_MINIMAL_BUILD` contains an empty entry (a stray `;`) |
| `:267` | `CRYPTO_MINIMAL_BUILD` lists the same ID twice |
| `:341` | a knob contradicts the minimal list (member OFF, or an omitted entry forced ON) |
| `:353` | the composition registers no algorithm at all |
| `:675` | an unknown `CRYPTO_ENABLE_*` name (typo, wrong level, wrong spelling of an ID) |
| `:688` | the retired `CRYPTO_FOUNDATION` appears on the command line in either polarity |

## 2. What was measured

### 2.1 Composition sweep — 36 fresh trees, no failures

Each tree was configured from an empty directory (Release,
`CRYPTO_BUILD_TESTS=ON`), built, and ran its whole CTest suite; the registry
count in the table is read from that tree's own generated
`crypto_composition.json`, and the test total from its own CTest summary, so no
number here is transcribed from a plan.

| case | trees | registry entries | tests |
|---|---|---|---|
| default (full registry) | 1 | 62 | 49/49 |
| one family OFF, rest ON | 12 | 49, 52, 53, 55, 57, 57, 58, 59, 60, 60, 61, 61 | 39–48, all passing |
| only one family ON | 12 | 1, 1, 2, 2, 3, 4, 5, 5, 7, 9, 10, 13 | 18–28, all passing |
| one algorithm OFF | 6 | 56, 58, 59, 61, 61, 61 | 44–48, all passing |
| minimal builds | 5 | 1, 3, 3, 4, 62 | 18, 22, 24, 21, 49, all passing |

The family-OFF rows are exactly `62 - |family|` and the only-family rows exactly
`|family|`, so the registry composition and the derivation agree entry by entry;
the per-test totals shrink only where a suite drives code the configuration no
longer links, which is requirement 1 and requirement 8 behaving, not an
exemption. `CRYPTO_MINIMAL_BUILD` with the whole ID list reproduces the default
tree's 62 entries and 49 tests; a one-ID minimal build registers 1 entry and
still passes everything it runs. Shared-upstream combinations are covered by the
only-family and minimal rows: `min-shared` (3 entries across two components that
need the same Foundation code) and `min-hacl` (4 entries through the HACL*
component) both build and pass.

The suite grew from 49 to 51 tests after this sweep, when the package gate was
added (2.3); the sweep trees predate that, and the current default tree is 51/51.

### 2.2 Impossible configurations — 15 refusals, now part of the matrix

`scripts/verify_matrix.sh` replays a negative catalogue on every run
(`COMPOSITION_NEGATIVES=on` is the default, `off` skips it). Each case configures
a throwaway tree and must fail **with a CMake Error raised by
`cmake/CryptoComposition.cmake`**; the site is part of the assertion, because a
host without a compiler — or any unrelated configure breakage — would otherwise
read as "correctly refused". A case that configures cleanly is a `FAIL` row, and
a missing compiler produces `NOT RUN` rows rather than green ones.

Cases: unknown knob, misspelled level-2 algorithm knob, unknown ID in
`CRYPTO_MINIMAL_BUILD`, duplicated ID, trailing/leading/middle/whole-empty list
entry, minimal list contradicting an algorithm OFF, minimal list contradicting an
omitted entry forced ON, family OFF with a member ON, a non-`ON`/`OFF` value, all
12 families OFF, and the retired `CRYPTO_FOUNDATION` in both polarities.

Result: 15/15 refused, each by the composition module — measured again as part of
this document's run (`neg-* PASS refused: …` rows, messages in
`results/<host>-<utc>/negatives/*.log`).

### 2.3 Installed CMake package

`find_package(CryptoLab)` is now a real package, not an accident of the install
layout: `install(TARGETS crypto crypto_shared EXPORT CryptoLabTargets)` with
`EXPORT_NAME`, `BUILD_INTERFACE`/`INSTALL_INTERFACE` include directories,
`configure_package_config_file` plus `write_basic_package_version_file`
(`SameMajorVersion`), and `install(EXPORT … NAMESPACE CryptoLab::)`.

`tests/check_package_config.py` (CTest `check_package_config`) proves the package
rather than its file list: it installs to a temporary prefix, generates throwaway
consumer projects, links both flavours, and requires the registry count the
consumer prints to equal the `count` in the build's own
`crypto_composition.json`; the flavour actually linked is read from the artifact
with `objdump -p`, and `bcrypt` is asserted to travel inside the exported static
target. `check_package_config_selftest` is the fail-closed control: with
`CryptoLabConfig.cmake` deleted the consumer must fail, so a package that merely
happens to resolve cannot pass.

`tests/check_install_sdk.py` asserts the package file set exactly —
`CryptoLabConfig.cmake`, `CryptoLabConfigVersion.cmake`, `CryptoLabTargets.cmake`
plus CMake's own `CryptoLabTargets-<config>.cmake` companions, nothing else —
while still rejecting every other stray file, any test artifact and any
unexpected license text. `tests/test_infra_negative.py` carries the controls for
that classifier: the complete set and the set plus a per-config companion are
accepted; a stray find-module, a missing core file, a second cmake directory and
an empty set are each refused. The license addenda are asserted the same way but
derived, not listed: see 5.3.

Full suite in a tree with the package wired: 51/51. Re-measured across the eight
matrix configurations after the packaging fix below — `check_install_sdk`,
`check_package_config` and `check_package_config_selftest` pass in all eight
trees, the package gate taking 2.8–3.5 s per tree (Release
`results/mingw64_nt-10.0-26300-x86_64-20261207T192101Z`, per-config install reruns
after it). The consumer's `INTERFACE_INCLUDE_DIRECTORIES` in
`CryptoLabTargets.cmake` is a single `${_IMPORT_PREFIX}/include` next to
`INTERFACE_LINK_LIBRARIES "bcrypt"`; `scripts/verify_matrix.sh` supplies the
sanitizer runtime directory that the `clang-asan` consumer run needs (§4).

### 2.4 Documentation side of the composition

Implemented as the owner decided (D11): the comparison is a mandatory step of the
CryptoLab documentation pipeline in DOCS-Web, not a checker pointed at a build by
hand. `tools/validate_docs.py` runs it for every project in its `REGISTRY_CHECKED`
set (`cryptolab`) on every validation pass, and the pipeline cannot be brought up
without it. Because a docs pipeline only clones FormaGUI, the always-available
record is the generated `content-src/cryptolab/registry-snapshot.json`, and any
live source the host can reach — a sibling CryptoLab working tree, the commit
archive unpacked by `tools/source_lock.py`, or a build tree given with
`--composition` — is cross-checked against it, so both directions of drift fail:
a catalog that disagrees with the registry, and a snapshot left behind by a
registry change. Measured on this host: full run reports
`PASSED: Registry [dev] 62 записи, 12 семейств: catalog.html сверен с
registry-snapshot.json и согласован с 1 живым источником` with the expected
`WARNING` that the `070b3076` archive holds no composition module (it was added
after that commit), and the whole chain — publish, validate, the four test suites
including the new `tools/test_registry_gate.py`, staging, `check_identity` —
returns 0. Against a `CRYPTO_ENABLE_AEAD=OFF` tree the same step FAILS with
exactly the drift (62 claimed vs 55 records, the 7 AEAD names listed as absent
from the registry). Regenerating the snapshot is an explicit
`--write-snapshot` run against a live source, and the tool records which source
and its SHA-256 in the file's `origin` field.

### 2.5 Final matrix run after the fixes

With the packaging and gate fixes of §3 in the tree, the whole matrix was re-run
from scratch on this host
(`results/mingw64_nt-10.0-26300-x86_64-20261207T192101Z`, `MATRIX_OK`):

| row | result |
|---|---|
| `gcc-debug`, `clang-debug`, `gcc-release`, `clang-release`, `clang-ubsan`, `clang-asan` | 51/51 each |
| `gcc-stack` | 52/52 |
| `gcc-testrng` | 53/53 |
| `neg-*` (15 impossible configurations) | 15/15 refused by `cmake/CryptoComposition.cmake` |
| `abi-gcc-release`, `abi-clang-release` | exactly `crypto_get_alg`, `crypto_get_algorithms` |

The four clang rows that were red on the previous run are green, and the reason is
the one in §3 — the consumer now inherits the tree's own flags — not a change in
what the package installs. Afterwards the install-rule fix was applied, the eight
trees were reconfigured and the three install/package gates re-run in place: all
green, with the `clang-asan` caveat of §4. A fresh Release tree built from the
final state runs the full suite 51/51 (`build-pkgfix`), and
`tests/check_kernel_integrity.py` still reports 188 files byte-identical across the
two kernel baselines.

## 3. Defects found while doing this, and what happened to them

- **`CRYPTO_TEST_RNG=ON` could not build.** The test-RNG twin object target
  `crypto_core_testrng` carries its own include list and did not get the directory
  holding the generated `crypto_composition.h`, so every adapter translation unit
  in that configuration died on `fatal error: crypto_composition.h: No such file
  or directory`. This came in with the composition change — the generated header
  replaced what used to be a compile definition — and stayed invisible until a run
  actually selected the `gcc-testrng` configuration. Fixed by giving the twin the
  same generated-header directory as `crypto_core`; that tree is 53/53 again.
- **`check_install_sdk` failed on a legitimate artifact.** Once the package was
  wired it reported `unexpected files under lib/cmake/CryptoLab:
  CryptoLabTargets-release.cmake` — CMake's own per-config companion, which
  `CryptoLabTargets.cmake` loads. Handled by the exact-set classifier in 2.3
  rather than by widening a waiver, and pinned by the negative controls.
- **`check_package_config` configured its consumers without the tested tree's
  flags.** The gate passed the compiler and generator through but not
  `CMAKE_C_FLAGS`, so on this host a clang tree built the consumer without
  `--target=x86_64-w64-mingw32`: the same archive linked against a different
  runtime and the run died on `undefined symbol: fprintf`. That is a property of
  the command line, not of the package, and it made four clang rows red. Fixed by
  reading `CMAKE_C_FLAGS` (and, for an ASan-built archive,
  `CRYPTO_SANITIZE_ADDRESS`) from the tested tree's own `CMakeCache.txt`. `-fsanitize=undefined`
  is deliberately not forwarded: its MinGW runtime clashes with the ucrt shim
  (duplicate `__local_stdio_printf_options`) as soon as the consumer links it too,
  while the library-only form already links and runs. The inheritance is now
  pinned in `tests/test_infra_negative.py`, so dropping it fails a control instead
  of producing a confusing red row.
- **The exported target carried its include directory twice.**
  `install(TARGETS … INCLUDES DESTINATION …)` added `${_IMPORT_PREFIX}/include`
  next to the same path already contributed by the targets'
  `INSTALL_INTERFACE`, so `CryptoLabTargets.cmake` listed it twice. Harmless to a
  consumer, wrong as a package file; the keyword was dropped rather than the
  interface, which is what the gate and the docs describe.

- **A stale "13/13 eol-only" reading of the SLH kernel** during the provenance
  work came from the reference checkout, not from CryptoLab's bytes; see
  `KERNEL-PROVENANCE-CLOSURE-2026-12-08.md` §3 for the mechanism
  (`core.autocrlf=true` applies to `git archive` as well as to a checkout).

## 4. Limits of what was verified here

- The Debian side of the matrix has not been re-run from this host. Nothing about
  a Linux runtime scenario is claimed by 2.1–2.3 and 2.5 beyond the file-set
  logic, which is platform-independent.
- The clang configurations need `CC_CLANG` plus
  `CRYPTO_MATRIX_C_FLAGS_CLANG=--target=x86_64-w64-mingw32` on this host, and the
  script header says so. Invoked without them clang is detected in an
  MSVC-shaped flavour where the static archive and the DLL import library both
  want `cryptolab.lib`, and Ninja refuses the graph (`multiple rules generate
  cryptolab.lib`). That collision is pre-existing and belongs to the unsupported
  invocation, not to this round: a tree configured from `HEAD` without the flag
  fails identically at its own `build.ninja:1232`.
- `clang-asan` adds one host dependency to the package gate: the consumer
  executable imports `clang_rt.asan_dynamic-x86_64.dll`, which clang installs under
  its resource directory and does not put in the process search path.
  `scripts/verify_matrix.sh` derives that directory from
  `$CC -print-resource-dir` and prepends it to `PATH` for the test run, so the row
  is green inside the matrix; the same gate invoked by hand from a shell without
  that directory fails both consumers with `rc=3221225781`
  (`STATUS_DLL_NOT_FOUND`). Measured both ways here. A failing run of that shape
  describes the invocation, not the package, and widening the gate to patch the
  environment was rejected: the location belongs to the toolchain, and the script
  reports the case (`NOTE no ASan runtime located`) instead of treating an empty
  lookup as a pass.
- The negative catalogue asserts configure-time refusal only. It says nothing
  about a refused configuration that would otherwise have built.
- Combinations whose upstream components are shared were exercised through the
  only-family and minimal rows, not as an exhaustive enumeration of 2^12.
- The sweeps used the default full registry plus the single-flag cases above; a
  composition-off build was not re-audited for constant-time behaviour, which does
  not depend on the composition but was not re-measured here either.

## 5. Closed by the owner (D10–D13)

The four questions this document left open were decided on 2026-12-08 and are
recorded, with their consequences, in `OWNER-DECISIONS-FINAL-2026-12-08.md`; the
configuration surface and the installed CMake package are declared functionally
complete, to be revisited only for a defect.

1. **ML-KEM line endings — option B (D10).** The production bytes stay as they
   are; no manifest end-of-line field, no gate change, no moved integrity
   baseline. The claim is qualified instead: `mlkem1024` is content-identical to
   mlkem-native v2.0.0 with a line-ending deviation, which is what §2–§4 of
   `KERNEL-PROVENANCE-CLOSURE-2026-12-08.md` already measured.
2. **`tools/check_cryptolab_registry.py` — mandatory docs-pipeline gate (D11).**
   The catalog/composition comparison is a step of the CryptoLab documentation
   pipeline in DOCS-Web, not a checker you point at a build by hand; see 2.4.
3. **`src/kernels/sntrup1277/LICENSE` — separate manifest, kernel untouched
   (D12).** The license file names supporting files of the laboratory tree that
   this repository does not ship. Editing it would violate byte-identity and make
   `tests/check_kernel_integrity.py` fail on an added file, so the correction is
   a CryptoLab-owned record in `licenses/upstream/sntrup1277/README.md` (the D4
   addenda channel): the digest of the untouched original, a per-path table of
   what is and is not shipped, and the position that the file is not modified.
   The addenda set — `krml`, `slhdsa-c`, `sntrup1277` — now follows the registry
   composition on both sides: `CMakeLists.txt` installs a record only when its
   kernel or component is in the build, and `tests/check_install_sdk.py` derives
   the expected set from that tree's `crypto_composition.json` (`kernels`,
   `components`) instead of a hardcoded tuple. Measured three ways on this host:
   full tree → 5 addenda files; `CRYPTO_ENABLE_KEM=OFF` (kernels `mldsa+slh`) →
   4, no `sntrup1277`; `CRYPTO_ENABLE_SIGN=OFF` (kernels `mlkem+sntrup`) → 4, no
   `slhdsa-c`; all three `install-sdk` runs `fails=0`. The `--expect-foundation`
   override, which would have had to invent a kernel list of its own, is gone:
   the composition file is the only answer. Controls in
   `tests/test_infra_negative.py` pin both directions and fail if a directory
   under `licenses/upstream/` is missing from the table.
4. **Stale build trees — clean after preserving the evidence (D13).** Nothing
   shipped needs the trees that still hold the retired `CRYPTO_FOUNDATION` cache
   entry. Recounted from the caches themselves rather than from the earlier note,
   which said "20 of the 42": on this host **42** `CMakeCache.txt` files carry a
   live `CRYPTO_FOUNDATION` entry, and they split three ways — **29** ordinary
   configuration trees (17 top-level `build-*` roots, 3 under `build-smoke-g5`,
   1 `build-matrix-win/foundation-off`, 8 under `.scratch/`),
   **7** replay trees under `audits/**` that are dated evidence, and **6**
   `neg-*` trees whose entire purpose is to record the configure-time refusal.
   Historical replay scripts under `audits/**` keep naming the retired switch and
   are not touched, and the `neg-*` artifacts are left holding it for the same
   reason. The 29 real trees were cleared with the command the module itself
   prints (`cmake -U CRYPTO_FOUNDATION -B <dir>`), nothing deleted: 27 reconfigured
   green with the entry gone (one of them, `build-off`, was done first as the
   control and also proves the hazard — a stale tree now aborts reconfiguration at
   `cmake/CryptoComposition.cmake:687`), and 2 came back refused for reasons that
   belong to the tree, not to the cleanup:
   `.scratch/ubsan-diag` fails CMake's own compiler test with the known clang
   duplicate `__local_stdio_printf_options` link error (§4), and
   `.scratch/stage2-battery-repro/main-build-rng-tests-off` hits the IA-017 guard
   `CRYPTO_TEST_RNG=ON requires CRYPTO_BUILD_TESTS=ON` at `CMakeLists.txt:58` —
   which is that reproduction tree behaving exactly as designed. Per tree, the
   `.scratch/d13/clean.log` line records the exit code, that no
   `CRYPTO_FOUNDATION` line survived, and the `count` of the tree's own regenerated
   `crypto_composition.json` (62 everywhere: clearing the retired switch returns a
   stale tree to the current default composition, which is the point).
   `build-m-gcc-rel` was rebuilt and re-tested after clearing to prove a cleaned
   tree is still a working tree: 35 targets, `rc=0`, and 51/51 in its own CTest
   summary (62.7 s).
   One limit worth stating: the evidence base itself is on-disk only — `results/`
   is git-ignored and most of `audits/**` is untracked while commits are not
   authorized, so "preserved" here means untouched by this cleanup, not
   version-controlled.

## 6. Reproduce

Full matrix including the refusals, on this host:

    CC_CLANG=F:/System/LLVM/bin/clang.exe \
    CRYPTO_MATRIX_C_FLAGS_CLANG=--target=x86_64-w64-mingw32 \
    BUILD_ROOT=$PWD/build-matrix-win sh scripts/verify_matrix.sh

A single composition case, e.g. AEAD off, with the compiler matrix over it:

    COMPOSITION_FLAGS=-DCRYPTO_ENABLE_AEAD=OFF sh scripts/verify_matrix.sh

Package and install gates, and the catalog check against the same tree:

    cmake -G Ninja -S . -B build -DCMAKE_BUILD_TYPE=Release -DCRYPTO_BUILD_TESTS=ON
    cmake --build build && ctest --test-dir build          # 51/51
    python ../DOCS-Web/tools/check_cryptolab_registry.py \
        --composition build/crypto_composition.json        # 62 records, 12 families

Nothing in these commands writes outside its own build tree.
