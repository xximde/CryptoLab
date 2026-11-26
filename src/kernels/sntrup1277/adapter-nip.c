/* Production adapter: exports the catalog public API symbols
 * crypto_kem_sntrup1277_ref_{keypair,enc,dec} on top of the libntruprime
 * 20260717 core (src-libntruprime/, compiled with
 * -DCRYPTO_NAMESPACE(name)=crypto_kem_sntrup1277_nip_##name, symbols
 * crypto_kem_sntrup1277_nip_kem_{keypair,enc,dec}).
 *
 * P2.1 approved patch (RNG error propagation): the core keypair/enc now
 * return int (0 on success, -1 when randombytes fails; the only failure
 * source inside the fixed-parameter core is the RNG). The adapter forwards
 * that result verbatim. keypair/enc may leave partially written buffers on
 * failure -- the caller must zeroize on nonzero return. dec is
 * deterministic and never fails.
 */

#include "crypto_kem_sntrup1277.h"
#include "nip_kem.h"

int crypto_kem_sntrup1277_ref_keypair(unsigned char *pk, unsigned char *sk)
{
  return crypto_kem_sntrup1277_nip_kem_keypair(pk, sk);
}

int crypto_kem_sntrup1277_ref_enc(unsigned char *c, unsigned char *k, const unsigned char *pk)
{
  return crypto_kem_sntrup1277_nip_kem_enc(c, k, pk);
}

int crypto_kem_sntrup1277_ref_dec(unsigned char *k, const unsigned char *c, const unsigned char *sk)
{
  crypto_kem_sntrup1277_nip_kem_dec(k, c, sk);
  return 0;
}
