/*
 * RD-1: Monocypher 4.0.3 as an external differential oracle (owner decision
 * D-3). Test subsystem only: the oracle is linked into this executable and
 * into nothing that ships, which is what the ORACLE_MANIFEST.json linkage rule
 * and tests/check_static_link.py both assert.
 *
 * Compatibility matrix. Rows are judged on operation semantics, not on name
 * agreement, as RD-1 requires. "diff" means this file compares the two sides
 * byte for byte over the listed parameter sweep.
 *
 *  CryptoLab entry        | op              | Monocypher 4.0.3        | status
 *  -----------------------+-----------------+-------------------------+---------
 *  blake2b      (HASH)    | hash, ctx_*     | crypto_blake2b[_init/   | diff
 *  variable digest 1..64  | one-shot/stream | update/final]           |
 *  blake2b-keyed (MAC)    | generate,verify,| crypto_blake2b_keyed,   | diff
 *  key 1..64, tag 1..64   | ctx_*           | crypto_blake2b_keyed_   |
 *                         |                 | init                    |
 *  poly1305      (MAC)    | generate,verify | crypto_poly1305         | diff
 *  key = r||s (32), tag 16| one-shot only   |                         |
 *  chacha20    (CIPHER)   | xor, ctx_*      | crypto_chacha20_ietf    | diff
 *  key 32, nonce 12,      |                 | (key, nonce[12], ctr as |
 *  counter = block index   |                 | block index)           |
 *  chacha20-poly1305(AEAD)| enc/dec, both   | crypto_aead_init_ietf,  | diff
 *  key 32, nonce 12,tag16 | shapes          | crypto_aead_write/read  |
 *  argon2id    (PBKDF)    | derive          | crypto_argon2 with      | diff
 *  t,m,lanes,tag 4..1024  |                 | CRYPTO_ARGON2_ID, no    |
 *                         |                 | extras                  |
 *  argon2id    (PBKDF)    | encode,         | none: 4.0.3 has no PHC  | excluded
 *                         | verify_string   | encoder or verifier     |
 *  blake2s, blake2s-keyed | all             | none (no BLAKE2s)       | excluded
 *  blake3 and its MAC/KDF | all             | none (no BLAKE3)        | excluded
 *  sha2/sha3/shake/cshake | all             | none (no SHA-2/3, no    | excluded
 *  /turboshake/kt/kmac    |                 | SP 800-185 variants)    |
 *  hmac-*, hkdf-*         | all             | none (HMAC was removed  | excluded
 *                         |                 | from the 4.x core)      |
 *  siphash-2-4            | all             | none                    | excluded
 *  aes-128/192/256        | block_encrypt,  | none (Monocypher 4 has   | excluded
 *  aes-*-gcm              | block_decrypt   | no AES at all, so no    | excluded
 *  ascon-aead128          | all             | GCM either)             | excluded
 *  mlkem1024, mldsa87,    | all             | none (no PQ)            | excluded
 *  sntrup1277             |                 |                         |
 *  system-rng             | random          | none: an OS RNG has no  | excluded
 *                         |                 | deterministic oracle     |
 *
 * Monocypher-side functions with no CryptoLab counterpart (x25519, eddsa,
 * prehashed ed25519, elligator, chacha20_h, the djb/x AEAD and chacha20
 * variants, crypto_wipe, crypto_verify*) are not driven here. The x variant is
 * driven by the sibling test tests/foundation/test_oracle_libsodium_xchacha.c,
 * which covers the two XChaCha registry entries RD-6 added; the djb variant
 * stays undriven because no registry entry uses original ChaCha20 with the
 * 8-byte nonce.
 *
 * Own-code test: it allocates nothing (the harness class keeps the allocation
 * ban) and every buffer is static. The oracle is only ever called inside the
 * ranges its own API documents, because Monocypher compiles its assertions
 * out under NDEBUG and would then write out of bounds rather than complain.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "crypto.h"
#include "monocypher.h"

static int fails;
static int checks;

#define CHECK(cond, tag)                                       \
    do {                                                       \
        checks++;                                              \
        if (!(cond)) {                                         \
            fails++;                                           \
            printf("FAIL %s [line %d]\n", tag, __LINE__);      \
        }                                                      \
    } while (0)

#define MAXMSG 4200u
#define WORK_KIB 256u

static uint8_t msg[MAXMSG];
static uint8_t aad[MAXMSG];
static uint8_t out_a[MAXMSG];
static uint8_t out_b[MAXMSG];
static uint8_t ref_a[MAXMSG];
static uint8_t ref_b[MAXMSG];
static uint8_t tag_a[64];
static uint8_t tag_b[64];
static uint8_t key[64];
static uint8_t nonce[24];
/* Argon2 work area: 8-byte aligned for the kernel's block words. */
static uint64_t argon_work[WORK_KIB * 128u];

/* One caller-owned context, wide and aligned enough for every descriptor
 * under test; each section checks context_size against it first. */
static uint64_t ctx_store[128];   /* 1 KiB, suitably aligned */
#define CTX ((void *)ctx_store)
#define CTX_CAP sizeof(ctx_store)

