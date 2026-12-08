# Kernel provenance closure — ML-KEM-1024, ML-DSA-87, sntrup1277

Date: 2026-12-08 (measurements taken 2026-12-07T18:12Z on the Windows x64 host,
GCC 16.2.0 toolchain, system Python 3.14.4).
Scope: `src/kernels/mlkem1024`, `src/kernels/mldsa87`, `src/kernels/sntrup1277`,
plus `src/kernels/slh-dsa-sha2-256f` as a control — it is the one kernel whose
manifest already carried an upstream pin, so verifying it tests the method rather
than the record.
No kernel file was read-only-violated: nothing under `src/kernels/**` was
modified while producing this document.

## 1. Why this was open, and an earlier wrong conclusion

`src/kernels/EXTRACTION_MANIFEST.json` records upstream provenance for exactly
one kernel (`slh-dsa-sha2-256f` @ `pq-code-package/slhdsa-c`
`dbfe42e6b0268ba31d568166550ee5bffa3be67d`). For the other three, the
byte-identity claim rested on the extraction chain (`FINAL` tree pinned by
`FINAL/SHA256SUMS`), not on an upstream reference.

An earlier note in this work stream reported these upstreams as unreachable from
this host. That conclusion was wrong and is corrected here: the hosts were
reachable, the *repository URLs recorded in `THIRD_PARTY_NOTICES.md:18-19` were
wrong* (`github.com/pq-crystals/mlkem-native` and
`github.com/pq-crystals/mldsa-native` both answer HTTP 404; `git` then falls back
to asking for a username, which is what looked like an authentication failure).
The projects live under the Post-Quantum Cryptography Alliance organisation:

- `https://github.com/pq-code-package/mlkem-native`
- `https://github.com/pq-code-package/mldsa-native`

`pq-crystals/dilithium` is a real repository but is the Round-3 reference, not a
final-FIPS-204 implementation, so it is not the provenance of the shipped kernel;
`mldsa87/LICENSE` names it only as the ancestor of the fork.

## 2. Reference pins and how each was verified from this host

| kernel | upstream | pin | verification performed |
|---|---|---|---|
| `mlkem1024` | `pq-code-package/mlkem-native` tag `v2.0.0` | commit `d1b2fe782888bdb761a50336012923180be7f502` | `git ls-remote --tags` resolves `refs/tags/v2.0.0` to that commit |
| `mldsa87` | `pq-code-package/mldsa-native` tag `v2.0.0` | commit `834a90d5e846ffa1e1611bd24e160bb2e9b86d35`; archive `97a7305c32b62cbcae97891823176e18ca96d9eaafc3728587d75bb113862a40` | `git ls-remote --tags` confirms the commit; the downloaded `v2.0.0` tarball hashes to the recorded digest |
| `sntrup1277` (primary, `IMPL=nip`) | `libntruprime-20260717`, `https://libntruprime.cr.yp.to/libntruprime-20260717.tar.gz` | archive `768350cd57a9395d80545d2091ed27cd7ccf93c09b41671e4e50e053bcb0bff1` | downloaded (2 708 862 B) and hashed to the recorded digest |
| `sntrup1277` (rollback, `IMPL=ref`) | `ntruprime-20201007`, `https://ntruprime.cr.yp.to/nist/ntruprime-20201007.tar.gz` | archive `280e5dad090144446a49cc0e283163b8167a7961f5ccb183817501fcc3b695ce` | downloaded and hashed to the recorded digest |
| `slh-dsa-sha2-256f` (control) | `pq-code-package/slhdsa-c` | commit `dbfe42e6b0268ba31d568166550ee5bffa3be67d` (already in `EXTRACTION_MANIFEST.json`) | no ref names this commit, so `git ls-remote` cannot confirm it; it was fetched by id with `git fetch --depth 1 origin <sha>`, which GitHub answers because `uploadpack.allowAnySHA1InWant` is enabled there |

The tag→commit and archive→digest relations are the two facts that a provenance
pin has to assert; both now reproduce independently of the machine that performed
the extraction. The per-file result is in §3.

## 3. Per-file comparison against the upstream trees

Method: every shipped file was hashed; a file counts as **exact** if its SHA-256
equals some upstream file's SHA-256, and as **EOL-only** if it matches after
converting CRLF to LF. Comparison against the upstream archive is path-aware for
`sntrup1277` and content-keyed (path-independent) for the two `*-native` trees,
which is the stronger form: a shipped file with any upstream origin is found.

