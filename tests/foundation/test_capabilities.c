/* IA-002: capability bits and size fields against what the API really does.
 *
 * include/crypto.h declares capabilities as a promise to a generic caller:
 * a bit says "this operation exists", a NULL pointer says the same thing, and
 * the two must agree, because a portable caller tests one and calls the other.
 * The registry was audited against 62 entries where they did not: the BLAKE2
 * hash descriptors omitted CRYPTO_CAP_VARIABLE although the documented
 * contract at include/crypto.h:207 promises it and the one-shot path accepts
 * short outputs, and the three keyed BLAKE MAC entries set CRYPTO_CAP_RESET
 * although crypto_mac_ops has no ctx_reset member at all.
 *
 * This test walks every descriptor the shipped registry reports and does three
 * things. It compares each capability bit with the pointer that implements it,
 * both directions: a bit without a function is a lie, a function without a bit
 * is unreachable to a generic caller. It checks the size windows for internal
 * order (default inside min..max, no inverted pair, no half lifecycle). And it
 * asks the library the question the bit promises: hash and MAC one-shot paths
 * are called at both ends of their declared window, so a window that metadata
 * claims and behaviour refuses is caught, not just a bit that disagrees with a
 * pointer.
 *
 * Failures are hard. Two things are reported as NOTE instead. A streaming
 * short output through the plain ctx_init path is refused where that call
 * commits the length; an entry that offers ctx_init_ex is held to it as a
 * requirement, so a NOTE here means an entry that declares a window it cannot
 * reach at all. And an open-ended ceiling (KMAC uses a UINT32_MAX marker)
 * cannot be separated from a real limit by metadata alone, so the probe only
 * tests the window it can reach with its own buffers.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "crypto.h"

#define CTX_CAP  4096u /* registry max context_size is 2048               */
#define OUT_CAP  1024u
#define IN_CAP    256u
#define KEY_CAP   512u
#define SENTINEL (SIZE_MAX / 8u) /* open-ended ceiling marker     */

static int fails, checks, notes;
/* The context alignment a component requires comes from its descriptor,
 * and the widest demand in the registry is XXH3 at 64 bytes. A long double
 * union is 16-byte aligned on GCC but only 8 on clang for Windows, so the
 * requirement is stated instead of inferred from a scalar type. */
#define CTX_ALIGN_MAX 64u
static _Alignas(CTX_ALIGN_MAX) uint8_t ctx_mem[CTX_CAP];
static uint8_t out_buf[OUT_CAP], in_buf[IN_CAP], tag_buf[OUT_CAP];
static uint8_t key_buf[KEY_CAP];
static uint8_t ref_buf[OUT_CAP];   /* one-shot answer to compare a ctx path with */

static void req(int ok, const char *name, const char *what)
{
    checks++;
    if (!ok) {
        printf("FAIL %s: %s\n", name, what);
        fails++;
    }
}

static void note(const char *name, const char *what)
{
    printf("NOTE %s: %s\n", name, what);
    notes++;
}

static uint32_t alg_caps(const crypto_algorithm *a)
{
    switch (a->type) {
    case CRYPTO_ALG_KEM:       return 0;
    case CRYPTO_ALG_SIGN:      return 0;
    case CRYPTO_ALG_HASH:      return a->hash.capabilities;
    case CRYPTO_ALG_XOF:       return a->xof.capabilities;
    case CRYPTO_ALG_MAC:       return a->mac.capabilities;
    case CRYPTO_ALG_KDF:       return a->kdf.capabilities;
    case CRYPTO_ALG_PBKDF:     return a->pbkdf.capabilities;
    case CRYPTO_ALG_CIPHER:    return a->cipher.capabilities;
    case CRYPTO_ALG_AEAD:      return a->aead.capabilities;
    case CRYPTO_ALG_FAST_HASH: return a->fast_hash.capabilities;
    case CRYPTO_ALG_CHECKSUM:  return a->checksum.capabilities;
    case CRYPTO_ALG_RNG:       return a->rng.capabilities;
    default:                   return 0;
    }
}

static const char *type_name(crypto_algorithm_type t)
{
    switch (t) {
    case CRYPTO_ALG_KEM:       return "kem";
    case CRYPTO_ALG_SIGN:      return "sign";
    case CRYPTO_ALG_HASH:      return "hash";
    case CRYPTO_ALG_XOF:       return "xof";
    case CRYPTO_ALG_MAC:       return "mac";
    case CRYPTO_ALG_KDF:       return "kdf";
    case CRYPTO_ALG_PBKDF:     return "pbkdf";
    case CRYPTO_ALG_CIPHER:    return "cipher";
    case CRYPTO_ALG_AEAD:      return "aead";
    case CRYPTO_ALG_FAST_HASH: return "fast_hash";
    case CRYPTO_ALG_CHECKSUM:  return "checksum";
    case CRYPTO_ALG_RNG:       return "rng";
    default:                   return "?";
    }
}

/* A capability bit that needs a function pointer which is not there. */
/* Testing a member against NULL is the only portable way to ask whether an
 * operation is carried; converting a function pointer to void * is not C17. */
static void need_ptr(const char *name, uint32_t caps, uint32_t bit,
                     int present, const char *what)
{
    checks++;
    if ((caps & bit) && !present) {
        printf("FAIL %s: %s is declared but the pointer is NULL\n", name, what);
        fails++;
    } else if (!(caps & bit) && present) {
        printf("FAIL %s: %s exists but the capability bit is missing\n",
               name, what);
        fails++;
    }
}

static void check_hash(const char *name, const crypto_hash_ops *o)
{
    crypto_param_value v;
    size_t n;
    int rc;

    printf("SIZES\t%s\tout %lu..%lu (default %lu)\n", name,
           (unsigned long)o->min_output_size,
           (unsigned long)o->max_output_size, (unsigned long)o->digest_size);
    req(o->min_output_size <= o->digest_size &&
        o->digest_size <= o->max_output_size, name,
        "digest_size outside [min_output_size, max_output_size]");
    need_ptr(name, o->capabilities, CRYPTO_CAP_RESET, o->ctx_reset != NULL,
             "CRYPTO_CAP_RESET");
    need_ptr(name, o->capabilities, CRYPTO_CAP_STREAMING,
             o->ctx_init != NULL, "CRYPTO_CAP_STREAMING (ctx_init)");
    req((o->ctx_update == NULL) == (o->ctx_init == NULL) &&
        (o->ctx_finalize == NULL) == (o->ctx_init == NULL), name,
        "half a streaming lifecycle is exported");
    if (!(o->capabilities & CRYPTO_CAP_ONESHOT) || o->hash == NULL) {
        req(o->hash != NULL, name, "hash one-shot pointer is NULL");
        return;
    }
    if (o->min_output_size == 0 || o->max_output_size > OUT_CAP ||
        o->min_output_size > o->max_output_size)
        return;
    /* The bit is about the caller choosing a length: ask the library. */
    for (n = 0; n < IN_CAP; n++)
        in_buf[n] = (uint8_t)n;
    rc = o->hash(out_buf, o->digest_size, in_buf, 16);
    req(rc == CRYPTO_OK, name, "one-shot at digest_size did not return OK");
    if (o->min_output_size < o->max_output_size) {
        rc = o->hash(out_buf, o->min_output_size, in_buf, 16);
        req(rc == CRYPTO_OK, name,
            "one-shot at min_output_size refused: VARIABLE claimed, not shown");
        rc = o->hash(out_buf, o->max_output_size, in_buf, 16);
        req(rc == CRYPTO_OK, name,
            "one-shot at max_output_size refused: VARIABLE claimed, not shown");
        req((o->capabilities & CRYPTO_CAP_VARIABLE) != 0, name,
            "min_output_size < max_output_size without CRYPTO_CAP_VARIABLE");
    } else {
        req((o->capabilities & CRYPTO_CAP_VARIABLE) == 0, name,
            "CRYPTO_CAP_VARIABLE on a fixed-length digest");
    }
    /* Streaming with a short finalize is what a generic caller hits next. */
    if (o->ctx_init != NULL && o->context_size <= CTX_CAP) {
        rc = o->ctx_init(ctx_mem);
        if (rc == CRYPTO_OK) {
            rc = o->ctx_update(ctx_mem, in_buf, 16);
            if (rc == CRYPTO_OK) {
                rc = o->ctx_finalize(ctx_mem, out_buf, o->min_output_size);
                if (rc != CRYPTO_OK && o->min_output_size < o->max_output_size &&
                    o->ctx_init_ex == NULL)
                    note(name,
                         "streaming finalize at min_output_size is refused: the "
                         "public ctx_init fixes the length and this entry "
                         "carries no ctx_init_ex");
            }
        }
        /* Where the entry does carry ctx_init_ex, a short streaming digest is a
         * requirement, not an ABI question: commit the length at
         * initialisation and ask that context for exactly that digest. */
        if (o->ctx_init_ex != NULL && o->min_output_size < o->max_output_size) {
            v.id = CRYPTO_PARAM_OUTPUT_SIZE;
            v.value = o->min_output_size;
            rc = o->ctx_init_ex(ctx_mem, &v, 1u);
            if (rc == CRYPTO_OK)
                rc = o->ctx_update(ctx_mem, in_buf, 16);
            if (rc == CRYPTO_OK)
                rc = o->ctx_finalize(ctx_mem, out_buf, o->min_output_size);
            req(rc == CRYPTO_OK, name,
                "ctx_init_ex at min_output_size refused: a window is declared "
                "but not reachable through a context");
            if (rc == CRYPTO_OK &&
                o->hash(ref_buf, o->min_output_size, in_buf, 16) == CRYPTO_OK)
                req(memcmp(out_buf, ref_buf, o->min_output_size) == 0, name,
                    "ctx_init_ex digest differs from the one-shot at that length");
        }
        if (o->ctx_clear != NULL)
            o->ctx_clear(ctx_mem);
    }
}