/* Distinct, reproducible bytes: index-driven, no RNG, so both sides see
 * exactly the same input without any shared generator state. */
static void fill(uint8_t *b, size_t n, unsigned salt) {
    size_t i;
    for (i = 0; i < n; i++)
        b[i] = (uint8_t)(i * 31u + salt * 7u + 11u);
}

static const crypto_algorithm *alg(const char *name) {
    const crypto_algorithm *a = crypto_get_alg(name);
    if (a == NULL)
        printf("FAIL registry entry %s is absent\n", name);
    return a;
}

static int all_zero(const uint8_t *p, size_t n) {
    size_t i;
    for (i = 0u; i < n; i++) {
        if (p[i] != 0u)
            return 0;
    }
    return 1;
}

/* ------------------------------------------------------------------ blake2b */

static const size_t b2_sizes[] = { 0u, 1u, 63u, 64u, 65u, 127u, 128u, 129u,
                                   132u, 1080u, 1081u, 4096u, 4097u };
static const size_t b2_outs[] = { 1u, 8u, 20u, 32u, 63u, 64u };

static void test_blake2b(void) {
    const crypto_hash_ops *h;
    size_t si, oi, cut;

    const crypto_algorithm *al = alg("blake2b");
    CHECK(al != NULL, "blake2b present in the registry");
    if (al == NULL)
        return;
    h = &al->hash;
    CHECK(h->digest_size == 64u && h->max_output_size == 64u
          && h->min_output_size == 1u, "blake2b descriptor dimensions");
    CHECK(h->capabilities & CRYPTO_CAP_STREAMING, "blake2b streaming cap");
    CHECK(h->context_size <= CTX_CAP && h->ctx_init != NULL,
          "blake2b context fits the harness buffer");

    for (si = 0; si < sizeof b2_sizes / sizeof b2_sizes[0]; si++) {
        for (oi = 0; oi < sizeof b2_outs / sizeof b2_outs[0]; oi++) {
            size_t n = b2_sizes[si];
            size_t ol = b2_outs[oi];
            char tag[96];
            snprintf(tag, sizeof tag, "blake2b one-shot in=%zu out=%zu", n, ol);
            fill(msg, n, 1u);
            memset(out_a, 0xa5, ol);
            memset(out_b, 0x5a, ol);
            CHECK(h->hash(out_a, ol, msg, n) == CRYPTO_OK, tag);
            crypto_blake2b(out_b, ol, msg, n);
            CHECK(memcmp(out_a, out_b, ol) == 0, tag);
        }
    }

    /* Streaming: every split of the same message must reproduce the one-shot
     * digest, including a split at the block boundary and an empty update. */
    for (si = 0; si < sizeof b2_sizes / sizeof b2_sizes[0]; si++) {
        size_t n = b2_sizes[si];
        char tag[96];
        fill(msg, n, 2u);
        h->hash(ref_a, 64u, msg, n);
        for (cut = 0; cut <= n; cut += (n / 4u) + 1u) {
            snprintf(tag, sizeof tag, "blake2b stream in=%zu cut=%zu", n, cut);
            CHECK(h->ctx_init(CTX) == CRYPTO_OK, tag);
            if (cut > 0u)
                CHECK(h->ctx_update(CTX, msg, cut) == CRYPTO_OK, tag);
            CHECK(h->ctx_update(CTX, msg + cut, n - cut) == CRYPTO_OK, tag);
            CHECK(h->ctx_finalize(CTX, out_a, 64u) == CRYPTO_OK, tag);
            CHECK(memcmp(out_a, ref_a, 64u) == 0, tag);
            /* A finalised context refuses further input, then recovers. */
            CHECK(h->ctx_update(CTX, msg, 1u) == CRYPTO_ERR_CONTEXT, tag);
            CHECK(h->ctx_reset(CTX) == CRYPTO_OK, tag);
            CHECK(h->ctx_update(CTX, msg, n) == CRYPTO_OK, tag);
            CHECK(h->ctx_finalize(CTX, out_b, 64u) == CRYPTO_OK, tag);
            CHECK(memcmp(out_b, ref_a, 64u) == 0, tag);
            h->ctx_clear(CTX);
        }
    }

    /* Oracle-shaped stream: Monocypher's own incremental API against ours. */
    {
        crypto_blake2b_ctx mc;
        size_t chunk;
        fill(msg, 4097u, 3u);
        h->hash(ref_a, 64u, msg, 4097u);
        crypto_blake2b_init(&mc, 64u);
        for (chunk = 0u; chunk < 4097u; chunk += 333u) {
            size_t take = (4097u - chunk < 333u) ? (4097u - chunk) : 333u;
            crypto_blake2b_update(&mc, msg + chunk, take);
        }
        crypto_blake2b_final(&mc, ref_b);
        CHECK(memcmp(ref_a, ref_b, 64u) == 0, "blake2b cross-streaming");
    }

    /* Out-of-range outputs are rejected, never clamped. An empty output buffer
     * is the buffer-side failure (CRYPTO_ERR_OUTPUT_TOO_SMALL); a length above
     * max_output_size is an argument error, which is what the wrapper does
     * before it reaches the kernel (cf_blake2.c, cf_check_bounds). */
    CHECK(h->hash(out_a, 0u, msg, 8u) == CRYPTO_ERR_OUTPUT_TOO_SMALL,
          "blake2b zero-length output rejected");
    CHECK(h->hash(out_a, 65u, msg, 8u) == CRYPTO_ERR_INVALID_ARG,
          "blake2b oversized output rejected");
    CHECK(h->hash(out_a, 32u, NULL, 0u) == CRYPTO_OK,
          "blake2b NULL input with zero length accepted");
    {
        uint8_t empty[64];
        CHECK(h->hash(out_a, 64u, msg, 0u) == CRYPTO_OK,
              "blake2b empty one-shot accepted");
        crypto_blake2b(empty, 64u, msg, 0u);
        CHECK(memcmp(out_a, empty, 64u) == 0, "blake2b empty-input agreement");
    }
}

