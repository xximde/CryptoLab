/*
 * cf_libsodium_namespace.h -- symbol namespacing for the imported libsodium
 * XChaCha closure (owner decision D-7 step b: the mechanism is a project
 * supplied header, because libsodium has no namespacing macro of its own).
 *
 * The eight imported translation units define 52 link-visible globals
 * (measured with nm --defined-only -g over the objects built at
 * 77e1ce5d6dee871c49ef211222ba18ef0c486bda): 50 crypto_* names -- the public
 * entry points plus the two implementation records -- and the two
 * _crypto_*_pick_best_implementation functions. Renaming is not cosmetic:
 * the test-only AEGIS oracle of RD-5 also defines crypto_verify_16,
 * crypto_verify_32 and crypto_verify_64 from libsodium's own
 * crypto_verify/verify.c, and a test executable links that oracle together
 * with the crypto library, so two unprefixed definitions would be one
 * duplicate-symbol link failure. The collision was anticipated in
 * tests/oracle/libsodium-aegis/ORACLE_MANIFEST.json (usage_constraints.
 * collision_note); namespacing resolves it here rather than renaming the
 * oracle, which keeps the oracle byte-identical to upstream as D-3 requires.
 *
 * The spelling is cf_libsodium_upstream_<name>, following the
 * cf_aegis_upstream_<name> precedent set for RD-5. The mapping is one-to-one
 * and mechanical: no name is dropped, so an upstream sync can be diffed
 * symbol by symbol.
 *
 * Nothing that is not a link-visible symbol needs an entry. The typedefs
 * (crypto_stream_chacha20_implementation and friends) and every macro in the
 * imported headers -- crypto_stream_chacha20_KEYBYTES,
 * crypto_aead_xchacha20poly1305_ietf_ABYTES, ... -- are single tokens, so a
 * function-like rename never touches them; that is also why the renaming of
 * crypto_verify_16 cannot disturb crypto_verify_16_BYTES.
 *
 * sodium_memzero is in this header too: it is the only external function the
 * imported tree needs and does not define itself (measured with nm -u over the
 * eight objects: crypto_* cross-references, memset, and sodium_memzero). It is
 * a substrate, not an upstream symbol, so it gets the shorter
 * cf_libsodium_memzero spelling; its definition lives in cf_libsodium.c.
 *
 * Every translation unit that declares or defines these names must see this
 * header -- the upstream units through -include cf_libsodium_namespace.h and
 * cf_libsodium.c through an explicit #include -- otherwise the link fails on a
 * dangling reference.
 */
#ifndef CF_LIBSODIUM_NAMESPACE_H
#define CF_LIBSODIUM_NAMESPACE_H

/* substrate: defined by CryptoLab code on top of cf_scrub() */
#define sodium_memzero cf_libsodium_memzero

/* crypto_verify/verify.c */
#define crypto_verify_16 cf_libsodium_upstream_crypto_verify_16
#define crypto_verify_16_bytes cf_libsodium_upstream_crypto_verify_16_bytes
#define crypto_verify_32 cf_libsodium_upstream_crypto_verify_32
#define crypto_verify_32_bytes cf_libsodium_upstream_crypto_verify_32_bytes
#define crypto_verify_64 cf_libsodium_upstream_crypto_verify_64
#define crypto_verify_64_bytes cf_libsodium_upstream_crypto_verify_64_bytes

/* crypto_core/hchacha20/core_hchacha20.c */
#define crypto_core_hchacha20 cf_libsodium_upstream_crypto_core_hchacha20
#define crypto_core_hchacha20_constbytes \
    cf_libsodium_upstream_crypto_core_hchacha20_constbytes
#define crypto_core_hchacha20_inputbytes \
    cf_libsodium_upstream_crypto_core_hchacha20_inputbytes
#define crypto_core_hchacha20_keybytes \
    cf_libsodium_upstream_crypto_core_hchacha20_keybytes
#define crypto_core_hchacha20_outputbytes \
    cf_libsodium_upstream_crypto_core_hchacha20_outputbytes

/* crypto_stream/chacha20/ref/chacha20_ref.c */
#define crypto_stream_chacha20_ref_implementation \
    cf_libsodium_upstream_crypto_stream_chacha20_ref_implementation

/* crypto_stream/chacha20/stream_chacha20.c */
#define _crypto_stream_chacha20_pick_best_implementation \
    cf_libsodium_upstream_crypto_stream_chacha20_pick_best_implementation
#define crypto_stream_chacha20 cf_libsodium_upstream_crypto_stream_chacha20
#define crypto_stream_chacha20_ietf cf_libsodium_upstream_crypto_stream_chacha20_ietf
#define crypto_stream_chacha20_ietf_ext \
    cf_libsodium_upstream_crypto_stream_chacha20_ietf_ext
#define crypto_stream_chacha20_ietf_ext_xor_ic \
    cf_libsodium_upstream_crypto_stream_chacha20_ietf_ext_xor_ic
#define crypto_stream_chacha20_ietf_keybytes \
    cf_libsodium_upstream_crypto_stream_chacha20_ietf_keybytes
#define crypto_stream_chacha20_ietf_messagebytes_max \
    cf_libsodium_upstream_crypto_stream_chacha20_ietf_messagebytes_max
