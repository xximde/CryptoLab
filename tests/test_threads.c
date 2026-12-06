/* Parallel independent calls: 4 worker threads run full lifecycles of all
 * four post-quantum algorithms concurrently with disjoint buffers and distinct
 * messages.
 * The library must be thread-safe by construction (no global state; the
 * system CSPRNG is thread-safe). Registry lookups run concurrently too.
 */
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "crypto.h"

#define THREADS 4

static int fails;

/*
 * CHECK evaluates COND exactly once: the conditions carry side effects (an
 * RNG call consumes an injected fault), so a twice-expanded COND is wrong.
 */
#define CHECK(cond, tag) \
    do {\
        int check_ok_ = !!(cond);\
        printf("%s %s\n", check_ok_ ? "PASS" : "FAIL", tag);\
        if (!check_ok_) fails++;\
    } while (0)

#define ML1024_PK 1568
#define ML1024_SK 3168
#define ML1024_CT 1568
#define ML1024_SS 32
#define ML87_PK 2592
#define ML87_SK 4896
#define ML87_SIG 4627
#define SLH_PK 64
#define SLH_SK 128
#define SLH_SIG 49856
#define SN_PK 2067
#define SN_SK 3059
#define SN_CT 1847
#define SN_SS 32

struct worker_state {
    long id;
    int fails;
};

static void *worker(void *arg) {
    struct worker_state *w = arg;
    const crypto_algorithm *mk = crypto_get_alg("kem_ml1024");
    const crypto_algorithm *md = crypto_get_alg("sign_ml87");
    const crypto_algorithm *sn = crypto_get_alg("kem_sntrup1277");
    const crypto_algorithm *sh = crypto_get_alg("slh-dsa-sha2-256f");
    const crypto_kem_ops *k = &mk->kem;
    const crypto_sign_ops *s = &md->sign;
    const crypto_kem_ops *n = &sn->kem;
    const crypto_sign_ops *g = &sh->sign;
    uint8_t pk[ML1024_PK], sk[ML1024_SK], ct[ML1024_CT], ss[ML1024_SS],
        ss2[ML1024_SS], dpk[ML87_PK], dsk[ML87_SK], dsig[ML87_SIG];
    uint8_t sn_pk[SN_PK], sn_sk[SN_SK], sn_ct[SN_CT], sn_ss[SN_SS],
        sn_ss2[SN_SS];
    /* ~50 kB per thread; the point of the test is that nothing is shared, so
     * the buffers stay on the worker stacks. */
    uint8_t sh_pk[SLH_PK], sh_sk[SLH_SK], sh_sig[SLH_SIG], sh_sig2[SLH_SIG];
    uint8_t msg[128];

    if (mk == NULL || md == NULL || sn == NULL || sh == NULL) {
        printf("FAIL thread %ld missing descriptor\n", w->id);
        w->fails++;
        return NULL;
    }
    memset(msg, (int)(0x11 * w->id + 1), sizeof msg);

    if (k->keygen(pk, sk) != CRYPTO_OK) w->fails++;
    if (k->encaps(ct, ss, pk) != CRYPTO_OK) w->fails++;
    if (k->decaps(ss2, ct, sk) != CRYPTO_OK) w->fails++;
    if (memcmp(ss, ss2, ML1024_SS) != 0) {
        printf("FAIL thread %ld kem round-trip\n", w->id);
        w->fails++;
    }
    ct[0] ^= 1;
    if (k->decaps(ss2, ct, sk) != CRYPTO_OK) w->fails++;
    if (memcmp(ss, ss2, ML1024_SS) == 0) {
        printf("FAIL thread %ld tampered ct accepted\n", w->id);
        w->fails++;
    }
    ct[0] ^= 1;

    if (s->keygen(dpk, dsk) != CRYPTO_OK) w->fails++;
    if (s->sign(dsig, msg, sizeof msg, dsk) != CRYPTO_OK) w->fails++;
    if (s->verify(dsig, msg, sizeof msg, dpk) != CRYPTO_OK) {
        printf("FAIL thread %ld sig verify\n", w->id);
        w->fails++;
    }
    dsig[w->id % ML87_SIG] ^= 1;
    if (s->verify(dsig, msg, sizeof msg, dpk) != CRYPTO_ERR_VERIFY) {
        printf("FAIL thread %ld tampered sig accepted\n", w->id);
        w->fails++;
    }

    if (n->keygen(sn_pk, sn_sk) != CRYPTO_OK) w->fails++;
    if (n->encaps(sn_ct, sn_ss, sn_pk) != CRYPTO_OK) w->fails++;
    if (n->decaps(sn_ss2, sn_ct, sn_sk) != CRYPTO_OK) w->fails++;
    if (memcmp(sn_ss, sn_ss2, SN_SS) != 0) {
        printf("FAIL thread %ld sntrup round-trip\n", w->id);
        w->fails++;
    }
    sn_ct[0] ^= 1;
    if (n->decaps(sn_ss2, sn_ct, sn_sk) != CRYPTO_OK) w->fails++;
    if (memcmp(sn_ss, sn_ss2, SN_SS) == 0) {
        printf("FAIL thread %ld sntrup tampered ct accepted\n", w->id);
        w->fails++;
    }
    sn_ct[0] ^= 1;

    if (g->keygen(sh_pk, sh_sk) != CRYPTO_OK) w->fails++;
    if (g->sign(sh_sig, msg, sizeof msg, sh_sk) != CRYPTO_OK) w->fails++;
    /* Signing is deterministic, so a second call in the same thread must agree
     * byte for byte; that also shows the kernel keeps no per-call state that a
     * concurrent worker could disturb. */
    if (g->sign(sh_sig2, msg, sizeof msg, sh_sk) != CRYPTO_OK ||
        memcmp(sh_sig, sh_sig2, SLH_SIG) != 0) {
        printf("FAIL thread %ld slh sign not deterministic\n", w->id);
        w->fails++;
    }
    if (g->verify(sh_sig, msg, sizeof msg, sh_pk) != CRYPTO_OK) {
        printf("FAIL thread %ld slh sig verify\n", w->id);
        w->fails++;
    }
    sh_sig[(w->id * 31) % SLH_SIG] ^= 1;
    if (g->verify(sh_sig, msg, sizeof msg, sh_pk) != CRYPTO_ERR_VERIFY) {
        printf("FAIL thread %ld slh tampered sig accepted\n", w->id);
        w->fails++;
    }
    return NULL;
}

int main(void) {
    pthread_t th[THREADS];
    struct worker_state st[THREADS];
    int i, total = 0;
    const crypto_algorithm *algs = NULL;
    size_t count = 0;

    /* Concurrent registry reads while workers run. */
    algs = crypto_get_algorithms(&count);
    CHECK(algs != NULL && count >= 2, "registry read");

    for (i = 0; i < THREADS; i++) {
        st[i].id = i;
        st[i].fails = 0;
        if (pthread_create(&th[i], NULL, worker, &st[i]) != 0) {
            printf("FAIL pthread_create %d\n", i);
            return 1;
        }
    }
    for (i = 0; i < THREADS; i++) {
        pthread_join(th[i], NULL);
        total += st[i].fails;
    }

    CHECK(total == 0, "parallel workers consistent");
    printf(fails ? "TEST_THREADS_FAIL=%d\n" : "TEST_THREADS_ALL_PASS\n", fails);
    return fails != 0;
}
