# Foundation integration — group brief (wave 1)

Working document for the parallel import groups of §20 of the Foundation
Integration specification. The integrator (main session) owns `include/crypto.h`,
`src/crypto.c`, the root `CMakeLists.txt`, the shared manifests and the shared
gates. Group agents own only the directories named in their assignment.

## 0. Ground truth locations

| item | path |
|---|---|
| library repo | `H:\code\Projects\CryptoLab` |
| public API contract | `H:\code\Projects\CryptoLab\include\crypto.h` (read §"Foundation" comments and the ops structs) |
| own helpers | `H:\code\Projects\CryptoLab\src\foundation\common\cf_util.h` / `.c` |
| manifest gate + schema | `H:\code\Projects\CryptoLab\tests\verify_foundation.py` |
| allocation gate | `H:\code\Projects\CryptoLab\tests\check_noalloc.py` |
| mutable-global gate | `H:\code\Projects\CryptoLab\tests\check_globals.py` |
| static-link gate | `H:\code\Projects\CryptoLab\tests\check_static_link.py`, `tests\static_link_baseline.json` |
| PQ adapter example | `H:\code\Projects\CryptoLab\src\adapters\` , `src\crypto.c` |
| extracted upstreams (read-only) | `F:\proj\pq\upstream-refs\foundation\dl\<component>\` |

Toolchain on this host: GCC 16.2.0 (MinGW-w64 UCRT, `gcc`), Clang 23.1.5
(`clang`, needs `-target x86_64-w64-mingw32`), Python 3.14 (`python`).
No sanitizer runtime in GCC; Clang UBSan works in trap mode. There is no Linux
and no WSL on this host: everything you verify is Windows-only, and that must
be stated in your report.

## 1. Rules that bind every group

1. **D-0 allocation scope.** CryptoLab's own code (`src/crypto.c`,
   `src/adapters/`, `src/random.c`, `src/foundation/common/`,
   `src/foundation/wrappers/`, `tests/`) must stay allocation-free. Imported
   upstream code under `src/foundation/upstream/` may allocate; that is allowed
   and must be *documented* in the manifest, not removed. Never add allocator
   hooks, slicing, or a shim allocator just to make an upstream allocation-free.
   OOM is reported through `CRYPTO_ERR_MEMORY`, never converted into `abort()`.
2. **D-2 language.** Own code: strict C17, compiled with `-pedantic-errors
   -Wall -Wextra -Werror` in this project. Upstream code may need documented
   per-target relaxations — those go in the root CMakeLists (integrator's job)
   and must be listed in your report with the exact warning that forces them.
3. **D-8 portability.** Portable reference C only. No assembly, no intrinsics,
   no `__attribute__((target(...)))`, no `#pragma GCC target`, no
   `__builtin_cpu_supports`, no runtime CPU dispatch, no AES-NI/AVX/NEON/GFNI
   paths. `tests/verify_foundation.py` rejects these in imported files.
4. **D-7 namespacing**, in this priority order:
   (a) an upstream-provided mechanism (`-DXXH_NAMESPACE=`,
   `MLK_CONFIG_NAMESPACE_PREFIX`-style defines, `Hacl_` prefixes that already
   exist), (b) compile definitions we supply, (c) a minimal documented patch.
   Mass renaming is forbidden. Every *own* internal symbol must start with
   `cf_`. Global symbols that stay unprefixed must be added to
   `tests/static_link_baseline.json` — the integrator does that, you just
   report the measured prefixes.
5. **D-10 registry shape.** Descriptors are `static const` in `src/crypto.c`,
   the lookup is by string name, exactly two symbols are exported. Wrappers
   therefore expose plain functions plus context-size/alignment macros; they
   never build descriptors themselves and never register anything.
6. **Buffer contract.** All buffers caller-provided. Validate before computing,
   in this order: NULL/pointer sanity → sizes → overlap → then the kernel call.
   `msg`/`in` may be NULL only when the length is 0. On any error the output
   buffer must not contain partial material: zero it (`cf_scrub`) and return.
   Never return unauthenticated plaintext from an AEAD decrypt: on tag mismatch
   scrub the plaintext output and return `CRYPTO_ERR_VERIFY`.
