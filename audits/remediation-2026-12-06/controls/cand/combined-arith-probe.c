/* Mechanism probe for the AEAD combined-length arithmetic. Not part of the
 * build: compiled twice (host and -m32 -c) to show what the missing SIZE_MAX
 * bound means on each. The 32-bit binary is not executed - this host has no
 * 32-bit runtime (gcc -print-multi-lib reports only ".;"). */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* the shape the wrappers used: total computed and compared in size_t */
static size_t total_before(size_t pt_len)
{
    return pt_len + 16u;
}

/* the shape now: total computed in uint64_t, bounded, only then narrowed */
static int total_after(size_t pt_len, size_t *out)
{
    uint64_t t;
    if (pt_len > UINT64_MAX - 16u)
        return 1;
    t = (uint64_t)pt_len + 16u;
    if (t > (uint64_t)SIZE_MAX)
        return 1;
    *out = (size_t)t;
    return 0;
}

#if SIZE_MAX == 4294967295u /* a 32-bit size_t */
_Static_assert((size_t)((size_t)SIZE_MAX - 8u + (size_t)16u) == (size_t)7u,
               "plaintext-plus-tag total wraps into 7 bytes");
_Static_assert(!(((size_t)SIZE_MAX - 8u) > (uint64_t)68719476704u),
               "the MAX_PT guard is inert here: 2^36-32 does not fit in size_t");
#endif

int main(void)
{
    size_t got = 0;
    size_t huge = SIZE_MAX - 8u;

    printf("sizeof(size_t)=%zu SIZE_MAX=%zu\n", sizeof(size_t), SIZE_MAX);
    printf("total_before(huge)=%zu (wrapped below the real total: %d)\n",
           total_before(huge), total_before(huge) < huge);
    printf("total_after(huge,&got)=%d (refused: %d)\n", total_after(huge, &got),
           total_after(huge, &got) == 1);
    return 0;
}
