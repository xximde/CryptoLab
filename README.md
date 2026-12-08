# CryptoLab

A minimalist cryptographic library. The current release integrates three
post-quantum kernels (ML-KEM-1024, sntrup1277, ML-DSA-87) behind a
two-function C API. Hash functions, symmetric encryption, AEAD and KDFs will
join the same registry in later releases; the registry architecture already
supports additional primitive categories.

## Guarantees and constraints

- C17 for CryptoLab's own code, with `CMAKE_C_EXTENSIONS OFF` and
  `-pedantic-errors`. Imported upstream keeps its original sources: compiler
  extensions, assembler barriers and platform headers are allowed there, while
  every algorithm builds from its portable scalar backend — hardware-dependent
  computational backends and runtime CPU dispatch stay disabled, and compiler
  auto-vectorisation within the target architecture is permitted (owner
  decision D-8 as revised 2026-12-05; `AGENTS.md` §D-8).
  `tests/check_portability.py` enforces that: it re-preprocesses every
  translation unit with the exact flags recorded in
  `build/compile_commands.json`, so an inactive platform branch and an active
  one are told apart, then scans only the code that the build really compiles
  for inline assembler with an instruction in it, optional-width intrinsics,
  `target` attributes, CPU queries and dynamic loading; a second layer reads
  the disassembly of the shipped objects for instructions above the x86-64
  baseline and for dispatch symbols. Optimizer barriers (`__asm__("" :
  "+r"(x))`) are permitted and counted. `--selftest` proves both directions —
  a branch the build disables must pass, a branch the build enables must fail —
  and a source the build produced an object for but cannot attribute to a
  recorded command fails as `UNATTRIBUTABLE`, so no manifest can exempt a
  component.
  **Resolved (owner decision 2026-12-06, refining D-5 and D-8):** the sntrup1277
  `cryptoint` headers select x86-64 scalar inline assembler through
  `defined(__GNUC__) && defined(__x86_64__)`, so 200 assembler statements in 8
  headers are live in the current build. They are permitted as-is, and the
  kernels are left byte-identical: no C rewrite, no `-D__FILC__` fallback, no
  change to the crypto semantics. The permission is a per-region classification,
  never a directory waiver — `tests/PQ_KERNEL_ASM_ALLOWANCE.json` pins each
  kernel file's SHA-256 and each permitted region's template digest, and
  `tests/check_portability.py` fails with `KERNEL ALLOWANCE REVOKED` if a kernel
  byte changes, `KERNEL ASM REGION NOT PINNED` for an assembler statement the
  pin does not list, and `KERNEL ASM NOT SCALAR` for a region that names a
  vector register, an assembler directive or a mnemonic outside the scalar
  baseline set. The pin is derived, not authored: `python
  tests/gen_kernel_allowance.py <build-dir>` replays the same preprocessor view
  the gate reads and prints `DERIVED_MATCHES_PIN` for an untouched checkout
  (`--write` regenerates the file, which is an owner decision, not a way to
  silence a failing gate). The ban on hardware-dependent computational backends
  and runtime CPU dispatch is unchanged. `tests/check_kernel_integrity.py`
  independently compares the whole `src/kernels/` tree with the pinned baseline
  commit, so an edit fails even where it adds no assembler. See
  `audits/D8-PORTABILITY-GATE-2026-12-05.md`.
- No dynamic allocation in CryptoLab's own code — the public wrapper and
  registry (`src/crypto.c`), the adapters (`src/adapters/`), the OS RNG bridge
  (`src/random.c`) and the test harness (`tests/`) — no threads, no mutable
  global state, no TLS, no hidden contexts, no mandatory initialization or
  deinitialization.
  **Scope of the allocation rule:** it binds CryptoLab-authored components
  only. Imported upstream code is permitted to allocate internally; the
  allocation ban is not a property of the transitive closure of the library.
  (Owner decision D-0; `tests/check_noalloc.py` enforces exactly this scope,
  attributing objects by source path and reporting permitted allocator
  references from imported objects as `NOTE` instead of failing on them.) All
  three currently integrated kernels happen to be allocation-free, so today
  the distinction changes no artifact.
- All output buffers are caller-provided with sizes taken from the
  descriptors; the CryptoLab layer never allocates and never grows a buffer.
  A caller never has to release anything the library produced, whatever an
  imported kernel does internally.
- Thread-safe: concurrent calls are safe as long as they operate on disjoint
  buffers (never share one output buffer between concurrent operations).
- No external cryptographic runtime dependencies: only the OS RNG is used
  (Windows `BCryptGenRandom`, Linux `getrandom(2)`). No DRBG, no weak
  fallback, no `abort()`/`exit()`. On a system-RNG failure the whole output
  buffer is scrubbed before the error is returned.
- The kernels are byte-identical extractions of audited implementations,
  with two approved exceptions carried by the sntrup1277 core: the P2.1
  RNG-error-propagation patch (contract-only change) and the P5.1/P5.2
  secret-scrubbing patches (volatile zeroization of temporary secret-derived
  stack buffers in kem.c and in the eight nested translation units; crypto
  math untouched, differential test 65/65 after the patches). One
  end-of-line qualification applies to ML-KEM: its 35 shipped files are
  content-identical to mlkem-native `v2.0.0` but store CRLF where upstream
  stores LF, inherited from the pinned extraction tree; the bytes stay as
  they are by owner decision of 2026-12-08 (option B), so "byte-identical to
  upstream" is exact for `mldsa87`, `sntrup1277` and `slh-dsa-sha2-256f` and
  content-level for `mlkem1024`. See
  `EXTRACTION_MANIFEST.json` (original transfer), the per-kernel
  `LICENSE` files, `src/kernels/sntrup1277/RNG_ERROR_PATCH.json`,
  `src/kernels/sntrup1277/SECRET_SCRUB_PATCH.json` and
  `src/kernels/sntrup1277/EXTENDED_SCRUB_PATCH.json` for provenance and the
  patches' SHA-256 records.
- The shared library exports exactly two symbols: `crypto_get_alg` and
  `crypto_get_algorithms`.

## Public API (`include/crypto.h`)

