# CryptoLab license addenda

This directory holds license texts and attribution notes that CryptoLab ships
**in addition to** the license files bundled inside the imported source
trees. It exists so that additional texts can be redistributed without
touching any file under `src/kernels/**` or `src/foundation/upstream/**`
(byte-identity of those trees is pinned by `EXTRACTION_MANIFEST.json` and
`tests/check_kernel_integrity.py` — adding a file there would break the
gates, not fix them).

Rules of this directory:

- every text file is a verbatim license text; commentary lives in the
  `README.md` of the same subdirectory;
- a subdirectory is added only when a conservative reading of an upstream
  grant (owner decision D4, `audits/OWNER-DECISIONS-FINAL-2026-12-08.md`)
  requires shipping more than the bundled file, or when the choice exercised
  by CryptoLab must be recorded;
- a record that describes a kernel or a component is shipped only when the
  build actually links it — the install rules and `tests/check_install_sdk.py`
  both derive the set from `crypto_composition.json`, so a configuration with
  `CRYPTO_ENABLE_SIGN=OFF` ships no SLH-DSA record;
- nothing here overrides, narrows or expands any upstream license;
  `THIRD_PARTY_NOTICES.md` remains the attribution index.

Layout:

    upstream/krml/        KaRaMeL runtime headers imported with HACL*
                          ("Apache 2.0 and MIT Licenses" — both texts shipped)
    upstream/slhdsa-c/    record of the grant choice exercised for SLH-DSA
    upstream/sntrup1277/  manifest of the files named by the kernel's original
                          LICENSE that this repository does not ship (owner
                          decision D12: the license text itself is not modified)

Installed into
`${CMAKE_INSTALL_DOCDIR}/third-party/addenda/...` by the rules in
`CMakeLists.txt`; completeness is asserted by `tests/check_install_sdk.py`.