/* Whether the streaming lifecycle commits the tag length is a per-component
 * property: the one-shot path and the ctx path can disagree. Ask both. */
static void mac_stream_probe(const char *name, const crypto_mac_ops *o)
{
    int rc;

    if (o->ctx_init == NULL || o->context_size > CTX_CAP ||
        o->min_tag_size >= o->max_tag_size)
        return;
    rc = o->ctx_init(ctx_mem, key_buf, o->key_size, NULL, 0);
    if (rc == CRYPTO_OK) {
        rc = o->ctx_update(ctx_mem, in_buf, 16);
        if (rc == CRYPTO_OK)
            rc = o->ctx_generate(ctx_mem, out_buf, o->min_tag_size);
        if (rc != CRYPTO_OK)
            note(name,
                 "streaming generate at min_tag_size is refused although "
                 "one-shot accepts it: this MAC commits the length at an init "
                 "that also takes the key, so it carries no ctx_init_ex");
    }
    if (o->ctx_clear != NULL)
        o->ctx_clear(ctx_mem);
}

static void check_mac(const char *name, const crypto_mac_ops *o)
{
    printf("SIZES\t%s\ttag %lu..%lu (default %lu)\tkey %lu..%lu (default %lu)\tnonce %lu\n", name,
           (unsigned long)o->min_tag_size, (unsigned long)o->max_tag_size,
           (unsigned long)o->tag_size, (unsigned long)o->min_key_size,
           (unsigned long)o->max_key_size, (unsigned long)o->key_size,
           (unsigned long)o->nonce_size);
    req(o->min_tag_size <= o->tag_size && o->tag_size <= o->max_tag_size, name,
        "tag_size outside [min_tag_size, max_tag_size]");
    req(o->min_key_size <= o->key_size && o->key_size <= o->max_key_size, name,
        "key_size outside [min_key_size, max_key_size]");
    /* crypto_mac_ops has no ctx_reset member, so the bit can never be true. */
    req((o->capabilities & CRYPTO_CAP_RESET) == 0, name,
        "CRYPTO_CAP_RESET on a MAC: crypto_mac_ops has no ctx_reset");
    need_ptr(name, o->capabilities, CRYPTO_CAP_STREAMING,
             o->ctx_init != NULL, "CRYPTO_CAP_STREAMING (ctx_init)");
    need_ptr(name, o->capabilities, CRYPTO_CAP_CUSTOM,
             o->generate_ext != NULL, "CRYPTO_CAP_CUSTOM (generate_ext)");
    req((o->ctx_update == NULL) == (o->ctx_init == NULL) &&
        (o->ctx_generate == NULL) == (o->ctx_init == NULL), name,
        "half a MAC streaming lifecycle is exported");
    req((o->ctx_verify == NULL) == (o->ctx_init == NULL), name,
        "ctx_verify without the rest of the streaming lifecycle");
    if ((o->capabilities & CRYPTO_CAP_VARIABLE) != 0)
        req(o->min_tag_size < o->max_tag_size, name,
            "CRYPTO_CAP_VARIABLE with a single tag length");
    else if (o->min_tag_size < o->max_tag_size)
        note(name, "several tag lengths offered without CRYPTO_CAP_VARIABLE");
    /* A ceiling of SIZE_MAX (or SIZE_MAX/8) is a sentinel, not a claim that a
     * caller can hand over that many bytes; the probe buffers are irrelevant. */
    if (o->max_tag_size >= SENTINEL || o->max_key_size >= SENTINEL)
        note(name, "an open-ended size ceiling (sentinel), indistinguishable "
                   "from a real limit by metadata alone");
    /* A declared window is a claim about the caller's freedom; test the claim. */
    if (o->generate == NULL || o->key_size == 0 || o->key_size > KEY_CAP) {
        note(name, "no bounded one-shot generate to probe the tag window");
    } else if (o->nonce_size != 0) {
        note(name, "tag-window probe skipped: the MAC requires a nonce");
    } else if (o->max_tag_size > OUT_CAP && o->min_tag_size != 0) {
        /* The ceiling is a sentinel, so the window is probed at its lower edge
         * and at the largest length the buffers allow. */
        int lo = o->generate(out_buf, o->min_tag_size, key_buf, o->key_size,
                             NULL, 0, in_buf, 16) == CRYPTO_OK;
        int hi = o->generate(out_buf, OUT_CAP, key_buf, o->key_size,
                             NULL, 0, in_buf, 16) == CRYPTO_OK;

        req(!(lo && hi) || (o->capabilities & CRYPTO_CAP_VARIABLE) != 0, name,
            "caller-chosen tag length without CRYPTO_CAP_VARIABLE");
        if (lo && hi && (o->capabilities & CRYPTO_CAP_VARIABLE) != 0)
            note(name, "an open-ended tag ceiling: VARIABLE is honoured within "
                       "the probe buffers, the real limit is not derivable "
                       "from metadata");
        mac_stream_probe(name, o);
    } else if (o->min_tag_size == 0) {
        note(name, "a tag window that starts at zero length");
    } else {
        int ok_def, ok_min, ok_max;

        ok_def = o->generate(out_buf, o->tag_size, key_buf, o->key_size,
                             NULL, 0, in_buf, 16) == CRYPTO_OK;
        ok_min = o->generate(out_buf, o->min_tag_size, key_buf, o->key_size,
                             NULL, 0, in_buf, 16) == CRYPTO_OK;
        ok_max = o->generate(out_buf, o->max_tag_size, key_buf, o->key_size,
                             NULL, 0, in_buf, 16) == CRYPTO_OK;
        req(ok_def, name, "one-shot generate at tag_size refused");
        if (o->min_tag_size < o->max_tag_size) {
            req(ok_min && ok_max, name,
                "tag window claimed but not honoured at both ends");
            req((o->capabilities & CRYPTO_CAP_VARIABLE) != 0, name,
                "caller-chosen tag length without CRYPTO_CAP_VARIABLE");
        }
        if (o->verify != NULL) {
            int rc = o->generate(tag_buf, o->min_tag_size, key_buf,
                                 o->key_size, NULL, 0, in_buf, 16);

            req(rc == CRYPTO_OK &&
                o->verify(tag_buf, o->min_tag_size, key_buf, o->key_size,
                          NULL, 0, in_buf, 16) == CRYPTO_OK, name,
                "verify refuses the shortest tag generate accepts");
            rc = o->generate(tag_buf, o->max_tag_size, key_buf, o->key_size,
                             NULL, 0, in_buf, 16);
            req(rc == CRYPTO_OK &&
                o->verify(tag_buf, o->max_tag_size, key_buf, o->key_size,
                          NULL, 0, in_buf, 16) == CRYPTO_OK, name,
                "verify refuses the longest tag generate accepts");
            if (rc == CRYPTO_OK && o->max_tag_size > 1u &&
                o->min_tag_size < o->max_tag_size)
                req(o->verify(tag_buf, o->max_tag_size - 1u, key_buf,
                              o->key_size, NULL, 0, in_buf, 16) != CRYPTO_OK,
                    name, "a truncated tag authenticates");
        }
        mac_stream_probe(name, o);
    }
}

