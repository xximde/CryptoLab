// 20250302 djb: port to -Wc++-compat
#include "crypto_encode_1277x2627.h"
#include "crypto_encode.h"
#include "crypto_int16.h"
#include "crypto_int8.h"
#define int16 crypto_int16

#define p 1277

/* P5.2 approved patch (nested scrubbing): x is derived from the input
   polynomial a, which is secret-derived on every call path (Round_and_encode
   over pk*r in enc and dec), so it is zeroized by volatile byte stores after
   the encoded result has been written for the caller. Volatile accesses are
   observable side effects (C17 5.1.2.3), so the optimizer cannot remove
   them. Arithmetic and the output bytes are unchanged.
   Tracked in EXTENDED_SCRUB_PATCH.json. */
static void scrub(void *s,unsigned long long len)
{
  volatile unsigned char *v = s;
  while (len--) *v++ = 0;
}

void crypto_encode(unsigned char *out,const void *v)
{
  const int16 *a = (const int16 *) v;
  int16 x[p];
  int i;

  for (i = 0;i < p;++i) x[i] = 3*((10923*a[i]+16384)>>15);
  crypto_encode_1277x2627(out,x);
  scrub(x,sizeof x);
}