#define crypto_stream_chacha20_ietf_noncebytes \
    cf_libsodium_upstream_crypto_stream_chacha20_ietf_noncebytes
#define crypto_stream_chacha20_ietf_xor cf_libsodium_upstream_crypto_stream_chacha20_ietf_xor
#define crypto_stream_chacha20_ietf_xor_ic \
    cf_libsodium_upstream_crypto_stream_chacha20_ietf_xor_ic
#define crypto_stream_chacha20_keybytes \
    cf_libsodium_upstream_crypto_stream_chacha20_keybytes
#define crypto_stream_chacha20_messagebytes_max \
    cf_libsodium_upstream_crypto_stream_chacha20_messagebytes_max
#define crypto_stream_chacha20_noncebytes \
    cf_libsodium_upstream_crypto_stream_chacha20_noncebytes
#define crypto_stream_chacha20_xor cf_libsodium_upstream_crypto_stream_chacha20_xor
#define crypto_stream_chacha20_xor_ic \
    cf_libsodium_upstream_crypto_stream_chacha20_xor_ic

/* crypto_stream/xchacha20/stream_xchacha20.c */
#define crypto_stream_xchacha20 cf_libsodium_upstream_crypto_stream_xchacha20
#define crypto_stream_xchacha20_keybytes \
    cf_libsodium_upstream_crypto_stream_xchacha20_keybytes
#define crypto_stream_xchacha20_messagebytes_max \
    cf_libsodium_upstream_crypto_stream_xchacha20_messagebytes_max
#define crypto_stream_xchacha20_noncebytes \
    cf_libsodium_upstream_crypto_stream_xchacha20_noncebytes
#define crypto_stream_xchacha20_xor cf_libsodium_upstream_crypto_stream_xchacha20_xor
#define crypto_stream_xchacha20_xor_ic \
    cf_libsodium_upstream_crypto_stream_xchacha20_xor_ic

/* crypto_onetimeauth/poly1305/donna/poly1305_donna.c */
#define crypto_onetimeauth_poly1305_donna_implementation \
    cf_libsodium_upstream_crypto_onetimeauth_poly1305_donna_implementation

/* crypto_onetimeauth/poly1305/onetimeauth_poly1305.c */
#define _crypto_onetimeauth_poly1305_pick_best_implementation \
    cf_libsodium_upstream_crypto_onetimeauth_poly1305_pick_best_implementation
#define crypto_onetimeauth_poly1305 cf_libsodium_upstream_crypto_onetimeauth_poly1305
#define crypto_onetimeauth_poly1305_bytes \
    cf_libsodium_upstream_crypto_onetimeauth_poly1305_bytes
#define crypto_onetimeauth_poly1305_final \
    cf_libsodium_upstream_crypto_onetimeauth_poly1305_final
#define crypto_onetimeauth_poly1305_init \
    cf_libsodium_upstream_crypto_onetimeauth_poly1305_init
#define crypto_onetimeauth_poly1305_keybytes \
    cf_libsodium_upstream_crypto_onetimeauth_poly1305_keybytes
#define crypto_onetimeauth_poly1305_statebytes \
    cf_libsodium_upstream_crypto_onetimeauth_poly1305_statebytes
#define crypto_onetimeauth_poly1305_update \
    cf_libsodium_upstream_crypto_onetimeauth_poly1305_update
#define crypto_onetimeauth_poly1305_verify \
    cf_libsodium_upstream_crypto_onetimeauth_poly1305_verify

/* crypto_aead/xchacha20poly1305/aead_xchacha20poly1305.c */
#define crypto_aead_xchacha20poly1305_ietf_abytes \
    cf_libsodium_upstream_crypto_aead_xchacha20poly1305_ietf_abytes
#define crypto_aead_xchacha20poly1305_ietf_decrypt \
    cf_libsodium_upstream_crypto_aead_xchacha20poly1305_ietf_decrypt
#define crypto_aead_xchacha20poly1305_ietf_decrypt_detached \
    cf_libsodium_upstream_crypto_aead_xchacha20poly1305_ietf_decrypt_detached
#define crypto_aead_xchacha20poly1305_ietf_encrypt \
    cf_libsodium_upstream_crypto_aead_xchacha20poly1305_ietf_encrypt
#define crypto_aead_xchacha20poly1305_ietf_encrypt_detached \
    cf_libsodium_upstream_crypto_aead_xchacha20poly1305_ietf_encrypt_detached
#define crypto_aead_xchacha20poly1305_ietf_keybytes \
    cf_libsodium_upstream_crypto_aead_xchacha20poly1305_ietf_keybytes
#define crypto_aead_xchacha20poly1305_ietf_messagebytes_max \
    cf_libsodium_upstream_crypto_aead_xchacha20poly1305_ietf_messagebytes_max
#define crypto_aead_xchacha20poly1305_ietf_npubbytes \
    cf_libsodium_upstream_crypto_aead_xchacha20poly1305_ietf_npubbytes
#define crypto_aead_xchacha20poly1305_ietf_nsecbytes \
    cf_libsodium_upstream_crypto_aead_xchacha20poly1305_ietf_nsecbytes

#endif /* CF_LIBSODIUM_NAMESPACE_H */
