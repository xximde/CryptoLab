/*
 * cf_blake2_namespace.h -- symbol namespacing for the imported BLAKE2
 * reference files (D-7 mechanism (b): compile definitions supplied by this
 * project; the upstream sources carry no namespace mechanism).
 *
 * Every translation unit that includes blake2.h -- the two upstream .c
 * files (compiled with -include of this header), the wrapper below and the
 * shim -- must see the same renames, otherwise the link fails. The renamed
 * identifiers are function names only; the blake2b_state / blake2s_state
 * / param types keep their upstream spelling (types carry no link name).
 *
 * This header is CryptoLab own code; it lives in the wrapper directory so
 * that it stays in the strict "own" gate class.
 */
#ifndef CF_BLAKE2_NAMESPACE_H
#define CF_BLAKE2_NAMESPACE_H

#define blake2b cf_blake2b_one_shot
#define blake2b_init cf_blake2b_init
#define blake2b_init_key cf_blake2b_init_key
#define blake2b_init_param cf_blake2b_init_param
#define blake2b_update cf_blake2b_update
#define blake2b_final cf_blake2b_final

#define blake2s cf_blake2s_one_shot
#define blake2s_init cf_blake2s_init
#define blake2s_init_key cf_blake2s_init_key
#define blake2s_init_param cf_blake2s_init_param
#define blake2s_update cf_blake2s_update
#define blake2s_final cf_blake2s_final

/* compatibility alias defined in blake2b-ref.c (maps to blake2b); it is a
 * defined external symbol, so it must be namespaced like the others. */
#define blake2 cf_blake2_compat_one_shot

#endif /* CF_BLAKE2_NAMESPACE_H */
