# Third-party notices

CryptoLab's own code is Apache-2.0 (`LICENSE`). Everything below is imported
from upstream projects and keeps its own license and notices. Two kinds of
import exist and the distinction is deliberate:

- **shipped** — code physically present in this repository, byte-verified by a
  manifest, and linked into `libcrypto`.
- **planned** — a component approved by the owner for the Foundation layer but
  not imported yet. It is listed here so the license position is settled before
  code lands, and its `FOUNDATION_MANIFEST.json` records the same fields once it
  is.

## 1. Shipped components (PQ kernels)

| Component | Upstream | License | Files | In-repo notice |
|---|---|---|---|---|
| ML-KEM-1024 kernel | mlkem-native (fork of the public-domain Kyber reference), https://github.com/pq-crystals/mlkem-native | MIT OR ISC OR Apache-2.0 (recipient's choice) | 35 | `src/kernels/mlkem1024/LICENSE` |
| ML-DSA-87 kernel | mldsa-native (fork of the public-domain Dilithium reference), https://github.com/pq-crystals/mldsa-native | Apache-2.0 | 35 | `src/kernels/mldsa87/LICENSE` |
| sntrup1277 kernel | libntruprime 20260717 (NIST Round-3 ntruprime-20201007), https://ntruprime.cr.yp.to | Public domain / CC0 | 101 | `src/kernels/sntrup1277/LICENSE` |

Provenance: `src/kernels/EXTRACTION_MANIFEST.json` pins the SHA-256 of all 171
imported files and records that they are byte-identical to the extraction
source; the source tree itself is pinned by the FINAL tree manifest
(`FINAL/SHA256SUMS`, 559 files, list digest
`c27bb9afef9257578dfa5c078ddc9ec3dec3a574318e54ac02abd5437ace5164`). Upstream
**git revisions are not recorded in this repository** — a known provenance gap:
integrity is pinned by file hashes rather than by commit IDs. Closing it is an
owner decision for the trust-lock work (Foundation report §19).

Local modifications are recorded separately in the patch manifests
(`src/kernels/sntrup1277/RNG_ERROR_PATCH.json`, `SECRET_SCRUB_PATCH.json`,
`EXTENDED_SCRUB_PATCH.json`), each with pre- and post-patch hashes.
`tests/verify_sha256.py` re-checks the whole chain.

Portable-reference C only: no upstream assembly, intrinsics or CPU dispatch is
imported for any kernel (owner decision D-8), and the namespacing of kernel
symbols is done with the upstream mechanism
(`MLK_CONFIG_NAMESPACE_PREFIX`, `MLD_CONFIG_NAMESPACE_PREFIX`) rather than by
renaming (D-7).

## 2. Planned Foundation components