static void check_xof(const char *name, const crypto_xof_ops *o)
{
    need_ptr(name, o->capabilities, CRYPTO_CAP_RESET, o->ctx_reset != NULL,
             "CRYPTO_CAP_RESET");
    need_ptr(name, o->capabilities, CRYPTO_CAP_STREAMING,
             o->ctx_init != NULL, "CRYPTO_CAP_STREAMING (ctx_init)");
    need_ptr(name, o->capabilities, CRYPTO_CAP_CUSTOM,
             o->ctx_init_params != NULL, "CRYPTO_CAP_CUSTOM");
    req(o->xof != NULL, name, "XOF one-shot pointer is NULL");
    req((o->absorb == NULL) == (o->squeeze == NULL), name,
        "absorb without squeeze (or the reverse)");
    if (o->xof != NULL && o->context_size <= CTX_CAP) {
        size_t i;

        for (i = 0; i < 32; i++)
            in_buf[i] = (uint8_t)i;
        req(o->xof(out_buf, 1, in_buf, 16) == CRYPTO_OK, name,
            "one-byte XOF output refused");
        req(o->xof(out_buf, OUT_CAP, in_buf, 16) == CRYPTO_OK, name,
            "long XOF squeeze refused");
    }
}

static void check_kdf(const char *name, const crypto_kdf_ops *o)
{
    printf("SIZES\t%s\tout ..%lu\n", name, (unsigned long)o->max_output_size);
    req(o->derive != NULL, name, "KDF derive pointer is NULL");
    req((o->extract == NULL) == (o->expand == NULL), name,
        "extract without expand (or the reverse)");
    req(o->max_output_size != 0, name, "KDF declares no output ceiling");
}

static void check_pbkdf(const char *name, const crypto_pbkdf_ops *o)
{
    printf("SIZES\t%s\tout %lu..%lu\n", name,
           (unsigned long)o->min_output_size,
           (unsigned long)o->max_output_size);
    req(o->derive != NULL, name, "PBKDF derive pointer is NULL");
    req(o->min_output_size <= o->max_output_size &&
        o->min_salt_size <= o->max_salt_size &&
        o->min_password_size <= o->max_password_size &&
        o->min_memory_kib <= o->max_memory_kib &&
        o->min_iterations <= o->max_iterations &&
        o->min_lanes <= o->max_lanes, name, "a PBKDF limit pair is inverted");
    need_ptr(name, o->capabilities, CRYPTO_CAP_PHC, o->encode != NULL,
             "CRYPTO_CAP_PHC (encode)");
    req((o->verify_string == NULL) == (o->encode == NULL), name,
        "PHC encode without verify_string (or the reverse)");
}

static void check_cipher(const char *name, const crypto_cipher_ops *o)
{
    int oneshot = o->block_encrypt != NULL || o->xor != NULL;

    req(o->block_encrypt != NULL || o->xor != NULL, name,
        "a cipher that is neither block nor stream");
    need_ptr(name, o->capabilities, CRYPTO_CAP_STREAMING,
             o->ctx_init != NULL, "CRYPTO_CAP_STREAMING (ctx_init)");
    need_ptr(name, o->capabilities, CRYPTO_CAP_ONESHOT, oneshot,
             "CRYPTO_CAP_ONESHOT");
    req(o->block_decrypt == NULL || o->block_encrypt != NULL, name,
        "block_decrypt without block_encrypt");
    req(o->ctx_xor == NULL || o->ctx_init != NULL, name,
        "ctx_xor without ctx_init");
}

static void check_aead(const char *name, const crypto_aead_ops *o)
{
    printf("SIZES\t%s\ttag %lu..%lu (default %lu)\tnonce %lu\n", name,
           (unsigned long)o->min_tag_size, (unsigned long)o->max_tag_size,
           (unsigned long)o->tag_size, (unsigned long)o->nonce_size);
    req(o->min_tag_size <= o->tag_size && o->tag_size <= o->max_tag_size, name,
        "tag_size outside [min_tag_size, max_tag_size]");
    need_ptr(name, o->capabilities, CRYPTO_CAP_DETACHED,
             o->encrypt_detached != NULL, "CRYPTO_CAP_DETACHED");
    need_ptr(name, o->capabilities, CRYPTO_CAP_COMBINED,
             o->encrypt_combined != NULL, "CRYPTO_CAP_COMBINED");
    req((o->decrypt_detached == NULL) == (o->encrypt_detached == NULL), name,
        "one half of the detached pair");
    req((o->decrypt_combined == NULL) == (o->encrypt_combined == NULL), name,
        "one half of the combined pair");
    if ((o->capabilities & CRYPTO_CAP_VARIABLE) != 0)
        req(o->min_tag_size < o->max_tag_size, name,
            "CRYPTO_CAP_VARIABLE with a single AEAD tag length");
    else if (o->min_tag_size < o->max_tag_size)
        note(name, "several tag lengths offered without CRYPTO_CAP_VARIABLE");
}

static void check_fast_hash(const char *name, const crypto_fast_hash_ops *o)
{
    need_ptr(name, o->capabilities, CRYPTO_CAP_SEEDED,
             o->hash_seeded != NULL, "CRYPTO_CAP_SEEDED");
    need_ptr(name, o->capabilities, CRYPTO_CAP_STREAMING,
             o->ctx_init != NULL, "CRYPTO_CAP_STREAMING (ctx_init)");
    need_ptr(name, o->capabilities, CRYPTO_CAP_ONESHOT, o->hash != NULL,
             "CRYPTO_CAP_ONESHOT");
    req(o->ctx_init_seeded == NULL || o->ctx_init != NULL, name,
        "ctx_init_seeded without ctx_init");
}

static void check_checksum(const char *name, const crypto_checksum_ops *o)
{
    need_ptr(name, o->capabilities, CRYPTO_CAP_STREAMING,
             o->ctx_init != NULL, "CRYPTO_CAP_STREAMING (ctx_init)");
    need_ptr(name, o->capabilities, CRYPTO_CAP_ONESHOT,
             o->checksum != NULL, "CRYPTO_CAP_ONESHOT");
    req(o->params != NULL, name, "CRC descriptor without parameters");
    req(o->output_size <= OUT_CAP, name, "checksum output beyond the buffer");
}

static void check_rng(const char *name, const crypto_rng_ops *o)
{
    req(o->random != NULL, name, "RNG without a random pointer");
    req(o->max_request_size != 0, name, "RNG with a zero max_request_size");
}

/* ------------------------------------------------------------------ *
 * Parameter tables versus behaviour
 * ------------------------------------------------------------------ */

/*
 * The tables are the numeric half of the contract, and the descriptors are
 * static data: nothing in a descriptor says whether the library keeps the
 * promise. This asks, row by row, for every entry in the registry. For each row
 * the accepted values are passed through the call its own stage and modes name,
 * and the values just outside it must be refused. A SET is probed at its holes
 * as well, because that is the difference between a set and a window (AEGIS-256
 * accepts 16 and 32, and nothing between).
 *
 * The harness allocates nothing, so a value past the probe's static buffers
 * cannot be reached; such an edge is counted and skipped, never assumed. A row
 * whose every edge is unreachable is reported as a NOTE.
 */
#define PROBE_SUF_CAP 256u   /* CF_XKCP_KT_CUSTOM_MAX is the widest here     */
#define PROBE_MEM_KIB 65536u /* argon2 memory the sweep is willing to ask for */
#define BOUND_NA      (-40000) /* this value is not probeable through this call */

static size_t bound_skips;
static size_t bound_rows;
static size_t bound_unprobeable; /* descriptor-fixed values, not call arguments */
/* Per-row ledger counters, emitted as ROW lines so the correspondence between a
 * declared window and what the component actually accepted or refused is
 * derivable from this run instead of being retyped into a report. */
static size_t row_accepts, row_refuses, row_na;
static int quiet_rows;
static uint8_t suf_buf[PROBE_SUF_CAP];

static void row_ledger(const char *name, const crypto_param_desc *r)
{
    if (quiet_rows) {
        return;
    }
    printf("ROW\t%s\tid=%u\tshape=%u\tstage=%u\tmodes=%u\tmin=%lu\tmax=%lu\t"
           "step=%lu\tset=%lu\tok=%lu\tref=%lu\tna=%lu\n", name, r->id, r->shape,
           r->stage, r->modes, (unsigned long)r->min, (unsigned long)r->max,
           (unsigned long)r->step, (unsigned long)r->set_len,
           (unsigned long)row_accepts, (unsigned long)row_refuses,
           (unsigned long)row_na);
}

