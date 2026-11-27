// 20240812 djb: more cryptoint usage
#include "crypto_core.h"
#include "params.h"

#include "crypto_int8.h"
#include "crypto_int16.h"
#include "crypto_int32.h"
#define int8 crypto_int8
#define int16 crypto_int16
#define int32 crypto_int32
typedef int8 small;

typedef int16 Fq;
/* always represented as -(q-1)/2...(q-1)/2 */

/* P5.2 approved patch (nested scrubbing): fg and h always end as products
   with a secret multiplier (r in enc/Hide, g in keypair, f in dec), and f/
   f32 end secret-derived whenever the multiplicand is (keypair); all four
   are zeroized by volatile byte stores on every exit. Volatile accesses are
   observable side effects (C17 5.1.2.3), so the optimizer cannot remove
   them. Arithmetic and the output bytes are unchanged. Tracked in
   EXTENDED_SCRUB_PATCH.json. */
static void scrub(void *s,unsigned long long len)
{
  volatile unsigned char *v = s;
  while (len--) *v++ = 0;
}


/* works for -7000000 < x < 7000000 if q in 4591, 4621, 5167, 6343, 7177, 7879 */
static Fq Fq_freeze(int32 x)
{
  x -= q*((q18*x)>>18);
  x -= q*((q27*x+67108864)>>27);
  return x;
}

void crypto_core(unsigned char *outbytes,const unsigned char *inbytes,const unsigned char *kbytes,const unsigned char *cbytes)
{
  Fq f[p];
  int32 f32[p];
  int32 fg[p+p-1];
  Fq h[p];
  int i,j;

  crypto_decode_pxint16(f,inbytes);
  for (i = 0;i < p;++i)
    f32[i] = Fq_freeze(f[i]);

  for (i = 0; i < p + p - 1; ++i) fg[i] = 0;
  for (j = 0; j < p; ++j) {
    small gjx = kbytes[j];
    small gj0 = crypto_int8_bottombit_01(gjx);
    int32 gj = gj0-(gjx&(gj0<<1));
    for (i = 0; i < p; ++i) fg[i + j] += f32[i] * gj;
  }
  for (i = p; i < p + p - 1; ++i) fg[i - p] += fg[i];
  for (i = p; i < p + p - 1; ++i) fg[i - p + 1] += fg[i];
  for (i = 0; i < p; ++i) h[i] = Fq_freeze(fg[i]);

  crypto_encode_pxint16(outbytes,h);
  scrub(f,sizeof f);
  scrub(f32,sizeof f32);
  scrub(fg,sizeof fg);
  scrub(h,sizeof h);
}