| Component | Upstream | Revision pinned for import | License | Primitives |
|---|---|---|---|---|
| HACL* | https://github.com/hacl-star/hacl-star | `f557259007db9933442dde10aa995c1b00bd3446` | Apache-2.0 WITH LLVM-exception | SHA-2, SHA-3, SHAKE, HMAC, HKDF, ChaCha20, Poly1305, ChaCha20-Poly1305 |
| XKCP | https://github.com/XKCP/XKCP | `d789b57c26dd` | Mostly CC0/public domain, per-file exceptions (XKCP license) | cSHAKE, KMAC, TurboSHAKE, KT128/KT256 |
| BearSSL | https://www.bearssl.org | release **0.6** (no public git pin): `bearssl-0.6.tar.gz`, 765094 bytes, SHA-256 `6705bba1714961b41a728dfc5debbe348d2966c117649392f8c8139efc83ff14`, SHA-512 `f9ed25683cfc6c4abe7f1203a2b82ed101ee4c9e0f9ab60755b6a09c8d1e8e4f64d413624e7bb9c4b0033f909a2e4568a1d916cc6ce4736222900691e1f8359a`. Fetched from the MacPorts distfile mirror because bearssl.org served a truncated file from this host; the SHA-512 equals the value pkgsrc records for the upstream release, which is what makes the copy attributable | MIT-style (Thomas Pornin) | portable AES (bitsliced `aes_ct`/`aes_ct64`), AES-GCM |
| BLAKE2 | https://github.com/BLAKE2/BLAKE2 | `ed1974ea8343` | CC0 1.0 | BLAKE2b, BLAKE2s (keyed variants included) |
| BLAKE3 | https://github.com/BLAKE3-team/BLAKE3 | `3d2992d47ca4` (C 1.8.9) | CC0 / Apache-2.0 (dual) | BLAKE3, keyed and derive-key modes |
| libsodium | https://github.com/jedisct1/libsodium | `77e1ce5d6dee` (1.0.22) | ISC | XChaCha20, XChaCha20-Poly1305 |
| Monocypher | https://github.com/LoupVaillant/Monocypher | `ab2b16dd619a` (tree reports CHANGELOG 4.0.3, 2026-06-15) | 2-clause BSD OR CC0 (dual) | **test oracle only, never linked into the library** (D-3) |
| SipHash | https://github.com/veorq/SipHash | `32d067603b93` | MIT OR Apache-2.0 OR CC0 (dual/triple) | siphash-2-4 |
| Ascon | https://github.com/ascon/ascon-c | `446347f21b20` | CC0 1.0 | ascon-aead128 |
| AEGIS | https://github.com/jedisct1/libaegis | `f26dfc4abaf3` | MIT | aegis256 |
| AES-GCM-SIV | https://github.com/line/aes-gcm-siv | `62eea479dc2c` (1.6.0) | Apache-2.0 | aes-128/256-gcm-siv |
| xxHash | https://github.com/Cyan4973/xxHash | `c87183a77d67` (tag v0.8.4; the local clone sits at dev-HEAD `2ec67caeb18e`, so the import must check out the tag) | BSD-2-Clause (+ MIT for the library build) | xxh32, xxh64, xxh3-64, xxh3-128 |
| rapidhash | https://github.com/Nicoshev/rapidhash | `bc4b4baa48a1` (tag rapidhash_v3) | MIT-style (Copyright 2025 Nicolas De Carli) | rapidhash |
| libcrc | https://github.com/lammertb/libcrc | `7719e2112a9a` | MIT | crc32, crc32c |
| xz / liblzma | https://github.com/tukaani-project/xz | `4ff438ec456a` (5.8.5) | 0BSD (liblzma) | crc64-xz |
| Argon2 | https://github.com/P-H-C/phc-winner-argon2 | `f57e61e19229e23c4445b85494dbf7c07de721cb` | CC0 OR Apache-2.0 (dual) | argon2id (Raw + PHC encode/verify, D-12) |

Every imported file must appear in its component's
`src/foundation/upstream/<component>/FOUNDATION_MANIFEST.json` with its
upstream and repository SHA-256 and its exact `upstream_path` inside the
archive, and the whole set is re-verified by `tests/verify_foundation.py`,
which additionally rejects assembly sources, hardware intrinsics, target
attributes and CPU-feature dispatch (D-8) and requires the allocation contract of
each component to be documented (D-0). The manifest shape is the RD-14 schema
(`schema_version: 3`): a Git source is pinned by the full commit SHA, an archive
release by version + canonical URL + `archive_sha256`, local edits are declared
in a top-level `patches` list with the digest of each patch record, and the
field set is closed so an undeclared key fails the gate. `--provenance <dir>`
re-derives every `sha256_upstream` from the pinned archive instead of trusting
the manifest.
### 2.1 How these pins were verified (2026-12-05)

GitHub's commits API resolved the short revisions in the table above to full
40-character commit IDs; the values and the caveats are recorded in
`audits/PREFLIGHT-FOUNDATION-2026-12-05.md` §7.1. After 60 anonymous API calls
the rate limit was exhausted, so the remaining rows were confirmed
differently: `LoupVaillant/Monocypher@ab2b16dd619a` and
`ascon/ascon-c@main` were confirmed by a successful archive fetch of exactly
that ref (a nonexistent ref returns an error body, not a tarball), and BearSSL
has no git pin at all — its 0.6 release is pinned by tarball digest, with the
SHA-512 cross-checked against the value pkgsrc publishes.

No component in this table has been imported yet at the time of writing: the
`src/foundation/upstream/` tree is populated wave by wave, and each import has
to produce its own `FOUNDATION_MANIFEST.json`, verified by
`tests/verify_foundation.py`. A row here is provenance intent, not evidence
that code landed.


## 3. Not used

- Classic asymmetry of any kind (RSA, DH, DSA, ECDH, ECDSA, X25519, X448,
  Ed25519, Ed448), including hybrid schemes — excluded from the registry.
- MD5, SHA-1, DES, 3DES, RC4, PBKDF2, scrypt, HMAC-DRBG, CTR-DRBG, Hash-DRBG,
  AEGIS-128L, wyhash, MurmurHash3 — excluded by the owner, not by license.
- Whole-library imports for a handful of primitives — each component is
  imported as the minimal file set that implements its declared primitives.