Each reference tree has to arrive as raw object bytes. On this host that means a
release tarball, or `git archive` run with `-c core.autocrlf=false`: a plain
`git checkout` — and, less obviously, a plain `git archive` — applies the
Git-for-Windows system default `core.autocrlf=true` and rewrites every LF file to
CRLF. That produced a false "13/13 eol-only" reading of the SLH control before the
reference was read as blobs; the corrected run reports it exact, and nothing about
CryptoLab's bytes changed between the two readings. Any future provenance run on a
Windows host must keep that flag, or it will manufacture an EOL finding.

| kernel | files shipped | exact | EOL-only | explained elsewhere |
|---|---|---|---|---|
| `mlkem1024` | 35 | **0** | **35** | — |
| `mldsa87` | 36 | **35** | 0 | 1 own document, see below |
| `sntrup1277` | 104 | **37** (36 nip + 1 Round-3 header) | 0 | 9 patched, 26 generated, 32 own/support, see below |
| `slh-dsa-sha2-256f` | 13 | **13** | 0 | — |

The classification above is produced by `audits/kernel-provenance-2026-12-08/verify_provenance.py`,
which prints `RESULT: every shipped kernel file is exact, eol-only or a recorded
derived/patched path` for this state — that is, no shipped kernel file is
unaccounted for in any of the four trees.

`mldsa87`: the 35 exact files include `mldsa/mldsa_native.h`,
`mldsa/mldsa_native_config.h` and `mldsa/src/**`, which upstream keeps under
`examples/basic/mldsa_native/` — the composition recorded in
`F:/proj/pq/ml-dsa-87/UPSTREAM.md`. The 36th file,
`src/kernels/mldsa87/SECURITY_CLASSIFICATION.md`, is not an upstream file at all:
it is CryptoLab's own classification document (it carries the CT-audit approval
text). It lives inside the kernel directory, so it is counted in the kernel tree's
file census and in `tests/check_kernel_integrity.py`'s comparison even though no
kernel byte depends on it.

`sntrup1277`: of the 104 shipped files,
- 35 under `src-libntruprime/crypto_*/` are byte-identical to
  `libntruprime-20260717`;
- 9 differ, and all 9 are recorded local edits:
  `crypto_core/inv3sntrup1277/bits64/recip.c`,
  `crypto_core/invsntrup1277/portable/recip.c`,
  `crypto_core/mult3sntrup1277/compact/mult.c`,
  `crypto_core/multsntrup1277/compact/mult.c`,
  `crypto_core/scale3sntrup1277/ref/core.c`,
  `crypto_encode/1277x2627round/ref/encode.c`,
  `crypto_hash/sha512/ref/hash.c`,
  `crypto_hashblocks/sha512/compact/blocks.c` (the eight files of
  `EXTENDED_SCRUB_PATCH.json`) and
  `crypto_kem/sntrup1277/factored/kem.c` (`RNG_ERROR_PATCH.json`,
  `SECRET_SCRUB_PATCH.json`). No file differs from upstream without a manifest
  entry, which is the statement AGENTS.md requires;
- 26 under `src-libntruprime/c0/` are headers produced by upstream's own `autogen`
  tooling on the machine that ran it. The archive contains no `C0/` files at all,
  so these bytes have no upstream reference to be identical to; they are CRLF here
  because the generator ran on Windows. They are a derived input, not a kernel
  source, and one of them is carried in `RNG_ERROR_PATCH.json` for the same reason;
- `src-libntruprime/glue/` (27 files), `adapter-nip.c` and the three patch JSONs
  are CryptoLab's/FINAL's own code and records; `src/` contributes a single
  Round-3 header (`crypto_kem_sntrup1277.h`), exact against the archive.

### Adjacent findings (recorded, not fixed)

- `src/kernels/sntrup1277/LICENSE` is CryptoLab's own attribution text, not an
  upstream file, and it is the only license text shipped for this kernel: the
  archive's `cryptoint/LICENSE` and `doc/license.md` were not imported (9
  `cryptoint/` files are shipped, all exact). For public-domain software no upstream
  grant text is required, but `THIRD_PARTY_NOTICES.md:20` points at our own file as
  "the in-repo notice", so the reader should know it is ours — which the archive's
  own statements (`doc/license.md`) would corroborate if ever cited.
  The top-level text still describes `tests/sha512.c`, `tests/kat_fds.c`,
  `tests/pqclean/randombytes.h` and a `Makefile` as "supporting code written for
  this standalone build" — those paths belong to the laboratory tree the kernel
  came from and are not shipped under `src/kernels/`. The licensing statement is
  correct for what is shipped; the file list is stale. Changing it means editing a
  file inside `src/kernels/`, so it is listed here rather than done.