7. **Context contract (D-13).** Context memory belongs to the caller; the
   wrapper never allocates it, never stores a pointer to it in a global, and
   never requires an init function to have run. `ctx_clear` must scrub the whole
   context with volatile stores. Use-after-finalize must return
   `CRYPTO_ERR_CONTEXT`, double-finalize likewise.
8. **Scrubbing.** Any stack or heap buffer that ever held key material, a
   password, an intermediate hash state or a plaintext must be scrubbed on every
   exit path.
9. **Forbidden algorithms** (spec §6): no RSA/DH/DSA/ECDH/ECDSA/X25519/X448/
   Ed25519/Ed448, no MD5, SHA-1, DES/3DES, RC4, PBKDF1/HMAC-DRBG/CTR-DRBG/
   Hash-DRBG, no scrypt, no wyhash, no MurmurHash3, no AEGIS-128L, no CBC/ECB/
   CFB/OFB/CTR as public modes. If an upstream file drags in one of these, do
   not import that file.
10. **Do not touch** `src/kernels/**`, `src/adapters/**`, `src/crypto.c`,
    `include/crypto.h`, the root `CMakeLists.txt`, `tests/*.py`, the existing
    `build-*` directories, or another group's directories. Do not run
    `cmake`, `ctest`, `git commit`, `git push`, `git checkout`, `git stash`.

## 2. Directory layout each group produces

```
src/foundation/upstream/<comp>/           byte-identical imported files
src/foundation/upstream/<comp>/FOUNDATION_MANIFEST.json
src/foundation/upstream/<comp>/LICENSE    upstream license text (verbatim)
src/foundation/upstream/<comp>/PATCHES/   only if a documented patch exists
src/foundation/wrappers/<comp>/cf_<comp>.c
src/foundation/wrappers/<comp>/cf_<comp>.h
tests/foundation/test_<group>.c
```

Manifest schema (version 3, normalised under owner decision RD-14 and enforced
by `tests/verify_foundation.py`):

```json
{
  "schema_version": 3,
  "component": "<directory name>",
  "upstream": "<canonical project name>",
  "url": "https://github.com/...",
  "version": "<release identifier or null>",
  "revision": "<full 40-char commit sha, or null for an archive release>",
  "archive_sha256": "<64-hex digest of the archive actually obtained>",
  "license": "<SPDX-ish>",
  "namespace_mechanism": "what keeps these symbols apart (D-7)",
  "portability": "which files were taken and why the SIMD ones were not (D-8)",
  "allocation": {
    "alloc_policy": "...", "oom_channel": "...", "ownership": "...",
    "lifecycle": "...", "freeing": "...", "partial_init_handling": "...",
    "secret_scrubbing": "...", "resource_limits": "..."
  },
  "provenance": {
    "source": "git | archive", "method": "how the pin was established",
    "verified_on": "YYYY-MM-DD", "evidence": "...", "bundle": "<archive name>",
    "archive_url": "...", "archive_bytes": 0, "version_note": "required if version is null"
  },
  "patches": [
    { "id": "CL-<COMP>-NN", "patch_file": "PATCHES/CL-<COMP>-NN.patch",
      "sha256_patch": "...", "files": ["<imported path>"], "reason": "...",
      "kind": "CryptoLab-authored patch record; no upstream counterpart" }
  ],
  "files": [
    { "path": "Hacl_Hash_SHA2.c", "upstream_path": "dist/gcc-compatible/Hacl_Hash_SHA2.c",
      "sha256_upstream": "...", "sha256_final": "...", "status": "identical" }
  ]
}
```