/* One row of one entry, by id and stage; two rows share an id when a
 * parameter is settable both per call and at initialisation (BLAKE2). */
static const crypto_param_desc *row_at(const crypto_algorithm *a, uint16_t id,
                                       uint8_t stage)
{
    size_t i;

    for (i = 0; i < a->param_count; i++)
        if (a->param_table[i].id == id && a->param_table[i].stage == stage)
            return &a->param_table[i];
    return NULL;
}

static int bound_refused(int rc)
{
    return rc == CRYPTO_ERR_INVALID_ARG || rc == CRYPTO_ERR_OUTPUT_TOO_SMALL;
}

static void bound_report(const char *name, const crypto_param_desc *r,
                         size_t value, int expect_ok, int rc)
{
    if (rc == BOUND_NA) {
        bound_skips++;
        row_na++;
        return;
    }
    checks++;
    if (expect_ok) {
        row_accepts++;
    } else {
        row_refuses++;
    }
    if (expect_ok ? (rc == CRYPTO_OK) : bound_refused(rc))
        return;
    fails++;
    printf("FAIL %s: id %u shape %u stage %u modes %u value %lu expected %s, "
           "got %d\n", name, r->id, r->shape, r->stage, r->modes,
           (unsigned long)value, expect_ok ? "acceptance" : "refusal", rc);
}

/*
 * Bind `value` to the parameter of row r and call the entry through the path
 * the row names, with every other argument valid. other_id/other_value carry
 * the partner of a DEPENDS rule and are ignored elsewhere. BOUND_NA means the
 * call shape or the probe buffers cannot express the question.
 */
static int call_bound(const crypto_algorithm *a, const crypto_param_desc *r,
                      size_t value, uint16_t other_id, size_t other_value)
{
    uint16_t id = r->id;
    int use_ctx = r->stage == CRYPTO_PARAM_STAGE_AT_INIT ||
                  ((r->modes & CRYPTO_MODE_ONE_SHOT) == 0 &&
                   (r->modes & CRYPTO_MODE_STREAMING) != 0);
    int rc;

    if (r->modes == 0u)
        return BOUND_NA; /* a descriptive rule source, never an argument */
    switch (a->type) {
    case CRYPTO_ALG_HASH: {
        const crypto_hash_ops *o = &a->hash;
        if (id != CRYPTO_PARAM_OUTPUT_SIZE || value > OUT_CAP)
            return BOUND_NA;
        if (!use_ctx)
            return o->hash != NULL ? o->hash(out_buf, value, in_buf, 16)
                                   : BOUND_NA;
        if (r->stage == CRYPTO_PARAM_STAGE_AT_INIT) {
            crypto_param_value v;
            if (o->ctx_init_ex == NULL)
                return BOUND_NA;
            v.id = id;
            v.value = value;
            rc = o->ctx_init_ex(ctx_mem, &v, 1u);
        } else {
            if (o->ctx_init == NULL)
                return BOUND_NA;
            rc = o->ctx_init(ctx_mem);
        }
        if (rc != CRYPTO_OK)
            return rc;
        rc = o->ctx_update(ctx_mem, in_buf, 16);
        if (rc != CRYPTO_OK)
            return rc;
        return o->ctx_finalize(ctx_mem, out_buf, value);
    }
    case CRYPTO_ALG_XOF: {
        const crypto_xof_ops *o = &a->xof;
        if (id == CRYPTO_PARAM_OUTPUT_SIZE) {
            if (value > OUT_CAP)
                return BOUND_NA;
            if (!use_ctx)
                return o->xof != NULL ? o->xof(out_buf, value, in_buf, 16)
                                      : BOUND_NA;
            if (o->ctx_init == NULL)
                return BOUND_NA;
            rc = o->ctx_init(ctx_mem);
        } else if (id == CRYPTO_PARAM_CUSTOM_SIZE) {
            if (value > PROBE_SUF_CAP || o->ctx_init_params == NULL)
                return BOUND_NA;
            rc = o->ctx_init_params(ctx_mem, NULL, 0, suf_buf, value);
        } else {
            return BOUND_NA;
        }
        if (rc != CRYPTO_OK)
            return rc;
        rc = o->absorb(ctx_mem, in_buf, 16);
        if (rc != CRYPTO_OK)
            return rc;
        if (o->finalize != NULL) {
            rc = o->finalize(ctx_mem);
            if (rc != CRYPTO_OK)
                return rc;
        }
        return o->squeeze(ctx_mem, out_buf, id == CRYPTO_PARAM_OUTPUT_SIZE
                                               ? value : 16);
    }
    case CRYPTO_ALG_MAC: {
        const crypto_mac_ops *o = &a->mac;
        size_t key_len = o->key_size, tag_len = o->tag_size;
        size_t nonce_len = 0;
        const uint8_t *nonce = NULL;

        if (id == CRYPTO_PARAM_KEY_SIZE) {
            if (value > KEY_CAP)
                return BOUND_NA;
            key_len = value;
        } else if (id == CRYPTO_PARAM_NONCE_SIZE) {
            if (value > KEY_CAP)
                return BOUND_NA;
            nonce = key_buf;
            nonce_len = value;
        } else if (id == CRYPTO_PARAM_OUTPUT_SIZE) {
            if (value > OUT_CAP)
                return BOUND_NA;
            tag_len = value;
        } else if (id == CRYPTO_PARAM_CUSTOM_SIZE) {
            if (value > PROBE_SUF_CAP || o->generate_ext == NULL)
                return BOUND_NA;
            return o->generate_ext(tag_buf, o->tag_size, key_buf, o->key_size,
                                   NULL, 0, NULL, 0, suf_buf, value, in_buf, 16);
        } else {
            return BOUND_NA;
        }
        if (!use_ctx) {
            if (o->generate == NULL)
                return BOUND_NA;
            return o->generate(tag_buf, tag_len, key_buf, key_len, nonce,
                               nonce_len, in_buf, 16);
        }
        if (o->ctx_init == NULL || o->context_size > CTX_CAP)
            return BOUND_NA;
        rc = o->ctx_init(ctx_mem, key_buf, key_len, nonce, nonce_len);
        if (rc != CRYPTO_OK)
            return rc;
        rc = o->ctx_update(ctx_mem, in_buf, 16);
        if (rc != CRYPTO_OK)
            return rc;
        return o->ctx_generate(ctx_mem, tag_buf, tag_len);
    }
    case CRYPTO_ALG_KDF: {
        const crypto_kdf_ops *o = &a->kdf;
        size_t out_len = 32, secret_len = 32, salt_len = 0, info_len = 4;

        if (o->derive == NULL)
            return BOUND_NA;
        if (id == CRYPTO_PARAM_OUTPUT_SIZE) {
            if (value > OUT_CAP)
                return BOUND_NA;
            out_len = value;
        } else if (id == CRYPTO_PARAM_SECRET_SIZE) {
            if (value > KEY_CAP)
                return BOUND_NA;
            secret_len = value;
        } else if (id == CRYPTO_PARAM_SALT_SIZE) {
            if (value > KEY_CAP)
                return BOUND_NA;
            salt_len = value;
        } else if (id == CRYPTO_PARAM_INFO_SIZE ||
                   id == CRYPTO_PARAM_CUSTOM_SIZE) {
            if (value > PROBE_SUF_CAP)
                return BOUND_NA;
            info_len = value;
        } else {
            return BOUND_NA;
        }
        if (secret_len > o->max_secret_size || secret_len < o->min_secret_size)
            secret_len = o->min_secret_size;
        return o->derive(out_buf, out_len, secret_len ? key_buf : NULL,
                         secret_len, salt_len ? key_buf : NULL, salt_len,
                         info_len ? suf_buf : NULL, info_len);
    }
    case CRYPTO_ALG_PBKDF: {
        const crypto_pbkdf_ops *o = &a->pbkdf;
        size_t out_len = 32, pwd_len = 8, salt_len = 16;
        uint32_t iters = o->min_iterations, mem = o->min_memory_kib;
        uint32_t lanes = o->min_lanes;

        if (o->derive == NULL)
            return BOUND_NA;
        /* A DEPENDS row of this entry constrains the partner argument:
         * argon2id requires mem_kib >= 8 * lanes (cf_argon2.c:70), so a probe
         * of the lanes window has to raise memory with it. A pair that the rule
         * itself refuses is not evidence that the probed bound lies. */
        {
            const crypto_param_desc *dep = row_at(a, CRYPTO_PARAM_MEMORY_KIB,
                                                  r->stage);
            if (dep != NULL && dep->shape == CRYPTO_PARAM_SHAPE_DEPENDS &&
                dep->rule == CRYPTO_PARAM_RULE_DEP_MIN_MULT &&
                dep->step != 0u && dep->other_id == id) {
                size_t need = value * dep->step;
                if (need > (size_t)mem) {
                    if (need > PROBE_MEM_KIB)
                        return BOUND_NA;
                    mem = (uint32_t)need;
                }
            }
        }
        if (id == CRYPTO_PARAM_OUTPUT_SIZE) {
            if (value > OUT_CAP)
                return BOUND_NA;
            out_len = value;
        } else if (id == CRYPTO_PARAM_PASSWORD_SIZE) {
            if (value > KEY_CAP)
                return BOUND_NA;
            pwd_len = value;
        } else if (id == CRYPTO_PARAM_SALT_SIZE) {
            if (value > KEY_CAP)
                return BOUND_NA;
            salt_len = value;
        } else if (id == CRYPTO_PARAM_ITERATIONS) {
            if (value > UINT32_MAX)
                return BOUND_NA;
            iters = (uint32_t)value;
        } else if (id == CRYPTO_PARAM_MEMORY_KIB) {
            if (value > PROBE_MEM_KIB)
                return BOUND_NA;
            mem = (uint32_t)value;
        } else if (id == CRYPTO_PARAM_LANES) {
            if (value > UINT32_MAX)
                return BOUND_NA;
            lanes = (uint32_t)value;
        } else {
            return BOUND_NA;
        }
        if (other_id == CRYPTO_PARAM_ITERATIONS && other_value <= UINT32_MAX)
            iters = (uint32_t)other_value;
        if (other_id == CRYPTO_PARAM_LANES && other_value <= UINT32_MAX)
            lanes = (uint32_t)other_value;
        if (other_id == CRYPTO_PARAM_MEMORY_KIB && other_value <= PROBE_MEM_KIB)
            mem = (uint32_t)other_value;
        return o->derive(out_buf, out_len, pwd_len ? key_buf : NULL, pwd_len,
                         salt_len ? key_buf : NULL, salt_len, iters, mem, lanes);
    }
    case CRYPTO_ALG_AEAD: {
        const crypto_aead_ops *o = &a->aead;
        size_t key_len = o->key_size, nonce_len = o->nonce_size;
        static uint8_t ct_buf[OUT_CAP];
        size_t written = 0;

        if (id == CRYPTO_PARAM_KEY_SIZE || id == CRYPTO_PARAM_NONCE_SIZE) {
            if (value > KEY_CAP)
                return BOUND_NA;
            if (id == CRYPTO_PARAM_KEY_SIZE)
                key_len = value;
            else
                nonce_len = value;
            if (o->encrypt_detached != NULL)
                return o->encrypt_detached(ct_buf, tag_buf, in_buf, 16, key_buf,
                                           nonce_len, NULL, 0, key_buf, key_len);
            /* An AEAD with only the combined representation carries the same
             * key and nonce lengths, so the row is probeable there too. */
            if (o->encrypt_combined == NULL)
                return BOUND_NA;
            return o->encrypt_combined(ct_buf, sizeof ct_buf, &written, in_buf,
                                       16, key_buf, nonce_len, NULL, 0, key_buf,
                                       key_len);
        }
        if (id == CRYPTO_PARAM_OUTPUT_SIZE && o->encrypt_detached != NULL &&
            o->decrypt_detached != NULL) {
            if (value > OUT_CAP)
                return BOUND_NA;
            /* a valid message first, then the tag length under test */
            rc = o->encrypt_detached(ct_buf, tag_buf, in_buf, 16, key_buf,
                                     o->nonce_size, NULL, 0, key_buf,
                                     o->key_size);
            if (rc != CRYPTO_OK)
                return rc;
            rc = o->decrypt_detached(out_buf, ct_buf, 16, tag_buf, value,
                                     key_buf, o->nonce_size, NULL, 0, key_buf,
                                     o->key_size);
            /* An accepted tag length cannot verify here: the message was sealed
             * with the produced length, and AEGIS's two tag lengths are
             * different values, not truncations (cf_aegis.h). A verification
             * failure is therefore the proof that the length passed
             * validation, which is what this row claims. The refusal a row
             * outside the set asks for happens before verification. */
            return rc == CRYPTO_ERR_VERIFY ? CRYPTO_OK : rc;
        }
        return BOUND_NA;
    }
    case CRYPTO_ALG_FAST_HASH: {
        const crypto_fast_hash_ops *o = &a->fast_hash;
        uint64_t seed = value <= UINT64_MAX ? (uint64_t)value : 0;

        if (id == CRYPTO_PARAM_OUTPUT_SIZE) {
            if (value > OUT_CAP || o->hash == NULL)
                return BOUND_NA;
            return o->hash(out_buf, value, in_buf, 16);
        }
        if (id == CRYPTO_PARAM_SEED) {
            if (!use_ctx) {
                if (o->hash_seeded == NULL)
                    return BOUND_NA;
                return o->hash_seeded(out_buf, o->output_size, in_buf, 16, seed);
            }
            if (o->ctx_init_seeded == NULL || o->context_size > CTX_CAP)
                return BOUND_NA;
            rc = o->ctx_init_seeded(ctx_mem, seed);
            if (rc != CRYPTO_OK)
                return rc;
            rc = o->ctx_update(ctx_mem, in_buf, 16);
            if (rc != CRYPTO_OK)
                return rc;
            return o->ctx_finalize(ctx_mem, out_buf, o->output_size);
        }
        return BOUND_NA;
    }
    case CRYPTO_ALG_RNG: {
        if (id != CRYPTO_PARAM_MAX_REQUEST || a->rng.random == NULL ||
            value > OUT_CAP)
            return BOUND_NA;
        return a->rng.random(out_buf, value);
    }
    default:
        /* cipher and checksum take no length argument; KEM and SIGN carry no
         * rows. The table mirrors the descriptor, which test_crypto checks. */
        return BOUND_NA;
    }
}