```c
typedef enum { CRYPTO_OK = 0, CRYPTO_ERR_INVALID_ARG = -1,
               CRYPTO_ERR_RANDOM = -2, CRYPTO_ERR_VERIFY = -3,
               CRYPTO_ERR_INTERNAL = -4, CRYPTO_ERR_OUTPUT_TOO_SMALL = -5,
               CRYPTO_ERR_CONTEXT = -6, CRYPTO_ERR_MEMORY = -7,
               CRYPTO_ERR_UNSUPPORTED = -8 } crypto_status;

const crypto_algorithm *crypto_get_alg(const char *name);
const crypto_algorithm *crypto_get_algorithms(size_t *count);
```

`crypto_algorithm` carries `name`, `type`, `public_key_size`,
`secret_key_size`, a `type`-selected ops union and, in its tail,
`param_table` / `param_count`:

- KEM: `keygen(pk, sk)`, `encaps(ct, ss, pk)`, `decaps(ss, ct, sk)`,
  `ciphertext_size`, `shared_secret_size`.
- Signature: `keygen(pk, sk)`, `sign(sig, msg, msglen, sk)`,
  `verify(sig, msg, msglen, pk)`, `signature_size`.
- Foundation families: `hash`, `xof`, `mac`, `kdf`, `pbkdf`, `cipher`, `aead`,
  `fast_hash`, `checksum`, `rng` -- twelve types in total, one ops struct per
  descriptor.

Status codes:

| code | meaning |
|------|---------|
| `CRYPTO_OK` | success |
| `CRYPTO_ERR_INVALID_ARG` | NULL or overlapping buffers, a value outside the accepted window |
| `CRYPTO_ERR_RANDOM` | the OS random source failed; outputs are zeroed |
| `CRYPTO_ERR_VERIFY` | signature or tag verification failed |
| `CRYPTO_ERR_INTERNAL` | kernel-level invariant violation |
| `CRYPTO_ERR_OUTPUT_TOO_SMALL` | a caller output buffer is shorter than the descriptor requires; nothing written |
| `CRYPTO_ERR_CONTEXT` | the streaming context does not allow this operation (not initialised, already finalised, double finalised) |
| `CRYPTO_ERR_MEMORY` | an imported upstream could not obtain memory; the documented OOM channel, never retried, never an abort |
| `CRYPTO_ERR_UNSUPPORTED` | the operation is not provided (NULL function pointer in the descriptor) |

### Parameter tables

Every registry entry carries a static table of the numeric parameters it
accepts, so a discrete set (an AEGIS tag of 16 or 32), a stepped range, an
implementation cap (HKDF info <= 4096) and a value committed at context
initialisation (a short BLAKE2b output) are data a caller reads instead of
prose it has to trust. Reading the table is the discovery mechanism:

```c
const crypto_param_desc *t = crypto_get_alg("blake2b")->param_table;
size_t n = crypto_get_alg("blake2b")->param_count;
```

A row names the parameter (`id`, closed dictionary `CRYPTO_PARAM_*`), the form
of the accepted set (`shape` with `min`/`max`/`step`/`set`), when the value
becomes immutable (`stage`: `AT_OPERATION` or `AT_INIT`), which operations take
it (`modes`), whether it may be omitted (`flags`), and for a derived value the
rule and its source (`rule`, `other_id`). The dictionaries are append-only
within a major version and there is no caller extension; a row that is absent
means the parameter is not modelled in 1.0, not that the algorithm rejects the
value. Table invariants, and every declared bound against what the component
actually accepts, are gated by `test_crypto` and by the bound sweep in
`test_foundation_capabilities`.

`ctx_init_ex(ctx, vals, count)` -- present in `crypto_hash_ops` and
`crypto_mac_ops` -- is the only way to commit a parameter whose row is
`AT_INIT`. `ctx_init(ctx)` is exactly `ctx_init_ex(ctx, NULL, 0)`, so defaults
stay what the descriptor states. An unknown id, a row that is not `AT_INIT`, a
duplicate id or a value outside the window returns `CRYPTO_ERR_INVALID_ARG` and
leaves the context uninitialised. Where an entry has no parameter selectable at
initialisation the slot is NULL; a keyed MAC has no `ctx_init_ex` in 1.0 because
its initialiser already takes the key and the table has no channel for both.

Semantics worth knowing:

- **Decapsulation never reports `CRYPTO_ERR_VERIFY`.** A malformed
  ciphertext yields `CRYPTO_OK` with a pseudorandom shared secret (FIPS 203
  implicit rejection, deterministic per (ct, sk) pair). The library does not
  act as a ciphertext-validity oracle.
- `sign_ml87` uses the empty context (FIPS 204 "pure" ML-DSA); the public
  API exposes no context parameter. `msg` may be `NULL` only when
  `msglen == 0`.
- `slh-dsa-sha2-256f` is FIPS 205 SLH-DSA-256f with SHA-2, the internal
  (context-free) form, and it signs deterministically: the same `(sk, msg)`
  pair yields the same 49856-byte signature, because the kernel derives `R`
  from `SK.prf` rather than drawing it from the RNG. Keygen is the only
  operation that consumes randomness (96 bytes), so
  `CRYPTO_ERR_RANDOM` can come from `keygen` only. The name spells the hash
  family because the SHAKE-256f variant is not registered: its audit ended
  `BLOCKED — ADDITIONAL EVIDENCE REQUIRED`.
- `slh-dsa-sha2-256f` is **integrated, not verified**: its constant-time
  campaign ended `CONDITIONAL — OWNER DECISION REQUIRED` and the remaining
  conditions are recorded in
  `audits/SLH-DSA-SHA2-256F-INTEGRATION-2026-12-06.md`. Shipping the algorithm
  does not close that audit.
- On `CRYPTO_ERR_RANDOM` (and other failures) all output buffers of the
  failed operation are zeroed before the error is returned; the OS RNG
  wrapper itself additionally scrubs the entire requested buffer on any
  system-level RNG failure with volatile stores (optimizer-proof; Windows
  and Linux paths alike).
- Overlap policy: `encaps` rejects ct/ss overlapping each other or pk;
  `decaps` rejects ss overlapping ct or sk; `sign` rejects sig overlapping
  msg or sk. Adjacent (touching, non-overlapping) buffers are accepted.

Registered algorithms (always built, fixed set):

