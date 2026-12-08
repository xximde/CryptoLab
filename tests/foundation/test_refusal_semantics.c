/* IA-003: one failure semantics for the whole registry.
 *
 * include/crypto.h promises "Nothing is written" for
 * CRYPTO_ERR_OUTPUT_TOO_SMALL and "No output is written" for
 * CRYPTO_ERR_MEMORY, while a failed authentication must hand back zeroized
 * plaintext. Those two rules are only coherent together if they are tied to
 * where the rejection happens:
 *
 *   - a refusal raised before the transform runs has produced no secret, and
 *     the buffer it declines to write belongs to the caller, so it must stay
 *     byte-exact;
 *   - a failure raised after the kernel ran may leave key material in an
 *     output, so that span is zeroized before the status is returned.
 *
 * Every case drives a descriptor the way a generic caller would: lengths come
 * from the descriptor, a refusal must leave every watched caller buffer
 * untouched, and each refused call is retried with sufficient capacity to prove
 * that the refusal was the length path and that the streaming state survived
 * it. The post-kernel half is asserted too, so the zeroization this test
 * preserves cannot silently disappear later.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "crypto.h"

#define OUT_CAP   32768u /* >= every max_output_size refused as "too long"  */
#define DATA_CAP   8192u
#define TAG_CAP    1024u
#define KEY_CAP     512u
#define CTX_CAP    4096u /* registry max context_size is 2048               */

static int fails, checks;

static uint8_t out_buf[OUT_CAP], out_ref[OUT_CAP];
static uint8_t pt_buf[DATA_CAP], pt_ref[DATA_CAP];
static uint8_t ct_buf[DATA_CAP], ct_ref[DATA_CAP];
static uint8_t tag_buf[TAG_CAP], tag_ref[TAG_CAP];
static uint8_t in_buf[DATA_CAP], key_buf[KEY_CAP], nonce_buf[64];
static uint8_t alias_ref[DATA_CAP];
static uint8_t ref_digest[128], ref_tag[TAG_CAP];
/* The context alignment a component requires comes from its descriptor,
 * and the widest demand in the registry is XXH3 at 64 bytes. A long double
 * union is 16-byte aligned on GCC but only 8 on clang for Windows, so the
 * requirement is stated instead of inferred from a scalar type. */
#define CTX_ALIGN_MAX 64u
static _Alignas(CTX_ALIGN_MAX) uint8_t ctx_mem[CTX_CAP];

static const uint8_t *watch_p[4];
static const uint8_t *watch_r[4];
static size_t watch_n[4];
static size_t watch_i;

static void watch_reset(void)
{
    watch_i = 0;
}

static void watch_arm(uint8_t *p, uint8_t *ref, size_t n)
{
    size_t i;

    for (i = 0; i < n; i++)
        p[i] = (uint8_t)(0x5au + i * 31u + (i >> 8) * 7u);
    memcpy(ref, p, n);
    if (watch_i < 4 && n != 0) {
        watch_p[watch_i] = p;
        watch_r[watch_i] = ref;
        watch_n[watch_i] = n;
        watch_i++;
    }
}

/* The first caller byte this call touched, or -1 when it touched none. */
static long first_touched(void)
{
    size_t k, i;

    for (k = 0; k < watch_i; k++) {
        for (i = 0; i < watch_n[k]; i++) {
            if (watch_p[k][i] != watch_r[k][i])
                return (long)(i + (k == 1 ? 0x1000000u : k == 2 ? 0x2000000u : 0));
        }
    }
    return -1;
}

static void refused(const char *name, const char *op, int rc, int want)
{
    long at = first_touched();

    checks++;
    if (rc == want && at < 0)
        return;
    fails++;
    if (rc == want)
        printf("FAIL %s: %s status right but wrote_at=%ld\n", name, op, at);
    else if (at < 0)
        printf("FAIL %s: %s rc=%d want=%d (wrote nothing)\n", name, op, rc, want);
    else
        printf("FAIL %s: %s rc=%d want=%d wrote_at=%ld\n", name, op, rc, want, at);
}

/* OQ-3 settles the zero-byte output contract: a zero-length XOF request is
 * valid, returns CRYPTO_OK, writes nothing and leaves the stream position
 * and the cryptographic state untouched. */
static void zero_len_ok(const char *name, const char *op, int rc)
{
    checks++;
    if (first_touched() >= 0) {
        fails++;
        printf("FAIL %s: %s wrote_at=%ld\n", name, op, first_touched());
        return;
    }
    if (rc != CRYPTO_OK) {
        fails++;
        printf("FAIL %s: %s rc=%d want=0\n", name, op, rc);
        return;
    }
}

static void passed(const char *name, const char *op, int rc)
{
    checks++;
    if (rc == CRYPTO_OK)
        return;
    fails++;
    printf("FAIL %s: %s rc=%d want=0\n", name, op, rc);
}

static void expect(const char *name, const char *op, int ok)
{
    checks++;
    if (ok != 0)
        return;
    fails++;
    printf("FAIL %s: %s\n", name, op);
}

static int all_zero(const uint8_t *p, size_t n)
{
    size_t i;

    for (i = 0; i < n; i++) {
        if (p[i] != 0u)
            return 0;
    }
    return 1;
}

static void arm_inputs(void)
{
    size_t i;

    for (i = 0; i < sizeof in_buf; i++)
        in_buf[i] = (uint8_t)(i * 7u + 1u);
    for (i = 0; i < sizeof key_buf; i++)
        key_buf[i] = (uint8_t)(i * 11u + 2u);
    for (i = 0; i < sizeof nonce_buf; i++)
        nonce_buf[i] = (uint8_t)(i * 13u + 3u);
}

/* ------------------------------------------------------------------ */
/* HASH                                                               */
/* ------------------------------------------------------------------ */