- `THIRD_PARTY_NOTICES.md:18-19` point at `pq-crystals/mlkem-native` and
  `pq-crystals/mldsa-native`; both return HTTP 404. The org is `pq-code-package`.
  Row 18 also predates the EOL finding above, so its "byte-identical" phrasing
  needs the §4 qualification.

## 4. The one deviation from upstream: ML-KEM line endings (inherited, not introduced)

Every file in `src/kernels/mlkem1024/` — the 33 code files as well as `LICENSE`
and `FIPS202.md` — is stored with CRLF where upstream v2.0.0 stores LF. The
content is otherwise identical, so no cryptographic byte differs, and the claim
that is literally false is the *upstream* one: "byte-identical upstream
extraction" of this kernel.

What the manifest actually asserts is a different, narrower and still-true
proposition. Its `"byte_identical": true` flag compares each `sha256_final`
(the file in the laboratory `FINAL` tree) with each `sha256_production` (the file
in `src/kernels/`), and it is accurate: all 184 records were re-hashed for this
document, every `sha256_final` equals the digest of the corresponding `FINAL`
file, and every `sha256_production` equals the shipped bytes — the 13 that did not
are exactly the 13 carried by the patch manifests, and they match their
`patched_sha256` from the last manifest that touched them. So CryptoLab's import
introduced nothing.

The line endings were therefore inherited: all 35 files are CRLF in
`F:/proj/pq/FINAL/ml-kem-1024/` as well, and `FINAL` is pinned by its own
`SHA256SUMS`. The laboratory's `ml-kem-1024/UPSTREAM.md:21` makes the same
"byte-identical to upstream v2.0.0" statement about that tree, so the imprecision
predates this repository; the most likely mechanism is a `git clone` of
mlkem-native on a Windows host, where the Git-for-Windows system default
`core.autocrlf=true` rewrites the working files before they are copied out — the
same trap that §3 describes from the other side.

This is committed state, not a checkout artefact: `.gitattributes` deliberately
exempts `src/kernels/**` from end-of-line handling (`-text`), and the same rule
that protects the Foundation and oracle digests from re-normalisation is what makes
the CRLF persist in the object store — `git cat-file blob HEAD:src/kernels/mlkem1024/…`
returns bytes containing `\r\n`, while the same command on the SLH tree returns
pure LF. `mldsa87` came through the same extraction process without it, and
`slh-dsa-sha2-256f`, imported by a different route at all (a direct fetch of the
pinned commit), is exact in all 13 files. The deviation is confined to ML-KEM:
35 of the 188 files under the four kernel directories (189 counting
`src/kernels/EXTRACTION_MANIFEST.json` itself).

Consequences to keep in mind, in either direction:
- the KAT/ACVP behaviour cannot be affected — the C preprocessor and compiler treat
  both endings the same, and all suites pass;
- `tests/check_kernel_integrity.py` compares `src/kernels/**` against baseline
  commit `1efa11b`, so it currently PASSES precisely because the CRLF is stable;
- `tests/PQ_KERNEL_ASM_ALLOWANCE.json` is line-ending-sensitive in principle but
  out of scope here: it pins 8 files, all under `src/kernels/sntrup1277/`, and no
  ML-KEM file carries a pinned assembler region;
- `tests/verify_sha256.py` hard-fails with `FINAL != PRODUCTION` when a record's
  two digests differ, which is what makes option A below a schema question rather
  than a re-hash.

### Options presented

**A. Normalise the ML-KEM production tree to LF.** 35 files, mechanical, and it
makes the shipped bytes equal to upstream v2.0.0. The follow-through is bigger than
a re-hash: `sha256_final` would still be the CRLF digest of the pinned `FINAL` file
while `sha256_production` becomes the LF digest, so `tests/verify_sha256.py` fails
its `FINAL != PRODUCTION` assertion for those 35 records until the manifest gains an
explicit per-record end-of-line field and the gate learns to honour it (plus a
negative control, per AGENTS.md). `tests/check_kernel_integrity.py` compares against
`1efa11b` byte-for-byte, so the baseline reference has to move or record this
deviation. The allowance pin is not involved. Re-run `check_kernel_integrity`,
`check_portability` and the full matrix. Per AGENTS.md this edits `src/kernels/**`
and is an owner decision; it is not being done here. Note that it fixes the symptom
inside this repository only: the `FINAL` source tree stays CRLF, so the two-digest
difference is permanent rather than transitional.