/* One row, all of its edges. */
static void sweep_row(const char *name, const crypto_algorithm *a,
                      const crypto_param_desc *r)
{
    size_t reachable = 0, k, v;
    uint16_t other_id = 0;
    size_t other_value = 0, other_near = 0;
    int rc;

    bound_rows++;
    row_accepts = row_refuses = row_na = 0;
    if (r->modes == 0u || a->type == CRYPTO_ALG_CIPHER) {
        /* Either the descriptive source of a rule, which no call takes
         * (design 5.3), or a size the cipher API carries in the descriptor
         * instead of as an argument. Nothing to ask the library. */
        bound_unprobeable++;
        row_na++;
        row_ledger(name, r);
        return;
    }
    if (r->shape == CRYPTO_PARAM_SHAPE_DEPENDS) {
        const crypto_param_desc *o = row_at(a, r->other_id, r->stage);
        if (o != NULL) {
            other_id = r->other_id;
            /* The baseline edges are probed with the partner as small as the
             * entry allows, so they test this row's own window; the rule's
             * movement is probed separately at the partner's far end. */
            other_near = o->min;
            other_value = o->max;
        }
    }
    if (r->shape == CRYPTO_PARAM_SHAPE_SET) {
        for (k = 0; k < r->set_len; k++) {
            rc = call_bound(a, r, (size_t)r->set[k], other_id, other_near);
            bound_report(name, r, (size_t)r->set[k], 1, rc);
            if (rc != BOUND_NA)
                reachable++;
        }
        /* a hole inside the window must be refused: that is what SET means */
        for (k = 1; k < r->set_len; k++) {
            if (r->set[k] <= r->set[k - 1] + 1)
                continue;
            v = (size_t)r->set[k] - 1u;
            rc = call_bound(a, r, v, other_id, other_near);
            bound_report(name, r, v, 0, rc);
            if (rc != BOUND_NA)
                reachable++;
        }
    } else {
        v = r->min;
        rc = call_bound(a, r, v, other_id, other_near);
        bound_report(name, r, v, 1, rc);
        if (rc != BOUND_NA)
            reachable++;
        if (r->shape == CRYPTO_PARAM_SHAPE_STEP && r->step != 0 &&
            r->max > r->min + r->step) {
            v = r->min + r->step;
            rc = call_bound(a, r, v, other_id, other_near);
            bound_report(name, r, v, 1, rc);
            if (rc != BOUND_NA)
                reachable++;
            v = r->min + r->step + 1u; /* between the strides */
            rc = call_bound(a, r, v, other_id, other_near);
            bound_report(name, r, v, 0, rc);
            if (rc != BOUND_NA)
                reachable++;
        }
        if (r->max != r->min) {
            v = r->max;
            rc = call_bound(a, r, v, other_id,
                            r->shape == CRYPTO_PARAM_SHAPE_DEPENDS
                                ? other_value : other_near);
            bound_report(name, r, v, 1, rc);
            if (rc != BOUND_NA)
                reachable++;
        }
        if (r->shape == CRYPTO_PARAM_SHAPE_DEPENDS && other_id != 0 &&
            r->rule == CRYPTO_PARAM_RULE_DEP_MIN_MULT &&
            other_value * r->step >= other_value) {
            /* the dependent floor moves with its source */
            v = other_value * r->step;
            if (v >= r->min && v <= r->max) {
                rc = call_bound(a, r, v, other_id, other_value);
                bound_report(name, r, v, 1, rc);
                if (rc != BOUND_NA)
                    reachable++;
                rc = call_bound(a, r, v - 1u, other_id, other_value);
                bound_report(name, r, v - 1u, 0, rc);
                if (rc != BOUND_NA)
                    reachable++;
            }
        }
    }
    /* the values just outside the accepted set must be refused */
    if (r->min > 0) {
        rc = call_bound(a, r, r->min - 1u, other_id, other_near);
        /* A zero-length request to an extendable output or to the RNG is the
         * documented no-op (include/crypto.h, the XOF section), so it is not an
         * out-of-window value however the row numbers its window. */
        if (!(r->min == 1 && r->id == CRYPTO_PARAM_OUTPUT_SIZE &&
              a->type == CRYPTO_ALG_XOF) &&
            !(r->min == 1 && r->id == CRYPTO_PARAM_MAX_REQUEST &&
              a->type == CRYPTO_ALG_RNG)) {
            bound_report(name, r, r->min - 1u, 0, rc);
            if (rc != BOUND_NA)
                reachable++;
        } else {
            row_na++; /* the documented zero-length no-op is not an edge */
        }
    }
    if (r->max < SIZE_MAX) {
        rc = call_bound(a, r, r->max + 1u, other_id, other_near);
        bound_report(name, r, r->max + 1u, 0, rc);
        if (rc != BOUND_NA)
            reachable++;
    }
    if (reachable == 0)
        note(name, "a parameter row no edge of which the probe can reach");
    row_ledger(name, r);
}