static void probe_hash(const crypto_algorithm *a)
{
    const crypto_hash_ops *h = &a->hash;
    size_t dsz = h->digest_size, mn = h->min_output_size, mx = h->max_output_size;
    size_t msg = 64;
    int rc;

    if (h->hash == NULL || dsz == 0 || dsz > 128)
        return;
    watch_reset();
    watch_arm(out_buf, out_ref, dsz + 16);
    rc = h->hash(out_buf, 0, in_buf, msg);
    refused(a->name, "hash zero-length", rc, CRYPTO_ERR_OUTPUT_TOO_SMALL);

    watch_reset();
    watch_arm(out_buf, out_ref, dsz + 16);
    rc = h->hash(out_buf, mx + 16, in_buf, msg);
    /* Past max_output_size the request is not a capacity problem at all: the
     * buffer is bigger than the algorithm can ever fill, so the length itself
     * is the invalid argument. Same rule whether the output is fixed or
     * variable. */
    refused(a->name, "hash oversized", rc, CRYPTO_ERR_INVALID_ARG);

    watch_reset();
    watch_arm(out_buf, out_ref, dsz + 16);
    rc = h->hash(out_buf, dsz, NULL, msg);
    refused(a->name, "hash NULL input", rc, CRYPTO_ERR_INVALID_ARG);

    if (mn == mx && dsz > 1) {
        watch_reset();
        watch_arm(out_buf, out_ref, dsz);
        rc = h->hash(out_buf, dsz - 1, in_buf, msg);
        refused(a->name, "hash too short", rc, CRYPTO_ERR_OUTPUT_TOO_SMALL);
    }
    passed(a->name, "hash reference", h->hash(ref_digest, dsz, in_buf, msg));

    if (h->ctx_init == NULL || h->ctx_update == NULL || h->ctx_finalize == NULL
        || h->context_size == 0 || h->context_size > CTX_CAP)
        return;

    /* streaming finalize into a short buffer: refusal, then state survival */
    watch_reset();
    passed(a->name, "hash ctx_init", h->ctx_init(ctx_mem));
    passed(a->name, "hash ctx_update", h->ctx_update(ctx_mem, in_buf, msg));
    watch_arm(out_buf, out_ref, dsz + 16);
    rc = h->ctx_finalize(ctx_mem, out_buf, mn == mx ? dsz - 1 : 0);
    refused(a->name, "hash stream finalize short", rc,
            CRYPTO_ERR_OUTPUT_TOO_SMALL);
    passed(a->name, "hash stream retry after refusal",
           h->ctx_finalize(ctx_mem, out_buf, dsz));
    expect(a->name, "hash stream digest after refusal matches one-shot",
           memcmp(out_buf, ref_digest, dsz) == 0);
    if (h->ctx_clear != NULL)
        h->ctx_clear(ctx_mem);

    /* a second finalize is a context refusal, also before the transform */
    watch_reset();
    passed(a->name, "hash ctx_init 2", h->ctx_init(ctx_mem));
    passed(a->name, "hash ctx_update 2", h->ctx_update(ctx_mem, in_buf, msg));
    passed(a->name, "hash ctx_finalize 2",
           h->ctx_finalize(ctx_mem, out_buf, dsz));
    watch_arm(out_buf, out_ref, dsz + 16);
    rc = h->ctx_finalize(ctx_mem, out_buf, dsz);
    refused(a->name, "hash double finalize", rc, CRYPTO_ERR_CONTEXT);
    if (h->ctx_clear != NULL)
        h->ctx_clear(ctx_mem);
}

/* ------------------------------------------------------------------ */
/* XOF                                                                */
/* ------------------------------------------------------------------ */

static void probe_xof(const crypto_algorithm *a)
{
    const crypto_xof_ops *x = &a->xof;
    int rc;

    if (x->xof == NULL)
        return;
    watch_reset();
    watch_arm(out_buf, out_ref, 128);
    rc = x->xof(out_buf, 0, in_buf, 32);
    zero_len_ok(a->name, "xof zero-length", rc);

    watch_reset();
    watch_arm(out_buf, out_ref, 128);
    rc = x->xof(out_buf, 32, NULL, 32);
    refused(a->name, "xof NULL input", rc, CRYPTO_ERR_INVALID_ARG);

    if (x->ctx_init == NULL || x->absorb == NULL || x->squeeze == NULL
        || x->context_size == 0 || x->context_size > CTX_CAP)
        return;
    watch_reset();
    passed(a->name, "xof ctx_init", x->ctx_init(ctx_mem));
    passed(a->name, "xof absorb", x->absorb(ctx_mem, in_buf, 32));
    if (x->finalize != NULL)
        passed(a->name, "xof finalize", x->finalize(ctx_mem));
    watch_arm(out_buf, out_ref, 128);
    rc = x->squeeze(ctx_mem, out_buf, 0);
    zero_len_ok(a->name, "xof squeeze zero-length", rc);
    passed(a->name, "xof squeeze after refusal", x->squeeze(ctx_mem, out_buf, 32));
    if (x->ctx_clear != NULL)
        x->ctx_clear(ctx_mem);
}

/* ------------------------------------------------------------------ */
/* MAC                                                                */
/* ------------------------------------------------------------------ */