| name | pk | sk | ct/ss | sig |
|------|----|----|-------|-----|
| `kem_ml1024` (ML-KEM-1024) | 1568 | 3168 | 1568 / 32 | — |
| `kem_sntrup1277`           | 2067 | 3059 | 1847 / 32 | — |
| `sign_ml87` (ML-DSA-87)    | 2592 | 4896 | — | 4627 |
| `slh-dsa-sha2-256f` (FIPS 205 SLH-DSA-256f, SHA2) | 64 | 128 | — | 49856 |

Which entries a build contains is a configuration decision, not a fixed set: by
default the registry is the whole 62 entries above, and `CRYPTO_ENABLE_<FAMILY>`,
`CRYPTO_ENABLE_<ALGORITHM>` and `CRYPTO_MINIMAL_BUILD` narrow it (see *Build
options*). `test_crypto` asserts the configured count exactly and
`test_composition` asserts that the shipped registry is exactly that
composition, so an entry that appears or disappears without the configuration
asking for it fails a suite rather than passing unnoticed. `test_abi` pins the
descriptor layout itself -- `sizeof(crypto_algorithm)` is 208, `param_table`
sits at 192 and `param_count` at 200, `ctx_init_ex` closes `crypto_hash_ops` and
`crypto_mac_ops`, and every enumeration member and capability bit keeps its
number -- so a reordered field fails the build on both compiler legs instead of
shipping as a silent source-compatible, binary-breaking change. The set built in
the default configuration of this tree, by registry type:

| type | names |
|------|-------|
| `rng` | `system-rng` — the operating-system CSPRNG (`crypto_random`, single-shot, no DRBG, no fallback, requests up to `0xFFFFFFFF` bytes, output fully zeroed on a system RNG failure) |
| `hash` | `blake2b`, `blake2s` |
| `xof` | `blake3`, `cshake128`, `cshake256`, `turboshake128`, `turboshake256`, `kt128`, `kt256` |
| `mac` | `blake2b-keyed`, `blake2s-keyed`, `blake3-keyed`, `siphash-2-4`, `kmac128`, `kmac256` |
| `kdf` | `blake3-derive-key` |
| `pbkdf` | `argon2id` (Raw derive, PHC encode and PHC verify) |
| `cipher` | `aes-128`, `aes-192`, `aes-256` (single-block), `xchacha20` (stream, 64-bit block counter) |
| `aead` | `aes-128-gcm`, `aes-192-gcm`, `aes-256-gcm`, `ascon-aead128`, `aegis-256`, `chacha20-poly1305`, `xchacha20-poly1305` |
| `fast_hash` | `xxh32`, `xxh64`, `xxh3-64`, `xxh3-128`, `rapidhash` — non-cryptographic, class N: no constant-time claim, no secret input is expected (owner decisions RD-2 and RD-9); `rapidhash` is one-shot only, because the pinned upstream revision has no streaming interface |
| `checksum` | `crc32`, `crc32c`, `crc64-xz` — unkeyed error-detection codes, class N: no constant-time claim and no secret input is expected (owner decisions RD-7 and RD-8). All three are one-shot and streaming, the tables are frozen `static const` words with no runtime generation and no initialization, and the catalogue parameters (polynomial, init, xorout, refin/refout, check value) are readable back from the descriptor. `crc64-xz` processes four bytes per step from a 4 x 256 slice-by-4 table |

Landed on 2026-12-05: `crc32`, `crc32c` (RD-7), `crc64-xz` (RD-8) and
`rapidhash` (RD-9). Landed on 2026-12-06: `aegis-256` (RD-5), `xchacha20` and
`xchacha20-poly1305` (RD-6).
`aes-128-gcm-siv` and `aes-256-gcm-siv` are EXCLUDED from the
planned composition by RD-4 (2026-12-06): every portable-C source of AES-GCM-SIV
reads AES and POLYVAL tables indexed by secret data (D-4), and the isolated
AWS-LC subset cannot be linked without TLS, mutexes and once-controls; the full
RFC 8452 KAT was not reproduced. `aes-192-gcm-siv` is not offered at all — the
considered upstream rejects a 24-byte key (`lib/src/aes_gcmsiv.c:163`) and
RFC 8452 defines only the 128- and 256-bit variants. `sha512-224` and
`sha512-256` are EXCLUDED from the planned composition by RD-3 (2026-12-05) and
are no longer counted as a coverage gap. The rows and reasons are in
`audits/FOUNDATION-INTEGRATION-REPORT-2026-12-05.md` §5.
`aegis-256` is the RFC 10032 variant with a 32-byte key, a 32-byte nonce and the
detached and combined forms of all four one-shot operations. It produces a
256-bit tag and accepts a 128-bit or 256-bit tag for verification: the two
lengths are different folds of the state, not truncations of one another, so the
accepted set is exactly `{16, 32}` and any other length is refused as
`CRYPTO_ERR_INVALID_ARG` rather than passed to the kernel — an upstream encrypt
call with, say, `maclen = 20` silently writes an all-zero tag and reports
success (`src/aegis256.c:400-402`).
`xchacha20` and `xchacha20-poly1305` are the draft-irtf-cfrg-xchacha
construction imported from libsodium (RD-6): the HChaCha20 subkey from the key
and `nonce[0:16]`, then ChaCha20 over `nonce[16:24]`. The cipher's `counter` is
the 64-bit ChaCha20 *block* index, not a byte offset, and a call is refused when
`ceil(len/64)` would carry it past 2^64; both entries are one-shot and support
in-place operation, which is the shape upstream itself uses. The AEAD has a
24-byte nonce, a 32-byte key and exactly one 16-byte tag, so `min_tag_size`,
`max_tag_size` and `tag_size` are equal and the accepted set is not a range. A
failed verification returns `CRYPTO_ERR_VERIFY` having written no plaintext and
having zeroed the plaintext span. Overlapping buffers are refused, including the
detached tag over the ciphertext it is returned beside, which is the one output
the tag step does not read. `sodium_init()`, runtime CPU detection and the
`*_keygen` entry points are not part of the imported closure (D-8, D-13).
Integrated from HACL* are `sha224`…`sha512`, `sha3-*`, `shake*`, `hmac-*`,
`hkdf-*`, `chacha20`, `poly1305` and `chacha20-poly1305`. See
`audits/FOUNDATION-BLOCKERS-2026-12-05.md` for what each blocker needs. A Foundation-OFF build registers the three
post-quantum algorithms and nothing else, which keeps the PQ artifacts
identical to the pre-Foundation library.

## Build

Requirements: CMake >= 3.24, a C17 compiler (GCC or Clang), Ninja or any
other generator.