static void bound_sweep(const char *name, const crypto_algorithm *a)
{
    size_t i;

    if (a->param_table == NULL) {
        req(0, name, "an entry with no parameter table at all");
        return;
    }
    for (i = 0; i < a->param_count; i++)
        sweep_row(name, a, &a->param_table[i]);
}

/*
 * Negative control for the sweep: a table that lies must fail. Each mutation
 * below is a row that differs from the entry's real one in exactly the way a
 * transcription error or a stale constant would, and the sweep has to notice.
 * Without this the sweep could silently degrade into "call something and ignore
 * the answer".
 */
static int param_selftest(void)
{
    const crypto_algorithm *a = crypto_get_alg("blake2b");
    crypto_param_desc wrong;
    const crypto_param_desc *real;
    uint64_t set[2];
    int fails0, notes0;

    if (a == NULL) {
        printf("SELFTEST_SKIP no blake2b in this configuration\n");
        return 0;
    }
    real = row_at(a, CRYPTO_PARAM_OUTPUT_SIZE, CRYPTO_PARAM_STAGE_AT_OPERATION);
    if (real == NULL) {
        printf("SELFTEST_FAIL blake2b has no one-shot output row\n");
        return 1;
    }
    fails0 = fails;
    bound_sweep("blake2b", a);
    if (fails != fails0) {
        printf("SELFTEST_FAIL the shipped table did not pass its own sweep\n");
        return 1;
    }

    /* a window one value too wide */
    wrong = *real;
    wrong.max += 1u;
    fails0 = fails;
    sweep_row("selftest-wide", a, &wrong);
    if (fails == fails0) {
        printf("SELFTEST_FAIL a window wider than the library accepts went "
               "unnoticed\n");
        return 1;
    }

    /* a window that includes zero, which BLAKE2 refuses */
    wrong = *real;
    wrong.min = 0u;
    wrong.flags |= CRYPTO_PARAM_F_OPTIONAL;
    fails0 = fails;
    sweep_row("selftest-zero", a, &wrong);
    if (fails == fails0) {
        printf("SELFTEST_FAIL a floor below the accepted lengths went "
               "unnoticed\n");
        return 1;
    }

    /* a window presented as a set: the hole has to be refused, and BLAKE2
     * hashes every length, so it must not be */
    wrong = *real;
    set[0] = 16u;
    set[1] = 64u;
    wrong.shape = CRYPTO_PARAM_SHAPE_SET;
    wrong.min = 16u;
    wrong.max = 64u;
    wrong.set = set;
    wrong.set_len = 2u;
    fails0 = fails;
    sweep_row("selftest-set", a, &wrong);
    if (fails == fails0) {
        printf("SELFTEST_FAIL a set that is really a window went unnoticed\n");
        return 1;
    }

    /* a row for a parameter this entry does not take: nothing is probeable, so
     * the sweep has to say so instead of passing quietly */
    wrong = *real;
    wrong.id = CRYPTO_PARAM_KEY_SIZE;
    wrong.min = 1u;
    wrong.max = 64u;
    notes0 = notes;
    fails0 = fails;
    sweep_row("selftest-na", a, &wrong);
    if (notes == notes0) {
        printf("SELFTEST_FAIL an unprobeable row was reported as checked\n");
        return 1;
    }
    if (fails != fails0) {
        printf("SELFTEST_FAIL the unprobeable row also failed\n");
        return 1;
    }
    printf("SELFTEST_OK\n");
    return 0;
}

/* ------------------------------------------------------------------ */
/* Machine-readable registry dump (--dump-json)                          */
/*                                                                       */
/* The documentation pipeline generates the per-algorithm reference pages from
 * this output, so the numbers on a page are what the library reports rather
 * than what someone wrote down. Keys are emitted in a fixed order and entries in
 * registry order, which makes two runs comparable with diff. The probe allocates
 * nothing here either: it walks the descriptors it was given. */

static void j_key(const char *k, int *first)
{
    if (!*first) {
        putchar(',');
    }
    *first = 0;
    printf("\"%s\":", k);
}

static void j_num(const char *k, unsigned long long v, int *first)
{
    j_key(k, first);
    printf("%llu", v);
}

static void j_flag(const char *k, int present, int *first)
{
    j_key(k, first);
    printf("%s", present ? "true" : "false");
}

static void j_str(const char *k, const char *v, int *first)
{
    j_key(k, first);
    putchar('"');
    if (v != NULL) {
        fputs(v, stdout);
    }
    putchar('"');
}

static void j_params(const crypto_algorithm *a, int *first)
{
    size_t i, k;

    j_num("param_count", (unsigned long long)a->param_count, first);
    j_key("params", first);
    putchar('[');
    for (i = 0; i < a->param_count; i++) {
        const crypto_param_desc *r = &a->param_table[i];
        int pf = 1;
        if (i) {
            putchar(',');
        }
        putchar('{');
        j_num("id", r->id, &pf);
        j_num("shape", r->shape, &pf);
        j_num("stage", r->stage, &pf);
        j_num("modes", r->modes, &pf);
        j_num("flags", r->flags, &pf);
        j_num("rule", r->rule, &pf);
        j_num("other_id", r->other_id, &pf);
        j_num("min", (unsigned long long)r->min, &pf);
        j_num("max", (unsigned long long)r->max, &pf);
        j_num("step", (unsigned long long)r->step, &pf);
        j_key("set", &pf);
        if (r->set == NULL) {
            fputs("null", stdout);
        } else {
            putchar('[');
            for (k = 0; k < r->set_len; k++) {
                printf("%s%llu", k ? "," : "", (unsigned long long)r->set[k]);
            }
            putchar(']');
        }
        j_num("set_len", (unsigned long long)r->set_len, &pf);
        putchar('}');
    }
    putchar(']');
}