static void probe_mac(const crypto_algorithm *a)
{
    const crypto_mac_ops *m = &a->mac;
    size_t tsz = m->tag_size, mn = m->min_tag_size, mx = m->max_tag_size;
    size_t klen = m->key_size, nlen = m->nonce_size, msg = 48;
    const uint8_t *nonce = nlen == 0 ? NULL : nonce_buf;
    int rc;

    if (m->generate == NULL || tsz == 0 || tsz > TAG_CAP)
        return;
    watch_reset();
    watch_arm(tag_buf, tag_ref, tsz + 16);
    rc = m->generate(tag_buf, 0, key_buf, klen, nonce, nlen, in_buf, msg);
    refused(a->name, "mac generate zero-length", rc,
            CRYPTO_ERR_OUTPUT_TOO_SMALL);

    watch_reset();
    watch_arm(tag_buf, tag_ref, tsz + 16);
    rc = m->generate(tag_buf, tsz, key_buf, klen, nonce, nlen, NULL, msg);
    refused(a->name, "mac generate NULL message", rc, CRYPTO_ERR_INVALID_ARG);

    watch_reset();
    watch_arm(tag_buf, tag_ref, tsz + 16);
    rc = m->generate(tag_buf, tsz, key_buf, 0, nonce, nlen, in_buf, msg);
    refused(a->name, "mac generate empty key", rc,
            m->min_key_size != 0 ? CRYPTO_ERR_INVALID_ARG : CRYPTO_OK);

    watch_reset();
    watch_arm(tag_buf, tag_ref, tsz + 16);
    rc = m->generate(tag_buf, mx + 1, key_buf, klen, nonce, nlen, in_buf, msg);
    refused(a->name, "mac generate oversized", rc, CRYPTO_ERR_INVALID_ARG);

    if (mn == mx && tsz > 1) {
        watch_reset();
        watch_arm(tag_buf, tag_ref, tsz);
        rc = m->generate(tag_buf, tsz - 1, key_buf, klen, nonce, nlen, in_buf, msg);
        refused(a->name, "mac generate too short", rc,
                CRYPTO_ERR_OUTPUT_TOO_SMALL);
    }
    passed(a->name, "mac generate reference",
           m->generate(ref_tag, tsz, key_buf, klen, nonce, nlen, in_buf, msg));

    /* verify is read-only: the tag it rejects must come back unchanged */
    watch_reset();
    watch_arm(tag_buf, tag_ref, tsz);
    rc = m->verify(tag_buf, tsz, key_buf, klen, nonce, nlen, in_buf, msg);
    checks++;
    if (rc == CRYPTO_ERR_VERIFY && first_touched() < 0) {
        /* as documented */
    } else {
        fails++;
        printf("FAIL %s: mac verify read-only rc=%d wrote_at=%ld\n", a->name, rc,
               first_touched());
    }

    if (m->ctx_init == NULL || m->ctx_update == NULL || m->ctx_generate == NULL
        || m->context_size == 0 || m->context_size > CTX_CAP)
        return;
    watch_reset();
    passed(a->name, "mac ctx_init", m->ctx_init(ctx_mem, key_buf, klen, nonce, nlen));
    passed(a->name, "mac ctx_update", m->ctx_update(ctx_mem, in_buf, msg));
    watch_arm(tag_buf, tag_ref, tsz + 16);
    rc = m->ctx_generate(ctx_mem, tag_buf, mn == mx ? tsz - 1 : 0);
    refused(a->name, "mac ctx_generate short", rc, CRYPTO_ERR_OUTPUT_TOO_SMALL);
    passed(a->name, "mac ctx_generate retry", m->ctx_generate(ctx_mem, tag_buf, tsz));
    expect(a->name, "mac tag after refusal matches one-shot",
           memcmp(tag_buf, ref_tag, tsz) == 0);
    if (m->ctx_clear != NULL)
        m->ctx_clear(ctx_mem);
}

/* ------------------------------------------------------------------ */
/* KDF / PBKDF                                                        */
/* ------------------------------------------------------------------ */

static void probe_kdf(const crypto_algorithm *a)
{
    const crypto_kdf_ops *d = &a->kdf;
    int rc;

    if (d->derive == NULL)
        return;
    watch_reset();
    watch_arm(out_buf, out_ref, 64);
    rc = d->derive(out_buf, 0, in_buf, 32, NULL, 0, NULL, 0);
    refused(a->name, "kdf derive zero-length", rc, CRYPTO_ERR_OUTPUT_TOO_SMALL);

    watch_reset();
    watch_arm(out_buf, out_ref, 64);
    rc = d->derive(out_buf, 32, NULL, 32, NULL, 0, NULL, 0);
    refused(a->name, "kdf derive NULL secret", rc, CRYPTO_ERR_INVALID_ARG);

    if (d->max_output_size + 1 <= OUT_CAP) {
        watch_reset();
        watch_arm(out_buf, out_ref, d->max_output_size + 1);
        rc = d->derive(out_buf, d->max_output_size + 1, in_buf, 32, NULL, 0,
                       NULL, 0);
        refused(a->name, "kdf derive over max", rc, CRYPTO_ERR_INVALID_ARG);
    }
    if (d->extract != NULL) {
        watch_reset();
        watch_arm(out_buf, out_ref, 64);
        rc = d->extract(out_buf, 0, in_buf, 32, NULL, 0);
        refused(a->name, "kdf extract zero-length", rc,
                CRYPTO_ERR_OUTPUT_TOO_SMALL);
    }
    if (d->expand != NULL) {
        watch_reset();
        watch_arm(out_buf, out_ref, 64);
        rc = d->expand(out_buf, 0, key_buf, 32, NULL, 0);
        refused(a->name, "kdf expand zero-length", rc,
                CRYPTO_ERR_OUTPUT_TOO_SMALL);
    }
}

