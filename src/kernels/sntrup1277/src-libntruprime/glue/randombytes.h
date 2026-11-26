#ifndef randombytes_H
#define randombytes_H

/* P2.1 approved patch (RNG error propagation): the contract changes from
   void to int. Returns 0 on success and nonzero on system-RNG failure; on
   failure the contents of the output buffer are unspecified. The patch
   changes only this contract; random values, their distribution and the
   bytes consumed per call are unchanged. */
int randombytes(unsigned char *,unsigned long long);

#endif