/* ------------------------------------------------------------- blake2b-keyed */

static void test_blake2b_keyed(void) {
    const crypto_mac_ops *m;
    static const size_t kls[] = { 1u, 16u, 32u, 63u, 64u };
    static const size_t tls[] = { 1u, 16u, 32u, 64u };
    size_t ki, ti, si;

    const crypto_algorithm *al = alg("blake2b-keyed");
    CHECK(al != NULL, "blake2b-keyed present in the registry");
    if (al == NULL)
        return;
    m = &al->mac;
    CHECK(m->max_key_size == 64u && m->min_key_size == 1u
          && m->nonce_size == 0u, "blake2b-keyed descriptor dimensions");
    CHECK(m->context_size <= CTX_CAP, "blake2b-keyed context fits");

    for (ki = 0; ki < sizeof kls / sizeof kls[0]; ki++) {
        for (si = 0; si < sizeof b2_sizes / sizeof b2_sizes[0]; si++) {
            for (ti = 0; ti < sizeof tls / sizeof tls[0]; ti++) {
                size_t kl = kls[ki], n = b2_sizes[si], tl = tls[ti];
                char tag[96];
                snprintf(tag, sizeof tag, "blake2b-keyed key=%zu in=%zu tag=%zu",
                         kl, n, tl);
                fill(key, kl, 4u);
                fill(msg, n, 5u);
                memset(out_a, 0, tl);
                CHECK(m->generate(out_a, tl, key, kl, NULL, 0u, msg, n)
                      == CRYPTO_OK, tag);
                crypto_blake2b_keyed(out_b, tl, key, kl, msg, n);
                CHECK(memcmp(out_a, out_b, tl) == 0, tag);
                CHECK(m->verify(out_b, tl, key, kl, NULL, 0u, msg, n)
                      == CRYPTO_OK, tag);
                out_b[tl / 2u] ^= 0x80u;
                CHECK(m->verify(out_b, tl, key, kl, NULL, 0u, msg, n)
                      == CRYPTO_ERR_VERIFY, tag);
                out_b[tl / 2u] ^= 0x80u;
                key[0] ^= 1u;
                CHECK(m->verify(out_b, tl, key, kl, NULL, 0u, msg, n)
                      == CRYPTO_ERR_VERIFY, tag);
                key[0] ^= 1u;
            }
        }
    }

    /* Keyed streaming against the oracle's keyed_init. */
    {
        crypto_blake2b_ctx mc;
        size_t chunk;
        fill(key, 64u, 6u);
        fill(msg, 1081u, 7u);
        m->generate(ref_a, 64u, key, 64u, NULL, 0u, msg, 1081u);
        crypto_blake2b_keyed_init(&mc, 64u, key, 64u);
        for (chunk = 0u; chunk < 1081u; chunk += 127u) {
            size_t take = (1081u - chunk < 127u) ? (1081u - chunk) : 127u;
            crypto_blake2b_update(&mc, msg + chunk, take);
        }
        crypto_blake2b_final(&mc, ref_b);
        CHECK(memcmp(ref_a, ref_b, 64u) == 0, "blake2b-keyed cross-streaming");
        CHECK(m->ctx_init(CTX, key, 64u, NULL, 0u) == CRYPTO_OK,
              "blake2b-keyed ctx_init");
        CHECK(m->ctx_update(CTX, msg, 500u) == CRYPTO_OK,
              "blake2b-keyed ctx_update");
        CHECK(m->ctx_update(CTX, msg + 500u, 581u) == CRYPTO_OK,
              "blake2b-keyed ctx_update tail");
        CHECK(m->ctx_generate(CTX, out_a, 64u) == CRYPTO_OK,
              "blake2b-keyed ctx_generate");
        CHECK(memcmp(out_a, ref_a, 64u) == 0, "blake2b-keyed stream equals oracle");
        CHECK(m->ctx_verify(CTX, ref_a, 64u) == CRYPTO_OK,
              "blake2b-keyed ctx_verify reuses the context");
        m->ctx_clear(CTX);
    }

    /* A zero-length key is outside the descriptor and must be refused. */
    CHECK(m->generate(out_a, 32u, key, 0u, NULL, 0u, msg, 8u)
          == CRYPTO_ERR_INVALID_ARG, "blake2b-keyed empty key rejected");
    CHECK(m->generate(out_a, 65u, key, 32u, NULL, 0u, msg, 8u)
          == CRYPTO_ERR_INVALID_ARG, "blake2b-keyed oversized tag rejected");
}