static void probe_pbkdf(const crypto_algorithm *a)
{
    const crypto_pbkdf_ops *p = &a->pbkdf;
    size_t cap = p->phc_string_capacity, written = 0;
    int rc;

    if (p->derive == NULL)
        return;
    watch_reset();
    watch_arm(out_buf, out_ref, 64);
    rc = p->derive(out_buf, 0, in_buf, 16, in_buf + 256, 16, p->min_iterations,
                   p->min_memory_kib, 1);
    refused(a->name, "pbkdf derive zero-length", rc, CRYPTO_ERR_OUTPUT_TOO_SMALL);

    watch_reset();
    watch_arm(out_buf, out_ref, 64);
    rc = p->derive(out_buf, 32, in_buf, 16, in_buf + 256, 16,
                   p->max_iterations + 1, p->min_memory_kib, 1);
    refused(a->name, "pbkdf derive iterations over max", rc,
            CRYPTO_ERR_INVALID_ARG);

    watch_reset();
    watch_arm(out_buf, out_ref, 64);
    rc = p->derive(out_buf, p->max_output_size + 1, in_buf, 16, in_buf + 256, 16,
                   p->min_iterations, p->min_memory_kib, 1);
    refused(a->name, "pbkdf derive over max", rc, CRYPTO_ERR_INVALID_ARG);

    if (p->encode == NULL || cap < 2)
        return;
    watch_reset();
    watch_arm(out_buf, out_ref, cap + 8);
    written = 0xa5a5a5a5u;
    /* 16 bytes is below every possible PHC rendering of a valid parameter set
     * (the prefix alone is longer), so this is the capacity path and not an
     * accidental success with a still-adequate buffer. */
    rc = p->encode((char *)out_buf, 16u, &written, in_buf, 16, in_buf + 256,
                   16, p->min_iterations, p->min_memory_kib, 1);
    refused(a->name, "pbkdf encode short buffer", rc,
            CRYPTO_ERR_OUTPUT_TOO_SMALL);
    /* OQ-2 settles the value-result contract: a failed call stores 0, never
     * a leftover value and never the required size. */
    expect(a->name, "pbkdf encode refusal clears written", written == 0);
}

/* ------------------------------------------------------------------ */
/* CIPHER                                                             */
/* ------------------------------------------------------------------ */

static void probe_cipher(const crypto_algorithm *a)
{
    const crypto_cipher_ops *c = &a->cipher;
    int rc;

    if (c->block_encrypt != NULL && c->block_size != 0 && c->block_size < DATA_CAP) {
        watch_reset();
        watch_arm(out_buf, out_ref, c->block_size + 16);
        rc = c->block_encrypt(out_buf, NULL, key_buf);
        refused(a->name, "block_encrypt NULL input", rc, CRYPTO_ERR_INVALID_ARG);
    }
    if (c->xor != NULL) {
        watch_reset();
        watch_arm(out_buf, out_ref, 256);
        rc = c->xor(out_buf, NULL, 64, key_buf, nonce_buf, 1);
        refused(a->name, "cipher xor NULL input", rc, CRYPTO_ERR_INVALID_ARG);
        if (c->max_data_size != 0 && c->max_data_size < DATA_CAP) {
            watch_reset();
            watch_arm(out_buf, out_ref, 256);
            rc = c->xor(out_buf, in_buf, c->max_data_size + 1, key_buf, nonce_buf, 1);
            refused(a->name, "cipher xor over max_data_size", rc,
                    CRYPTO_ERR_INVALID_ARG);
        }
    }
    if (c->ctx_init == NULL || c->ctx_xor == NULL || c->context_size == 0
        || c->context_size > CTX_CAP)
        return;
    watch_reset();
    rc = c->ctx_init(ctx_mem, key_buf, nonce_buf, 1);
    passed(a->name, "cipher ctx_init", rc);
    watch_arm(out_buf, out_ref, 256);
    rc = c->ctx_xor(ctx_mem, out_buf, NULL, 64);
    refused(a->name, "cipher ctx_xor NULL input", rc, CRYPTO_ERR_INVALID_ARG);
    passed(a->name, "cipher ctx_xor retry after refusal",
           c->ctx_xor(ctx_mem, out_buf, in_buf, 64));
    expect(a->name, "cipher ctx_xor produced ciphertext",
           memcmp(out_buf, in_buf, 64) != 0);
    if (c->ctx_clear != NULL)
        c->ctx_clear(ctx_mem);
}

/* ------------------------------------------------------------------ */
/* AEAD                                                               */
/* ------------------------------------------------------------------ */

