#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "crypto.h"

static _Alignas(max_align_t) unsigned char ctx[4096];

int main(void)
{
    const char *names[] = { "turboshake128", "turboshake256" };
    const uint8_t domains[] = { 0, 1, 0x1f, 0x7f, 0x80, 0xff };
    uint8_t out[32], reference[32];
    size_t i, j, k;
    for (i = 0; i < 2; i++) {
        const crypto_algorithm *a = crypto_get_alg(names[i]);
        if (a == NULL || a->xof.context_size > sizeof ctx ||
            a->xof.context_alignment > _Alignof(max_align_t) ||
            a->xof.ctx_init_params == NULL) return 2;
        if (a->xof.xof(reference, sizeof reference, (const uint8_t *)"abc", 3) != CRYPTO_OK) return 3;
        for (j = 0; j < sizeof domains; j++) {
            int init, absorb = 99, squeeze = 99;
            memset(ctx, 0xa5, sizeof ctx);
            memset(out, 0x5a, sizeof out);
            init = a->xof.ctx_init_params(ctx, NULL, 0, &domains[j], 1);
            if (init == CRYPTO_OK) {
                absorb = a->xof.absorb(ctx, (const uint8_t *)"abc", 3);
                if (absorb == CRYPTO_OK) squeeze = a->xof.squeeze(ctx, out, sizeof out);
                a->xof.ctx_clear(ctx);
            }
            printf("%s D=%02x init=%d absorb=%d squeeze=%d default_equal=%d output=", names[i], domains[j], init, absorb, squeeze, memcmp(out, reference, sizeof out) == 0);
            for (k = 0; k < sizeof out; k++) printf("%02x", out[k]);
            putchar('\n');
        }
    }
    return 0;
}