static void j_entry(const crypto_algorithm *a)
{
    int first = 1;
    const crypto_crc_params *cp;

    putchar('{');
    j_str("id", a->name, &first);
    j_str("family", type_name(a->type), &first);
    j_num("caps", alg_caps(a), &first);
    j_num("public_key_size", (unsigned long long)a->public_key_size, &first);
    j_num("secret_key_size", (unsigned long long)a->secret_key_size, &first);
    j_key("fields", &first);
    putchar('{');
    first = 1;
    switch (a->type) {
    case CRYPTO_ALG_KEM:
        j_num("ciphertext_size", (unsigned long long)a->kem.ciphertext_size, &first);
        j_num("shared_secret_size", (unsigned long long)a->kem.shared_secret_size, &first);
        break;
    case CRYPTO_ALG_SIGN:
        j_num("signature_size", (unsigned long long)a->sign.signature_size, &first);
        break;
    case CRYPTO_ALG_HASH:
        j_num("digest_size", (unsigned long long)a->hash.digest_size, &first);
        j_num("min_output_size", (unsigned long long)a->hash.min_output_size, &first);
        j_num("max_output_size", (unsigned long long)a->hash.max_output_size, &first);
        j_num("block_size", (unsigned long long)a->hash.block_size, &first);
        j_num("context_size", (unsigned long long)a->hash.context_size, &first);
        j_num("context_alignment", (unsigned long long)a->hash.context_alignment, &first);
        break;
    case CRYPTO_ALG_XOF:
        j_num("context_size", (unsigned long long)a->xof.context_size, &first);
        j_num("context_alignment", (unsigned long long)a->xof.context_alignment, &first);
        break;
    case CRYPTO_ALG_MAC:
        j_num("key_size", (unsigned long long)a->mac.key_size, &first);
        j_num("min_key_size", (unsigned long long)a->mac.min_key_size, &first);
        j_num("max_key_size", (unsigned long long)a->mac.max_key_size, &first);
        j_num("tag_size", (unsigned long long)a->mac.tag_size, &first);
        j_num("min_tag_size", (unsigned long long)a->mac.min_tag_size, &first);
        j_num("max_tag_size", (unsigned long long)a->mac.max_tag_size, &first);
        j_num("nonce_size", (unsigned long long)a->mac.nonce_size, &first);
        j_num("context_size", (unsigned long long)a->mac.context_size, &first);
        j_num("context_alignment", (unsigned long long)a->mac.context_alignment, &first);
        break;
    case CRYPTO_ALG_KDF:
        j_num("max_output_size", (unsigned long long)a->kdf.max_output_size, &first);
        j_num("min_secret_size", (unsigned long long)a->kdf.min_secret_size, &first);
        j_num("max_secret_size", (unsigned long long)a->kdf.max_secret_size, &first);
        break;
    case CRYPTO_ALG_PBKDF:
        j_num("min_output_size", (unsigned long long)a->pbkdf.min_output_size, &first);
        j_num("max_output_size", (unsigned long long)a->pbkdf.max_output_size, &first);
        j_num("min_salt_size", (unsigned long long)a->pbkdf.min_salt_size, &first);
        j_num("max_salt_size", (unsigned long long)a->pbkdf.max_salt_size, &first);
        j_num("min_password_size", (unsigned long long)a->pbkdf.min_password_size, &first);
        j_num("max_password_size", (unsigned long long)a->pbkdf.max_password_size, &first);
        j_num("min_memory_kib", a->pbkdf.min_memory_kib, &first);
        j_num("max_memory_kib", a->pbkdf.max_memory_kib, &first);
        j_num("min_iterations", a->pbkdf.min_iterations, &first);
        j_num("max_iterations", a->pbkdf.max_iterations, &first);
        j_num("min_lanes", a->pbkdf.min_lanes, &first);
        j_num("max_lanes", a->pbkdf.max_lanes, &first);
        j_num("phc_string_capacity", (unsigned long long)a->pbkdf.phc_string_capacity, &first);
        break;
    case CRYPTO_ALG_CIPHER:
        j_num("key_size", (unsigned long long)a->cipher.key_size, &first);
        j_num("nonce_size", (unsigned long long)a->cipher.nonce_size, &first);
        j_num("block_size", (unsigned long long)a->cipher.block_size, &first);
        j_num("max_data_size", (unsigned long long)a->cipher.max_data_size, &first);
        j_num("context_size", (unsigned long long)a->cipher.context_size, &first);
        j_num("context_alignment", (unsigned long long)a->cipher.context_alignment, &first);
        break;
    case CRYPTO_ALG_AEAD:
        j_num("key_size", (unsigned long long)a->aead.key_size, &first);
        j_num("nonce_size", (unsigned long long)a->aead.nonce_size, &first);
        j_num("tag_size", (unsigned long long)a->aead.tag_size, &first);
        j_num("min_tag_size", (unsigned long long)a->aead.min_tag_size, &first);
        j_num("max_tag_size", (unsigned long long)a->aead.max_tag_size, &first);
        j_num("max_plaintext_size", (unsigned long long)a->aead.max_plaintext_size, &first);
        j_num("max_ad_size", (unsigned long long)a->aead.max_ad_size, &first);
        break;
    case CRYPTO_ALG_FAST_HASH:
        j_num("output_size", (unsigned long long)a->fast_hash.output_size, &first);
        j_num("context_size", (unsigned long long)a->fast_hash.context_size, &first);
        j_num("context_alignment", (unsigned long long)a->fast_hash.context_alignment, &first);
        break;
    case CRYPTO_ALG_CHECKSUM:
        j_num("output_size", (unsigned long long)a->checksum.output_size, &first);
        j_num("context_size", (unsigned long long)a->checksum.context_size, &first);
        j_num("context_alignment", (unsigned long long)a->checksum.context_alignment, &first);
        j_key("crc_params", &first);
        cp = a->checksum.params;
        putchar('{');
        if (cp != NULL) {
            int cf = 1;
            j_num("polynomial", cp->polynomial, &cf);
            j_num("init_value", cp->init_value, &cf);
            j_num("xor_value", cp->xor_value, &cf);
            j_num("width_bits", cp->width_bits, &cf);
            j_num("refin", cp->refin, &cf);
            j_num("refout", cp->refout, &cf);
            j_num("check_value", cp->check_value, &cf);
        }
        putchar('}');
        break;
    case CRYPTO_ALG_RNG:
        j_num("max_request_size", (unsigned long long)a->rng.max_request_size, &first);
        break;
    default:
        break;
    }
    putchar('}');

    /* Which operations this entry actually carries. A NULL member is false, so a
     * page can say "not provided" from the same run instead of from memory. */
    j_key("ops", &first);
    putchar('{');
    first = 1;
    switch (a->type) {
    case CRYPTO_ALG_KEM:
        j_flag("keygen", a->kem.keygen != NULL, &first);
        j_flag("encaps", a->kem.encaps != NULL, &first);
        j_flag("decaps", a->kem.decaps != NULL, &first);
        break;
    case CRYPTO_ALG_SIGN:
        j_flag("keygen", a->sign.keygen != NULL, &first);
        j_flag("sign", a->sign.sign != NULL, &first);
        j_flag("verify", a->sign.verify != NULL, &first);
        break;
    case CRYPTO_ALG_HASH:
        j_flag("hash", a->hash.hash != NULL, &first);
        j_flag("ctx_init", a->hash.ctx_init != NULL, &first);
        j_flag("ctx_update", a->hash.ctx_update != NULL, &first);
        j_flag("ctx_finalize", a->hash.ctx_finalize != NULL, &first);
        j_flag("ctx_reset", a->hash.ctx_reset != NULL, &first);
        j_flag("ctx_clear", a->hash.ctx_clear != NULL, &first);
        j_flag("ctx_init_ex", a->hash.ctx_init_ex != NULL, &first);
        break;
    case CRYPTO_ALG_XOF:
        j_flag("xof", a->xof.xof != NULL, &first);
        j_flag("ctx_init", a->xof.ctx_init != NULL, &first);
        j_flag("ctx_init_params", a->xof.ctx_init_params != NULL, &first);
        j_flag("absorb", a->xof.absorb != NULL, &first);
        j_flag("finalize", a->xof.finalize != NULL, &first);
        j_flag("squeeze", a->xof.squeeze != NULL, &first);
        j_flag("ctx_reset", a->xof.ctx_reset != NULL, &first);
        j_flag("ctx_clear", a->xof.ctx_clear != NULL, &first);
        break;
    case CRYPTO_ALG_MAC:
        j_flag("generate", a->mac.generate != NULL, &first);
        j_flag("verify", a->mac.verify != NULL, &first);
        j_flag("generate_ext", a->mac.generate_ext != NULL, &first);
        j_flag("verify_ext", a->mac.verify_ext != NULL, &first);
        j_flag("ctx_init", a->mac.ctx_init != NULL, &first);
        j_flag("ctx_update", a->mac.ctx_update != NULL, &first);
        j_flag("ctx_generate", a->mac.ctx_generate != NULL, &first);
        j_flag("ctx_verify", a->mac.ctx_verify != NULL, &first);
        j_flag("ctx_clear", a->mac.ctx_clear != NULL, &first);
        j_flag("ctx_init_ex", a->mac.ctx_init_ex != NULL, &first);
        break;
    case CRYPTO_ALG_KDF:
        j_flag("derive", a->kdf.derive != NULL, &first);
        j_flag("extract", a->kdf.extract != NULL, &first);
        j_flag("expand", a->kdf.expand != NULL, &first);
        break;
    case CRYPTO_ALG_PBKDF:
        j_flag("derive", a->pbkdf.derive != NULL, &first);
        j_flag("encode", a->pbkdf.encode != NULL, &first);
        j_flag("verify_string", a->pbkdf.verify_string != NULL, &first);
        break;
    case CRYPTO_ALG_CIPHER:
        j_flag("block_encrypt", a->cipher.block_encrypt != NULL, &first);
        j_flag("block_decrypt", a->cipher.block_decrypt != NULL, &first);
        j_flag("xor", a->cipher.xor != NULL, &first);
        j_flag("ctx_init", a->cipher.ctx_init != NULL, &first);
        j_flag("ctx_xor", a->cipher.ctx_xor != NULL, &first);
        j_flag("ctx_clear", a->cipher.ctx_clear != NULL, &first);
        break;
    case CRYPTO_ALG_AEAD:
        j_flag("encrypt_detached", a->aead.encrypt_detached != NULL, &first);
        j_flag("decrypt_detached", a->aead.decrypt_detached != NULL, &first);
        j_flag("encrypt_combined", a->aead.encrypt_combined != NULL, &first);
        j_flag("decrypt_combined", a->aead.decrypt_combined != NULL, &first);
        break;
    case CRYPTO_ALG_FAST_HASH:
        j_flag("hash", a->fast_hash.hash != NULL, &first);
        j_flag("hash_seeded", a->fast_hash.hash_seeded != NULL, &first);
        j_flag("ctx_init", a->fast_hash.ctx_init != NULL, &first);
        j_flag("ctx_init_seeded", a->fast_hash.ctx_init_seeded != NULL, &first);
        j_flag("ctx_update", a->fast_hash.ctx_update != NULL, &first);
        j_flag("ctx_finalize", a->fast_hash.ctx_finalize != NULL, &first);
        j_flag("ctx_clear", a->fast_hash.ctx_clear != NULL, &first);
        break;
    case CRYPTO_ALG_CHECKSUM:
        j_flag("checksum", a->checksum.checksum != NULL, &first);
        j_flag("ctx_init", a->checksum.ctx_init != NULL, &first);
        j_flag("ctx_update", a->checksum.ctx_update != NULL, &first);
        j_flag("ctx_finalize", a->checksum.ctx_finalize != NULL, &first);
        j_flag("ctx_clear", a->checksum.ctx_clear != NULL, &first);
        break;
    case CRYPTO_ALG_RNG:
        j_flag("random", a->rng.random != NULL, &first);
        break;
    default:
        break;
    }
    putchar('}');

    j_params(a, &first);
    fputs("}\n", stdout);
}