**B. Keep the bytes and state the truth.** Leave `src/kernels/mlkem1024` exactly as
it is and qualify the upstream claim where it is made: "content-identical to
upstream mlkem-native v2.0.0; the shipped bytes carry CRLF, inherited from the
pinned extraction tree and pinned here by SHA-256 of the shipped bytes" in
`THIRD_PARTY_NOTICES.md`, `README.md` and the new `provenance` record, with this
document as the verification evidence. Zero kernel risk, every gate stays green,
and CryptoLab's own contract — the import equals the source tree it pins — remains
literally true.

B is the cheaper and the more accurate of the two: the difference is inherited, not
introduced, and A buys literal upstream equality only by making the manifest describe
two trees that no longer hash the same. A is the right choice if the owner wants the
shipped repository to be diffable against upstream byte-for-byte.

### Decision (owner, 2026-12-08): B

The owner approved option B: `src/kernels/mlkem1024` stays
byte-for-byte as it is, the provenance wording is qualified instead, and no
manifest schema change, gate change or integrity-baseline move follows from this.
The wording adopted, wherever the ML-KEM extraction is described:

> content-identical to upstream mlkem-native v2.0.0 (tag `v2.0.0`, commit
> `d1b2fe78…`); the shipped files carry CRLF where upstream stores LF, inherited
> from the pinned extraction tree, so the SHA-256 records in
> `EXTRACTION_MANIFEST.json` describe the shipped bytes and no cryptographic byte
> differs from upstream.

Applied to: `THIRD_PARTY_NOTICES.md` (ML-KEM row and the deviation paragraph), the
ML-KEM block of `src/kernels/EXTRACTION_MANIFEST.json` (`provenance_note` and
`mlkem1024.line_endings`, metadata only — no kernel file touched), `README.md` and
the DOCS-Web provenance page. The claim "byte-identical upstream extraction" is no
longer made unqualified for ML-KEM anywhere in this repository; for `mldsa87`,
`slh-dsa-sha2-256f` and `sntrup1277` it stands as measured.

This closes the last open question of §2–§4. The facts recorded above do not
depend on the choice.

## 5. Reproduce

From an empty directory (nothing enters the repository):

    curl -sSL -o mlkem.tar.gz  https://github.com/pq-code-package/mlkem-native/archive/refs/tags/v2.0.0.tar.gz
    curl -sSL -o mldsa.tar.gz  https://github.com/pq-code-package/mldsa-native/archive/refs/tags/v2.0.0.tar.gz
    curl -sSL -o nip.tar.gz    https://libntruprime.cr.yp.to/libntruprime-20260717.tar.gz
    curl -sSL -o ref.tar.gz    https://ntruprime.cr.yp.to/nist/ntruprime-20201007.tar.gz
    sha256sum mldsa.tar.gz nip.tar.gz ref.tar.gz
    git ls-remote --tags https://github.com/pq-code-package/mlkem-native   # v2.0.0 -> d1b2fe78…
    git ls-remote --tags https://github.com/pq-code-package/mldsa-native   # v2.0.0 -> 834a90d5…
    git init slh && git -C slh remote add origin https://github.com/pq-code-package/slhdsa-c
    git -C slh fetch --depth 1 origin dbfe42e6b0268ba31d568166550ee5bffa3be67d
    for t in mlkem mldsa nip ref; do tar -xzf $t.tar.gz; done

    python <repo>/audits/kernel-provenance-2026-12-08/verify_provenance.py \
        --mlkem mlkem-native-2.0.0 --mldsa mldsa-native-2.0.0 \
        --nip libntruprime-20260717 \
        --ref ntruprime-20201007/Reference_Implementation/kem/sntrup1277 \
        --slh slh

The script classifies every file under `src/kernels/<kernel>` as exact, eol-only,
a recorded derived/patched path, or FINDING, and exits non-zero on the first two
categories of problem (an unresolvable reference tree counts as SKIPPED and also
fails, so a pin cannot silently decay into "unverified but green"). It reads the
SLH reference through `git archive -c core.autocrlf=false`; `--slh-commit`
overrides the pinned id. `api.github.com` from this host is rate-limited, so
`git ls-remote` and the archive downloads are the reliable routes.