static void probe_aead(const crypto_algorithm *a)
{
    const crypto_aead_ops *k = &a->aead;
    size_t tsz = k->tag_size, mx = k->max_tag_size;
    size_t pt_len = 64, ad_len = 32, nlen = k->nonce_size;
    size_t wr = 0u;
    int rc;

    if (tsz == 0 || tsz > TAG_CAP)
        return;
    if (k->encrypt_detached != NULL) {
        watch_reset();
        watch_arm(ct_buf, ct_ref, pt_len + 16);
        watch_arm(tag_buf, tag_ref, tsz + 16);
        rc = k->encrypt_detached(ct_buf, tag_buf, in_buf, pt_len, nonce_buf, nlen,
                                 in_buf + 512, ad_len, key_buf, 0);
        refused(a->name, "aead detached empty key", rc, CRYPTO_ERR_INVALID_ARG);

        watch_reset();
        watch_arm(ct_buf, ct_ref, pt_len + 16);
        watch_arm(tag_buf, tag_ref, tsz + 16);
        rc = k->encrypt_detached(ct_buf, tag_buf, NULL, pt_len, nonce_buf, nlen,
                                 in_buf + 512, ad_len, key_buf, k->key_size);
        refused(a->name, "aead detached NULL plaintext", rc,
                CRYPTO_ERR_INVALID_ARG);

        watch_reset();
        watch_arm(ct_buf, ct_ref, pt_len + 16);
        watch_arm(tag_buf, tag_ref, tsz + 16);
        rc = k->encrypt_detached(ct_buf, tag_buf, in_buf, pt_len, nonce_buf, nlen,
                                 in_buf + 512, ad_len, key_buf, k->key_size + 1);
        refused(a->name, "aead detached long key", rc, CRYPTO_ERR_INVALID_ARG);

        watch_reset();
        watch_arm(ct_buf, ct_ref, pt_len + 16);
        watch_arm(tag_buf, tag_ref, tsz + 16);
        rc = k->encrypt_detached(ct_buf, tag_buf, in_buf, pt_len, nonce_buf, nlen,
                                 in_buf + 512, ad_len, key_buf, k->key_size);
        passed(a->name, "aead detached encrypt", rc);
        watch_reset();
        watch_arm(tag_buf, tag_ref, tsz + 16);
        rc = k->decrypt_detached(pt_buf, ct_buf, pt_len, tag_buf, 0, nonce_buf,
                                 nlen, in_buf + 512, ad_len, key_buf, k->key_size);
        /* In the decrypt direction the tag is caller *input*, so its length is
         * an argument problem in both directions, never a capacity refusal. */
        refused(a->name, "aead detached tag zero-length", rc,
                CRYPTO_ERR_INVALID_ARG);

        watch_reset();
        watch_arm(tag_buf, tag_ref, mx + 16);
        rc = k->decrypt_detached(pt_buf, ct_buf, pt_len, tag_buf, mx + 1,
                                 nonce_buf, nlen, in_buf + 512, ad_len, key_buf,
                                 k->key_size);
        refused(a->name, "aead detached tag over max", rc, CRYPTO_ERR_INVALID_ARG);

        /* post-kernel half: authentication failure must zeroize the plaintext */
        watch_reset();
        watch_arm(pt_buf, pt_ref, pt_len);
        watch_arm(tag_buf, tag_ref, tsz);
        tag_buf[0] ^= 0x01u;
        rc = k->decrypt_detached(pt_buf, ct_buf, pt_len, tag_buf, tsz, nonce_buf,
                                 nlen, in_buf + 512, ad_len, key_buf, k->key_size);
        checks += 2;
        if (rc != CRYPTO_ERR_VERIFY) {
            fails++;
            printf("FAIL %s: aead detached auth failure rc=%d\n", a->name, rc);
        }
        if (!all_zero(pt_buf, pt_len)) {
            fails++;
            printf("FAIL %s: aead detached auth failure left plaintext\n", a->name);
        }
    }

    if (k->encrypt_combined != NULL) {
        /* OQ-2 settles the length-counter contract (payload length on
         * success, 0 on failure, NULL allowed); probe_written_aead() drives
         * it in full. Here the counter just rides along with the refusal
         * probes it already participates in. */
        watch_reset();
        watch_arm(out_buf, out_ref, pt_len + tsz + 16);
        rc = k->encrypt_combined(out_buf, pt_len + tsz - 1, &wr, in_buf, pt_len,
                                 nonce_buf, nlen, in_buf + 512, ad_len, key_buf,
                                 k->key_size);
        refused(a->name, "aead combined out too short", rc,
                CRYPTO_ERR_OUTPUT_TOO_SMALL);
        /* An absurd input length has to be refused by the arithmetic bound, not
         * by the capacity check: an unbounded plaintext-plus-tag total narrowed
         * to size_t comes back smaller than out_len and would then be written. */
        watch_reset();
        watch_arm(out_buf, out_ref, pt_len + tsz + 16);
        refused(a->name, "aead combined absurd length",
                k->encrypt_combined(out_buf, pt_len + tsz, &wr, in_buf,
                                    SIZE_MAX - 1u, nonce_buf, nlen, in_buf + 512,
                                    0u, key_buf, k->key_size),
                CRYPTO_ERR_INVALID_ARG);
        passed(a->name, "aead combined encrypt",
               k->encrypt_combined(out_buf, pt_len + tsz, &wr, in_buf, pt_len,
                                   nonce_buf, nlen, in_buf + 512, ad_len, key_buf,
                                   k->key_size));
        memcpy(ct_buf, out_buf, pt_len + tsz);
    }

    if (k->decrypt_combined != NULL) {
        size_t clen = pt_len + tsz;
        size_t plain = clen > tsz ? clen - tsz : 0;
        watch_reset();
        watch_arm(out_buf, out_ref, plain + 16);
        watch_arm(ct_buf, ct_ref, clen);
        rc = k->decrypt_combined(out_buf, plain - 1, &wr, ct_buf, clen, nonce_buf,
                                 nlen, in_buf + 512, ad_len, key_buf, k->key_size);
        refused(a->name, "aead combined out too short", rc,
                CRYPTO_ERR_OUTPUT_TOO_SMALL);
        checks++;
        if (memcmp(ct_buf, ct_ref, clen) != 0) {
            fails++;
            printf("FAIL %s: aead combined refusal altered the ciphertext\n",
                   a->name);
        }
        /* post-kernel half: a tampered combined ciphertext leaves no plaintext */
        watch_reset();
        watch_arm(out_buf, out_ref, plain);
        watch_arm(ct_buf, ct_ref, clen);
        ct_buf[0] ^= 0x01u;
        rc = k->decrypt_combined(out_buf, plain, &wr, ct_buf, clen, nonce_buf,
                                 nlen, in_buf + 512, ad_len, key_buf, k->key_size);
        checks += 2;
        if (rc != CRYPTO_ERR_VERIFY) {
            fails++;
            printf("FAIL %s: aead combined auth failure rc=%d\n", a->name, rc);
        }
        if (!all_zero(out_buf, plain)) {
            fails++;
            printf("FAIL %s: aead combined auth failure left plaintext\n", a->name);
        }
    }
}

/* ------------------------------------------------------------------ */
/* FAST_HASH / CHECKSUM                                               */
/* ------------------------------------------------------------------ */