/* ---------------------------------------------------------------- poly1305 */

static const size_t p1_sizes[] = { 0u, 1u, 15u, 16u, 17u, 31u, 32u, 63u, 64u,
                                   65u, 133u, 1024u, 4097u };

static void test_poly1305(void) {
    const crypto_mac_ops *m;
    size_t si;

    const crypto_algorithm *al = alg("poly1305");
    CHECK(al != NULL, "poly1305 present in the registry");
    if (al == NULL)
        return;
    m = &al->mac;
    /* Semantic precondition: both sides take the 32-byte r||s key and produce
     * a 16-byte tag with no nonce. If the descriptor ever changes shape the
     * comparison below would be meaningless, so it is asserted first. */
    CHECK(m->key_size == 32u && m->min_key_size == 32u && m->tag_size == 16u
          && m->min_tag_size == 16u && m->max_tag_size == 16u
          && m->nonce_size == 0u, "poly1305 descriptor dimensions");

    for (si = 0; si < sizeof p1_sizes / sizeof p1_sizes[0]; si++) {
        size_t n = p1_sizes[si];
        char tag[80];
        snprintf(tag, sizeof tag, "poly1305 in=%zu", n);
        fill(key, 32u, 8u);
        fill(msg, n, 9u);
        memset(tag_a, 0, 16u);
        CHECK(m->generate(tag_a, 16u, key, 32u, NULL, 0u, msg, n) == CRYPTO_OK,
              tag);
        crypto_poly1305(tag_b, msg, n, key);
        CHECK(memcmp(tag_a, tag_b, 16u) == 0, tag);
        CHECK(m->verify(tag_b, 16u, key, 32u, NULL, 0u, msg, n) == CRYPTO_OK, tag);
        /* Negative controls: tag bit, message byte, key byte, wrong length. */
        tag_b[7] ^= 0x01u;
        CHECK(m->verify(tag_b, 16u, key, 32u, NULL, 0u, msg, n)
              == CRYPTO_ERR_VERIFY, tag);
        tag_b[7] ^= 0x01u;
        if (n > 0u) {
            msg[0] ^= 0x40u;
            CHECK(m->verify(tag_b, 16u, key, 32u, NULL, 0u, msg, n)
                  == CRYPTO_ERR_VERIFY, tag);
            msg[0] ^= 0x40u;
        }
        key[31] ^= 0x80u;
        CHECK(m->verify(tag_b, 16u, key, 32u, NULL, 0u, msg, n)
              == CRYPTO_ERR_VERIFY, tag);
        key[31] ^= 0x80u;
        CHECK(m->generate(tag_a, 15u, key, 32u, NULL, 0u, msg, n)
              == CRYPTO_ERR_OUTPUT_TOO_SMALL, tag);
        CHECK(m->generate(tag_a, 16u, key, 31u, NULL, 0u, msg, n)
              == CRYPTO_ERR_INVALID_ARG, tag);
    }

    /* The oracle's incremental interface must agree with its one-shot form and
     * with CryptoLab, on a message that crosses the 16-byte chunk boundary. */
    {
        crypto_poly1305_ctx mc;
        fill(key, 32u, 10u);
        fill(msg, 133u, 11u);
        crypto_poly1305(ref_a, msg, 133u, key);
        crypto_poly1305_init(&mc, key);
        crypto_poly1305_update(&mc, msg, 7u);
        crypto_poly1305_update(&mc, msg + 7u, 9u);
        crypto_poly1305_update(&mc, msg + 16u, 0u);
        crypto_poly1305_update(&mc, msg + 16u, 117u);
        crypto_poly1305_final(&mc, ref_b);
        CHECK(memcmp(ref_a, ref_b, 16u) == 0, "poly1305 oracle self-agreement");
        m->generate(tag_a, 16u, key, 32u, NULL, 0u, msg, 133u);
        CHECK(memcmp(tag_a, ref_a, 16u) == 0, "poly1305 stream equals CryptoLab");
    }
}

/* ---------------------------------------------------------------- chacha20 */

static const size_t cc_sizes[] = { 0u, 1u, 3u, 63u, 64u, 65u, 127u, 128u,
                                   255u, 1024u, 4097u };
static const uint64_t cc_counters[] = { 0u, 1u, 2u, 5u, 1023u, 1024u,
                                        0xffffffffull - 1u };

