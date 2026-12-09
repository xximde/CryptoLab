# sntrup1277 kernel — license-notice manifest (upstream text left untouched)

The imported sntrup1277 kernel (`src/kernels/sntrup1277`, 101 records in
`src/kernels/EXTRACTION_MANIFEST.json`, all of them `byte_identical: true`) ships
the upstream `LICENSE` exactly as the laboratory tree published it:

    src/kernels/sntrup1277/LICENSE
    SHA-256 3108df64d204ba118f2d4e4e47891550428173df7db9d6bff373510899c0e06b
    (= sha256_final and sha256_production of that record, so the shipped bytes are
       the extracted bytes; nothing was edited here)

That text describes the **upstream package**, and several of the paths it names do
not exist in this repository. Measured 2026-12-08 against `src/kernels/sntrup1277/`
and against the whole tree:

| named in the upstream `LICENSE` | present here | how it reads in this repository |
|---|---|---|
| the reference implementation under `src/` | yes (`src/kernels/sntrup1277/src`, `src-libntruprime`) | applies: the kernel code itself |
| official KAT files under `kats/` | no | statement about the upstream package only |
| PQClean implementation under `tests/pqclean/` | no (no PQClean tree anywhere in this repo) | statement about the upstream package only |
| NIST software under `tests/nist-rng/` (`rng.h`, `rng_portable.c`) | no (`find` for `nist-rng`, `rng_portable.*`: no hits) | statement about the upstream package only |
| glue/test-support files `tests/sha512.[ch]`, `tests/kat_fds.c`, `tests/sha512_adapter.c`, `tests/test_*.c`, `tests/pqclean/randombytes.h`, `Makefile` | no | statement about the upstream package only |

## Position taken (owner decision of 2026-12-08)

- The original `LICENSE` is **not modified**. CryptoLab does not edit license texts
  inside kernel trees, and `tests/check_kernel_integrity.py` pins
  `src/kernels/sntrup1277/` against the import baseline — it would and must fail on
  any deviation, including an added or reworded notice.
- This addendum is the correction channel instead: it records, outside the kernel
  tree, which sentences of the upstream notice describe files this distribution does
  not contain.
- What this distribution actually ships under this component is the public-domain
  sntrup1277 reference code (NIST round-3 submission `ntruprime-20201007`, submitted
  as public-domain software) plus CryptoLab's own adapter
  (`src/kernels/sntrup1277/adapter-nip.c`, CryptoLab code) and the three
  CryptoLab-owned patch records (`RNG_ERROR_PATCH.json`,
  `SECRET_SCRUB_PATCH.json`, `EXTENDED_SCRUB_PATCH.json`). None of them inherits an
  obligation from the upstream `tests/` or `kats/` paragraphs, because none of those
  files is distributed here.
- The absence of a KAT directory for sntrup1277 is a test-coverage fact, not a
  licensing one; it is stated in the limitations page rather than implied by this
  file.

## Reproduce

    sha256sum src/kernels/sntrup1277/LICENSE        # the digest above
    grep -c '"algorithm": "sntrup1277"' src/kernels/EXTRACTION_MANIFEST.json
    for p in kats tests/pqclean tests/nist-rng tests/sha512.c tests/kat_fds.c Makefile; do
        [ -e "src/kernels/sntrup1277/$p" ] && echo "present $p" || echo "absent  $p"
    done
    ctest --test-dir <build> -R check_kernel_integrity   # PASS = the notice is intact

Related: `licenses/THIRD_PARTY_NOTICES.md` (sntrup1277 row). The sntrup1277
portability findings (2026-12-06) and the kernel-provenance closure review
(2026-12-08) are internal working records of this project and are not
distributed with the repository; the reproducible evidence is the commands
above and the gates they invoke.