static void probe_fast(const crypto_algorithm *a)
{
    const crypto_fast_hash_ops *f = &a->fast_hash;
    size_t osz = f->output_size;
    int rc;

    if (f->hash == NULL || osz == 0)
        return;
    watch_reset();
    watch_arm(out_buf, out_ref, osz + 16);
    rc = f->hash(out_buf, 0, in_buf, 32);
    refused(a->name, "fast hash zero-length", rc, CRYPTO_ERR_OUTPUT_TOO_SMALL);

    watch_reset();
    watch_arm(out_buf, out_ref, osz);
    rc = f->hash(out_buf, osz - 1, in_buf, 32);
    refused(a->name, "fast hash too short", rc, CRYPTO_ERR_OUTPUT_TOO_SMALL);

    watch_reset();
    watch_arm(out_buf, out_ref, osz + 16);
    rc = f->hash(out_buf, osz + 1, in_buf, 32);
    refused(a->name, "fast hash oversized", rc, CRYPTO_ERR_INVALID_ARG);

    watch_reset();
    watch_arm(out_buf, out_ref, osz + 16);
    rc = f->hash(out_buf, osz, NULL, 32);
    refused(a->name, "fast hash NULL input", rc, CRYPTO_ERR_INVALID_ARG);

    if (f->hash_seeded != NULL) {
        watch_reset();
        watch_arm(out_buf, out_ref, osz + 16);
        rc = f->hash_seeded(out_buf, 0, in_buf, 32, 7);
        refused(a->name, "fast hash_seeded zero-length", rc,
                CRYPTO_ERR_OUTPUT_TOO_SMALL);
    }

    if (f->ctx_init == NULL || f->ctx_update == NULL || f->ctx_finalize == NULL
        || f->context_size == 0 || f->context_size > CTX_CAP)
        return;
    watch_reset();
    passed(a->name, "fast hash ctx_init", f->ctx_init(ctx_mem));
    passed(a->name, "fast hash ctx_update", f->ctx_update(ctx_mem, in_buf, 32));
    watch_arm(out_buf, out_ref, osz + 16);
    rc = f->ctx_finalize(ctx_mem, out_buf, 0);
    refused(a->name, "fast hash finalize zero-length", rc,
            CRYPTO_ERR_OUTPUT_TOO_SMALL);
    watch_reset();
    watch_arm(out_buf, out_ref, osz + 16);
    rc = f->ctx_finalize(ctx_mem, out_buf, osz - 1);
    refused(a->name, "fast hash finalize too short", rc,
            CRYPTO_ERR_OUTPUT_TOO_SMALL);
    passed(a->name, "fast hash finalize retry",
           f->ctx_finalize(ctx_mem, out_buf, osz));
    if (f->ctx_clear != NULL)
        f->ctx_clear(ctx_mem);
}

static void probe_checksum(const crypto_algorithm *a)
{
    const crypto_checksum_ops *s = &a->checksum;
    size_t osz = s->output_size;
    int rc;

    if (s->checksum == NULL || osz == 0)
        return;
    watch_reset();
    watch_arm(out_buf, out_ref, osz + 16);
    rc = s->checksum(out_buf, 0, in_buf, 32);
    refused(a->name, "checksum zero-length", rc, CRYPTO_ERR_OUTPUT_TOO_SMALL);

    watch_reset();
    watch_arm(out_buf, out_ref, osz);
    rc = s->checksum(out_buf, osz - 1, in_buf, 32);
    refused(a->name, "checksum too short", rc, CRYPTO_ERR_OUTPUT_TOO_SMALL);

    watch_reset();
    watch_arm(out_buf, out_ref, osz + 16);
    rc = s->checksum(out_buf, osz + 1, in_buf, 32);
    refused(a->name, "checksum oversized", rc, CRYPTO_ERR_INVALID_ARG);

    if (s->ctx_init == NULL || s->ctx_update == NULL || s->ctx_finalize == NULL
        || s->context_size == 0 || s->context_size > CTX_CAP)
        return;
    watch_reset();
    passed(a->name, "checksum ctx_init", s->ctx_init(ctx_mem));
    passed(a->name, "checksum ctx_update", s->ctx_update(ctx_mem, in_buf, 32));
    watch_arm(out_buf, out_ref, osz + 16);
    rc = s->ctx_finalize(ctx_mem, out_buf, osz - 1);
    refused(a->name, "checksum finalize too short", rc,
            CRYPTO_ERR_OUTPUT_TOO_SMALL);
    watch_reset();
    watch_arm(out_buf, out_ref, osz + 16);
    rc = s->ctx_finalize(ctx_mem, out_buf, 0);
    refused(a->name, "checksum finalize zero-length", rc,
            CRYPTO_ERR_OUTPUT_TOO_SMALL);
    passed(a->name, "checksum finalize retry",
           s->ctx_finalize(ctx_mem, out_buf, osz));
    if (s->ctx_clear != NULL)
        s->ctx_clear(ctx_mem);
}

/* ------------------------------------------------------------------ */

/* ------------------------------------------------------------------ */
/* OQ-2: value-result length counters                                  */
/* ------------------------------------------------------------------ */

/* Every operation that takes a size_t *written -- pbkdf encode() and the
 * AEAD combined forms -- honours one contract: the payload length on
 * success, 0 on any failure, NULL allowed, and no store through the pointer
 * until its aliasing has been checked. An aliased counter is an INVALID_ARG
 * refusal that leaves the pointer and every other buffer of the call
 * untouched, because storing through it would corrupt caller data. Both
 * probes drive the descriptors, so every shipped implementation is covered
 * without naming it. Memory and RNG failure paths have no deterministic
 * trigger here and the operations carry no streaming context; the matrix
 * document records both as N/A rather than asserting nothing. */

#define WR_SENTINEL ((size_t)0xDEADBEEFu)

static const char *wr_target_name(size_t ti, int dec)
{
    static const char *enc_names[5] = { "out", "pt", "nonce", "ad", "key" };
    static const char *dec_names[5] = { "out", "ct", "nonce", "ad", "key" };
    static const char *pb_names[3] = { "out", "password", "salt" };
    if (dec < 0)
        return pb_names[ti];
    return dec ? dec_names[ti] : enc_names[ti];
}

static void wr_alias_fail(const crypto_algorithm *a, const char *what,
                          const char *tn, size_t off, const char *why)
{
    fails++;
    printf("FAIL %s: %s %s+%zu %s\n", a->name, what, tn, off, why);
}