`status` is `"identical"` (then both hashes are equal) or `"patched"` (then they
differ, and the entry carries `patch_ids` naming the `patches[]` records that
produced `sha256_final`). Every regular file below the component directory other
than the manifest itself must appear either in `files` or as a `patch_file`, so
neither an imported byte nor a patch record can go undeclared. The field set is
closed: an unrecognised key is a gate failure, which is what keeps the manifest
from becoming an exemption channel.

Pin semantics are RD-14's: a Git source carries the full commit SHA in
`revision`; an archive release carries `version` + the canonical URL +
`archive_sha256` and leaves `revision` null. An archive digest is never written
into `revision` (BearSSL 0.6 was recorded that way in version 2 and the
validator now rejects it).

`tests/verify_foundation.py --provenance <dir>` goes one step further than the
schema check: it recomputes `archive_sha256` from the bundle in `<dir>` and
compares every `sha256_upstream` against the declared `upstream_path` member of
that archive, so the origin claim is reproducible offline. A component whose
bundle is absent is reported as `SKIP`, never as verified.

Build the manifest with a script, never by hand — the hashes must be real.

## 3. What each group returns to the integrator

A single report containing:

1. files imported (with upstream revision and license), patches applied and why;
2. the wrapper's public surface: every `cf_` function signature, the context
   size/alignment macros, and the capability bits you recommend per algorithm;
3. the exact GCC/Clang command lines you used to compile and run the tests, plus
   the verbatim test output;
4. the `crypto_algorithm` entries you expect in `src/crypto.c` (one code block
   per registry ID, matching the ops struct field order exactly);
5. the CMake block you would add (target name, sources, include dirs, defines,
   per-target warning relaxations) — the integrator applies it;
6. any deviation, unresolved risk, or rule you could not satisfy. Do not paper
   over a problem: a `BLOCKED` line with evidence is worth more than a green
   test that hides a violation.