### Supported platforms (owner decision D3, 2026-12-08)

The supported and promised platforms for this release are **Windows x86-64**
(MinGW-w64, UCRT) and **Linux x86-64**. No claim is made for 32-bit Windows
or Linux, or for any other architecture: those combinations are neither
verified nor covered by the test matrix, and absence of a claim is not a
statement that the code fails there. This is a policy about the verification
surface, not about the code: nothing restricts the sources architecturally
beyond what the contract already allows, the portable scalar backends remain
the build product for every registry entry, and no artificial
architecture-specific limitations are added. Only configurations actually
exercised in this environment are listed under "Verified configurations"
below.

```sh
cmake -B build -G Ninja
cmake --build build
ctest --test-dir build
```

Artifacts: `build/static/libcryptolab.a` and `build/shared/cryptolab.dll`
(Windows; on Linux `build/shared/libcryptolab.so.1.0.0` with
`SOVERSION 1`, SONAME `libcryptolab.so.1`). The library name is
`cryptolab` — deliberately NOT `crypto`, which collides with OpenSSL's
`libcrypto` on Debian. The public API symbols (`crypto_get_alg`,
`crypto_get_algorithms`) and the public header (`crypto.h`) keep their
names.

Version: `1.0.0-rc.1` — release candidate of the frozen ABI v1.0.0
(`project(cryptolab VERSION 1.0.0)` plus `CRYPTOLAB_RELEASE_CANDIDATE` in
`CMakeLists.txt`; the SONAME major matches the `CRYPTOLAB_1.0` symbol version).
The stable 1.0.0 is not declared until independent verification is closed, so
`CRYPTOLAB_VERSION` is reported as `1.0.0-rc.1` at configure time.

Install:

```sh
cmake --install build --prefix /usr/local
# -> /usr/local/include/crypto.h
# -> /usr/local/lib/libcryptolab.a
# -> /usr/local/lib/libcryptolab.so.0.1.0 + SONAME symlinks (Linux)
# -> /usr/local/bin/cryptolab.dll (Windows runtime)
```

Consumers link with `-lcryptolab` and include `<crypto.h>`. On Windows,
consumers of the **static** library must additionally link the system BCrypt
import library (`-lbcrypt`, needed for `BCryptGenRandom`); the shared library
carries that dependency itself.

Options:

| option | default | effect |
|--------|---------|--------|
| `CRYPTO_BUILD_TESTS` | ON | build the test suite |
| `CRYPTO_TEST_RNG` | OFF | test-only RNG hooks (fault injection, deterministic stream, call counter) for `test_rng_fail` / `test_differential` |
| `CRYPTO_SANITIZE_ADDRESS` | OFF | `-fsanitize=address` (requires a toolchain with the ASan runtime) |
| `CRYPTO_SANITIZE_UNDEFINED` | OFF | trap-mode UBSan (`-fsanitize=undefined -fsanitize-trap=undefined`); needs no runtime |
| `CRYPTO_STACK_USAGE` | OFF | `-fstack-usage` + `stack_analysis` test reporting per-operation total stack use |
| `CRYPTO_ENABLE_<FAMILY>` | ON | one option per registry family: `KEM`, `SIGN`, `RNG`, `HASH`, `XOF`, `MAC`, `KDF`, `PBKDF`, `CIPHER`, `AEAD`, `FAST_HASH`, `CHECKSUM`. `OFF` removes every entry of that family from the registry and drops the wrappers, kernels and adapters that then serve nothing |
| `CRYPTO_ENABLE_<ALGORITHM>` | unset (= ON) | one option per registry ID, the ID upper-cased with `-` written as `_` (`CRYPTO_ENABLE_SHA256`, `CRYPTO_ENABLE_SLH_DSA_SHA2_256F`). `OFF` removes that one entry. The C macro generated for the same ID carries an extra `ALG_` (`CRYPTO_ENABLE_ALG_SHA256`); the cache knob and the macro are different spellings |
| `CRYPTO_MINIMAL_BUILD` | empty | semicolon list of exact registry IDs; when set it alone decides the registry, which is how a minimal build is expressed without 62 flags |
| `CRYPTO_TEST_ORACLE_MONOCYPHER` | ON | link Monocypher into the test harness as an external differential oracle; never linked into the library, and inert (with a configure note) when the composition leaves out the entries its suites drive (default flipped from OFF on 2026-12-06, owner decision 2) |
| `CRYPTO_TEST_ORACLE_XZ_CRC64` | ON | link XZ's `crc64_small.c` into the test harness as the CRC-64/XZ differential oracle; never linked into the library, and inert (with a configure note) when no `crc64-xz` entry is built |
| `CRYPTO_TEST_ORACLE_LIBSODIUM_AEGIS` | ON | link libsodium's soft AEGIS-256 backend into the test harness as the AEGIS-256 differential oracle (owner decision RD-5); never linked into the library |

The three levels are read together, and the rules are stated once in
`cmake/CryptoComposition.cmake`: one record per registry ID with its family, its
wrapper component and its kernel group. Everything else — which sources are
compiled, which object targets reach the two libraries, which test suites are
registered, which third-party notices are installed and the generated
`crypto_composition.h` / `crypto_composition.json` that the C code and the gates
read — is derived from that list, so no algorithm set is written down twice. An
unknown `CRYPTO_ENABLE_*` name, an unknown or duplicated ID in
`CRYPTO_MINIMAL_BUILD`, a knob that contradicts the minimal list or a family
that is off while one of its algorithms is explicitly forced on is a CMake error,
never a silent narrowing. So is the retired monolithic `CRYPTO_FOUNDATION` switch:
it no longer exists, and ignoring one on the command line would give a build that
does not match the intent behind it (`cmake -U CRYPTO_FOUNDATION -B <build-dir>`
clears it out of a cache written before the change). The configure status line
labels the result `full`, `partial` or `minimal`.

What a configuration change never affects: the public header, the descriptor
layout, the ABI, and the two exported symbols. A disabled entry is absent from
`crypto_get_algorithms()` and `crypto_get_alg()` returns NULL for it.
`src/random.c` — the entropy bridge the kernels and adapters call — is compiled
in every configuration, including one with no `system-rng` entry, so switching
the public RNG off cannot break internal entropy acquisition.