static void probe_written_aead(const crypto_algorithm *a)
{
    const crypto_aead_ops *k = &a->aead;
    size_t tsz = k->tag_size, nlen = k->nonce_size;
    size_t pt_len = 64, ad_len = 32, total = pt_len + tsz;
    size_t wr, ti, off;
    int rc;

    if (k->encrypt_combined == NULL || k->decrypt_combined == NULL)
        return;
    if (tsz == 0 || tsz > TAG_CAP || nlen > sizeof nonce_buf)
        return;

    /* success stores the payload length; NULL is allowed and the result is
     * identical; the counter is overwritten whatever it held */
    watch_reset();
    watch_arm(out_buf, out_ref, total);
    wr = WR_SENTINEL;
    passed(a->name, "written aead reference encrypt",
           k->encrypt_combined(out_buf, total, &wr, in_buf, pt_len, nonce_buf,
                               nlen, in_buf + 512, ad_len, key_buf,
                               k->key_size));
    expect(a->name, "written aead success stores payload length",
           wr == total);
    memcpy(ct_buf, out_buf, total);

    watch_reset();
    watch_arm(out_buf, out_ref, total);
    passed(a->name, "written aead NULL counter encrypt",
           k->encrypt_combined(out_buf, total, NULL, in_buf, pt_len, nonce_buf,
                               nlen, in_buf + 512, ad_len, key_buf,
                               k->key_size));
    expect(a->name, "written aead NULL counter matches reference",
           memcmp(out_buf, ct_buf, total) == 0);

    /* every failure stores 0 */
    watch_reset();
    watch_arm(out_buf, out_ref, total);
    wr = WR_SENTINEL;
    refused(a->name, "written aead encrypt short capacity",
            k->encrypt_combined(out_buf, total - 1, &wr, in_buf, pt_len,
                                nonce_buf, nlen, in_buf + 512, ad_len,
                                key_buf, k->key_size),
            CRYPTO_ERR_OUTPUT_TOO_SMALL);
    expect(a->name, "written aead capacity refusal clears counter", wr == 0);

    watch_reset();
    watch_arm(out_buf, out_ref, total);
    wr = WR_SENTINEL;
    rc = k->encrypt_combined(out_buf, total, &wr, in_buf, pt_len, nonce_buf,
                             nlen, in_buf + 512, ad_len, key_buf,
                             k->key_size + 1);
    refused(a->name, "written aead invalid key", rc, CRYPTO_ERR_INVALID_ARG);
    expect(a->name, "written aead invalid key clears counter", wr == 0);

    /* authentication failure: the counter is cleared with the plaintext */
    ct_buf[0] ^= 0x01u;
    watch_reset();
    wr = WR_SENTINEL;
    rc = k->decrypt_combined(out_buf, pt_len, &wr, ct_buf, total, nonce_buf,
                             nlen, in_buf + 512, ad_len, key_buf, k->key_size);
    ct_buf[0] ^= 0x01u;
    expect(a->name, "written aead tamper verify", rc == CRYPTO_ERR_VERIFY);
    expect(a->name, "written aead tamper clears counter", wr == 0);

    /* the operations are stateless: the next call after a failure succeeds */
    watch_reset();
    wr = WR_SENTINEL;
    passed(a->name, "written aead decrypt after failure",
           k->decrypt_combined(out_buf, pt_len, &wr, ct_buf, total, nonce_buf,
                               nlen, in_buf + 512, ad_len, key_buf,
                               k->key_size));
    expect(a->name, "written aead decrypt stores plaintext length",
           wr == pt_len);

    /* alias matrix, encrypt: exact and +2 overlap of the counter with each
     * buffer of the call is refused, the target stays byte-exact */
    for (ti = 0; ti < 5; ti++) {
        uint8_t *target = ti == 0 ? out_buf :
                          ti == 1 ? in_buf :
                          ti == 2 ? nonce_buf :
                          ti == 3 ? in_buf + 512 : key_buf;
        size_t tlen = ti == 0 ? total :
                      ti == 1 ? pt_len :
                      ti == 2 ? nlen :
                      ti == 3 ? ad_len : k->key_size;
        for (off = 0; off <= 2; off += 2) {
            const char *tn = wr_target_name(ti, 0);
            memcpy(alias_ref, target, tlen);
            rc = k->encrypt_combined(out_buf, total, (size_t *)(target + off),
                                     in_buf, pt_len, nonce_buf, nlen,
                                     in_buf + 512, ad_len, key_buf,
                                     k->key_size);
            checks += 2;
            if (rc != CRYPTO_ERR_INVALID_ARG)
                wr_alias_fail(a, "written aead enc alias", tn, off, "rc");
            if (memcmp(target, alias_ref, tlen) != 0)
                wr_alias_fail(a, "written aead enc alias", tn, off,
                              "target damaged");
        }
    }

    /* alias matrix, decrypt: same rule with the ciphertext as input */
    for (ti = 0; ti < 5; ti++) {
        uint8_t *target = ti == 0 ? out_buf :
                          ti == 1 ? ct_buf :
                          ti == 2 ? nonce_buf :
                          ti == 3 ? in_buf + 512 : key_buf;
        size_t tlen = ti == 0 ? pt_len :
                      ti == 1 ? total :
                      ti == 2 ? nlen :
                      ti == 3 ? ad_len : k->key_size;
        for (off = 0; off <= 2; off += 2) {
            const char *tn = wr_target_name(ti, 1);
            memcpy(alias_ref, target, tlen);
            rc = k->decrypt_combined(out_buf, pt_len, (size_t *)(target + off),
                                     ct_buf, total, nonce_buf, nlen,
                                     in_buf + 512, ad_len, key_buf,
                                     k->key_size);
            checks += 2;
            if (rc != CRYPTO_ERR_INVALID_ARG)
                wr_alias_fail(a, "written aead dec alias", tn, off, "rc");
            if (memcmp(target, alias_ref, tlen) != 0)
                wr_alias_fail(a, "written aead dec alias", tn, off,
                              "target damaged");
        }
    }
}

