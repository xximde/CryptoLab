# CryptoLab

A minimalist, allocation-free C17 cryptographic library integrating four
post-quantum kernels and a broad symmetric/hash/KDF Foundation layer behind a
single static registry and two exported entry points.

**Status:** 1.0.0-rc.1 — development. Not independently verified for production
use. No formal constant-time or side-channel assurance is claimed. See
[Security limitations](#security-limitations).

## Algorithms

| Category | Entries |
|---|---|
| KEM | ML-KEM-1024, sntrup1277 |
| Signatures | ML-DSA-87, SLH-DSA-SHA2-256f (pure FIPS 205) |
| Hashes | SHA-2 (224/256/384/512), SHA-3 (224–512), SHAKE, BLAKE2b/s, BLAKE3, cSHAKE, TupleHash, TurboSHAKE |
| MAC | HMAC (SHA-2, SHA-3), Poly1305, BLAKE2b/s-keyed, BLAKE3-keyed, SipHash-2-4, KMAC |
| AEAD | AES-GCM (128/192/256), ChaCha20-Poly1305, XChaCha20-Poly1305, Ascon-AEAD128, AEGIS-256 |
| Stream | ChaCha20, XChaCha20 |
| Block cipher | AES-128/192/256 (ECB/CBC/CTR via BearSSL) |
| KDF | HKDF (SHA-256/384/512), BLAKE3-derive-key |
| PBKDF | Argon2id |
| Non-crypto hash | xxHash32/64, XXH3-64/128, RapidHash |
| Checksum | CRC32, CRC32C, CRC64-XZ |
| Random | System CSPRNG (getrandom/BCryptGenRandom) |

Total: 62 registry entries across 12 families.

The set is configurable at build time via `CRYPTO_MINIMAL_BUILD`. Each entry is
a descriptor of fixed size; no algorithm allocates a caller-visible buffer.

## Guarantees

- C17, `CMAKE_C_EXTENSIONS OFF`, `-pedantic-errors` for all CryptoLab-authored
  code. Imported upstream retains its native dialect.
- No dynamic allocation in CryptoLab's own layer (wrappers, registry, adapters,
  RNG bridge, test harness). Upstream kernels may allocate internally.
- No threads, no mutable global state, no TLS, no hidden contexts, no mandatory
  init/deinit, no `abort()`/`exit()`/`signal()`.
- No external runtime dependencies beyond the OS CSPRNG.
- Exactly two exported symbols: `crypto_get_alg`, `crypto_get_algorithms`.
- All output buffers are caller-provided.
- The public API never asks the caller to free anything.

## Build

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
ctest --test-dir build --output-on-failure
```

Requirements: CMake >= 3.20, C17 compiler (GCC >= 12 or Clang >= 15),
Python 3 (for the property-gate suite; not needed with `CRYPTO_BUILD_TESTS=OFF`).

Supported platforms: Windows x86-64, Linux x86-64.

### Configuration options

| Option | Default | Purpose |
|---|---|---|
| `CRYPTO_BUILD_TESTS` | ON | Build test executables and register CTest |
| `CRYPTO_TEST_RNG` | ON | Deterministic RNG for tests |
| `CRYPTO_MINIMAL_BUILD` | (full) | Restrict to a named algorithm subset |
| `CRYPTO_STACK_USAGE` | OFF | Emit `-fstack-usage` records |
| `CRYPTO_SANITIZE_UNDEFINED` | OFF | Enable UBSan |
| `CRYPTO_SANITIZE_ADDRESS` | OFF | Enable ASan |

## Usage

```c
#include <crypto.h>
#include <stdio.h>

int main(void) {
    const crypto_algorithm *sha = crypto_get_alg("sha256");
    if (!sha) return 1;

    unsigned char out[32];
    const unsigned char msg[] = "hello";
    if (sha->hash.hash(out, sizeof out, msg, sizeof msg - 1) != CRYPTO_OK)
        return 1;

    for (int i = 0; i < 32; i++) printf("%02x", out[i]);
    printf("\n");
    return 0;
}
```

Compile: `cc -std=c17 -Iinclude -o demo demo.c build/libcryptolab.a`

## Documentation

Full algorithm descriptions, parameter tables, error semantics, streaming
context lifecycle and examples are in the
[DOCS-Web reference](https://cryptolab.docs/). This README is the repository
overview only.

## Security limitations

- No independent formal verification of constant-time behaviour across all
  primitives. Some wrappers carry optimizer barriers proven by disassembly;
  the coverage is partial and per-component.
- KAT vectors confirm functional correctness on the tested platform and
  compiler; they do not exclude timing, power or fault side channels.
- Physical attacks, remote timing, fault injection and algorithmic cryptanalysis
  are outside scope.
- The library targets the portable scalar backend. Hardware-accelerated paths
  are disabled and not subject to these statements.

## Licensing

CryptoLab's own code: Apache License 2.0 (see `LICENSE`).

Imported upstream components retain their original licenses, listed in
`licenses/THIRD_PARTY_NOTICES.md`. The install SDK ships every upstream notice
regardless of the build composition.

## Repository layout

```
cmake/          Build-system helpers (composition, toolchain)
include/        Public headers (crypto.h)
licenses/       License addenda and third-party notices
scripts/        Developer verification scripts
src/            Source: adapters, foundation, kernels, random
tests/          Test harness, KAT data, property gates
```
