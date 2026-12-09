# KaRaMeL runtime headers (`krml/internal/*`) imported with HACL*

Every imported KaRaMeL runtime header (`src/foundation/upstream/hacl/krml/internal/*`
and `krml/lowstar_endianness.h`) carries the two-line notice:

    Copyright (c) INRIA and Microsoft Corporation. All rights reserved.
    Licensed under the Apache 2.0 and MIT Licenses.

The word "and" does not state whether this is a dual license (recipient
choice) or a cumulative requirement; the HACL* repository does not resolve
the reading in the files we import. The ambiguity is recorded in the project's
component license matrix §9 (internal review material, 2026-12-06).

## Position taken (owner decision D4, 2026-12-08)

Conservative: comply with **both** licenses' applicable requirements as if
each applied on its own, and ship **both** texts. Both licenses permit
redistribution of these headers and impose only attribution and
notice-retention duties in source form, which are met by:

- keeping every upstream file byte-identical, notice headers included
  (pinned by `src/kernels/EXTRACTION_MANIFEST.json` lineage and the
  Foundation manifests);
- reproducing `Apache-2.0.txt` (verbatim copy of the imported HACL*
  repository `LICENSE`, same bytes as
  `src/foundation/upstream/hacl/LICENSE`);
- reproducing `MIT.txt` (the MIT grant text as bundled in the imported HACL*
  code headers, e.g. `Hacl_Krmllib.h`; per-file copyright lines remain those
  written by upstream in each file);
- pointing at both from `THIRD_PARTY_NOTICES.md`.

Under either reading — OR or AND — the redistribution duties are satisfied by
the above; no warranty or endorsement is claimed or disclaimed beyond the
texts themselves.

This directory is an addendum, not an exemption: the original files were not
modified.
