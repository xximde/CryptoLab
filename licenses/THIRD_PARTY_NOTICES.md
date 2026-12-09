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
| ML-KEM-1024 kernel | mlkem-native (fork of the public-domain Kyber reference), https://github.com/pq-code-package/mlkem-native, tag `v2.0.0` @ `d1b2fe782888bdb761a50336012923180be7f502` | Repository grant: MIT OR ISC OR Apache-2.0 (recipient's choice), all three texts reproduced at the bottom of the in-repo `LICENSE`. Per-file: 32 imported C/H files carry `SPDX-License-Identifier: Apache-2.0 OR ISC OR MIT` — the per-file identifier matches the repo grant (live grep census, 2026-12-08) | 35 | `src/kernels/mlkem1024/LICENSE` |
| ML-DSA-87 kernel | mldsa-native (fork of the public-domain Dilithium reference), https://github.com/pq-code-package/mldsa-native, tag `v2.0.0` @ `834a90d5e846ffa1e1611bd24e160bb2e9b86d35` (archive `97a7305c…`) | Repository grant: Apache-2.0 OR ISC OR MIT (recipient's choice, all three texts at the bottom of the in-repo `LICENSE`). Per-file: 33 imported C/H files carry `SPDX-License-Identifier: Apache-2.0 OR ISC OR MIT` — the earlier claim of a bare per-file `Apache-2.0` was wrong and is corrected by live census (2026-12-08) | 35 | `src/kernels/mldsa87/LICENSE` |
| sntrup1277 kernel | libntruprime 20260717 (archive `768350cd…`; NIST Round-3 ntruprime-20201007, archive `280e5dad…`), https://ntruprime.cr.yp.to | Public domain (the in-repo `LICENSE` states the files carry no copyright or license restrictions; no CC0 text exists for this kernel). That `LICENSE` also lists supporting files of the laboratory tree that this repository does not ship — the file is left exactly as upstream wrote it and the discrepancy is recorded in `licenses/upstream/sntrup1277/README.md` (owner decision D12) | 101 | `src/kernels/sntrup1277/LICENSE` |
| SLH-DSA-SHA2-256f kernel | slhdsa-c (pq-code-package), https://github.com/pq-code-package/slhdsa-c at `dbfe42e6b0268ba31d568166550ee5bffa3be67d` | Apache-2.0 OR ISC OR MIT (recipient's choice; all 12 source/header files carry the tri SPDX). The bundled in-repo `LICENSE` reproduces only the ISC text; CryptoLab exercises the choice under **ISC** — the position and its reasoning are recorded in `licenses/upstream/slhdsa-c/README.md` (kernel tree untouched, owner decision D4) | 13 | `src/kernels/slh-dsa-sha2-256f/slhdsa-c/LICENSE` |

Provenance: `src/kernels/EXTRACTION_MANIFEST.json` pins the SHA-256 of all 184
imported files and records that they are byte-identical to the extraction
source; the extraction source tree is pinned by its own `SHA256SUMS` digest
list. That list
grew when the SLH-DSA kernel was imported, so two digests are in play and the difference
is deliberate rather than a drift: the three P1 kernels were verified against
the extraction source's `SHA256SUMS` at 559 files (list digest
`c27bb9afef9257578dfa5c078ddc9ec3dec3a574318e54ac02abd5437ace5164`), and the
SLH-DSA files against the same list as it stands now, 640 files (list digest
`30f4cd681ecd317824a1505dc3296448407268fbd3c22bc48869f7fa3bfe189d`). Upstream
revisions are now recorded for **all four** kernels: `EXTRACTION_MANIFEST.json`
`provenance` names a commit or a release-archive digest for each, and every shipped
file was re-checked against the upstream tree itself rather than only against the
extraction chain. The protocol, the per-file result and the one deviation it found
(ML-KEM stores CRLF where upstream v2.0.0 stores LF, inherited from the pinned
extraction tree, content otherwise identical) are recorded in the
kernel-provenance closure review of 2026-12-08, an internal working record that
is not distributed with this repository. The owner closed that deviation on
2026-12-08 by option B: the shipped ML-KEM bytes stay exactly as they are and the
claim is qualified — `mlkem1024` is **content-identical** to mlkem-native v2.0.0 with
a line-ending deviation, while "byte-identical to upstream" stands unqualified for
`mldsa87`, `sntrup1277` and `slh-dsa-sha2-256f`. No manifest schema, gate or
integrity-baseline change followed.