static void test_chacha20(void) {
    const crypto_cipher_ops *c;
    size_t si, ci;

    const crypto_algorithm *al = alg("chacha20");
    CHECK(al != NULL, "chacha20 present in the registry");
    if (al == NULL)
        return;
    c = &al->cipher;
    /* The comparison is only meaningful if the counter really is a block index
     * and the nonce really is the 12-byte IETF one, as Monocypher's
     * crypto_chacha20_ietf requires. */
    CHECK(c->key_size == 32u && c->nonce_size == 12u
          && c->max_data_size != 0u, "chacha20 descriptor dimensions");
    CHECK(c->context_size <= CTX_CAP, "chacha20 context fits");

    for (ci = 0; ci < sizeof cc_counters / sizeof cc_counters[0]; ci++) {
        for (si = 0; si < sizeof cc_sizes / sizeof cc_sizes[0]; si++) {
            size_t n = cc_sizes[si];
            uint64_t ctr = cc_counters[ci];
            char tag[96];
            if (ctr + (n + 63u) / 64u > 0x100000000ull)
                continue; /* would run past the 2^32 block space by design */
            snprintf(tag, sizeof tag, "chacha20 in=%zu ctr=%llu", n,
                     (unsigned long long)ctr);
            fill(key, 32u, 12u);
            fill(nonce, 12u, 13u);
            fill(msg, n, 14u);
            memset(out_a, 0, n);
            memset(out_b, 0, n);
            CHECK(c->xor(out_a, msg, n, key, nonce, ctr) == CRYPTO_OK, tag);
            crypto_chacha20_ietf(ref_b, msg, n, key, nonce, (uint32_t)ctr);
            CHECK(memcmp(out_a, ref_b, n) == 0, tag);
            /* Decrypt is the same keystream. */
            CHECK(c->xor(out_b, out_a, n, key, nonce, ctr) == CRYPTO_OK, tag);
            CHECK(memcmp(out_b, msg, n) == 0, tag);
            /* In-place, allowed by CRYPTO_CAP_INPLACE. */
            memcpy(out_a, msg, n);
            CHECK(c->xor(out_a, out_a, n, key, nonce, ctr) == CRYPTO_OK, tag);
            CHECK(c->xor(out_b, out_a, n, key, nonce, ctr) == CRYPTO_OK, tag);
            CHECK(memcmp(out_b, msg, n) == 0, tag);
        }
    }

    /* Streaming context against the oracle at an arbitrary block offset. */
    {
        size_t chunk;
        size_t off;
        fill(key, 32u, 15u);
        fill(nonce, 12u, 16u);
        fill(msg, 4097u, 17u);
        c->xor(ref_a, msg, 4097u, key, nonce, 3u);
        CHECK(c->ctx_init(CTX, key, nonce, 3u) == CRYPTO_OK, "chacha20 ctx_init");
        for (chunk = 0u; chunk < 4097u; chunk += 100u) {
            size_t take = (4097u - chunk < 100u) ? (4097u - chunk) : 100u;
            CHECK(c->ctx_xor(CTX, out_a + chunk, msg + chunk, take) == CRYPTO_OK,
                  "chacha20 ctx_xor");
        }
        CHECK(memcmp(out_a, ref_a, 4097u) == 0, "chacha20 stream equals one-shot");
        /* The oracle, one block at a time from the same starting index. */
        for (off = 0u; off < 4097u; off += 64u) {
            size_t take = (4097u - off < 64u) ? (4097u - off) : 64u;
            crypto_chacha20_ietf(ref_b + off, msg + off, take, key, nonce,
                                 (uint32_t)(3u + off / 64u));
        }
        CHECK(memcmp(ref_a, ref_b, 4097u) == 0, "chacha20 oracle block rebuild");
        c->ctx_clear(CTX);
    }

    /* The block-space ceiling is an argument error, never a silent keystream
     * wrap: the last representable block index is accepted for the bytes that
     * still fit inside it and refused for the request that would step past
     * 2^32 - 1 (cf_cc20_first_block). */
    fill(key, 32u, 18u);
    fill(nonce, 12u, 19u);
    CHECK(c->xor(out_a, msg, 16u, key, nonce, 0u) == CRYPTO_OK,
          "chacha20 baseline call");
    CHECK(c->xor(out_a, msg, 16u, key, nonce, 0xffffffffull) == CRYPTO_OK,
          "chacha20 last block index accepts the bytes that fit");
    CHECK(c->xor(out_a, msg, 64u, key, nonce, 0xffffffffull) == CRYPTO_OK,
          "chacha20 last block index accepts a full block");
    CHECK(c->xor(out_a, msg, 65u, key, nonce, 0xffffffffull)
          == CRYPTO_ERR_INVALID_ARG,
          "chacha20 request past the last block index rejected");
    CHECK(c->xor(out_a, msg, 16u, key, nonce, 0x100000000ull)
          == CRYPTO_ERR_INVALID_ARG, "chacha20 counter past the block space");
}

/* ------------------------------------------------------- chacha20-poly1305 */

static const size_t ae_pts[] = { 0u, 1u, 15u, 16u, 17u, 63u, 64u, 65u, 4097u };
static const size_t ae_ads[] = { 0u, 1u, 16u, 64u, 4097u };

