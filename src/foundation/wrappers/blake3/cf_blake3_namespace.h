/*
 * cf_blake3_namespace.h -- symbol namespacing for the imported BLAKE3 C
 * files (D-7 mechanism (b): compile definitions supplied by this project;
 * BLAKE3 provides no namespace macro).
 *
 * Applied to every translation unit that declares or calls these symbols:
 * upstream blake3.c and blake3_portable.c (via -include), the own portable
 * dispatch shim and the wrapper. Type names keep the upstream spelling;
 * only link-visible functions are renamed.
 */
#ifndef CF_BLAKE3_NAMESPACE_H
#define CF_BLAKE3_NAMESPACE_H

#define blake3_version cf_blake3_upstream_version
#define blake3_hasher_init cf_blake3_upstream_hasher_init
#define blake3_hasher_init_keyed cf_blake3_upstream_hasher_init_keyed
#define blake3_hasher_init_derive_key cf_blake3_upstream_hasher_init_derive_key
#define blake3_hasher_init_derive_key_raw \
    cf_blake3_upstream_hasher_init_derive_key_raw
#define blake3_hasher_update cf_blake3_upstream_hasher_update
#define blake3_hasher_finalize cf_blake3_upstream_hasher_finalize
#define blake3_hasher_finalize_seek cf_blake3_upstream_hasher_finalize_seek
#define blake3_hasher_reset cf_blake3_upstream_hasher_reset

/* Internal entry points blake3.c expects its dispatch layer to provide.
 * The definitions live in the own-code shim cf_blake3_dispatch_portable.c
 * (replacing the dropped c/blake3_dispatch.c, which carries a mutable
 * global and CPUID dispatch and must not enter the library). */
#define blake3_compress_in_place cf_blake3_dispatch_compress_in_place
#define blake3_compress_xof cf_blake3_dispatch_compress_xof
#define blake3_xof_many cf_blake3_dispatch_xof_many
#define blake3_hash_many cf_blake3_dispatch_hash_many
#define blake3_simd_degree cf_blake3_dispatch_simd_degree
#define blake3_compress_subtree_wide cf_blake3_upstream_compress_subtree_wide

#define blake3_compress_in_place_portable \
    cf_blake3_portable_compress_in_place
#define blake3_compress_xof_portable cf_blake3_portable_compress_xof
#define blake3_hash_many_portable cf_blake3_portable_hash_many

#endif /* CF_BLAKE3_NAMESPACE_H */