static int json_dump(const crypto_algorithm *reg, size_t count)
{
    size_t i;

    fputs("{\"schema\":1", stdout);
    printf(",\"abi\":{\"algorithm\":%llu,\"hash_ops\":%llu,\"mac_ops\":%llu,"
           "\"param_desc\":%llu,\"param_value\":%llu}",
           (unsigned long long)sizeof(crypto_algorithm),
           (unsigned long long)sizeof(crypto_hash_ops),
           (unsigned long long)sizeof(crypto_mac_ops),
           (unsigned long long)sizeof(crypto_param_desc),
           (unsigned long long)sizeof(crypto_param_value));
    fputs(",\"origin\":\"crypto_get_algorithms live dump "
          "(tests/foundation/test_capabilities.c --dump-json)\"", stdout);
    printf(",\"count\":%llu,\"entries\":[\n", (unsigned long long)count);
    for (i = 0; i < count; i++) {
        j_entry(&reg[i]);
        if (i + 1 < count) {
            putchar(',');
        }
    }
    fputs("]}\n", stdout);
    return 0;
}

int main(int argc, char **argv)
{
    size_t count = 0, i;
    const crypto_algorithm *reg = crypto_get_algorithms(&count);

    if (argc > 1 && strcmp(argv[1], "--selftest") == 0) {
        quiet_rows = 1; /* mutated tables are a control, not registry evidence */
        return param_selftest();
    }

    if (argc > 1 && strcmp(argv[1], "--dump-json") == 0) {
        if (reg == NULL || count == 0) {
            return 1;
        }
        return json_dump(reg, count);
    }

    if (reg == NULL || count == 0) {
        printf("CAPABILITIES_FAIL registry could not be enumerated\n");
        return 1;
    }
    for (i = 0; i < KEY_CAP; i++)
        key_buf[i] = (uint8_t)(i + 1);
    for (i = 0; i < IN_CAP; i++)
        in_buf[i] = (uint8_t)i;
    for (i = 0; i < PROBE_SUF_CAP; i++)
        suf_buf[i] = 'A'; /* printable: BLAKE3's context string requires it */
    printf("CAPABILITIES_START %lu descriptor(s)\n", (unsigned long)count);
    for (i = 0; i < count; i++) {
        const crypto_algorithm *a = &reg[i];
        const char *n = a->name ? a->name : "(null)";

        printf("REG\t%s\t%s\t%#lx\t%lu\t%lu\n", n, type_name(a->type),
               (unsigned long)alg_caps(a), (unsigned long)a->public_key_size,
               (unsigned long)a->secret_key_size);
        switch (a->type) {
        case CRYPTO_ALG_KEM:
            req(a->kem.keygen != NULL && a->kem.encaps != NULL &&
                a->kem.decaps != NULL, n, "incomplete KEM lifecycle");
            break;
        case CRYPTO_ALG_SIGN:
            req(a->sign.keygen != NULL && a->sign.sign != NULL &&
                a->sign.verify != NULL, n, "incomplete sign lifecycle");
            break;
        case CRYPTO_ALG_HASH:
            check_hash(n, &a->hash);
            break;
        case CRYPTO_ALG_XOF:
            check_xof(n, &a->xof);
            break;
        case CRYPTO_ALG_MAC:
            check_mac(n, &a->mac);
            break;
        case CRYPTO_ALG_KDF:
            check_kdf(n, &a->kdf);
            break;
        case CRYPTO_ALG_PBKDF:
            check_pbkdf(n, &a->pbkdf);
            break;
        case CRYPTO_ALG_CIPHER:
            check_cipher(n, &a->cipher);
            break;
        case CRYPTO_ALG_AEAD:
            check_aead(n, &a->aead);
            break;
        case CRYPTO_ALG_FAST_HASH:
            check_fast_hash(n, &a->fast_hash);
            break;
        case CRYPTO_ALG_CHECKSUM:
            check_checksum(n, &a->checksum);
            break;
        case CRYPTO_ALG_RNG:
            check_rng(n, &a->rng);
            break;
        default:
            req(0, n, "unknown algorithm type");
            break;
        }
        bound_sweep(n, a);
    }
    printf("CAPABILITIES_SUMMARY checks=%d fails=%d notes=%d descriptors=%lu "
           "param_rows=%lu bound_skips=%lu bound_unprobeable=%lu\n",
           checks, fails, notes, (unsigned long)count,
           (unsigned long)bound_rows, (unsigned long)bound_skips,
           (unsigned long)bound_unprobeable);
    if (fails) {
        printf("CAPABILITIES_FAIL\n");
        return 1;
    }
    printf("CAPABILITIES_OK\n");
    return 0;
}