static void test_aead(void) {
    const crypto_aead_ops *x;
    size_t pi, ai;

    const crypto_algorithm *al = alg("chacha20-poly1305");
    CHECK(al != NULL, "chacha20-poly1305 present in the registry");
    if (al == NULL)
        return;
    x = &al->aead;
    /* Both sides must mean RFC 7539: 32-byte key, 12-byte nonce, 16-byte tag,
     * keystream starting at block 1 with block 0 reserved for the Poly1305 key.
     */
    CHECK(x->key_size == 32u && x->nonce_size == 12u && x->tag_size == 16u
          && x->min_tag_size == 16u && x->max_tag_size == 16u,
          "chacha20-poly1305 descriptor dimensions");
    CHECK(x->capabilities & CRYPTO_CAP_DETACHED, "aead detached cap");
    CHECK(x->capabilities & CRYPTO_CAP_COMBINED, "aead combined cap");

    for (pi = 0; pi < sizeof ae_pts / sizeof ae_pts[0]; pi++) {
        for (ai = 0; ai < sizeof ae_ads / sizeof ae_ads[0]; ai++) {
            size_t pt_len = ae_pts[pi], ad_len = ae_ads[ai];
            crypto_aead_ctx mc;
            char tag[110];
            snprintf(tag, sizeof tag, "aead pt=%zu ad=%zu", pt_len, ad_len);
            fill(key, 32u, 20u);
            fill(nonce, 12u, 21u);
            fill(msg, pt_len, 22u);
            fill(aad, ad_len, 23u);
            memset(out_a, 0, pt_len);
            memset(tag_a, 0, 16u);
            CHECK(x->encrypt_detached(out_a, tag_a, msg, pt_len, nonce, 12u,
                                      aad, ad_len, key, 32u) == CRYPTO_OK, tag);
            crypto_aead_init_ietf(&mc, key, nonce);
            memset(ref_b, 0, pt_len);
            crypto_aead_write(&mc, ref_b, tag_b, aad, ad_len, msg, pt_len);
            CHECK(memcmp(out_a, ref_b, pt_len) == 0, tag);
            CHECK(memcmp(tag_a, tag_b, 16u) == 0, tag);

            /* Detached decrypt of the oracle's own output. */
            memset(out_b, 0, pt_len);
            CHECK(x->decrypt_detached(out_b, ref_b, pt_len, tag_b, 16u, nonce, 12u,
                                      aad, ad_len, key, 32u) == CRYPTO_OK, tag);
            CHECK(memcmp(out_b, msg, pt_len) == 0, tag);

            /* Combined shape: ct || tag, and the plaintext length drives
             * out_len exactly. */
            {
                size_t written = 0;
                memset(ref_a, 0, pt_len + 16u);
                CHECK(x->encrypt_combined(ref_a, pt_len + 16u, &written, msg,
                                          pt_len, nonce, 12u, aad, ad_len,
                                          key, 32u) == CRYPTO_OK, tag);
                CHECK(written == pt_len + 16u, tag);
                CHECK(memcmp(ref_a, out_a, pt_len) == 0, tag);
                CHECK(memcmp(ref_a + pt_len, tag_a, 16u) == 0, tag);
                memset(out_b, 0, pt_len);
                CHECK(x->decrypt_combined(out_b, pt_len, &written, ref_a,
                                          pt_len + 16u, nonce, 12u, aad, ad_len,
                                          key, 32u) == CRYPTO_OK, tag);
                CHECK(written == pt_len, tag);
                CHECK(memcmp(out_b, msg, pt_len) == 0, tag);
                /* Too small a combined buffer is refused, not truncated. */
                CHECK(x->encrypt_combined(ref_a, pt_len + 15u, &written, msg,
                                          pt_len, nonce, 12u, aad, ad_len,
                                          key, 32u)
                      == CRYPTO_ERR_OUTPUT_TOO_SMALL, tag);
            }

            /* Negative controls. Every one must authenticate-fail and must
             * leave the plaintext output zeroized (documented contract). Each
             * branch is poisoned and swept on its own: the contract binds the
             * call that failed, and one sweep at the end of the chain would
             * only prove that the last path scrubbed. __LINE__ in the FAIL line
             * says which branch leaked. */
            memset(out_b, 0, pt_len);
            if (pt_len > 0u) {
                /* With no ciphertext bytes the operation reads nothing, so a
                 * flipped buffer byte outside the span is not a forgery. */
                ref_b[0] ^= 0x01u;
                memset(out_b, 0xA5, pt_len);
                CHECK(x->decrypt_detached(out_b, ref_b, pt_len, tag_b, 16u, nonce,
                                          12u, aad, ad_len, key, 32u)
                      == CRYPTO_ERR_VERIFY, tag);
                CHECK(all_zero(out_b, pt_len), tag);
                ref_b[0] ^= 0x01u;
            }
            tag_b[0] ^= 0x80u;
            memset(out_b, 0xA5, pt_len);
            CHECK(x->decrypt_detached(out_b, ref_b, pt_len, tag_b, 16u, nonce,
                                      12u, aad, ad_len, key, 32u)
                  == CRYPTO_ERR_VERIFY, tag);
            CHECK(all_zero(out_b, pt_len), tag);
            tag_b[0] ^= 0x80u;
            if (ad_len > 0u) {
                aad[ad_len - 1u] ^= 0x10u;
                memset(out_b, 0xA5, pt_len);
                CHECK(x->decrypt_detached(out_b, ref_b, pt_len, tag_b, 16u,
                                          nonce, 12u, aad, ad_len, key, 32u)
                      == CRYPTO_ERR_VERIFY, tag);
                CHECK(all_zero(out_b, pt_len), tag);
                aad[ad_len - 1u] ^= 0x10u;
            }
            nonce[11] ^= 0xffu;
            memset(out_b, 0xA5, pt_len);
            CHECK(x->decrypt_detached(out_b, ref_b, pt_len, tag_b, 16u, nonce,
                                      12u, aad, ad_len, key, 32u)
                  == CRYPTO_ERR_VERIFY, tag);
            CHECK(all_zero(out_b, pt_len), tag);
            nonce[11] ^= 0xffu;
            key[0] ^= 0x01u;
            memset(out_b, 0xA5, pt_len);
            CHECK(x->decrypt_detached(out_b, ref_b, pt_len, tag_b, 16u, nonce,
                                      12u, aad, ad_len, key, 32u)
                  == CRYPTO_ERR_VERIFY, tag);
            CHECK(all_zero(out_b, pt_len), tag);
            key[0] ^= 0x01u;
            /* In-place: decrypt over the ciphertext the caller already holds. */
            memcpy(ref_a, out_a, pt_len);
            memcpy(ref_a + pt_len, tag_a, 16u);
            {
                size_t written = 0;
                CHECK(x->decrypt_combined(ref_a, pt_len + 16u, &written, ref_a,
                                          pt_len + 16u, nonce, 12u, aad, ad_len,
                                          key, 32u) == CRYPTO_OK, tag);
                CHECK(written == pt_len, tag);
                CHECK(memcmp(ref_a, msg, pt_len) == 0, tag);
            }
        }
    }

    /* The oracle's own streaming AEAD is a different message framing (the AD is
     * absorbed per write call), so it is deliberately not compared against the
     * one-shot descriptor here: chacha20-poly1305 declares
     * ONESHOT|DETACHED|COMBINED|INPLACE and no CRYPTO_CAP_STREAMING. */
    CHECK(!(x->capabilities & CRYPTO_CAP_STREAMING),
          "chacha20-poly1305 declares no streaming");
}

