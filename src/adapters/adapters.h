/*
 * Internal adapter declarations. Not installed, not part of the public API.
 *
 * Kernel RNG symbol isolation: each kernel TU is compiled with
 * -Drandombytes=<crypto_<kernel>_randombytes> so that no bare "randombytes"
 * symbol exists in the library and no incompatible function pointer types
 * are ever formed (mlkem/mldsa use int(...,size_t), the libntruprime glue
 * uses int(...,unsigned long long) per the P2.1 RNG-error-propagation
 * patch).
 */
#ifndef CRYPTO_ADAPTERS_H
#define CRYPTO_ADAPTERS_H

#include <stdint.h>

#include "crypto.h"
#include "random.h"

/* Kernel-facing RNG bridges (called by the kernels under their renamed
 * symbol). mlkem/mldsa/sntrup: int signature, failure propagates. */
int crypto_mlkem_randombytes(uint8_t *out, size_t outlen);
int crypto_mldsa_randombytes(uint8_t *out, size_t outlen);
/* libntruprime glue signature (unsigned long long length, P2.1 int contract). */
int crypto_sntrup_randombytes(unsigned char *out, unsigned long long n);

/* Adapter entry points return int (not crypto_status): the registry stores
 * them in the public ops structs whose members are int (*)(...). Calling a
 * function through an incompatible function-pointer type is undefined
 * behaviour (C11 6.3.2.3), and clang -fsanitize=function traps on it; the
 * enum constants convert to int at the return. */
/* ML-KEM-1024 */
int crypto_mlkem1024_keygen(uint8_t *pk, uint8_t *sk);
int crypto_mlkem1024_encaps(uint8_t *ct, uint8_t *ss,
                            const uint8_t *pk);
int crypto_mlkem1024_decaps(uint8_t *ss, const uint8_t *ct,
                            const uint8_t *sk);

/* ML-DSA-87 */
int crypto_mldsa87_keygen(uint8_t *pk, uint8_t *sk);
int crypto_mldsa87_sign(uint8_t *sig, const uint8_t *msg,
                        size_t msglen, const uint8_t *sk);
int crypto_mldsa87_verify(const uint8_t *sig, const uint8_t *msg,
                          size_t msglen, const uint8_t *pk);

/* sntrup1277 */
int crypto_sntrup1277_keygen(uint8_t *pk, uint8_t *sk);
int crypto_sntrup1277_encaps(uint8_t *ct, uint8_t *ss,
                             const uint8_t *pk);
int crypto_sntrup1277_decaps(uint8_t *ss, const uint8_t *ct,
                             const uint8_t *sk);

/* SLH-DSA-SHA2-256f. The kernel takes its RBG as a function pointer, so this
 * algorithm needs no renamed randombytes symbol (see adapters/slhdsa256f.c). */
int crypto_slh256f_keygen(uint8_t *pk, uint8_t *sk);
int crypto_slh256f_sign(uint8_t *sig, const uint8_t *msg,
                        size_t msglen, const uint8_t *sk);
int crypto_slh256f_verify(const uint8_t *sig, const uint8_t *msg,
                          size_t msglen, const uint8_t *pk);

#endif /* CRYPTO_ADAPTERS_H */
