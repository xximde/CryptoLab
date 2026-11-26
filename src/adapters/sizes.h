/*
 * Buffer sizes derived from the kernel headers (never duplicated constants).
 *
 * The #error guards are the compile-time detection required by the build
 * policy: if the ML-KEM or ML-DSA parameter set is missing or wrong (for
 * example ML-KEM-768 instead of ML-KEM-1024 -- mlkem-native silently
 * defaults to 768), compilation of the library fails here. The static
 * assertions additionally pin the FIPS 203 / FIPS 204 sizes so that a
 * drifted kernel header cannot change the documented contract unnoticed.
 */
#ifndef CRYPTO_SIZES_H
#define CRYPTO_SIZES_H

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

#include "crypto_kem_sntrup1277.h"

#define CRYPTO_SNTRUP_PK crypto_kem_sntrup1277_PUBLICKEYBYTES
#define CRYPTO_SNTRUP_SK crypto_kem_sntrup1277_SECRETKEYBYTES
#define CRYPTO_SNTRUP_CT crypto_kem_sntrup1277_CIPHERTEXTBYTES
#define CRYPTO_SNTRUP_SS crypto_kem_sntrup1277_BYTES

_Static_assert(CRYPTO_SNTRUP_PK == 2067, "sntrup1277 public key size");
_Static_assert(CRYPTO_SNTRUP_SK == 3059, "sntrup1277 secret key size");
_Static_assert(CRYPTO_SNTRUP_CT == 1847, "sntrup1277 ciphertext size");
_Static_assert(CRYPTO_SNTRUP_SS == 32, "sntrup1277 shared secret size");

#endif /* CRYPTO_SIZES_H */