Compile directly with `gcc`/`clang` into a scratch directory of your own
(e.g. `H:\code\Projects\CryptoLab\.scratch\<group>\`). Do not use the shared
`build-*` trees.

## 4. Group assignments

### Group B — HACL* (`upstream/hacl/`)

Pinned: `hacl-star/hacl-star` @ `f557259007db9933442dde10aa995c1b00bd3446`.
Take the KaRaMeL C output from `dist/gcc-compatible/` only, for:
`Hacl_Hash_SHA2.c` (sha224/256/384/512), `Hacl_Hash_SHA3.c` (sha3-224/256/384/
512, shake128/256), `Hacl_HMAC.c`, `Hacl_HKDF.c`, `Hacl_Chacha20.c`,
`Hacl_Poly1305.c` or `Hacl_MAC_Poly1305.c`, `Hacl_AEAD_Chacha20Poly1305.c`,
plus whatever `include/` headers and `KreMLin` support files those need
(`krml/internal/*.h`, `lib/Memzero0` is **not** acceptable — see below).
Never take a `*_Vec*`, `*_Simd*` or `Hacl_Hash_Blake2*` file (D-8, and BLAKE2
belongs to group D).
Known traps: HACL* emits `KRML_HOST_EXIT` / `exit()` in `Creduce`/`Fail`
shims — neutralize with the own fail-stop documented in
`audits/FOUNDATION-BLOCKERS-2026-12-05.md` §"additional findings" (a `_Noreturn`
`cf_krml_exit_guard` in `src/foundation/wrappers/hacl/`), never by importing
something that calls `exit`. Memzero: provide `Lib_Memzero0_memzero` yourself in
the wrapper directory calling `cf_scrub`; do not import upstream `Memzero0.c`
(Windows `Lib_Memzero0.c` pulls `<windows.h>`). `sha512-224`/`sha512-256`:
confirmed absent in this HACL* revision. Closed by RD-3 on 2026-12-05: both are
EXCLUDED from the planned composition, so no entry point is being sought and no
source is imported for them.

### Group C — XKCP (`upstream/xkcp/`)

Pinned: `XKCP/XKCP` @ `d789b57c26dd7d5f628f7527c2bd006bc33b6a93`.
Use `src/HEAD` (or `Standalone/`) portable C for KeccakP-1600 and the Simple/Kangaroo
APIs: cSHAKE128/256, KMAC128/256, TurboSHAKE128/256, KT128, KT256, and the
streaming absorb/squeeze lifecycle. XKCP's build system generates the low-level
permutation; take the portable `.c` variants only, never the `.S` files.
XKCP needs a `config.h` declaring `XKCP_has_KeccakP1600` — write that ourselves
and keep it in `src/foundation/wrappers/xkcp/` so it stays in the strict "own"
class, per the blocker report.

### Group D — BLAKE2 + BLAKE3 + SipHash

* BLAKE2: `BLAKE2/BLAKE2` @ `ed1974ea83433eba7b2d95c5dcd9ac33cb847913`,
  `ref/blake2.h`, `ref/blake2-impl.h`, `ref/blake2b-ref.c`, `ref/blake2s-ref.c`
  only (no SIMD, no bp/sp/xb/xs unless you can prove the portable variant).
  Provides `blake2b`, `blake2s`, `blake2b-keyed`, `blake2s-keyed`.
* BLAKE3: `BLAKE3-team/BLAKE3` @ `3d2992d47ca48a023da9f20dd458d1dadc3ab895`,
  `c/blake3.c`, `c/blake3.h`, `c/blake3_impl.h`, `c/blake3-portable.c`
  (the file is `blake3_portable.c` in that tree — verify the name).
  **Drop `c/blake3_dispatch.c`** (CPUID + `g_cpu_features` mutable global) and
  write an own portable dispatch shim in `src/foundation/wrappers/blake3/`.
  Provides `blake3`, `blake3-keyed`, `blake3-derive-key`, `blake3` XOF.
* SipHash: `veorq/SipHash` @ `32d067603b93b47828700880649198e0bfbbcffa`
  (`siphash.c`, `siphash.h`, `u128` handling) — document it as a keyed hash for
  hash-table protection, not a general MAC.

### Group E — AES (BearSSL)

Deferred: `bearssl-0.6.tar.gz` could not be fetched from bearssl.org in this
session. Do not start. (Owner fork on AES-GCM-SIV is also still open.)

Update 2026-12-06: this note is stale on both counts. BearSSL was fetched and
is integrated (`src/foundation/upstream/bearssl/`, 26 files, `aes-128/192/256`,
`aes-*-gcm` in the registry), and the AES-GCM-SIV fork was closed by RD-4: both
`aes-128-gcm-siv` and `aes-256-gcm-siv` are EXCLUDED, so no BearSSL-side
POLYVAL/GCM-SIV work is scheduled. See `FOUNDATION-BLOCKERS-2026-12-05.md` §8.1.

### Group F (Ascon part only) — `upstream/ascon/`

`ascon/ascon-c` @ `446347f21b209f3921c65ece70027c366cbe1693`, reference C:
`src/reference/` (opt32/opt64/8-bit variants are upstream-implemented; the
"reference" portable one is what we need), `crypto_aead/asconaead128/`.
Skip XChaCha20 and XChaCha20-Poly1305 (libsodium patch volume unresolved) and
AEGIS-256 (blocked by D-4 table-AES conflict). Verify against the CAESAR/
NIST SP 800-232 final KAT vectors (`LWC_AEAD_KAT_128_128.txt`).

Update 2026-12-06: the Ascon import landed as described, and both skips were
resolved by the owner — RD-6 approves the isolated libsodium import for
`xchacha20`/`xchacha20-poly1305`, RD-5 replaces the AEGIS source with
`aegis-aead/aegis-bitsliced`, whose AES core is bitsliced, so the D-4
table-AES conflict that blocked `jedisct1/libaegis` does not apply to it.
AEGIS is specified by RFC 10032, not by NIST SP 800-232.

### Group G — Argon2 (`upstream/argon2/`)

`P-H-C/phc-winner-argon2` @ `f57e61e19229e23c4445b85494dbf7c07de721cb`.
Import `src/argon2.c`, `src/core.[ch]`, `src/encoding.[ch]`, `src/blake2/blake2b.c`,
`src/blake2/blake2.h`, `src/blake2/blamka-round-ref.h` — that is, the reference
`ref.c` path, not `opt.c`, and not `thread.c` (compile with
`-DARGON2_NO_THREADS`). Register `argon2id` with Raw + PHC encode + PHC verify
through upstream `encoding.c`. Wrapper duties listed in the blocker report §8.4:
reject `$v=` outside {16,19}, enforce our own `m_cost` cap before the upstream
`malloc`, note that `ARGON2_DEFAULT_FLAGS` does not wipe the password, and
document the non-round-trippable `m_cost` rounding. Evaluate whether patch
P-A1 (`int FLAG_clear_internal_memory` in `core.c`) is needed; if yes, make it a
manifest `"patched"` entry with a one-line reason.

### Group H — non-crypto hashes + checksums

* xxHash: `Cyan4973/xxHash` @ `c87183a77d67f7d37e3d2d1b7eaac5e7c695e4f0`,
  `xxhash.c/.h` + `xxh3.h`/`xxh_x86dispatch` **excluded**; build with
  `-DXXH_NAMESPACE=CFLAB_` and `-DXXH_FORCE_MEMORY_ACCESS=0` and
  `-DXXH_DISABLE_X86`-equivalent portable settings (verify actual macro names).
  IDs: xxh32, xxh64, xxh3-64, xxh3-128, seeded variants, streaming where the
  upstream provides it.
* rapidhash: `Nicoshev/rapidhash` @ `bc4b4baa48a15ff52ff4725e1ccdcda62815221c`
  (**tag `rapidhash_v3`**, extracted at
  `F:\proj\pq\upstream-refs\foundation\dl\rapidhash-v3`), header-only; import
  only the header(s) that define the hash, not bench/collision/xxh copies that
  live in that tree. The repository HEAD (`1ae7842f59f25929a338e5a76e3fa350673e48e1`)
  is **not** equivalent: it adds a second 224-byte lane loop for long inputs,
  so its digests for messages above 112 bytes differ from v3. §5.7 requires a
  pinned algorithm version, so `dl/rapidhash` (HEAD) must not be the import
  source. Fix the version and the result semantics in the manifest and in the
  wrapper comments.
* crc32: `lammertb/libcrc` @ `7719e2112a9a960b1bba130d02bebdf58e8701f1`
  (`src/crc32.c`), reflect parameters from `include/libcrc.h`.
* crc64-xz: `tukaani-project/xz` @ `4ff438ec456af147cd881dc2e168c7d555ef5b51`,
  `src/liblzma/check/crc64_small.c` + the table generator (the fast variant uses
  `crc64_x86.S`, forbidden by D-8) and its `common.h` needs. `crc32c` has no
  reproducible source in libcrc — report it BLOCKED unless you find a portable
  table-driven generator inside an already-approved upstream.
* Do not import whole libraries for one function (spec §6).

### Group I — RNG

`system-rng` exposes the existing `crypto_randombytes` through a descriptor;
no new implementation. Keep the deterministic test RNG test-only.

## 5. Test expectations (every group)

* KAT vectors from the upstream's own test data or from the standard
  (SP 800-185, RFC 4231/5869, CAESAR, BLAKE3 test vectors, official Argon2
  KATs). Store under `tests/foundation/data/<group>/` and cite the source file
  in a header comment.
* Negative cases: wrong-length output, NULL with non-zero length, use-before
  init, double finalize, oversized input where a limit exists, and for AEAD/MAC
  a tampered-tag case proving `CRYPTO_ERR_VERIFY` with a scrubbed output.
* Streaming equivalence: byte-at-a-time update must equal one-shot.
* No test may allocate in a way that hides a library violation; the harness is
  checked for allocations by `check_noalloc.py`, so use fixed buffers or a
  documented stack/heap choice consistent with the harness class.