`CMAKE_BUILD_TYPE` is left empty by default, which keeps the audited flag set
(`-O0` for own code, `-O3`/`-O2` for the kernel targets) exactly as in the
verified configurations. The validation matrix runs both
`-DCMAKE_BUILD_TYPE=Debug` and `=Release`; setting one adds `-DNDEBUG` to the
whole build, so results are recorded per build type.

Parameter sets are fixed at build time (`MLK_CONFIG_PARAMETER_SET=1024`,
`MLD_CONFIG_PARAMETER_SET=87`, `MLD_CONFIG_NAMESPACE_PREFIX=mld`). A wrong
or missing ML-KEM parameter set fails compilation via `#error` in
`src/adapters/sizes.h` (mlkem-native would otherwise silently build
ML-KEM-768); static assertions pin the FIPS 203/204 buffer sizes.

## Licensing

CryptoLab's own code — the public API and registry, the PQ adapters, the OS RNG
bridge, the Foundation common/wrapper code and the test harness — is Apache-2.0
(`LICENSE`). Imported upstream components keep their own licenses and notices;
`THIRD_PARTY_NOTICES.md` lists, for each of them, the upstream project, the
pinned revision, the license, the files taken and the local patches, and the
original notices ship inside `src/kernels/*/LICENSE` and, for the Foundation
layer, `src/foundation/upstream/*/`. Where a conservative reading of an
upstream grant requires more than the bundled file — dual-license texts, a
record of a choice exercised, or a manifest of what an upstream license file
says about files this repository does not ship — the additional text lives in
CryptoLab's own `licenses/` addenda directory (see `licenses/README.md`), and
only for the components the build actually links; imported trees are never
edited to carry them. A component that is planned
but not yet imported is marked as such in the notices, so the license
position is settled before code lands.

## Architecture

```
include/crypto.h            public API (single header)
src/crypto.c                immutable static registry, lookup
src/random.{c,h}            OS CSPRNG wrapper (+ CRYPTO_TEST_RNG test hooks)
src/cryptolab.def           Windows export list (2 symbols)
src/cryptolab.exports       Linux version script (2 symbols)
src/adapters/               thin validation layer over each kernel
src/kernels/                byte-identical kernel extractions (imported
                            upstream code: allocation inside it is permitted,
                            every other rule still applies)
src/foundation/common/      own Foundation helpers (cf_scrub, cf_ct_eq,
                            checked loads/stores, size and overlap checks) —
                            strict class, allocation ban applies
src/foundation/wrappers/    own per-component adapters onto the ops structs;
                            also where our own config/shim files for imported
                            components live, deliberately in the strict class
src/foundation/upstream/    imported Foundation upstream code, one directory
                            per component, each with a FOUNDATION_MANIFEST.json
                            (schema v3, owner decision RD-14) pinned by SHA-256
                            and checked by tests/verify_foundation.py, which can
                            also re-derive the upstream digests from the pinned
                            archives with --provenance <dir>
tests/                      functional tests, KAT/ACVP, differential harness,
                            static property checks (Python, stdlib only)
```

Kernel RNG isolation: every kernel TU is compiled with
`-Drandombytes=crypto_<kernel>_randombytes`, so no bare `randombytes`
symbol exists and no incompatible function-pointer types are formed. All
three bridges share the `int` contract: `int f(uint8_t*, size_t)` for
mlkem/mldsa, `int f(unsigned char*, unsigned long long)` for the
libntruprime glue (P2.1 patch). The bridges forward to `crypto_randombytes`.

## sntrup1277 RNG-error patch (P2.1)

The libntruprime 20260717 core originally consumed randomness through
`void randombytes(...)` with `void` keypair/enc, making an RNG failure
architecturally unobservable (P2 blocker B1; sntrup1277 was gated behind an
experimental option). The user-approved P2.1 patch changes only the error
contract: `randombytes`, `Short_random`, `Small_random`, `crypto_kem_keypair`
and `crypto_kem_enc` return `int`, every `randombytes` call site checks the
result, and failures propagate to `CRYPTO_ERR_RANDOM` (outputs zeroized by
the adapter). Cryptographic math, parameters, random-value distributions,
RNG consumption and data formats are unchanged — proven by the differential
test (65/65 byte-identical digests vs the P1 objects). `crypto_kem_dec`
remains deterministic and void.

Provenance: `src/kernels/sntrup1277/RNG_ERROR_PATCH.json` pins the pre-patch
and post-patch SHA-256 of the five touched files; the original
`EXTRACTION_MANIFEST.json` stays untouched. The re-CT-audit package for the
modified core is `audits/CT-AUDIT-P2.1.md` (static checklist + dynamic
re-run plan for the Debian harness); the re-audit itself is pending.

## Verified configurations (Windows 11 x64, MinGW-w64 UCRT)

Actually exercised in this environment; nothing else is claimed:

Counts recorded before 2026-12-07 were measured with `CRYPTO_FOUNDATION=ON` /
`OFF`, the monolithic switch the registry composition replaced. They are kept as
the evidence they are; the composition matrix below re-measures the same trees
under the family, algorithm and minimal-build options.

- Registry composition and the installed CMake package (re-measured 2026-12-08):
  36 freshly configured trees — the full 62-entry registry, each of the 12
  families disabled in turn, each family alone, six single-algorithm `OFF`s and
  five `CRYPTO_MINIMAL_BUILD` shapes — built and passed their suites with the
  registry count read from each tree's own `crypto_composition.json`; 15
  impossible configurations are refused at configure time by
  `cmake/CryptoComposition.cmake`, and that catalogue now replays inside
  `scripts/verify_matrix.sh`. The final matrix run is `MATRIX_OK`: eight
  configurations green (`gcc-debug`, `clang-debug`, `gcc-release`,
  `clang-release`, `clang-ubsan`, `clang-asan` at 51/51, `gcc-stack` 52/52,
  `gcc-testrng` 53/53), the 15 refusals, and both ABI rows exporting exactly
  `crypto_get_alg` and `crypto_get_algorithms`. The installed package resolves
  from a consumer project in both flavours and reports the same registry as the
  build (`check_package_config`, plus its fail-closed
  `check_package_config_selftest`); the consumer is built with the compiler,
  generator and C flags recorded in the tested tree's own cache, which is what
  makes the clang and sanitizer configurations meaningful rather than accidental.
  Evidence, limits and the owner decisions still open:
  `audits/API-SDK-FINALIZATION-2026-12-08.md`.

