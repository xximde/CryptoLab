/*
 * Symbol namespacing for the imported Argon2 upstream (D-7 mechanism (b):
 * compile definitions supplied by this project; phc-winner-argon2 ships no
 * namespace knob). Applied with -include to the Argon2 translation units in
 * src/foundation/upstream/argon2/, and included directly (before argon2.h) by
 * every own-code translation unit that calls the upstream API.
 *
 * These are the generic, link-visible internal names Argon2 uses
 * (initialize(), finalize(), blake2b(), encode_string() ...). Left as they
 * are they would collide with any other unit in a host program, and
 * blake2b() would clash with the BLAKE2 component imported by Group D, so
 * every one of them is renamed.
 *
 * The public argon2_* API is renamed with it. Nothing outside this repository
 * is supposed to reach Argon2 through the archive: the registry in
 * src/crypto.c is the only approved surface (D-10), and the export list keeps
 * the shared library down to two symbols. Renaming also means a host program
 * that links a system libargon2 cannot bind CryptoLab's copy by accident,
 * which a baseline allowance in tests/static_link_baseline.json would not
 * prevent. Type names (argon2_context, argon2_type) and the ARGON2_* status
 * macros keep their upstream spelling; only link-visible functions move.
 */
#ifndef CF_ARGON2_NAMESPACE_H
#define CF_ARGON2_NAMESPACE_H

#define initialize cf_argon2_initialize
#define finalize cf_argon2_finalize
#define fill_segment cf_argon2_fill_segment
#define fill_memory_blocks cf_argon2_fill_memory_blocks
#define fill_first_blocks cf_argon2_fill_first_blocks
#define initial_hash cf_argon2_initial_hash
#define index_alpha cf_argon2_index_alpha
#define validate_inputs cf_argon2_validate_inputs
#define allocate_memory cf_argon2_allocate_memory
#define free_memory cf_argon2_free_memory
#define secure_wipe_memory cf_argon2_secure_wipe_memory
#define clear_internal_memory cf_argon2_clear_internal_memory
#define init_block_value cf_argon2_init_block_value
#define copy_block cf_argon2_copy_block
#define xor_block cf_argon2_xor_block
#define encode_string cf_argon2_encode_string
#define decode_string cf_argon2_decode_string
#define b64len cf_argon2_b64len
#define numlen cf_argon2_numlen
#define blake2b cf_argon2_blake2b
#define blake2b_init cf_argon2_blake2b_init
#define blake2b_init_key cf_argon2_blake2b_init_key
#define blake2b_init_param cf_argon2_blake2b_init_param
#define blake2b_update cf_argon2_blake2b_update
#define blake2b_final cf_argon2_blake2b_final
#define blake2b_long cf_argon2_blake2b_long

/* The public API of the reference implementation (include/argon2.h). */
#define argon2_ctx cf_argon2_argon2_ctx
#define argon2_encodedlen cf_argon2_argon2_encodedlen
#define argon2_error_message cf_argon2_argon2_error_message
#define argon2_hash cf_argon2_argon2_hash
#define argon2_type2string cf_argon2_argon2_type2string
#define argon2_verify cf_argon2_argon2_verify
#define argon2_verify_ctx cf_argon2_argon2_verify_ctx
#define argon2d_ctx cf_argon2_argon2d_ctx
#define argon2d_hash_encoded cf_argon2_argon2d_hash_encoded
#define argon2d_hash_raw cf_argon2_argon2d_hash_raw
#define argon2d_verify cf_argon2_argon2d_verify
#define argon2d_verify_ctx cf_argon2_argon2d_verify_ctx
#define argon2i_ctx cf_argon2_argon2i_ctx
#define argon2i_hash_encoded cf_argon2_argon2i_hash_encoded
#define argon2i_hash_raw cf_argon2_argon2i_hash_raw
#define argon2i_verify cf_argon2_argon2i_verify
#define argon2i_verify_ctx cf_argon2_argon2i_verify_ctx
#define argon2id_ctx cf_argon2_argon2id_ctx
#define argon2id_hash_encoded cf_argon2_argon2id_hash_encoded
#define argon2id_hash_raw cf_argon2_argon2id_hash_raw
#define argon2id_verify cf_argon2_argon2id_verify
#define argon2id_verify_ctx cf_argon2_argon2id_verify_ctx

#endif /* CF_ARGON2_NAMESPACE_H */