static void probe_written_pbkdf(const crypto_algorithm *a)
{
    const crypto_pbkdf_ops *p = &a->pbkdf;
    size_t cap = p->phc_string_capacity, wr, phclen, ti, off;
    int rc;

    if (p->encode == NULL || cap < 2 || cap > OUT_CAP)
        return;

    /* success stores the string length excluding the NUL terminator */
    watch_reset();
    watch_arm(out_buf, out_ref, cap);
    wr = WR_SENTINEL;
    passed(a->name, "written pbkdf reference encode",
           p->encode((char *)out_buf, cap, &wr, in_buf, 16, in_buf + 256, 16,
                     p->min_iterations, p->min_memory_kib, 1));
    expect(a->name, "written pbkdf encode stores string length",
           wr > 0 && wr < cap && out_buf[wr] == 0);
    phclen = wr;
    memcpy(ct_buf, out_buf, phclen + 1);

    watch_reset();
    watch_arm(out_buf, out_ref, cap);
    passed(a->name, "written pbkdf NULL counter",
           p->encode((char *)out_buf, cap, NULL, in_buf, 16, in_buf + 256, 16,
                     p->min_iterations, p->min_memory_kib, 1));
    expect(a->name, "written pbkdf NULL counter matches reference",
           memcmp(out_buf, ct_buf, phclen + 1) == 0);

    watch_reset();
    watch_arm(out_buf, out_ref, cap);
    wr = WR_SENTINEL;
    rc = p->encode((char *)out_buf, 16u, &wr, in_buf, 16, in_buf + 256, 16,
                   p->min_iterations, p->min_memory_kib, 1);
    refused(a->name, "written pbkdf short capacity", rc,
            CRYPTO_ERR_OUTPUT_TOO_SMALL);
    expect(a->name, "written pbkdf capacity clears counter", wr == 0);

    watch_reset();
    watch_arm(out_buf, out_ref, cap);
    wr = WR_SENTINEL;
    rc = p->encode((char *)out_buf, cap, &wr, in_buf, 16, in_buf + 256, 16,
                   p->max_iterations + 1u, p->min_memory_kib, 1);
    refused(a->name, "written pbkdf iterations over max", rc,
            CRYPTO_ERR_INVALID_ARG);
    expect(a->name, "written pbkdf invalid cost clears counter", wr == 0);

    /* alias matrix: the counter must not overlap out, the password or the
     * salt; a refused pointer is left untouched */
    for (ti = 0; ti < 3; ti++) {
        uint8_t *target = ti == 0 ? out_buf :
                          ti == 1 ? in_buf : in_buf + 256;
        size_t tlen = ti == 0 ? cap : 16u;
        for (off = 0; off <= 2; off += 2) {
            const char *tn = wr_target_name(ti, -1);
            memcpy(alias_ref, target, tlen);
            rc = p->encode((char *)out_buf, cap, (size_t *)(target + off),
                           in_buf, 16, in_buf + 256, 16, p->min_iterations,
                           p->min_memory_kib, 1);
            checks += 2;
            if (rc != CRYPTO_ERR_INVALID_ARG)
                wr_alias_fail(a, "written pbkdf alias", tn, off, "rc");
            if (memcmp(target, alias_ref, tlen) != 0)
                wr_alias_fail(a, "written pbkdf alias", tn, off,
                              "target damaged");
        }
    }
}

/* The whole suite rests on one mechanical promise: if a call touched a watched
 * caller buffer, first_touched() says so. Prove that before trusting any of the
 * "wrote nothing" verdicts below, because a broken detector would turn every
 * refusal case into a vacuous pass. */
static void selftest_detector(void)
{
    long hit;

    checks += 3;
    watch_reset();
    watch_arm(out_buf, out_ref, 64);
    if (first_touched() >= 0) {
        fails++;
        printf("FAIL detector: clean buffer reported as written\n");
    }
    out_buf[41] ^= 0x01u;
    hit = first_touched();
    if (hit != 41) {
        fails++;
        printf("FAIL detector: write at 41 reported as %ld\n", hit);
    }
    out_buf[41] ^= 0x01u;
    watch_reset();
    watch_arm(out_buf, out_ref, 64);
    watch_arm(tag_buf, tag_ref, 64);
    tag_buf[3] ^= 0x01u;
    if (first_touched() < 0x1000000L) {
        fails++;
        printf("FAIL detector: second watched span not covered\n");
    }
    tag_buf[3] ^= 0x01u;
    watch_reset();
}

int main(void)
{
    size_t i, count = 0;
    const crypto_algorithm *reg = crypto_get_algorithms(&count);

    selftest_detector();
    arm_inputs();
    for (i = 0; i < count; i++) {
        const crypto_algorithm *a = &reg[i];

        switch (a->type) {
        case CRYPTO_ALG_HASH:      probe_hash(a);     break;
        case CRYPTO_ALG_XOF:       probe_xof(a);      break;
        case CRYPTO_ALG_MAC:       probe_mac(a);      break;
        case CRYPTO_ALG_KDF:       probe_kdf(a);      break;
        case CRYPTO_ALG_PBKDF:     probe_pbkdf(a);
                                   probe_written_pbkdf(a); break;
        case CRYPTO_ALG_CIPHER:    probe_cipher(a);   break;
        case CRYPTO_ALG_AEAD:      probe_aead(a);
                                   probe_written_aead(a);  break;
        case CRYPTO_ALG_FAST_HASH: probe_fast(a);     break;
        case CRYPTO_ALG_CHECKSUM:  probe_checksum(a); break;
        /* KEM, SIGN and RNG entry points take no output lengths: their failure
         * semantics are the implicit-rejection and RNG-fault rules, exercised
         * by test_crypto and test_rng_fail. */
        default: break;
        }
    }
    printf("refusal-semantics: checks=%d fails=%d\n", checks, fails);
    return fails != 0;
}
