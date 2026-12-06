/*
 * cf_aegis_namespace.h -- symbol namespacing for the imported
 * aegis-bitsliced sources (D-7 mechanism (b): compile definitions supplied by
 * this project; the upstream tree has no namespacing mechanism of its own).
 *
 * The two imported translation units define exactly ten link-visible globals
 * (measured with nm --defined-only -g over the objects built at
 * 1ac46c4868b749d67221ef8bc76977705a333389): eight aegis256_* entry points from
 * src/aegis256.c and the two helpers from src/common.c. The gate
 * tests/check_static_link.py accepts only the crypto_/cf_ prefixes unless a
 * baseline namespace entry is approved, so the upstream units are compiled
 * with '-include cf_aegis_namespace.h' and each name gains a cf_ prefix.
 *
 * The chosen spelling is cf_aegis_upstream_<name>, following the
 * cf_blake3_upstream_hasher_init precedent, rather than the shorter
 * cf_aegis256_<name>. The reason is that the wrapper's own public API uses
 * cf_aegis256_encrypt_detached and friends (with the CryptoLab argument
 * contract: separate out_len/written validation, error codes instead of -1),
 * and those two roles must not share a spelling in one translation unit: this
 * file is included by the wrapper TU as well, so a cf_aegis256_encrypt_* macro
 * would rewrite the wrapper's own declarations and produce a type conflict.
 * The mapping to the upstream spelling stays one-to-one and mechanical.
 *
 * Nothing else needs an entry: AesBlock/AesBlocks/Vec are typedefs, the
 * macros (RATE, ALIGNMENT, LOAD32_LE, aegis256_KEYBYTES, ...) and the static
 * functions (aegis256_init, aegis256_mac, aegis_round, ...) emit no link
 * symbol, and the variant headers declare functions whose definitions are not
 * imported. The renamed set also stays clear of libsodium's public
 * crypto_aegis256_* family, which the differential oracle links against.
 *
 * Every TU that declares or defines these names must see this header -- the
 * upstream units through the -include flag and cf_aegis.c through an explicit
 * #include -- otherwise the link fails on a dangling reference.
 */
#ifndef CF_AEGIS_NAMESPACE_H
#define CF_AEGIS_NAMESPACE_H

/* src/include/aegis256.h + src/aegis256.c */
#define aegis256_abytes_max cf_aegis_upstream_abytes_max
#define aegis256_abytes_min cf_aegis_upstream_abytes_min
#define aegis256_decrypt cf_aegis_upstream_decrypt
#define aegis256_decrypt_detached cf_aegis_upstream_decrypt_detached
#define aegis256_encrypt cf_aegis_upstream_encrypt
#define aegis256_encrypt_detached cf_aegis_upstream_encrypt_detached
#define aegis256_keybytes cf_aegis_upstream_keybytes
#define aegis256_npubbytes cf_aegis_upstream_npubbytes

/* src/include/aegis.h + src/common.c */
#define aegis_verify_16 cf_aegis_upstream_verify_16
#define aegis_verify_32 cf_aegis_upstream_verify_32

#endif /* CF_AEGIS_NAMESPACE_H */
