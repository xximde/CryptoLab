/*
 * Buffer sizes derived from the kernel headers (never duplicated constants).
 *
 * The #error guards are the compile-time detection required by the build
 * policy: if the ML-KEM or ML-DSA parameter set is missing or wrong (for
 * example ML-KEM-768 instead of ML-KEM-1024 -- mlkem-native silently
 * defaults to 768), compilation of the library fails here. The static
 * assertions additionally pin the FIPS 203 / FIPS 204 sizes so that a
 * drifted kernel header cannot change the documented contract unnoticed.
 *
 * Each kernel block applies exactly when its algorithm is part of this build's
 * registry composition, which is the same condition that guards the registry
 * entry that consumes these macros. A composition without that algorithm
 * therefore neither compiles that kernel nor checks its sizes.
 */
#ifndef CRYPTO_SIZES_H
#define CRYPTO_SIZES_H

#include "crypto_composition.h"

#if CRYPTO_ENABLE_ALG_KEM_ML1024
#include "mlkem_native.h"

#if !defined(MLK_CONFIG_PARAMETER_SET) || MLK_CONFIG_PARAMETER_SET != 1024
#error "ML-KEM must be compiled with MLK_CONFIG_PARAMETER_SET=1024 (a build without this flag silently produces ML-KEM-768)"
#endif

#define CRYPTO_ML1024_PK MLKEM_PUBLICKEYBYTES(MLK_CONFIG_PARAMETER_SET)
#define CRYPTO_ML1024_SK MLKEM_SECRETKEYBYTES(MLK_CONFIG_PARAMETER_SET)
#define CRYPTO_ML1024_CT MLKEM_CIPHERTEXTBYTES(MLK_CONFIG_PARAMETER_SET)
#define CRYPTO_ML1024_SS MLKEM_BYTES

_Static_assert(CRYPTO_ML1024_PK == 1568, "ML-KEM-1024 public key size");
_Static_assert(CRYPTO_ML1024_SK == 3168, "ML-KEM-1024 secret key size");
_Static_assert(CRYPTO_ML1024_CT == 1568, "ML-KEM-1024 ciphertext size");
_Static_assert(CRYPTO_ML1024_SS == 32, "ML-KEM-1024 shared secret size");
#endif /* CRYPTO_ENABLE_ALG_KEM_ML1024 */

#if CRYPTO_ENABLE_ALG_SIGN_ML87
#include "mldsa_native.h"

#if !defined(MLD_CONFIG_PARAMETER_SET) || MLD_CONFIG_PARAMETER_SET != 87
#error "ML-DSA must be compiled with MLD_CONFIG_PARAMETER_SET=87"
#endif
#if !defined(MLD_CONFIG_NAMESPACE_PREFIX)
#error "ML-DSA must be compiled with MLD_CONFIG_NAMESPACE_PREFIX=mld"
#endif

#define CRYPTO_ML87_PK MLDSA_PUBLICKEYBYTES(MLD_CONFIG_PARAMETER_SET)
#define CRYPTO_ML87_SK MLDSA_SECRETKEYBYTES(MLD_CONFIG_PARAMETER_SET)
#define CRYPTO_ML87_SIG MLDSA_BYTES(MLD_CONFIG_PARAMETER_SET)

_Static_assert(CRYPTO_ML87_PK == 2592, "ML-DSA-87 public key size");
_Static_assert(CRYPTO_ML87_SK == 4896, "ML-DSA-87 secret key size");
_Static_assert(CRYPTO_ML87_SIG == 4627, "ML-DSA-87 signature size");
#endif /* CRYPTO_ENABLE_ALG_SIGN_ML87 */

#if CRYPTO_ENABLE_ALG_KEM_SNTRUP1277
#include "crypto_kem_sntrup1277.h"

#define CRYPTO_SNTRUP_PK crypto_kem_sntrup1277_PUBLICKEYBYTES
#define CRYPTO_SNTRUP_SK crypto_kem_sntrup1277_SECRETKEYBYTES
#define CRYPTO_SNTRUP_CT crypto_kem_sntrup1277_CIPHERTEXTBYTES
#define CRYPTO_SNTRUP_SS crypto_kem_sntrup1277_BYTES

_Static_assert(CRYPTO_SNTRUP_PK == 2067, "sntrup1277 public key size");
_Static_assert(CRYPTO_SNTRUP_SK == 3059, "sntrup1277 secret key size");
_Static_assert(CRYPTO_SNTRUP_CT == 1847, "sntrup1277 ciphertext size");
_Static_assert(CRYPTO_SNTRUP_SS == 32, "sntrup1277 shared secret size");
#endif /* CRYPTO_ENABLE_ALG_KEM_SNTRUP1277 */

#if CRYPTO_ENABLE_ALG_SLH_DSA_SHA2_256F
#include "slh_var.h"
#include "slh_dsa.h"

/* SLH-DSA-SHA2-256f (FIPS 205, n=32, h=68, d=17, hp=4, a=9, k=35, lg_w=4).
 * The kernel reports its sizes through slh_pk_sz()/slh_sk_sz()/slh_sig_sz() on
 * a runtime parameter table, so nothing here is a macro of the kernel; the
 * literals are the FIPS 205 values and test_kat_slhdsa compares them against
 * the kernel's own functions and against the official CAVP vector lengths. */
#if defined(SLH_EXPERIMENTAL)
#error "SLH_EXPERIMENTAL must not be defined: it switches the kernel to non-FIPS parameter maxima and enables mutable instrumentation globals"
#endif
#if !defined(SLH_MAX_N) || SLH_MAX_N != 32
#error "the SLH kernel must be built for the n=32 parameter set (SLH-DSA-256f)"
#endif
#if !defined(SLH_MAX_M) || SLH_MAX_M != 49
#error "the SLH kernel must keep the FIPS 205 message digest length m=49"
#endif

#define CRYPTO_SLH256F_PK (2u * 32u)                      /* pk = (PK.seed, PK.root) */
#define CRYPTO_SLH256F_SK (4u * 32u)                      /* sk = (SK.seed, SK.prf, PK.seed, PK.root) */
#define CRYPTO_SLH256F_SIG (49856u)                       /* n*(1 + k*(1+a) + h + d*len) */
#define CRYPTO_SLH256F_SEED (32u)                         /* R and every internal seed */

_Static_assert(CRYPTO_SLH256F_PK == 64, "SLH-DSA-SHA2-256f public key size");
_Static_assert(CRYPTO_SLH256F_SK == 128, "SLH-DSA-SHA2-256f secret key size");
_Static_assert(CRYPTO_SLH256F_SIG == 49856, "SLH-DSA-SHA2-256f signature size");
#endif /* CRYPTO_ENABLE_ALG_SLH_DSA_SHA2_256F */

#endif /* CRYPTO_SIZES_H */
