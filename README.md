# CryptoLab

A minimalist cryptographic library. The current release integrates three
post-quantum kernels (ML-KEM-1024, sntrup1277, ML-DSA-87) behind a
two-function C API. Hash functions, symmetric encryption, AEAD and KDFs will
join the same registry in later releases; the registry architecture already
supports additional primitive categories.

## Guarantees and constraints

- C17, portable reference C only, no compiler-specific extensions.
- No dynamic allocation (including inside the kernels), no threads, no
  mutable global state, no TLS, no hidden contexts, no mandatory
  initialization or deinitialization.
- All output buffers are caller-provided with sizes taken from the
  descriptors; the library never allocates and never grows buffers.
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
  math untouched, differential test 65/65 after the patches). See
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
               CRYPTO_ERR_INTERNAL = -4 } crypto_status;

const crypto_algorithm *crypto_get_alg(const char *name);
const crypto_algorithm *crypto_get_algorithms(size_t *count);
```

`crypto_algorithm` carries `name`, `type` (KEM or SIGN), key sizes and an
ops union:

- KEM: `keygen(pk, sk)`, `encaps(ct, ss, pk)`, `decaps(ss, ct, sk)`,
  `ciphertext_size`, `shared_secret_size`.
- Signature: `keygen(pk, sk)`, `sign(sig, msg, msglen, sk)`,
  `verify(sig, msg, msglen, pk)`, `signature_size`.

Status codes:

| code | meaning |
|------|---------|
| `CRYPTO_OK` | success |
| `CRYPTO_ERR_INVALID_ARG` | NULL or overlapping buffers |
| `CRYPTO_ERR_RANDOM` | the OS random source failed; outputs are zeroed |
| `CRYPTO_ERR_VERIFY` | signature verification failed (signatures only) |
| `CRYPTO_ERR_INTERNAL` | kernel-level invariant violation |

Semantics worth knowing:

- **Decapsulation never reports `CRYPTO_ERR_VERIFY`.** A malformed
  ciphertext yields `CRYPTO_OK` with a pseudorandom shared secret (FIPS 203
  implicit rejection, deterministic per (ct, sk) pair). The library does not
  act as a ciphertext-validity oracle.
- `sign_ml87` uses the empty context (FIPS 204 "pure" ML-DSA); the public
  API exposes no context parameter. `msg` may be `NULL` only when
  `msglen == 0`.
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

## Build

Requirements: CMake >= 3.24, a C17 compiler (GCC or Clang), Ninja or any
other generator. Windows (MinGW-w64, UCRT) and Linux are targeted; only
configurations actually exercised in this environment are listed under
"Verified configurations" below.

```sh
cmake -B build -G Ninja
cmake --build build
ctest --test-dir build
```

Artifacts: `build/static/libcryptolab.a` and `build/shared/cryptolab.dll`
(Windows; on Linux `build/shared/libcryptolab.so.0.1.0` with
`SOVERSION 0`, SONAME `libcryptolab.so.0`). The library name is
`cryptolab` — deliberately NOT `crypto`, which collides with OpenSSL's
`libcrypto` on Debian. The public API symbols (`crypto_get_alg`,
`crypto_get_algorithms`) and the public header (`crypto.h`) keep their
names.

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

Parameter sets are fixed at build time (`MLK_CONFIG_PARAMETER_SET=1024`,
`MLD_CONFIG_PARAMETER_SET=87`, `MLD_CONFIG_NAMESPACE_PREFIX=mld`). A wrong
or missing ML-KEM parameter set fails compilation via `#error` in
`src/adapters/sizes.h` (mlkem-native would otherwise silently build
ML-KEM-768); static assertions pin the FIPS 203/204 buffer sizes.

## Architecture

```
include/crypto.h            public API (single header)
src/crypto.c                immutable static registry, lookup
src/random.{c,h}            OS CSPRNG wrapper (+ CRYPTO_TEST_RNG test hooks)
src/cryptolab.def           Windows export list (2 symbols)
src/cryptolab.exports       Linux version script (2 symbols)
src/adapters/               thin validation layer over each kernel
src/kernels/                byte-identical kernel extractions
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

- GCC 16.2.0, default and Release builds (all three algorithms): 9/9
  (functional, threads, KAT/ACVP, provenance, no-alloc/globals/exports,
  infra negative controls).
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
- ASan: NOT verified — neither the GCC/MinGW toolchain nor the installed
  LLVM distribution ships an ASan runtime here (link fails); must be run in
  an environment that provides one.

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
