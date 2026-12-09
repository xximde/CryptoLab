# SLH-DSA kernel (slhdsa-c) — grant choice exercised

The imported SLH-DSA-SHA2-256f kernel
(`src/kernels/slh-dsa-sha2-256f/slhdsa-c`, pinned at upstream commit
`dbfe42e6b0268ba31d568166550ee5bffa3be67d`) carries, in all 12 of its C
source/header files, the identifier:

    SPDX-License-Identifier: Apache-2.0 OR ISC OR MIT

i.e. a triple license with the choice left to the recipient. The upstream
bundle inside the kernel tree reproduces only the ISC text
(`slhdsa-c/LICENSE`). The mismatch — tri-grant SPDX versus ISC-only bundled
text — is recorded in the project's component license matrix §9 (internal review
material, 2026-12-06).

## Position taken (owner decisions D4 and D5 discipline, 2026-12-08)

- CryptoLab exercises the recipient's choice and distributes this component
  under the **ISC** grant, which is the text bundled by upstream itself;
  the provided ISC grant is used as offered.
- All original SPDX headers and sources remain **byte-identical** — the
  kernel tree is not the place to add license files, and it is not touched
  (`tests/check_kernel_integrity.py` would and must fail on any deviation).
- No additional license texts are needed for this position: the chosen
  branch is documented here, and the ISC text travels with the kernel in
  the install SDK (`third-party/kernels/.../LICENSE`).
- If the owner later elects a different branch (Apache-2.0 or MIT), the
  corresponding text must be added to this directory as an addendum and
  `THIRD_PARTY_NOTICES.md` updated — this is a distribution choice, not a
  kernel modification.

Attribution: the code originates with Markku-Juhani O. Saarinen (2023–2025),
donated to the slhdsa-c project, per the upstream `LICENSE` header comment.