- GCC 16.2.0, default and Release builds (all three algorithms): 9/9
  (functional, threads, KAT/ACVP, provenance, no-alloc/globals/exports,
  infra negative controls). Those 9/9 counts are the PQ-only configurations;
  with the Foundation-bearing composition the same builds run 23 tests (see
  the Foundation matrix below; measured then with the switch the composition
  replaced).
- GCC 16.2.0, `CRYPTO_TEST_RNG=ON`: differential equivalence vs the P1
  FINAL-built objects, 65/65 digests (re-verified after the P5.1 scrub
  patch); RNG fault injection incl. every
  reachable sntrup1277 RNG call site (and the inv3 retry-loop site). In
  this configuration `test_rng_fail`/`test_differential` replace the
  production-library object checks, 9/9.
- GCC 16.2.0, `CRYPTO_STACK_USAGE=ON`: 10/10 incl. stack analysis.
- Clang 23.1.5 (`--target=x86_64-w64-mingw32`), Release: 9/9.
- Clang 23.1.5, `CRYPTO_SANITIZE_UNDEFINED=ON` (trap mode): 9/9.
- `cmake --install` verified to a local prefix (header, static archive,
  import library, DLL).
- Third-party C17 consumer (static and shared linking) verified end-to-end;
  static linking required `-lbcrypt` as documented above.
- `verify_sha256.py` with the P1 kernels tree: 171 files checked, 166
  cross-checked against the P1 sources, 0 mismatches.
- Production libraries contain no `CRYPTO_TEST_RNG` hook symbols and no
  bare `randombytes` symbol (verified via nm/objdump on the Release
  artifacts).
- ASan (clang 23, `--target=x86_64-w64-mingw32`,
  `-DCRYPTO_SANITIZE_ADDRESS=ON`): 23/23. The clang ASan runtime DLL lives
  under `F:/System/LLVM/lib/clang/<ver>/lib/windows`, not next to `clang.exe`,
  so the test processes need that directory on `PATH`;
  `ASAN_OPTIONS=allocator_may_return_null=1:detect_leaks=0` is used because
  LeakSanitizer does not exist on Windows. GCC ASan remains NOT verified —
  this MinGW build ships no ASan runtime.
- Current state (re-measured 2026-12-06 after the D-5/D-8 refinement):
  `build-found` (GCC, full composition, `CRYPTO_BUILD_TESTS=ON`, configured
  then with `CRYPTO_FOUNDATION=ON`) registers
  41 tests and all 41 pass. `check_portability` now reports 0 findings and
  `200 permitted kernel assembler region(s) across 8 kernel file(s)` over 139
  translation units, 32 permitted optimizer barriers and 109 library objects;
  `check_kernel_integrity` confirms 176 files under `src/kernels/` byte-identical
  to the pinned baseline `1efa11b8312e`. The same 41/41 holds for
  `build-m-clang-rel`, `build-m-ubsan` and `build-m-asan`; `build-off`
  (Foundation OFF) is 16/16; a fresh `CRYPTO_STACK_USAGE=ON` tree
  (`build-m-su2`) is 42/42 with `stack_analysis` passing. A fresh configure with
  the full composition yields `CRYPTO_TEST_ORACLE_MONOCYPHER:BOOL=ON`, so
  `test_oracle_monocypher` and `test_oracle_libsodium_xchacha` belong to the
  default suite; trees configured before the change keep their cached `OFF`
  until they are reconfigured. Full per-gate readings:
  `audits/FOUNDATION-INTEGRATION-REPORT-2026-12-05.md` §24.
- Current state (re-measured 2026-12-06 at HEAD `14ade57`, after the RD-10
  SLH-DSA-SHA2-256f import — this supersedes the counts in the previous bullet,
  which were recorded before that import): the full `scripts/verify_matrix.sh`
  run is green on all 8 configurations and both ABI steps, 42 tests per
  configuration and 43 in the `CRYPTO_STACK_USAGE` tree
  (`results/mingw64_nt-10.0-26300-x86_64-20261206T120442Z/`).
  `check_portability` reports 0 findings over 145 translation units (448 project
  sources reached), 32 permitted optimizer barriers, `200 permitted kernel
  assembler region(s) across 8 kernel file(s)` — unchanged, because the SLH
  kernel contains no assembler — and 114 library objects.
  `check_kernel_integrity` reports `188 file(s) byte-identical across 2
  baseline(s)`: `p1-kernel-import-2026-11-26@1efa11b8312e` (175 watched files —
  mlkem1024, mldsa87, sntrup1277) and
  `slh-dsa-sha2-256f-2026-12-06@0a7fabeab64c` (13 files). The ABI consumer now
  fingerprints the registry itself: `registry 62 entries, fingerprint
  7457081b5fc84bc5fed6e0620c6bd4074b97b77f417f13a162b066de8a12010a`, identical for
  GCC and Clang and for static and shared linkage. Earlier ABI lines labelled
  `88d4266f…` a registry digest; that value is `sha256("abcd")`, an API self-test,
  and never depended on the registry — see
  `audits/SLH-DSA-SHA2-256F-INTEGRATION-2026-12-06.md` §7.4. Full readings:
  `audits/DEBIAN-VALIDATION-PLAN-2026-12-06.md` §5 and §8.
