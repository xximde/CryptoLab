#ifndef nip_kem_H
#define nip_kem_H

/* libntruprime 20260717, selected portable implementation, compiled with
   -DCRYPTO_NAMESPACE(name)=crypto_kem_sntrup1277_nip_##name */

/* P2.1 approved patch (RNG error propagation): keypair/enc return int
   (0 on success, -1 on randombytes failure); dec remains deterministic
   and void. */
extern int crypto_kem_sntrup1277_nip_kem_keypair(unsigned char *,unsigned char *);
extern int crypto_kem_sntrup1277_nip_kem_enc(unsigned char *,unsigned char *,const unsigned char *);
extern void crypto_kem_sntrup1277_nip_kem_dec(unsigned char *,const unsigned char *,const unsigned char *);

#endif