/* ----------------------------------------------------------------- argon2id */

static void test_argon2(void) {
    const crypto_pbkdf_ops *p;
    /* t, m_kib, lanes, tag_len */
    static const uint32_t grid[][4] = {
        { 1u,   8u, 1u,   4u },
        { 1u,  64u, 1u,  32u },
        { 2u,  64u, 2u,  32u },
        { 3u,  64u, 1u,  32u },
        { 1u, 128u, 4u, 132u },
        { 2u, 256u, 8u,  64u },
        { 3u,  32u, 4u,   4u },
        { 1u, 256u, 1u, 1024u },
    };
    static const size_t salts[] = { 8u, 16u, 17u, 64u, 256u };
    static const size_t passes[] = { 0u, 1u, 63u, 4096u };
    size_t gi, si, pi;

    const crypto_algorithm *al = alg("argon2id");
    CHECK(al != NULL, "argon2id present in the registry");
    if (al == NULL)
        return;
    p = &al->pbkdf;
    CHECK(p->min_output_size == 4u && p->max_output_size == 1024u
          && p->min_salt_size == 8u && p->max_salt_size == 256u
          && p->min_lanes == 1u && p->max_lanes == 8u
          && p->min_iterations == 1u, "argon2id descriptor dimensions");

    for (gi = 0; gi < sizeof grid / sizeof grid[0]; gi++) {
        uint32_t t = grid[gi][0], m = grid[gi][1], lanes = grid[gi][2];
        uint32_t tl = grid[gi][3];
        char tag[110];
        crypto_argon2_config cfg;
        crypto_argon2_inputs in;
        snprintf(tag, sizeof tag, "argon2id t=%u m=%u p=%u tag=%u",
                 t, m, lanes, tl);
        CHECK((size_t)m * 1024u <= sizeof argon_work, tag);
        fill(key, 64u, 30u);              /* password   */
        fill(nonce, 24u, 31u);            /* salt start */
        in.pass = key;
        in.pass_size = 64u;
        in.salt = nonce;
        in.salt_size = 16u;
        cfg.algorithm = CRYPTO_ARGON2_ID;
        cfg.nb_blocks = m;
        cfg.nb_passes = t;
        cfg.nb_lanes = lanes;
        memset(ref_a, 0, tl);
        memset(ref_b, 0, tl);
        crypto_argon2(ref_a, tl, (void *)argon_work, cfg, in,
                      crypto_argon2_no_extras);
        CHECK(p->derive(ref_b, tl, key, 64u, nonce, 16u, t, m, lanes)
              == CRYPTO_OK, tag);
        CHECK(memcmp(ref_a, ref_b, tl) == 0, tag);
    }

    /* Salt and password boundaries, one parameter set. */
    for (si = 0; si < sizeof salts / sizeof salts[0]; si++) {
        char tag[90];
        snprintf(tag, sizeof tag, "argon2id salt=%zu", salts[si]);
        fill(nonce, 24u, 32u);
        fill(msg, salts[si], 33u);
        CHECK(p->derive(ref_a, 32u, (const uint8_t *)"passphrase", 10u, msg,
                        salts[si], 2u, 64u, 1u) == CRYPTO_OK, tag);
        {
            crypto_argon2_config cfg;
            crypto_argon2_inputs in;
            in.pass = (const uint8_t *)"passphrase";
            in.pass_size = 10u;
            in.salt = msg;
            in.salt_size = (uint32_t)salts[si];
            cfg.algorithm = CRYPTO_ARGON2_ID;
            cfg.nb_blocks = 64u;
            cfg.nb_passes = 2u;
            cfg.nb_lanes = 1u;
            memset(ref_b, 0, 32u);
            crypto_argon2(ref_b, 32u, (void *)argon_work, cfg, in,
                          crypto_argon2_no_extras);
        }
        CHECK(memcmp(ref_a, ref_b, 32u) == 0, tag);
    }
    for (pi = 0; pi < sizeof passes / sizeof passes[0]; pi++) {
        char tag[90];
        size_t pl = passes[pi];
        crypto_argon2_config cfg;
        crypto_argon2_inputs in;
        snprintf(tag, sizeof tag, "argon2id password=%zu", pl);
        fill(msg, pl, 34u);
        fill(aad, 16u, 35u);
        CHECK(p->derive(ref_a, 32u, msg, pl, aad, 16u, 1u, 64u, 1u)
              == CRYPTO_OK, tag);
        in.pass = msg;
        in.pass_size = (uint32_t)pl;
        in.salt = aad;
        in.salt_size = 16u;
        cfg.algorithm = CRYPTO_ARGON2_ID;
        cfg.nb_blocks = 64u;
        cfg.nb_passes = 1u;
        cfg.nb_lanes = 1u;
        memset(ref_b, 0, 32u);
        crypto_argon2(ref_b, 32u, (void *)argon_work, cfg, in,
                      crypto_argon2_no_extras);
        CHECK(memcmp(ref_a, ref_b, 32u) == 0, tag);
    }

    /* Limits: outside the descriptor the wrapper refuses before the kernel is
     * reached, and a mismatched m_cost/lanes pair is rejected too. */
    CHECK(p->derive(ref_a, 3u, key, 8u, nonce, 16u, 1u, 64u, 1u)
          == CRYPTO_ERR_INVALID_ARG, "argon2id tag below minimum");
    CHECK(p->derive(ref_a, 1025u, key, 8u, nonce, 16u, 1u, 64u, 1u)
          == CRYPTO_ERR_INVALID_ARG, "argon2id tag above maximum");
    CHECK(p->derive(ref_a, 32u, key, 8u, nonce, 7u, 1u, 64u, 1u)
          == CRYPTO_ERR_INVALID_ARG, "argon2id salt below minimum");
    CHECK(p->derive(ref_a, 32u, key, 8u, nonce, 257u, 1u, 64u, 1u)
          == CRYPTO_ERR_INVALID_ARG, "argon2id salt above maximum");
    CHECK(p->derive(ref_a, 32u, key, 8u, nonce, 16u, 0u, 64u, 1u)
          == CRYPTO_ERR_INVALID_ARG, "argon2id zero iterations");
    CHECK(p->derive(ref_a, 32u, key, 8u, nonce, 16u, 1u, 8u, 2u)
          == CRYPTO_ERR_INVALID_ARG, "argon2id m_cost below 8*lanes");
    CHECK(p->derive(ref_a, 32u, key, 8u, nonce, 16u, 1u, 64u, 9u)
          == CRYPTO_ERR_INVALID_ARG, "argon2id lanes above maximum");
}

int main(void) {
    printf("ORACLE Monocypher 4.0.3 @ ab2b16dd619ad5f6979a4fbe69cfa324a6fcc35f"
           " (test-only, owner decision D-3)\n");
    test_blake2b();
    test_blake2b_keyed();
    test_poly1305();
    test_chacha20();
    test_aead();
    test_argon2();
    printf("matrix: 6 differential rows (blake2b, blake2b-keyed, poly1305, "
           "chacha20, chacha20-poly1305, argon2id derive)\n");
    printf("matrix: argon2id encode/verify_string and every other registry "
           "entry have no Monocypher 4.0.3 counterpart; the excluded rows and "
           "their reasons are in the header of this file and in "
           "tests/oracle/monocypher/ORACLE_MANIFEST.json\n");
    if (fails != 0)
        printf("ORACLE_MONOCYPHER_FAIL=%d of %d checks\n", fails, checks);
    else
        printf("ORACLE_MONOCYPHER_ALL_PASS checks=%d\n", checks);
    return fails != 0;
}