Byte identity of what is *shipped* — as opposed to what was extracted — is bound
to this repository's own history by `tests/check_kernel_integrity.py`, which
pins one baseline tree object per kernel: `src/kernels` at `1efa11b` for the P1
import (the extraction manifest itself excluded, since it is CryptoLab's record)
and `src/kernels/slh-dsa-sha2-256f` at `0a7fabe` for the SLH kernel.

Local modifications are recorded separately in the patch manifests
(`src/kernels/sntrup1277/RNG_ERROR_PATCH.json`, `SECRET_SCRUB_PATCH.json`,
`EXTENDED_SCRUB_PATCH.json`), each with pre- and post-patch hashes.
`tests/verify_sha256.py` re-checks the whole chain.

Portable-reference C for every shipped kernel build. The one exception is the
owner ruling of 2026-12-06 on D-5/D-8: sntrup1277's byte-identical `cryptoint`
headers keep their original x86-64 **scalar** inline assembler, permitted
per-region by `tests/PQ_KERNEL_ASM_ALLOWANCE.json` and refused anywhere else,
so the kernel tree is not edited to make it text-portable. No kernel imports a
SIMD backend or runtime CPU dispatch, and no intrinsics are imported for any
kernel (D-8 as revised). Namespacing is done with each upstream's own mechanism
rather than by renaming (D-7): `MLK_CONFIG_NAMESPACE_PREFIX` and
`MLD_CONFIG_NAMESPACE_PREFIX` for ML-KEM and ML-DSA; libntruprime names are
already suffixed by the parameter set; slhdsa-c already carries its prefix in the
source — all 38 defined globals of its four translation units are 16 `slh_*` and
22 `sha2_*`, and its `fors_*`, `wots_*` and `xmss_*` names are file-scope statics
that never reach the link — so nothing is renamed there and
`tests/static_link_baseline.json` records both namespaces as upstream-owned
rather than silently reclassifying them.

## 2. Foundation components

Rows below carry two states, and the table itself does not distinguish them: an
**imported** component has its files on disk with a manifest and is verified by
the gates; a **planned** one only has an approved provenance intent. As of
2026-12-05:

- imported and linked into `libcrypto` (10 components, 107 code files,
  45 172 lines): HACL*, XKCP, BearSSL, BLAKE2, BLAKE3, SipHash, Ascon, Argon2,
  xxHash, rapidhash;
- imported as development-time tooling, never linked (RD-7): libcrc, 5 code
  files / 473 lines under `src/foundation/upstream/libcrc/`. Only its table
  generator was run, outside the library build, to fix the CRC-32 lookup words;
  no libcrc code reaches the shipped objects;
- imported for testing only, never linked (D-3): Monocypher, under
  `tests/oracle/monocypher/` with `ORACLE_MANIFEST.json`;
- imported for testing only, never linked (D-3, RD-8): XZ, 2 code files /
  580 lines under `tests/oracle/xz-crc64/` with `ORACLE_MANIFEST.json`
  (`crc64_small.c`, `crc64_table_le.h`, plus `COPYING.0BSD` and a
  CryptoLab-authored `check.h` shim). `check_static_link.py` excludes the two
  `lzma_*` symbols the manifest names and fails if a library object defines one;
  `llvm-nm` on `static/libcryptolab.a` and `shared/cryptolab.dll` reports zero
  `lzma` symbols;
- imported for testing only, never linked (D-3, RD-5 owner requirement 5):
  libsodium's soft AEGIS-256 backend, 3 translation units plus their complete
  include closure — 3 `.c` / 12 headers, 2 045 lines — and `LICENSE` (18 lines)
  under `tests/oracle/libsodium-aegis/` with `ORACLE_MANIFEST.json`. The tree
  keeps upstream's own relative layout, so no `#include` had to be edited. All 16
  files were re-hashed against the pinned commit archive on 2026-12-06;
  `check_static_link.py` fails if any of the 17 symbols the manifest names
  (`aegis256_soft_implementation`, `softaes_*`, `_aes_lut`, `crypto_verify_*`)
  reaches a shipped object;
- imported (RD-5, owner decision D-8 as revised): aegis-bitsliced, 2 `.c` plus 7
  headers, 2 052 lines, and `LICENSE` under `src/foundation/upstream/aegis/`, one
  patch (`CL-AEGIS-01`, `src/common.c`);
- imported (RD-6, owner decisions D-7, D-8 as revised, D-13): libsodium's
  XChaCha20 / XChaCha20-Poly1305 closure as a library component -- 8 `.c` plus
  their 22-header include closure and `LICENSE`, 2 878 lines as shipped, under
  `src/foundation/upstream/libsodium/` in upstream's own relative layout. Eight
  CryptoLab patches (`CL-SODIUM-01` … `CL-SODIUM-08`, 28 hunks over 9 files,
  recorded in `FOUNDATION_MANIFEST.json` and reproducible with
  `git apply -p1`): the `optblocker_u16` localisation, the two dispatchers made
  stateless and their descriptors `const`, the ten `sodium_misuse()` length
  guards turned into error returns, the five `*_keygen` entry points removed
  (D-13), and the stream-side subkey wipe. `sodium_init()`, `runtime.c`,
  `cpucache.c`, `randombytes.c`, `utils.c` and every SIMD backend are outside the
  import; the objects reach the own class only through `cf_libsodium_memzero`.
  D-7's namespace mechanism renames every imported symbol to
  `cf_libsodium_upstream_*`, which is why the bare `crypto_verify_*` names the
  AEGIS oracle defines below stay collision-free;
- excluded by owner decision, no files imported (RD-4): AES-GCM-SIV.

| Component | Upstream | Revision pinned for import | License | Primitives |
|---|---|---|---|---|
| HACL* | https://github.com/hacl-star/hacl-star | `f557259007db9933442dde10aa995c1b00bd3446` | MIT for the imported KaRaMeL C output (each `Hacl_*.c`/`Hacl_*.h` header carries the full MIT grant) and "Apache 2.0 **and** MIT" for the `krml/internal` runtime headers — the "and" does not resolve to OR-vs-AND in the upstream files (matrix §9); the conservative position (owner decision D4, 2026-12-08) complies with both grants and ships both texts verbatim in `licenses/upstream/krml/` with the reasoning in its `README.md`; the bundled `LICENSE` is the Apache-2.0 text and grants **no LLVM exception**, which the earlier wording of this row wrongly claimed (remediation IA-018) | SHA-2, SHA-3, SHAKE, HMAC, HKDF, ChaCha20, Poly1305, ChaCha20-Poly1305 |
| XKCP | https://github.com/XKCP/XKCP | `d789b57c26dd7d5f628f7527c2bd006bc33b6a93` | Mostly CC0/public domain, per-file exceptions (XKCP license) | cSHAKE, KMAC, TurboSHAKE, KT128/KT256 |
| BearSSL | https://www.bearssl.org | release **0.6** (no public git pin): `bearssl-0.6.tar.gz`, 765094 bytes, SHA-256 `6705bba1714961b41a728dfc5debbe348d2966c117649392f8c8139efc83ff14`, SHA-512 `f9ed25683cfc6c4abe7f1203a2b82ed101ee4c9e0f9ab60755b6a09c8d1e8e4f64d413624e7bb9c4b0033f909a2e4568a1d916cc6ce4736222900691e1f8359a`. Fetched from the MacPorts distfile mirror because bearssl.org served a truncated file from this host; the SHA-512 equals the value pkgsrc records for the upstream release, which is what makes the copy attributable | MIT-style (Thomas Pornin) | portable AES (bitsliced `aes_ct`/`aes_ct64`), AES-GCM |
| BLAKE2 | https://github.com/BLAKE2/BLAKE2 | `ed1974ea83433eba7b2d95c5dcd9ac33cb847913` | CC0 1.0 (the relied-on grant; the repo `COPYING` is the CC0 text, and the imported file headers additionally offer the OpenSSL licence or Apache-2.0 at the recipient's option) | BLAKE2b, BLAKE2s (keyed variants included) |
| BLAKE3 | https://github.com/BLAKE3-team/BLAKE3 | `3d2992d47ca48a023da9f20dd458d1dadc3ab895` (C 1.8.9) | CC0-1.0 OR Apache-2.0 OR Apache-2.0 WITH LLVM-exception (recipient's choice; all three texts imported as `LICENSE_CC0`, `LICENSE_A2`, `LICENSE_A2LLVM`) | BLAKE3, keyed and derive-key modes |
| libsodium | https://github.com/jedisct1/libsodium | `77e1ce5d6dee871c49ef211222ba18ef0c486bda` (master snapshot at or after 1.0.22; the ChangeLog head of that tree is "Version 1.0.22", `configure.ac` has library 26.4). Two downloads of that one commit exist locally and they are **not** byte-identical: `ls-pin.tar.gz` 2269372 bytes, SHA-256 `58cb82cc07e45e296cd9c02446452d82dd2a5c5ecba9ff10a23ed8ee183d55b0`, and `libsodium.tar.gz` 2269252 bytes, SHA-256 `035b97fbbe06cc477a5c192f16f056f4a06bb1d17ba0f150cf7ba8eefbffae87` (recomputed 2026-12-06 by `tests/verify_foundation.py --provenance`, which re-derives every `sha256_upstream` from the bundle: "bundle verified, 31 upstream file(s) match"). That difference is why the binding provenance record is the `git hash-object` identity of each path in the pinned commit's tree, not a tarball digest | ISC | **AEGIS-256 differential oracle, test-only** (D-3, RD-5 requirement 5) and the **XChaCha20 / XChaCha20-Poly1305 library component** (RD-6, landed 2026-12-06) |
| Monocypher | https://github.com/LoupVaillant/Monocypher | `ab2b16dd619ad5f6979a4fbe69cfa324a6fcc35f` (tree reports CHANGELOG 4.0.3, 2026-06-15) | 2-clause BSD OR CC0 (dual) | **test oracle only, never linked into the library** (D-3) |
| SipHash | https://github.com/veorq/SipHash | `32d067603b93b47828700880649198e0bfbbcffa` | MIT OR Apache-2.0 OR CC0 (dual/triple) | siphash-2-4 |
| Ascon | https://github.com/ascon/ascon-c | `446347f21b209f3921c65ece70027c366cbe1693` | CC0 1.0 | ascon-aead128 |
| AEGIS | https://github.com/aegis-aead/aegis-bitsliced | `1ac46c4868b749d67221ef8bc76977705a333389` (no release tags in this repository; the full commit SHA is the pin — owner requirement 4 of RD-5), commit archive `aegis.tar.gz`, 28206 bytes, SHA-256 `465ba480e2dc224443ec5f1277e1021abbd2d432c5ec62beaf742615e825858c`; 10 files byte-identical to the archive (2 `.c` + 7 headers, 2 052 lines, plus `LICENSE`), re-derived by `verify_foundation.py --provenance` on 2026-12-06. One patch: `CL-AEGIS-01` on `src/common.c`. `jedisct1/libaegis@f26dfc4abaf3` was the alternative candidate evaluated in the stage-4 research and is **not** what was imported | MIT | aegis-256 (RFC 10032, detached + combined, 256-bit tag produced, {128, 256}-bit tags accepted) |
| AES-GCM-SIV | https://github.com/line/aes-gcm-siv | `62eea479dc2c` (1.6.0) | Apache-2.0 | aes-128/256-gcm-siv |
| xxHash | https://github.com/Cyan4973/xxHash | `c87183a77d67f7d37e3d2d1b7eaac5e7c695e4f0` (tag v0.8.4), **imported**: `xxhash.tar.gz`, 1167704 bytes, SHA-256 `ed9fa05b338a5b308eca0c25e93fe4ba8e3adfaa6f94bedf1f39b0a0d1010751`; 3 files byte-identical, `--provenance` re-derived from the bundle | BSD-2-Clause for the imported library files; `cli/` is GPLv2 at this commit and is not imported | xxh32, xxh64, xxh3-64, xxh3-128 |
| rapidhash | https://github.com/Nicoshev/rapidhash | `bc4b4baa48a15ff52ff4725e1ccdcda62815221c` (tag rapidhash_v3), **imported**: `rapidhash-v3.tar.gz`, 119356 bytes, SHA-256 `b5cfa9d75466acae11704504852b752da2789732cdcfb0666999b2d1a53e97ff`; 2 files byte-identical, `--provenance` re-derived from the bundle. RD-9 pins this tag and forbids substituting the repository HEAD, which is a different file | MIT-style (Copyright 2025 Nicolas De Carli) | rapidhash |
| libcrc | https://github.com/lammertb/libcrc | `7719e2112a9a960b1bba130d02bebdf58e8701f1` (`git describe` = `v2.0-34-g7719e21`, 2021-04-21), **imported for development only**: `libcrc.tar.gz`, 27297 bytes, SHA-256 `7132970cbf93b36b80b465d9b65d3a780ab508b2fed1144aefa5d1ca8d40eece`; 6 files byte-identical to `git cat-file -p <rev>:<path>`, `--provenance` re-derived from the bundle. No file of this component is compiled into the library (RD-7) | MIT | source of the CRC-32 table only — the repository contains **no CRC-32C** (`castagnoli|crc32c|0x82f63b78|1EDC6F41` over the pinned tree: 0 hits; the only 32-bit polynomial is `CRC_POLY_32 = 0xEDB88320` at `include/checksum.h:52`), and its 64-bit row is `CRC_POLY_64 = 0x42F0E1EBA9EA3693` (`:53`) used by `init_crc64_tab()` in the **forward** form (`crc << 1`, high-bit test) with `CRC_START_64_WE` — i.e. CRC-64/WE, not CRC-64/XZ. The polynomial itself is the same ECMA-182 number RD-8 records for XZ; the reflection and init/xorout differ, so libcrc is not a usable table source for `crc64-xz` |
| xz / liblzma | https://github.com/tukaani-project/xz | `4ff438ec456af147cd881dc2e168c7d555ef5b51` (`src/liblzma/api/lzma/version.h` in that tree resolves to **5.8.2beta**, a pre-release master snapshot, not a tagged release), bundle SHA-256 `ba57fb50af42fa4f17aac0abd713aaa43f24d3bd0a175dc839352fe8a5a00730`, **imported for testing only**: `crc64_small.c`, `crc64_table_le.h`, `COPYING.0BSD` byte-identical and re-hashed against the pinned tree 2026-12-05; `crc64_fast.c` (`9e2604c8…`, CLMUL), `crc64_x86.S`, upstream `check.h` (`531ebc42…`) and `api/lzma/check.h` (`a6954d5e…`) are explicitly **not** imported | 0BSD (the manifest records that upstream also offers Apache-2.0 OR GPL-2.0+ alternatives for these files; only the 0BSD grant is relied on) | **differential oracle for crc64-xz only, never linked into the library** (D-3, RD-8). The shipped table values are XZ's, restated under `cf_crc64_xz_tab`; the 4th file in that directory, `check.h` (`4f2b04e4…`), is CryptoLab-authored and is marked `upstream_path: null` so the byte-identity claim cannot be read as covering it |
| Argon2 | https://github.com/P-H-C/phc-winner-argon2 | `f57e61e19229e23c4445b85494dbf7c07de721cb` | CC0 OR Apache-2.0 (dual) | argon2id (Raw + PHC encode/verify, D-12) |

Every imported file must appear in its component's
`src/foundation/upstream/<component>/FOUNDATION_MANIFEST.json` with its
upstream and repository SHA-256 and its exact `upstream_path` inside the
archive, and the whole set is re-verified by `tests/verify_foundation.py`.
That gate rejects assembly sources and untracked files as hard problems and
reports platform text (hardware intrinsics, target attributes, CPU-feature
macros) as a visible `FOUNDATION_NOTE` inventory — it reads files as bytes, so
it cannot tell a branch the build disables from one that is live. The D-8
verdict is `tests/check_portability.py`, which scans the preprocessed view of
each imported file under the flags actually recorded in
`compile_commands.json` and then the disassembly of the shipped objects; its
bidirectional controls live in `tests/test_infra_negative.py` and
`check_portability_selftest` (owner decision D-8 as revised 2026-12-05).
`verify_foundation.py` additionally requires the allocation contract of
each component to be documented (D-0). The manifest shape is the RD-14 schema
(`schema_version: 3`): a Git source is pinned by the full commit SHA, an archive
release by version + canonical URL + `archive_sha256`, local edits are declared
in a top-level `patches` list with the digest of each patch record, and the
field set is closed so an undeclared key fails the gate. `--provenance <dir>`
re-derives every `sha256_upstream` from the pinned archive instead of trusting
the manifest.

### 2.1 How these pins were verified (2026-12-05)

GitHub's commits API resolved the short revisions in the table above to full
40-character commit IDs; the values and the caveats are recorded in the
Foundation preflight review of 2026-12-05 §7.1, an internal working record that
is not distributed with this repository. After 60 anonymous API calls
the rate limit was exhausted, so the remaining rows were confirmed
differently: `LoupVaillant/Monocypher@ab2b16dd619a` and
`ascon/ascon-c@main` were confirmed by a successful archive fetch of exactly
that ref (a nonexistent ref returns an error body, not a tarball), and BearSSL
has no git pin at all — its 0.6 release is pinned by tarball digest, with the
SHA-512 cross-checked against the value pkgsrc publishes.

The imported rows above are the ones whose files, manifests and digests are in
this repository and re-checked by the gates; the remaining rows are provenance
intent only — a license position settled before code lands, not evidence that
code landed. `src/foundation/upstream/` is populated wave by wave and each
import has to produce its own `FOUNDATION_MANIFEST.json`.

### 2.2 Standards text kept as test data (2026-12-06)

Three specification documents are stored verbatim under
`tests/foundation/data/`, as the byte-pinned input of the vector generators and
not as code. None of them is compiled, linked or shipped:

- `aegis/rfc10032-aegis256.txt` (4 973 bytes) — Appendix A.3 of RFC 10032, the
  AEGIS-256 test vectors, taken from
  `https://www.rfc-editor.org/rfc/rfc10032.txt`; the source digest of the whole
  RFC and of the extract are written into `kat_aegis256.h` by
  `gen_aegis_vectors.py`.
- `libsodium/xchacha-a3-vectors.txt` — Appendix A.3 of
  draft-irtf-cfrg-xchacha-03, the byte-pinned input of
  `gen_xchacha_vectors.py`, taken from
  `https://www.ietf.org/archive/id/draft-irtf-cfrg-xchacha-03.txt`.
- `libsodium/draft-irtf-cfrg-xchacha-03.txt` (36 930 bytes) — the same draft in
  full, kept beside the extract so the framing rules the oracle relies on
  (HChaCha20 subkey, 64-bit block counter, RFC 7539 Poly1305 padding) can be
  read without a network fetch.

All three are IETF documents. The draft carries its notice in the file:
"Copyright (c) 2020 IETF Trust and the persons identified as the document
authors. All rights reserved.", subject to BCP 78 and the IETF Trust's Legal
Provisions Relating to IETF Documents
(https://trustee.ietf.org/license-info), which allow this use. RFC 10032 carries
the same class of notice in its full text; the stored file is the Appendix A.3
extract, so the attribution is recorded here instead of in the file itself.

## 3. Not used

- Classic asymmetry of any kind (RSA, DH, DSA, ECDH, ECDSA, X25519, X448,
  Ed25519, Ed448), including hybrid schemes — excluded from the registry.
- MD5, SHA-1, DES, 3DES, RC4, PBKDF2, scrypt, HMAC-DRBG, CTR-DRBG, Hash-DRBG,
  AEGIS-128L, wyhash, MurmurHash3 — excluded by the owner, not by license.
- Whole-library imports for a handful of primitives — each component is
  imported as the minimal file set that implements its declared primitives.