- Foundation matrix (owner decision D-0 in force: the allocation ban binds
  CryptoLab's own components, imported upstream code may allocate): the
  8-component readings below were recorded before the xxHash import, when CTest
  held 23 tests -- GCC Debug/Release 23/23, Clang Debug/Release 23/23, Clang
  UBSan 23/23, Clang ASan 23/23, GCC `CRYPTO_STACK_USAGE=ON` 24/24, GCC
  `CRYPTO_TEST_RNG=ON` 23/23.
- After the libsodium XChaCha import (owner decision RD-6) the suite is 37 tests
  in a tree without the Monocypher oracle and 39 with it. Re-measured on
  2026-12-06: GCC (build-found) 36/37, Clang Release (build-m-clang-rel) 38/39
  and the two sanitizer trees `build-m-ubsan` / `build-m-asan` 38/39 each, the
  oracle and both libsodium suites passing under both sanitizers; the only
  failure in all four being `check_portability` with the same
  1 140 pre-existing sntrup1277 findings (the owner decision that closed later
  the same day, see the D-5/D-8 note above,
  `audits/D8-PORTABILITY-GATE-2026-12-05.md`) -- the libsodium closure adds no
  finding there (0 of 1 140) and no library object outside its own target.
  `test_foundation_libsodium` passes with 145 checks in both compilers,
  `check_libsodium_vectors` with its 4 published-vector groups,
  `test_oracle_libsodium_xchacha` with 23 differential checks against
  Monocypher 4.0.3, and `test_oracle_libsodium_aegis` is unaffected
  (`checks=22`). Foundation counts re-derived from the manifests on disk:
  13 components / 170 pinned files / 151 code files / 50 557 code lines /
  24 patched files under 23 patch IDs, and a registry of 58 Foundation IDs (61
  with the three PQ entries -- that was the count before the RD-10 SLH-DSA
  entry landed later the same day; the current totals are in the table above). Beyond the shipped gates, semantic preservation for
  this import was measured two more ways: the eight patched translation units
  versus their pristine originals in one process (968 byte-level assertions,
  identical output digests, zero `sodium_misuse`/`randombytes_buf`/
  `sodium_runtime_has_*` calls) and both sides re-anchored on
  draft-irtf-cfrg-xchacha-03 A.3, so the oracle agreement is with the
  specification and not only between two implementations.
- After the rapidhash import (owner decision RD-9) the suite is 28 tests.
  Re-measured on 2026-12-05: GCC default 27/28, GCC Release 27/28, Clang Release
  27/28, Clang UBSan 27/28, Clang ASan 27/28 and GCC `CRYPTO_STACK_USAGE=ON`
  27/28; GCC Debug 26/27 and Clang Debug 26/27 and `CRYPTO_TEST_RNG=ON` 26/27,
  those three trees not building the Monocypher oracle. Every one of those
  single failures is `check_portability` with the same 1140 sntrup1277 findings;
  rapidhash adds no finding (the header has no assembler, intrinsic, target
  attribute or CPU query, and `compile_commands.json` records no `RAPIDHASH_*`
  definition for the unit that includes it). `test_foundation_rapidhash` passes
  with 654 checks in all eight trees (GCC default, GCC Release, GCC Debug, Clang
  Release, Clang Debug, Clang UBSan, Clang ASan, GCC `CRYPTO_STACK_USAGE=ON`);
  the stack-usage record for the wrapper is 112 bytes for `cf_rapidhash_hash`
  and 128 bytes for `cf_rapidhash_hash_seeded`. The
  Foundation registry is 52 IDs (55 with the three PQ entries), the import is 10
  components / 107 upstream code files / 45 172 lines, and
  `nm --extern-only --defined-only` on the wrapper object lists exactly
  `cf_rapidhash_hash` and `cf_rapidhash_hash_seeded`.
- After the checksum import (owner decisions RD-7 and RD-8) the suite is 31
  tests. Two of them are new to the family: the CTest gate `check_crc_tables`,
  which runs `tests/foundation/data/crc/gen_crc_tables.py check` to re-derive
  every table word and compare each header byte for byte, and
  `test_oracle_xz_crc64`, the live differential against XZ's own
  `crc64_small.c` (owner decision D-3, test subsystem only). Re-measured on
  2026-12-05: GCC default 30/31, GCC Release 30/31, Clang Release
  30/31, Clang UBSan 30/31, Clang ASan 30/31 and GCC `CRYPTO_STACK_USAGE=ON`
  30/31; GCC Debug 29/30, Clang Debug 29/30 and `CRYPTO_TEST_RNG=ON` 29/30,
  those trees not building the Monocypher oracle. `build-off` (Foundation OFF)
  is unchanged at 13/14; the XZ oracle option reports that it has no subject
  there and is not built. The single failure in every tree is still
  `check_portability` with the same 1140 sntrup1277 findings; neither the libcrc
  files nor the XZ oracle adds a finding or a library object — three libcrc
  files are reported as "imported source(s) not part of this configuration" and
  the oracle objects are harness-classified. `test_foundation_crc` passes with
  4 290 checks in all nine Foundation trees and `test_oracle_xz_crc64` with 130;
  the stack-usage records for `cf_crc.c` peak at 96 bytes
  (`cf_crc64_slice4`, the slice-by-4 core), the fifteen wrapper symbols are
  `cf_`-prefixed and the library exports are unchanged at `crypto_get_alg` and
  `crypto_get_algorithms`. `nm` over the shipped static library and DLL lists no
  `lzma_` symbol of any kind. The Foundation registry is 55 IDs (58 with the
  three PQ entries), the import is 11 components / 112 upstream code files /
  45 645 lines, of which libcrc is 5 files / 473 lines held only as the
  development-time table generator; separately, `tests/oracle/xz-crc64/` holds
  the test-only differential oracle: 2 byte-identical XZ files (580 lines), the
  0BSD licence text, and a 44-line CryptoLab shim `check.h` that replaces
  `common.h`/`mythread.h` so no XZ infrastructure is imported (RD-8).
- After the xxHash import the suite was 27 tests. Re-measured on 2026-12-05 in
  this environment: GCC (default build type) 26/26 and Clang Release 26/26 with
  `check_portability` excluded, which is the only failure and reports the 1140
  pre-existing live-assembler findings inside
  `src/kernels/sntrup1277/src-libntruprime/cryptoint/` (resolved the same day by
  the D-5/D-8 refinement above, see
  `audits/D8-PORTABILITY-GATE-2026-12-05.md`); xxHash adds no finding there.
  The Clang UBSan and Clang ASan trees were rebuilt with the new component and
  pass `test_foundation_xxhash` (586 checks) and `test_crypto`; their full
  27-test runs belong to the stage-5 matrix. 51 Foundation registry IDs at that
  point, 9 upstream components pinned by
  `src/foundation/upstream/*/FOUNDATION_MANIFEST.json`. No constant-time audit
  has been run for this layer; see
  `audits/FOUNDATION-INTEGRATION-REPORT-2026-12-05.md` §20, §21 and §32.
- External differential oracle (owner decision D-3, RD-1): Monocypher 4.0.3 at
  `ab2b16dd619ad5f6979a4fbe69cfa324a6fcc35f`, imported byte-identically into
  `tests/oracle/monocypher/` and pinned by `ORACLE_MANIFEST.json` (licence:
  dual 2-clause BSD OR CC0-1.0, text reproduced with the import). It is a
  test-subsystem dependency only: the `crypto_oracle_monocypher` object target
  is linked into `test_oracle_monocypher` and into nothing else, and
  `check_static_link.py` fails with `ORACLE-SYMBOL` if any symbol the manifest
  lists is defined by a library object. Six registry operations have a
  semantically matching Monocypher counterpart and are compared there --
  blake2b, blake2b-keyed, poly1305, chacha20, chacha20-poly1305 and the argon2id
  derive path (3 644 checks: one-shot, streaming, boundary sizes, parameter and
  nonce sweeps, plus negative and limit-rejection controls). Argon2 PHC
  encode/verify has no Monocypher 4.0.3 counterpart and stays covered by the
  RFC 9106 reference vectors; the excluded rows and their reasons are in the
  header of `tests/foundation/test_oracle_monocypher.c` and in the manifest.
  Since 2026-12-06 (owner decision 2) the oracle is built by default whenever
  the registry composition links the code it compares; since 2026-12-07 that is
  the composition itself rather than a switch.
  `-DCRYPTO_TEST_ORACLE_MONOCYPHER=OFF` opts out, and a composition without
  those components prints that the option has no effect and registers no oracle
  test. A differential oracle for the remaining Foundation rows has not
  been run.
  Re-verified 2026-12-05 with full configure→build→ctest cycles for the three
  configurations whose earlier records were contradictory or unattested: Clang
  UBSan 23/23, Clang ASan 23/23 (`test_foundation_hacl_stream` passes with
  `checks=1010 fails=0`), GCC stack-usage 24/24 including a per-test
  `stack_analysis` record. Protocols: `.scratch/reverify-20261205.log`, with the
  superseded logs kept in `.scratch/forensics-20261205/`.
- Second differential oracle (owner decision RD-8, using the D-3 mechanism): XZ
  5.8.2beta at `4ff438ec456af147cd881dc2e168c7d555ef5b51`, files
  `src/liblzma/check/crc64_small.c` and `src/liblzma/check/crc64_table_le.h`
  imported byte-identically into `tests/oracle/xz-crc64/` and pinned by
  `ORACLE_MANIFEST.json` (licence: 0BSD, text reproduced with the import). Like
  Monocypher it is a test-subsystem dependency only: the
  `crypto_oracle_xz_crc64` object target is linked into
  `test_oracle_xz_crc64` and into nothing else, `check_static_link.py` excludes
  the two `lzma_*` symbols the manifest lists and reports `ORACLE-SYMBOL` if a
  library object defines one, and the shipped `libcryptolab.a` / `cryptolab.dll`
  contain no `lzma_` symbol. `crc64_small.c` needs exactly one header from
  liblzma, `check.h`, and the CryptoLab-authored shim of that name supplies only
  what the module uses — `stdint/stddef/stdbool` in place of `common.h`, a plain
  `LZMA_API(type)` instead of the export machinery, and `mythread_once(f)` as an
  unconditional `(f())` instead of `mythread.h`, with
  `HAVE_FUNC_ATTRIBUTE_CONSTRUCTOR` left undefined. The comparison is therefore
  against a genuinely independent implementation: XZ's module builds its own
  256-word table at run time and steps one byte at a time, while `cf_crc.c` uses
  the frozen 4 x 256 slice-by-4 table. The upstream `crc64_table_le.h` is not
  compiled into the oracle at all; `test_crc.c` includes it to compare all 1 024
  shipped words against upstream's word for word. The comparison is 130 checks:
  32 one-shot lengths, 18 streaming cut points on a 1 023-byte buffer, a
  byte-wise chain against one call, and the catalogue vectors. Enable with
  `-DCRYPTO_TEST_ORACLE_XZ_CRC64=ON` in a composition that includes the
  CHECKSUM family; in one that does not, the option has no subject, so CMake
  says so and turns it off rather than failing the configure. No upstream XZ build system, header
  tree or infrastructure is imported: the single CryptoLab-authored shim
  `check.h` in that directory supplies the macros `crc64_small.c` expands, and
  `test_oracle_xz_crc64.c` declares the `lzma_crc64` prototype itself.

Linux (getrandom path) compiles by construction (`#error` guard, syscall
loop per the same design), but was NOT exercised in this environment.

## Security limitations

- ML-DSA-87 is integrated per its upstream security classification
  **APPROVED_WITH_LIMITATIONS** — the full original text, including all
  limitations and re-audit conditions, is carried in
  `src/kernels/mldsa87/SECURITY_CLASSIFICATION.md`. Read it before relying
  on ML-DSA-87.
- **sntrup1277 performs no public-key validation.** `encaps` with a
  malformed or hostile pk still returns `CRYPTO_OK` and writes deterministic
  ct/ss derived from that input (upstream libntruprime semantics; unlike
  ML-KEM, which validates pk and reports `CRYPTO_ERR_INTERNAL`). Callers
  must authenticate the public key through an outer protocol; the KEM's
  IND-CCA argument assumes an honest pk. Decapsulation of a malformed ct
  remains `CRYPTO_OK` with a deterministic per-(ct, sk) key (implicit
  rejection inside the core).
- The deterministic RNG stream behind `CRYPTO_TEST_RNG` is a counter-based
  test helper, NOT a secure RNG; production builds must be compiled without
  that option (test hooks do not exist in that configuration).
- The sntrup1277 core carries the P2.1 RNG-error patch and the P5.1/P5.2
  secret-scrubbing patches (see above); the dynamic re-CT-audit of the
  patched core is pending — until it completes, treat sntrup1277 as
  pending re-audit, see `audits/CT-AUDIT-P2.1.md` (§1.6 documents the P5.1
  delta, §1.7 the P5.2 nested-translation-unit delta).
- Temporary secret material in kernel stack frames is inventoried in
  `audits/SECRET-TEMP-INVENTORY-P3.1.md`; mlkem/mldsa scrub their
  intermediates by construction (FIPS 203 §3.3), and the sntrup core now
  scrubs all secret-derived stack buffers in kem.c and in the eight nested
  translation units via the P5.1/P5.2 patches (volatile stores,
  optimizer-confirmed at -O2/-O3 for GCC and Clang). Register/scalar/spill
  residues that portable C cannot address remain a documented standard
  limitation (see `EXTENDED_SCRUB_PATCH.json`, `residual_limitations`).
