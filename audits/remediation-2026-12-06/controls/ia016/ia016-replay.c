/* IA-016 replay probe: TurboSHAKE domain byte acceptance, all 256 values.
 *
 * Prints one line per D for the one-shot _d path and the streaming
 * ctx_init_params path, plus a 16-byte digest prefix for the accepted
 * one-shot calls so the runner can verify the fix did not change any
 * in-range digest. Harness code: no heap, no threads, deterministic. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "crypto.h"
#include "cf_xkcp.h"

static _Alignas(8) uint8_t ctx[CF_XKCP_TURBOSHAKE_CTX_SIZE];

static void hex16(const uint8_t *p, char *out) {
    static const char hex[] = "0123456789abcdef";
    unsigned i;
    for (i = 0u; i < 16u; i++) {
        out[2u * i] = hex[p[i] >> 4];
        out[2u * i + 1u] = hex[p[i] & 0x0Fu];
    }
    out[32u] = '\0';
}

int main(void) {
    static const uint8_t msg[1] = {0x61};
    uint8_t o[32];
    char hx[33];
    unsigned d;
    for (d = 0u; d < 256u; d++) {
        uint8_t db = (uint8_t)d;
        int rc1 = cf_xkcp_turboshake128_d(o, sizeof o, msg, 1u, db);
        int rc2 = cf_xkcp_turboshake128_ctx_init_params(ctx, NULL, 0u, &db, 1u);
        memset(ctx, 0, sizeof ctx);
        if (rc1 == CRYPTO_OK)
            hex16(o, hx);
        else
            hx[0] = '\0';
        printf("d=%02x oneshot=%d ctx=%d dg=%s\n", d, rc1, rc2, hx);
    }
    return 0;
}
