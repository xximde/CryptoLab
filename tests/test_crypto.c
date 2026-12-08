/* Public-API functional tests: registry lookup, descriptor validation,
 * KEM round-trips with implicit-rejection semantics, signature round-trips,
 * argument/overlap validation, output zeroization on failure.
 *
 * Runs in every build configuration (no test-RNG hooks needed). Which
 * algorithms it exercises is the composition this build was configured with:
 * cmake/CryptoComposition.cmake decides it, crypto_composition.h states it, and
 * nothing here repeats it.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "crypto.h"

#include "crypto_composition.h"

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

/*
 * Registry size: the number of entries the composition selected, read from
 * the generated header that guards the registry itself. Asserted exactly,
 * never as a lower bound, so an entry that appears or disappears without the
 * configuration asking for it fails here.
 */
#define EXPECTED_REGISTRY_COUNT CRYPTO_COMPOSITION_COUNT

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

static uint8_t pk[ML1024_PK], sk[ML1024_SK], ct[ML1024_CT],
    ss1[ML1024_SS], ss2[ML1024_SS], ss3[ML1024_SS];
static uint8_t pk2[ML1024_PK], sk2[ML1024_SK], ct2[ML1024_CT];
static uint8_t dpk[ML87_PK], dsk[ML87_SK], dsig[ML87_SIG], dsig2[ML87_SIG],
    dpk2[ML87_PK], dsk2[ML87_SK], msg[1024];
/* Keep the test binary's stack flat: large buffers must live in .bss. */
static uint8_t sn_pk[SN_PK], sn_sk[SN_SK], sn_ct[SN_CT],
    sn_ss1[SN_SS], sn_ss2[SN_SS], sn_ss3[SN_SS], sn_ct2[SN_CT];
/* Adjacency-test arenas: buffers that touch but do not overlap must be
 * accepted (spans_overlap boundary behavior). */
static uint8_t ml_adj[ML1024_PK + ML1024_CT + ML1024_SS];
static uint8_t ml_adj_ks[ML1024_PK + ML1024_SK];
static uint8_t sn_adj[SN_PK + SN_CT + SN_SS];
static uint8_t sn_adj_ks[SN_PK + SN_SK];
/* SLH-DSA signature buffers are large; .bss keeps them off the test stack. */
static uint8_t slh_pk[SLH_PK], slh_sk[SLH_SK], slh_pk2[SLH_PK], slh_sk2[SLH_SK];
static uint8_t slh_sig[SLH_SIG], slh_sig2[SLH_SIG];
static uint8_t slh_adj[SLH_SIG + 1024];
static uint8_t slh_adj_ks[SLH_PK + SLH_SK];

/* Capability bits are the contract for which members a caller may use
 * (include/crypto.h: the library never calls a NULL member, the caller tests
 * the bit). A descriptor that declares an operation it does not carry, or
 * carries one it does not declare, is a registry bug, so both directions are
 * checked here rather than left to the wrappers. Returns NULL when the entry
 * is consistent, otherwise a short reason. */
static char cap_why[192];

static const char *cap_bit(uint32_t caps, uint32_t bit, int present,
                           const char *what) {
    if (((caps & bit) != 0u) == (present != 0)) return NULL;
    snprintf(cap_why, sizeof cap_why, "%s: capability %s, operation %s", what,
             (caps & bit) != 0u ? "declared" : "undeclared",
             present != 0 ? "present" : "absent");
    return cap_why;
}

/* Testing a member against NULL is the only portable way to ask whether an
 * operation is carried; converting the pointer to void * is not C17. */
#define CB(bit, op) cap_bit(caps, (bit), (op) != NULL, #bit " / " #op)

static const char *capability_consistency(const crypto_algorithm *a) {
    uint32_t caps;
    const char *why;

    switch (a->type) {
    case CRYPTO_ALG_HASH:
        caps = a->hash.capabilities;
        if ((why = CB(CRYPTO_CAP_ONESHOT, a->hash.hash)) != NULL) return why;
        if ((caps & CRYPTO_CAP_STREAMING) != 0u) {
            if (a->hash.ctx_init == NULL || a->hash.ctx_update == NULL ||
                a->hash.ctx_finalize == NULL || a->hash.context_size == 0u)
                return "hash streaming incomplete";
        } else if (a->hash.ctx_init != NULL || a->hash.ctx_update != NULL ||
                   a->hash.ctx_finalize != NULL) {
            return "hash streaming ops without capability";
        }
        /* The header documents BLAKE2 as the variable-length family: an open
         * output window and the bit must say the same thing. */
        if ((a->hash.min_output_size < a->hash.max_output_size) !=
            ((caps & CRYPTO_CAP_VARIABLE) != 0u))
            return "hash variable flag and output window disagree";
        return CB(CRYPTO_CAP_RESET, a->hash.ctx_reset);
    case CRYPTO_ALG_XOF:
        caps = a->xof.capabilities;
        if ((why = CB(CRYPTO_CAP_ONESHOT, a->xof.xof)) != NULL) return why;
        if ((caps & CRYPTO_CAP_STREAMING) != 0u) {
            if ((a->xof.ctx_init == NULL && a->xof.ctx_init_params == NULL) ||
                a->xof.absorb == NULL || a->xof.squeeze == NULL ||
                a->xof.context_size == 0u)
                return "xof streaming incomplete";
        } else if (a->xof.absorb != NULL || a->xof.squeeze != NULL) {
            return "xof streaming ops without capability";
        }
        if ((why = CB(CRYPTO_CAP_RESET, a->xof.ctx_reset)) != NULL) return why;
        return CB(CRYPTO_CAP_CUSTOM, a->xof.ctx_init_params);
    case CRYPTO_ALG_MAC:
        caps = a->mac.capabilities;
        if ((why = CB(CRYPTO_CAP_ONESHOT, a->mac.generate)) != NULL) return why;
        if ((a->mac.generate != NULL) != (a->mac.verify != NULL))
            return "mac generate/verify disagree";
        if ((caps & CRYPTO_CAP_STREAMING) != 0u) {
            if (a->mac.ctx_init == NULL || a->mac.ctx_update == NULL ||
                a->mac.ctx_generate == NULL || a->mac.context_size == 0u)
                return "mac streaming incomplete";
        } else if (a->mac.ctx_init != NULL || a->mac.ctx_update != NULL ||
                   a->mac.ctx_generate != NULL) {
            return "mac streaming ops without capability";
        }
        if ((a->mac.generate_ext != NULL) != (a->mac.verify_ext != NULL))
            return "mac ext pair disagrees";
        /* crypto_mac_ops carries no ctx_reset member: the bit is always a lie. */
        if ((caps & CRYPTO_CAP_RESET) != 0u)
            return "mac advertises reset without a reset op";
        if ((a->mac.min_tag_size < a->mac.max_tag_size) !=
            ((caps & CRYPTO_CAP_VARIABLE) != 0u))
            return "mac variable flag and tag window disagree";
        return CB(CRYPTO_CAP_CUSTOM, a->mac.generate_ext);
    case CRYPTO_ALG_KDF:
        caps = a->kdf.capabilities;
        if ((why = CB(CRYPTO_CAP_ONESHOT, a->kdf.derive)) != NULL) return why;
        if ((a->kdf.extract != NULL) != (a->kdf.expand != NULL))
            return "kdf extract/expand pair disagrees";
        if (a->kdf.extract != NULL && (caps & CRYPTO_CAP_ONESHOT) == 0u)
            return "kdf staged ops without capability";
        return NULL;
    case CRYPTO_ALG_PBKDF:
        caps = a->pbkdf.capabilities;
        if ((why = CB(CRYPTO_CAP_ONESHOT, a->pbkdf.derive)) != NULL) return why;
        if ((a->pbkdf.encode != NULL) != (a->pbkdf.verify_string != NULL))
            return "pbkdf phc pair disagrees";
        return CB(CRYPTO_CAP_PHC, a->pbkdf.encode);
    case CRYPTO_ALG_CIPHER:
        caps = a->cipher.capabilities;
        if ((a->cipher.block_encrypt != NULL) !=
            (a->cipher.block_decrypt != NULL))
            return "cipher block pair disagrees";
        if ((a->cipher.block_encrypt != NULL) != (a->cipher.block_size != 0u))
            return "cipher block ops and block_size disagree";
        if ((why = cap_bit(caps, CRYPTO_CAP_ONESHOT,
                           a->cipher.block_encrypt != NULL ||
                           a->cipher.xor != NULL,
                           "CRYPTO_CAP_ONESHOT / a->cipher.block_encrypt "
                           "or a->cipher.xor")) != NULL)
            return why;
        if ((caps & CRYPTO_CAP_STREAMING) != 0u) {
            if (a->cipher.ctx_init == NULL || a->cipher.ctx_xor == NULL ||
                a->cipher.context_size == 0u)
                return "cipher streaming incomplete";
        } else if (a->cipher.ctx_init != NULL || a->cipher.ctx_xor != NULL) {
            return "cipher streaming ops without capability";
        }
        return NULL;
    case CRYPTO_ALG_AEAD:
        caps = a->aead.capabilities;
        if ((a->aead.encrypt_detached != NULL) !=
            (a->aead.decrypt_detached != NULL))
            return "aead detached pair disagrees";
        if ((a->aead.encrypt_combined != NULL) !=
            (a->aead.decrypt_combined != NULL))
            return "aead combined pair disagrees";
        if ((why = CB(CRYPTO_CAP_DETACHED, a->aead.encrypt_detached)) != NULL) return why;
        return CB(CRYPTO_CAP_COMBINED, a->aead.encrypt_combined);
    case CRYPTO_ALG_FAST_HASH:
        caps = a->fast_hash.capabilities;
        if ((why = CB(CRYPTO_CAP_ONESHOT, a->fast_hash.hash)) != NULL) return why;
        if ((why = CB(CRYPTO_CAP_SEEDED, a->fast_hash.hash_seeded)) != NULL) return why;
        if ((caps & CRYPTO_CAP_STREAMING) != 0u) {
            if (a->fast_hash.ctx_init == NULL ||
                a->fast_hash.ctx_update == NULL ||
                a->fast_hash.ctx_finalize == NULL ||
                a->fast_hash.context_size == 0u)
                return "fast-hash streaming incomplete";
        } else if (a->fast_hash.ctx_init != NULL ||
                   a->fast_hash.ctx_update != NULL ||
                   a->fast_hash.ctx_finalize != NULL) {
            return "fast-hash streaming ops without capability";
        }
        return NULL;
    case CRYPTO_ALG_CHECKSUM:
        caps = a->checksum.capabilities;
        if ((why = CB(CRYPTO_CAP_ONESHOT, a->checksum.checksum)) != NULL) return why;
        if ((caps & CRYPTO_CAP_STREAMING) != 0u) {
            if (a->checksum.ctx_init == NULL ||
                a->checksum.ctx_update == NULL ||
                a->checksum.ctx_finalize == NULL ||
                a->checksum.context_size == 0u)
                return "checksum streaming incomplete";
        } else if (a->checksum.ctx_init != NULL ||
                   a->checksum.ctx_update != NULL ||
                   a->checksum.ctx_finalize != NULL) {
            return "checksum streaming ops without capability";
        }
        return NULL;
    case CRYPTO_ALG_RNG:
        if (a->rng.random == NULL) return "rng has no random";
        if (a->rng.max_request_size == 0u) return "rng max_request_size unset";
        return NULL;
    default:
        return NULL; /* KEM and SIGN are covered by the checks above */
    }
}

/*
 * Parameter tables are the numeric half of the contract, so their internal
 * consistency is checked here rather than left to the Python gate: a row must
 * describe a real set, its stage must match an initialisation channel that
 * exists, and a DEPENDS row must point at another row of the same table. The
 * windows additionally have to agree with the descriptor fields they mirror,
 * because a table that contradicts its own descriptor is worse than no table.
 * Returns NULL when the entry is coherent, otherwise a short reason.
 */
static char pt_why[192];

#define PT_FAIL(...) (snprintf(pt_why, sizeof pt_why, __VA_ARGS__), pt_why)

static uint32_t entry_caps(const crypto_algorithm *a) {
    switch (a->type) {
    case CRYPTO_ALG_HASH: return a->hash.capabilities;
    case CRYPTO_ALG_XOF: return a->xof.capabilities;
    case CRYPTO_ALG_MAC: return a->mac.capabilities;
    case CRYPTO_ALG_KDF: return a->kdf.capabilities;
    case CRYPTO_ALG_PBKDF: return a->pbkdf.capabilities;
    case CRYPTO_ALG_CIPHER: return a->cipher.capabilities;
    case CRYPTO_ALG_AEAD: return a->aead.capabilities;
    case CRYPTO_ALG_FAST_HASH: return a->fast_hash.capabilities;
    case CRYPTO_ALG_CHECKSUM: return a->checksum.capabilities;
    case CRYPTO_ALG_RNG: return a->rng.capabilities;
    default: return 0u; /* KEM and SIGN carry no capability word */
    }
}

/* Only the hash and mac families have a parameterised initialisation. */
static int entry_has_init_ex(const crypto_algorithm *a) {
    switch (a->type) {
    case CRYPTO_ALG_HASH: return a->hash.ctx_init_ex != NULL;
    case CRYPTO_ALG_MAC: return a->mac.ctx_init_ex != NULL;
    default: return 0;
    }
}

static const crypto_param_desc *pt_row(const crypto_algorithm *a, uint16_t id,
                                       uint8_t stage) {
    size_t i;
    for (i = 0; i < a->param_count; i++)
        if (a->param_table[i].id == id && a->param_table[i].stage == stage)
            return &a->param_table[i];
    return NULL;
}

static const char *pt_shape_ok(const crypto_algorithm *a, size_t i) {
    const crypto_param_desc *r = &a->param_table[i];
    size_t k;

    if (r->id > CRYPTO_PARAM_HASHLEN)
        return PT_FAIL("row %zu: id %u outside the dictionary", i, r->id);
    if (r->shape > CRYPTO_PARAM_SHAPE_DEPENDS)
        return PT_FAIL("row %zu: shape %u unknown", i, r->shape);
    if (r->stage > CRYPTO_PARAM_STAGE_AT_INIT)
        return PT_FAIL("row %zu: stage %u unknown", i, r->stage);
    if ((r->rule == CRYPTO_PARAM_RULE_NONE) ==
        (r->shape == CRYPTO_PARAM_SHAPE_DEPENDS))
        return PT_FAIL("row %zu: rule and shape disagree", i);
    if (r->shape != CRYPTO_PARAM_SHAPE_SET && r->set != NULL)
        return PT_FAIL("row %zu: a set pointer on a non-SET shape", i);
    if (r->shape != CRYPTO_PARAM_SHAPE_SET && r->set_len != 0u)
        return PT_FAIL("row %zu: set_len on a non-SET shape", i);
    if (r->shape != CRYPTO_PARAM_SHAPE_STEP &&
        r->shape != CRYPTO_PARAM_SHAPE_DEPENDS && r->step != 0u)
        return PT_FAIL("row %zu: a step on a shape that has none", i);
    if (r->max < r->min)
        return PT_FAIL("row %zu: max below min", i);
    switch (r->shape) {
    case CRYPTO_PARAM_SHAPE_FIXED:
        if (r->max != r->min)
            return PT_FAIL("row %zu: FIXED with an open window", i);
        break;
    case CRYPTO_PARAM_SHAPE_SET:
        if (r->set == NULL || r->set_len == 0u || r->set_len > 16u)
            return PT_FAIL("row %zu: SET needs 1..16 values", i);
        if (r->set[0] != r->min || r->set[r->set_len - 1u] != r->max)
            return PT_FAIL("row %zu: SET bounds are not its endpoints", i);
        for (k = 1u; k < r->set_len; k++)
            if (r->set[k] <= r->set[k - 1u])
                return PT_FAIL("row %zu: SET not strictly ascending", i);
        break;
    case CRYPTO_PARAM_SHAPE_STEP:
        if (r->step == 0u)
            return PT_FAIL("row %zu: STEP without a stride", i);
        break;
    case CRYPTO_PARAM_SHAPE_DEPENDS:
        if (r->rule != CRYPTO_PARAM_RULE_DEP_EQUAL &&
            r->rule != CRYPTO_PARAM_RULE_DEP_MIN_MULT)
            return PT_FAIL("row %zu: DEPENDS with an unknown rule", i);
        if (r->rule == CRYPTO_PARAM_RULE_DEP_MIN_MULT && r->step == 0u)
            return PT_FAIL("row %zu: DEP_MIN_MULT without a factor", i);
        if (r->other_id == r->id || pt_row(a, r->other_id, r->stage) == NULL)
            return PT_FAIL("row %zu: DEPENDS source is not a row here", i);
        break;
    default:
        break;
    }
    /* modes 0 marks the descriptive source of a rule; no other row may claim
     * to be no argument at all, and no call argument may name an operation
     * this entry does not carry. */
    if (r->modes == 0u) {
        if (r->id != CRYPTO_PARAM_HASHLEN)
            return PT_FAIL("row %zu: no mode but not the HASHLEN source", i);
    } else {
        if ((r->modes & ~(CRYPTO_MODE_ONE_SHOT | CRYPTO_MODE_STREAMING)) != 0u)
            return PT_FAIL("row %zu: unknown mode bit", i);
        if (r->id == CRYPTO_PARAM_HASHLEN)
            return PT_FAIL("row %zu: HASHLEN is not a call argument", i);
        if ((r->modes & CRYPTO_MODE_ONE_SHOT) != 0u &&
            (entry_caps(a) & CRYPTO_CAP_ONESHOT) == 0u)
            return PT_FAIL("row %zu: one-shot mode without that capability", i);
        if ((r->modes & CRYPTO_MODE_STREAMING) != 0u &&
            (entry_caps(a) & CRYPTO_CAP_STREAMING) == 0u)
            return PT_FAIL("row %zu: streaming mode without that capability", i);
    }
    if (r->stage == CRYPTO_PARAM_STAGE_AT_INIT) {
        if (!entry_has_init_ex(a))
            return PT_FAIL("row %zu: AT_INIT without ctx_init_ex", i);
        if ((r->modes & CRYPTO_MODE_ONE_SHOT) != 0u)
            return PT_FAIL("row %zu: AT_INIT taken by a one-shot call", i);
    }
    if (r->id == CRYPTO_PARAM_SEED &&
        (a->type != CRYPTO_ALG_FAST_HASH ||
         (entry_caps(a) & CRYPTO_CAP_SEEDED) == 0u))
        return PT_FAIL("row %zu: a seed outside a seeded fast hash", i);
    return NULL;
}

static const char *param_table_consistency(const crypto_algorithm *a) {
    const crypto_param_desc *op, *in;
    size_t i;

    if (a->param_table == NULL) return "parameter table absent";
    if (entry_has_init_ex(a) &&
        pt_row(a, CRYPTO_PARAM_OUTPUT_SIZE, CRYPTO_PARAM_STAGE_AT_INIT) == NULL)
        return "ctx_init_ex offered without an AT_INIT parameter";
    for (i = 0; i < a->param_count; i++) {
        const char *why = pt_shape_ok(a, i);
        if (why != NULL) return why;
    }
    /* Two rows for one id (the BLAKE2 answer to OQ-10) must describe the same
     * values at both stages, or the initialisation window lies. */
    for (i = 0; i < a->param_count; i++) {
        if (a->param_table[i].stage != CRYPTO_PARAM_STAGE_AT_INIT) continue;
        op = pt_row(a, a->param_table[i].id, CRYPTO_PARAM_STAGE_AT_OPERATION);
        in = &a->param_table[i];
        if (op == NULL) return PT_FAIL("id %u initialisable but never an argument", in->id);
        if (op->shape != in->shape || op->min != in->min || op->max != in->max)
            return PT_FAIL("id %u: init window differs from the call window",
                           in->id);
    }
    /* The table mirrors descriptor fields: a row that contradicts the field is
     * a registry bug, not a documentation slip. */
    op = pt_row(a, CRYPTO_PARAM_OUTPUT_SIZE, CRYPTO_PARAM_STAGE_AT_OPERATION);
    if (op != NULL) {
        size_t lo = op->min, hi = op->max;
        switch (a->type) {
        case CRYPTO_ALG_HASH:
            if (lo != a->hash.min_output_size || hi != a->hash.max_output_size)
                return "OUTPUT_SIZE row and hash output window disagree";
            break;
        case CRYPTO_ALG_MAC:
            if (lo != a->mac.min_tag_size || hi != a->mac.max_tag_size)
                return "OUTPUT_SIZE row and mac tag window disagree";
            break;
        case CRYPTO_ALG_AEAD:
            if (lo != a->aead.min_tag_size || hi != a->aead.max_tag_size)
                return "OUTPUT_SIZE row and aead tag window disagree";
            break;
        case CRYPTO_ALG_KDF:
            if (hi != a->kdf.max_output_size)
                return "OUTPUT_SIZE row and kdf ceiling disagree";
            break;
        case CRYPTO_ALG_PBKDF:
            if (lo != a->pbkdf.min_output_size ||
                hi != a->pbkdf.max_output_size)
                return "OUTPUT_SIZE row and pbkdf output window disagree";
            break;
        case CRYPTO_ALG_FAST_HASH:
            if (lo != a->fast_hash.output_size ||
                hi != a->fast_hash.output_size)
                return "OUTPUT_SIZE row and fast-hash output size disagree";
            break;
        default:
            break;
        }
    }
    op = pt_row(a, CRYPTO_PARAM_KEY_SIZE, CRYPTO_PARAM_STAGE_AT_OPERATION);
    if (op != NULL) {
        switch (a->type) {
        case CRYPTO_ALG_MAC:
            if (op->min != a->mac.min_key_size || op->max != a->mac.max_key_size)
                return "KEY_SIZE row and mac key window disagree";
            break;
        case CRYPTO_ALG_AEAD:
            if (op->min != a->aead.key_size || op->max != a->aead.key_size)
                return "KEY_SIZE row and aead key size disagree";
            break;
        case CRYPTO_ALG_CIPHER:
            if (op->min != a->cipher.key_size ||
                op->max != a->cipher.key_size)
                return "KEY_SIZE row and cipher key size disagree";
            break;
        default:
            break;
        }
    }
    op = pt_row(a, CRYPTO_PARAM_NONCE_SIZE, CRYPTO_PARAM_STAGE_AT_OPERATION);
    if (op != NULL) {
        if (a->type == CRYPTO_ALG_AEAD &&
            (op->min != a->aead.nonce_size || op->max != a->aead.nonce_size))
            return "NONCE_SIZE row and aead nonce size disagree";
        if (a->type == CRYPTO_ALG_CIPHER &&
            (op->min != a->cipher.nonce_size || op->max != a->cipher.nonce_size))
            return "NONCE_SIZE row and cipher nonce size disagree";
        if (a->type == CRYPTO_ALG_MAC &&
            (op->min != a->mac.nonce_size || op->max != a->mac.nonce_size))
            return "NONCE_SIZE row and mac nonce size disagree";
    }
    if (a->type == CRYPTO_ALG_KDF) {
        op = pt_row(a, CRYPTO_PARAM_SECRET_SIZE, CRYPTO_PARAM_STAGE_AT_OPERATION);
        if (op != NULL && (op->min != a->kdf.min_secret_size ||
                           op->max != a->kdf.max_secret_size))
            return "SECRET_SIZE row and kdf secret window disagree";
    }
    if (a->type == CRYPTO_ALG_PBKDF) {
        const struct {
            uint16_t id; size_t min, max;
        } win[] = {
            { CRYPTO_PARAM_SALT_SIZE, a->pbkdf.min_salt_size,
              a->pbkdf.max_salt_size },
            { CRYPTO_PARAM_PASSWORD_SIZE, a->pbkdf.min_password_size,
              a->pbkdf.max_password_size },
            { CRYPTO_PARAM_MEMORY_KIB, a->pbkdf.min_memory_kib,
              a->pbkdf.max_memory_kib },
            { CRYPTO_PARAM_ITERATIONS, a->pbkdf.min_iterations,
              a->pbkdf.max_iterations },
            { CRYPTO_PARAM_LANES, a->pbkdf.min_lanes, a->pbkdf.max_lanes },
        };
        for (i = 0u; i < sizeof win / sizeof win[0]; i++) {
            op = pt_row(a, win[i].id, CRYPTO_PARAM_STAGE_AT_OPERATION);
            if (op == NULL) return PT_FAIL("pbkdf window for id %u absent",
                                           win[i].id);
            if (op->min != win[i].min || op->max != win[i].max)
                return PT_FAIL("id %u row and pbkdf window disagree", win[i].id);
        }
    }
    if (a->type == CRYPTO_ALG_RNG) {
        op = pt_row(a, CRYPTO_PARAM_MAX_REQUEST, CRYPTO_PARAM_STAGE_AT_OPERATION);
        if (op == NULL) return "rng has no MAX_REQUEST row";
        if (op->max != a->rng.max_request_size)
            return "MAX_REQUEST row and rng ceiling disagree";
    }
    return NULL;
}

static void registry_tests(void) {
    const crypto_algorithm *algs = NULL, *a;
    const char *why;
    size_t count = 0, i;

    algs = crypto_get_algorithms(&count);
    CHECK(algs != NULL, "get_algorithms non-NULL");
    CHECK(count == EXPECTED_REGISTRY_COUNT, "registry count as configured");
    CHECK(crypto_get_algorithms(NULL) != NULL, "get_algorithms NULL count");

#if CRYPTO_ENABLE_ALG_KEM_ML1024
    CHECK(crypto_get_alg("kem_ml1024") != NULL, "lookup kem_ml1024");
#endif
#if CRYPTO_ENABLE_ALG_SIGN_ML87
    CHECK(crypto_get_alg("sign_ml87") != NULL, "lookup sign_ml87");
#endif
#if CRYPTO_ENABLE_ALG_KEM_SNTRUP1277
    CHECK(crypto_get_alg("kem_sntrup1277") != NULL, "lookup kem_sntrup1277");
#endif
#if CRYPTO_ENABLE_ALG_SLH_DSA_SHA2_256F
    CHECK(crypto_get_alg("slh-dsa-sha2-256f") != NULL, "lookup slh-dsa-sha2-256f");
#endif
    CHECK(crypto_get_alg("kem_ml768") == NULL, "unknown algorithm");
    CHECK(crypto_get_alg("") == NULL, "empty name");
    CHECK(crypto_get_alg(NULL) == NULL, "NULL name");
#if CRYPTO_ENABLE_ALG_SYSTEM_RNG
    CHECK(crypto_get_alg("system-rng") != NULL, "lookup system-rng");
#endif

    for (i = 0; i < count; i++) {
        a = &algs[i];
        CHECK(a->name != NULL && a->name[0] != '\0', "registry name non-empty");
        CHECK(a->type <= CRYPTO_ALG_RNG, "registry type valid");
        if (a->type == CRYPTO_ALG_KEM || a->type == CRYPTO_ALG_SIGN) {
            CHECK(a->public_key_size > 0 && a->secret_key_size > 0,
                  "registry pq key sizes nonzero");
        } else {
            CHECK(a->public_key_size == 0 && a->secret_key_size == 0,
                  "registry foundation key sizes unused");
        }
        if (a->type == CRYPTO_ALG_KEM) {
            CHECK(a->kem.ciphertext_size > 0 && a->kem.shared_secret_size > 0 &&
                  a->kem.keygen && a->kem.encaps && a->kem.decaps,
                  "registry kem descriptor complete");
        } else if (a->type == CRYPTO_ALG_SIGN) {
            CHECK(a->sign.signature_size > 0 &&
                  a->sign.keygen && a->sign.sign && a->sign.verify,
                  "registry sign descriptor complete");
        } else if (a->type == CRYPTO_ALG_RNG) {
            CHECK(a->rng.max_request_size > 0 && a->rng.random != NULL,
                  "registry rng descriptor complete");
        }
        CHECK(crypto_get_alg(a->name) == a, "registry entry self-consistent");
        why = capability_consistency(a);
        CHECK(why == NULL, "registry capabilities match carried ops");
        if (why != NULL) printf("       %s: %s\n", a->name, why);
        why = param_table_consistency(a);
        CHECK(why == NULL, "registry parameter tables coherent");
        if (why != NULL) printf("       %s: %s\n", a->name, why);
    }
}

static void mlkem_tests(void) {
    const crypto_algorithm *a = crypto_get_alg("kem_ml1024");
    const crypto_kem_ops *k;
    int rc, t;

    /* Presence is the configuration's statement, not an assumption:
     * an absent entry is only correct when this build asked for it. */
    CHECK((a != NULL) == (CRYPTO_ENABLE_ALG_KEM_ML1024 != 0), "ml1024 as configured");
    if (a == NULL) return;
    k = &a->kem;
    CHECK(a->public_key_size == ML1024_PK, "ml1024 pk size");
    CHECK(a->secret_key_size == ML1024_SK, "ml1024 sk size");
    CHECK(k->ciphertext_size == ML1024_CT, "ml1024 ct size");
    CHECK(k->shared_secret_size == ML1024_SS, "ml1024 ss size");

    rc = k->keygen(pk, sk);
    CHECK(rc == CRYPTO_OK, "ml1024 keygen");
    rc = k->keygen(pk2, sk2);
    CHECK(rc == CRYPTO_OK, "ml1024 keygen second");
    CHECK(memcmp(pk, pk2, ML1024_PK) != 0, "ml1024 keygen independent");

    rc = k->encaps(ct, ss1, pk);
    CHECK(rc == CRYPTO_OK, "ml1024 encaps");
    rc = k->decaps(ss2, ct, sk);
    CHECK(rc == CRYPTO_OK, "ml1024 decaps");
    CHECK(memcmp(ss1, ss2, ML1024_SS) == 0, "ml1024 round-trip");
    rc = k->decaps(ss3, ct, sk);
    CHECK(rc == CRYPTO_OK, "ml1024 decaps repeat");
    CHECK(memcmp(ss1, ss3, ML1024_SS) == 0, "ml1024 decaps deterministic");

    ct[0] ^= 1;
    rc = k->decaps(ss2, ct, sk);
    CHECK(rc == CRYPTO_OK, "ml1024 tampered decaps: no validity oracle");
    CHECK(memcmp(ss1, ss2, ML1024_SS) != 0, "ml1024 tampered ss differs");
    rc = k->decaps(ss3, ct, sk);
    CHECK(rc == CRYPTO_OK, "ml1024 tampered decaps repeat");
    CHECK(memcmp(ss2, ss3, ML1024_SS) == 0,
          "ml1024 implicit rejection deterministic");
    ct[0] ^= 1;

    /* Arbitrarily corrupted ciphertexts: always CRYPTO_OK, never a verify
     * failure; rejected secrets are pseudorandom. */
    for (t = 0; t < 8; t++) {
        memset(ct2, (int)(0xA0 + t), sizeof ct2);
        rc = k->decaps(ss2, ct2, sk);
        CHECK(rc == CRYPTO_OK, "ml1024 random ct decaps OK");
        CHECK(memcmp(ss1, ss2, ML1024_SS) != 0, "ml1024 random ct ss differs");
    }

    /* Malformed public key (coefficient encodings out of range): kernel
     * rejects it; encaps must fail without leaving key material behind. */
    memcpy(pk2, pk, ML1024_PK);
    memset(pk2, 0xFF, 16);
    memset(ss1, 0x77, ML1024_SS);
    memset(ct2, 0x77, ML1024_CT);
    rc = k->encaps(ct2, ss1, pk2);
    CHECK(rc == CRYPTO_ERR_INTERNAL, "ml1024 malformed pk rejected");
    {
        int i;
        int zeroed = 1;
        for (i = 0; i < ML1024_CT; i++)
            if (ct2[i]) { zeroed = 0; break; }
        for (i = 0; i < ML1024_SS; i++)
            if (ss1[i]) { zeroed = 0; break; }
        CHECK(zeroed, "ml1024 failed encaps zeroizes outputs");
    }

    CHECK(k->keygen(NULL, sk) == CRYPTO_ERR_INVALID_ARG, "ml1024 keygen NULL pk");
    CHECK(k->keygen(pk, NULL) == CRYPTO_ERR_INVALID_ARG, "ml1024 keygen NULL sk");
    CHECK(k->encaps(NULL, ss1, pk) == CRYPTO_ERR_INVALID_ARG, "ml1024 encaps NULL ct");
    CHECK(k->encaps(ct, NULL, pk) == CRYPTO_ERR_INVALID_ARG, "ml1024 encaps NULL ss");
    CHECK(k->encaps(ct, ss1, NULL) == CRYPTO_ERR_INVALID_ARG, "ml1024 encaps NULL pk");
    CHECK(k->decaps(NULL, ct, sk) == CRYPTO_ERR_INVALID_ARG, "ml1024 decaps NULL ss");
    CHECK(k->decaps(ss1, NULL, sk) == CRYPTO_ERR_INVALID_ARG, "ml1024 decaps NULL ct");
    CHECK(k->decaps(ss1, ct, NULL) == CRYPTO_ERR_INVALID_ARG, "ml1024 decaps NULL sk");

    CHECK(k->keygen(pk, pk) == CRYPTO_ERR_INVALID_ARG, "ml1024 keygen overlap");
    CHECK(k->encaps(ct, ct, pk) == CRYPTO_ERR_INVALID_ARG, "ml1024 encaps ct/ss overlap");
    CHECK(k->encaps(ct, ct + 4, pk) == CRYPTO_ERR_INVALID_ARG,
          "ml1024 encaps partial overlap");
    CHECK(k->decaps(ss1, ss1, sk) == CRYPTO_ERR_INVALID_ARG,
          "ml1024 decaps ss/ct overlap");
    /* crypto.h: encaps ct/ss must not overlap pk either; decaps ss must not
     * overlap sk. */
    CHECK(k->encaps(ct, ss1, ct) == CRYPTO_ERR_INVALID_ARG,
          "ml1024 encaps pk overlaps ct");
    CHECK(k->encaps(ct, ss1, (const uint8_t *)ss1) == CRYPTO_ERR_INVALID_ARG,
          "ml1024 encaps pk overlaps ss");
    CHECK(k->decaps(ss1, ct, ss1) == CRYPTO_ERR_INVALID_ARG,
          "ml1024 decaps sk overlaps ss");
    /* Adjacent, non-overlapping buffers are legal (boundary of the span
     * check; the operations run for real on the adjacent layout). */
    CHECK(k->keygen(ml_adj_ks, ml_adj_ks + ML1024_PK) == CRYPTO_OK,
          "ml1024 keygen adjacent pk/sk");
    CHECK(k->encaps(ml_adj + ML1024_PK, ml_adj + ML1024_PK + ML1024_CT,
                    ml_adj_ks) == CRYPTO_OK,
          "ml1024 encaps adjacent ct/ss vs pk");
    CHECK(k->decaps(ml_adj + ML1024_PK + ML1024_CT, ml_adj + ML1024_PK,
                    ml_adj_ks + ML1024_PK) == CRYPTO_OK,
          "ml1024 decaps adjacent ss vs ct");
    CHECK(k->decaps(ss1, ct, sk) == CRYPTO_OK, "ml1024 works after arg rejects");
}

static void mldsa_tests(void) {
    const crypto_algorithm *a = crypto_get_alg("sign_ml87");
    const crypto_sign_ops *s;
    static const size_t lens[] = {0, 1, 2, 7, 64, 255, 1000, 1024};
    int rc, i, j, t;

    /* Presence is the configuration's statement, not an assumption:
     * an absent entry is only correct when this build asked for it. */
    CHECK((a != NULL) == (CRYPTO_ENABLE_ALG_SIGN_ML87 != 0), "ml87 as configured");
    if (a == NULL) return;
    s = &a->sign;
    CHECK(a->public_key_size == ML87_PK, "ml87 pk size");
    CHECK(a->secret_key_size == ML87_SK, "ml87 sk size");
    CHECK(s->signature_size == ML87_SIG, "ml87 sig size");

    rc = s->keygen(dpk, dsk);
    CHECK(rc == CRYPTO_OK, "ml87 keygen");
    rc = s->keygen(dpk2, dsk2);
    CHECK(rc == CRYPTO_OK, "ml87 keygen second");
    CHECK(memcmp(dpk, dpk2, ML87_PK) != 0, "ml87 keygen independent");

    /* Empty message: msg == NULL with msglen == 0 is the documented form. */
    rc = s->sign(dsig, NULL, 0, dsk);
    CHECK(rc == CRYPTO_OK, "ml87 sign empty msg NULL");
    rc = s->verify(dsig, NULL, 0, dpk);
    CHECK(rc == CRYPTO_OK, "ml87 verify empty msg NULL");
    rc = s->sign(dsig2, msg, 0, dsk);
    CHECK(rc == CRYPTO_OK, "ml87 sign empty msg pointer");
    rc = s->verify(dsig2, msg, 0, dpk);
    CHECK(rc == CRYPTO_OK, "ml87 verify empty msg pointer");
    /* Cross-verify each signature with the other message form: signatures
     * are randomized, so byte equality is not expected here. */
    CHECK(s->verify(dsig, msg, 0, dpk) == CRYPTO_OK,
          "ml87 cross-verify NULL-form sig with pointer form");
    CHECK(s->verify(dsig2, NULL, 0, dpk) == CRYPTO_OK,
          "ml87 cross-verify pointer-form sig with NULL form");

    /* Non-empty message round-trip and tampering. */
    memset(msg, 0x5A, 100);
    rc = s->sign(dsig, msg, 100, dsk);
    CHECK(rc == CRYPTO_OK, "ml87 sign");
    rc = s->verify(dsig, msg, 100, dpk);
    CHECK(rc == CRYPTO_OK, "ml87 verify");
    dsig[0] ^= 1;
    CHECK(s->verify(dsig, msg, 100, dpk) == CRYPTO_ERR_VERIFY,
          "ml87 corrupted sig rejected");
    dsig[0] ^= 1;
    dsig[ML87_SIG - 1] ^= 0x80;
    CHECK(s->verify(dsig, msg, 100, dpk) == CRYPTO_ERR_VERIFY,
          "ml87 corrupted sig tail rejected");
    dsig[ML87_SIG - 1] ^= 0x80;
    CHECK(s->verify(dsig, msg, 101, dpk) == CRYPTO_ERR_VERIFY,
          "ml87 wrong msg length rejected");
    msg[0] ^= 1;
    CHECK(s->verify(dsig, msg, 100, dpk) == CRYPTO_ERR_VERIFY,
          "ml87 corrupted msg rejected");
    msg[0] ^= 1;
    CHECK(s->verify(dsig, msg, 100, dpk2) == CRYPTO_ERR_VERIFY,
          "ml87 wrong pk rejected");

    /* All-zero signature: deterministic verification failure. */
    memset(dsig2, 0, ML87_SIG);
    CHECK(s->verify(dsig2, msg, 100, dpk) == CRYPTO_ERR_VERIFY,
          "ml87 zero sig rejected");

    /* NULL / overlap argument validation. */
    CHECK(s->sign(NULL, msg, 100, dsk) == CRYPTO_ERR_INVALID_ARG, "ml87 sign NULL sig");
    CHECK(s->sign(dsig, NULL, 100, dsk) == CRYPTO_ERR_INVALID_ARG, "ml87 sign NULL msg");
    CHECK(s->sign(dsig, msg, 100, NULL) == CRYPTO_ERR_INVALID_ARG, "ml87 sign NULL sk");
    CHECK(s->verify(NULL, msg, 100, dpk) == CRYPTO_ERR_INVALID_ARG, "ml87 verify NULL sig");
    CHECK(s->verify(dsig, NULL, 100, dpk) == CRYPTO_ERR_INVALID_ARG, "ml87 verify NULL msg");
    CHECK(s->verify(dsig, msg, 100, NULL) == CRYPTO_ERR_INVALID_ARG, "ml87 verify NULL pk");
    CHECK(s->sign(dsig, dsig, 100, dsk) == CRYPTO_ERR_INVALID_ARG,
          "ml87 sign sig/msg overlap");
    CHECK(s->sign(dsig, msg, 100, dsk) == CRYPTO_OK, "ml87 works after arg rejects");

    /* Failed signing (cannot be triggered without RNG faults) is covered in
     * test_rng_fail; zeroization on success path is structural. */

    /* Many messages: sign+verify with different lengths and sk/pk pairs. */
    for (i = 0; i < (int)(sizeof lens / sizeof lens[0]); i++) {
        for (j = 0; j < (int)lens[i] && j < 1024; j++)
            msg[j] = (uint8_t)(i * 31 + j * 7 + 3);
        rc = s->sign(dsig, msg, lens[i], i % 2 ? dsk2 : dsk);
        CHECK(rc == CRYPTO_OK, "ml87 multi sign");
        rc = s->verify(dsig, msg, lens[i], i % 2 ? dpk2 : dpk);
        CHECK(rc == CRYPTO_OK, "ml87 multi verify");
        for (t = 0; t < 4; t++) {
            dsig[(i * 7 + t * 997) % ML87_SIG] ^= 1;
            CHECK(s->verify(dsig, msg, lens[i], i % 2 ? dpk2 : dpk) ==
                    CRYPTO_ERR_VERIFY, "ml87 multi tampered verify");
            dsig[(i * 7 + t * 997) % ML87_SIG] ^= 1;
        }
    }
}

static void sntrup_tests(void) {
    const crypto_algorithm *a = crypto_get_alg("kem_sntrup1277");
    const crypto_kem_ops *k;
    int rc, t;

    /* Presence is the configuration's statement, not an assumption:
     * an absent entry is only correct when this build asked for it. */
    CHECK((a != NULL) == (CRYPTO_ENABLE_ALG_KEM_SNTRUP1277 != 0), "sntrup as configured");
    if (a == NULL) return;
    k = &a->kem;
    CHECK(a->public_key_size == SN_PK, "sntrup pk size");
    CHECK(a->secret_key_size == SN_SK, "sntrup sk size");
    CHECK(k->ciphertext_size == SN_CT, "sntrup ct size");
    CHECK(k->shared_secret_size == SN_SS, "sntrup ss size");

    rc = k->keygen(sn_pk, sn_sk);
    CHECK(rc == CRYPTO_OK, "sntrup keygen");
    rc = k->encaps(sn_ct, sn_ss1, sn_pk);
    CHECK(rc == CRYPTO_OK, "sntrup encaps");
    rc = k->decaps(sn_ss2, sn_ct, sn_sk);
    CHECK(rc == CRYPTO_OK, "sntrup decaps");
    CHECK(memcmp(sn_ss1, sn_ss2, SN_SS) == 0, "sntrup round-trip");

    sn_ct[0] ^= 1;
    rc = k->decaps(sn_ss2, sn_ct, sn_sk);
    CHECK(rc == CRYPTO_OK, "sntrup tampered decaps: no validity oracle");
    CHECK(memcmp(sn_ss1, sn_ss2, SN_SS) != 0, "sntrup tampered ss differs");
    rc = k->decaps(sn_ss3, sn_ct, sn_sk);
    CHECK(rc == CRYPTO_OK, "sntrup tampered decaps repeat");
    CHECK(memcmp(sn_ss2, sn_ss3, SN_SS) == 0, "sntrup implicit rejection deterministic");
    sn_ct[0] ^= 1;

    for (t = 0; t < 4; t++) {
        memset(sn_ct2, (int)(0x30 + t), sizeof sn_ct2);
        rc = k->decaps(sn_ss2, sn_ct2, sn_sk);
        CHECK(rc == CRYPTO_OK, "sntrup random ct decaps OK");
        CHECK(memcmp(sn_ss1, sn_ss2, SN_SS) != 0, "sntrup random ct ss differs");
    }

    CHECK(k->keygen(NULL, sn_sk) == CRYPTO_ERR_INVALID_ARG, "sntrup keygen NULL pk");
    CHECK(k->keygen(sn_pk, NULL) == CRYPTO_ERR_INVALID_ARG, "sntrup keygen NULL sk");
    CHECK(k->encaps(NULL, sn_ss1, sn_pk) == CRYPTO_ERR_INVALID_ARG, "sntrup encaps NULL ct");
    CHECK(k->encaps(sn_ct, NULL, sn_pk) == CRYPTO_ERR_INVALID_ARG, "sntrup encaps NULL ss");
    CHECK(k->encaps(sn_ct, sn_ss1, NULL) == CRYPTO_ERR_INVALID_ARG, "sntrup encaps NULL pk");
    CHECK(k->decaps(NULL, sn_ct, sn_sk) == CRYPTO_ERR_INVALID_ARG, "sntrup decaps NULL ss");
    CHECK(k->decaps(sn_ss1, NULL, sn_sk) == CRYPTO_ERR_INVALID_ARG, "sntrup decaps NULL ct");
    CHECK(k->decaps(sn_ss1, sn_ct, NULL) == CRYPTO_ERR_INVALID_ARG, "sntrup decaps NULL sk");
    CHECK(k->keygen(sn_pk, sn_pk) == CRYPTO_ERR_INVALID_ARG, "sntrup keygen overlap");
    /* crypto.h: encaps ct/ss must not overlap pk either; decaps ss must not
     * overlap sk. */
    CHECK(k->encaps(sn_ct, sn_ss1, sn_ct) == CRYPTO_ERR_INVALID_ARG,
          "sntrup encaps pk overlaps ct");
    CHECK(k->encaps(sn_ct, sn_ss1, (const uint8_t *)sn_ss1) ==
            CRYPTO_ERR_INVALID_ARG, "sntrup encaps pk overlaps ss");
    CHECK(k->decaps(sn_ss1, sn_ct, sn_ss1) == CRYPTO_ERR_INVALID_ARG,
          "sntrup decaps sk overlaps ss");
    /* Adjacent, non-overlapping buffers are legal. */
    CHECK(k->keygen(sn_adj_ks, sn_adj_ks + SN_PK) == CRYPTO_OK,
          "sntrup keygen adjacent pk/sk");
    CHECK(k->encaps(sn_adj + SN_PK, sn_adj + SN_PK + SN_CT, sn_adj_ks) ==
            CRYPTO_OK, "sntrup encaps adjacent ct/ss vs pk");
    CHECK(k->decaps(sn_adj + SN_PK + SN_CT, sn_adj + SN_PK,
                    sn_adj_ks + SN_PK) == CRYPTO_OK,
          "sntrup decaps adjacent ss vs ct");
    CHECK(k->decaps(sn_ss1, sn_ct, sn_sk) == CRYPTO_OK,
          "sntrup works after arg rejects");
}

static void slh_tests(void) {
    const crypto_algorithm *a = crypto_get_alg("slh-dsa-sha2-256f");
    const crypto_sign_ops *s;
    static const size_t lens[] = {0, 1, 2, 7, 64, 255, 1000, 1024};
    int rc, i, j, t;

    /* Presence is the configuration's statement, not an assumption:
     * an absent entry is only correct when this build asked for it. */
    CHECK((a != NULL) == (CRYPTO_ENABLE_ALG_SLH_DSA_SHA2_256F != 0), "slh256f as configured");
    if (a == NULL) return;
    s = &a->sign;
    CHECK(a->public_key_size == SLH_PK, "slh256f pk size");
    CHECK(a->secret_key_size == SLH_SK, "slh256f sk size");
    CHECK(s->signature_size == SLH_SIG, "slh256f sig size");

    rc = s->keygen(slh_pk, slh_sk);
    CHECK(rc == CRYPTO_OK, "slh256f keygen");
    rc = s->keygen(slh_pk2, slh_sk2);
    CHECK(rc == CRYPTO_OK, "slh256f keygen second");
    CHECK(memcmp(slh_pk, slh_pk2, SLH_PK) != 0, "slh256f keygen independent");

    /* Empty message, both documented spellings, and the deterministic contract:
     * the adapter signs with addrnd == NULL, so the two forms must produce the
     * same bytes. ML-DSA is randomized and cannot be checked this way. */
    rc = s->sign(slh_sig, NULL, 0, slh_sk);
    CHECK(rc == CRYPTO_OK, "slh256f sign empty msg NULL");
    rc = s->sign(slh_sig2, msg, 0, slh_sk);
    CHECK(rc == CRYPTO_OK, "slh256f sign empty msg pointer");
    CHECK(memcmp(slh_sig, slh_sig2, SLH_SIG) == 0,
          "slh256f deterministic across msg forms");
    CHECK(s->verify(slh_sig, msg, 0, slh_pk) == CRYPTO_OK,
          "slh256f verify empty msg pointer");
    CHECK(s->verify(slh_sig2, NULL, 0, slh_pk) == CRYPTO_OK,
          "slh256f verify empty msg NULL");

    /* Non-empty message round-trip and tampering. */
    memset(msg, 0x5A, 100);
    rc = s->sign(slh_sig, msg, 100, slh_sk);
    CHECK(rc == CRYPTO_OK, "slh256f sign");
    rc = s->sign(slh_sig2, msg, 100, slh_sk);
    CHECK(rc == CRYPTO_OK && memcmp(slh_sig, slh_sig2, SLH_SIG) == 0,
          "slh256f sign deterministic");
    CHECK(s->verify(slh_sig, msg, 100, slh_pk) == CRYPTO_OK,
          "slh256f verify");
    slh_sig[0] ^= 1;
    CHECK(s->verify(slh_sig, msg, 100, slh_pk) == CRYPTO_ERR_VERIFY,
          "slh256f corrupted sig head rejected");
    slh_sig[0] ^= 1;
    slh_sig[SLH_SIG - 1] ^= 0x80;
    CHECK(s->verify(slh_sig, msg, 100, slh_pk) == CRYPTO_ERR_VERIFY,
          "slh256f corrupted sig tail rejected");
    slh_sig[SLH_SIG - 1] ^= 0x80;
    CHECK(s->verify(slh_sig, msg, 101, slh_pk) == CRYPTO_ERR_VERIFY,
          "slh256f wrong msg length rejected");
    msg[0] ^= 1;
    CHECK(s->verify(slh_sig, msg, 100, slh_pk) == CRYPTO_ERR_VERIFY,
          "slh256f corrupted msg rejected");
    msg[0] ^= 1;
    CHECK(s->verify(slh_sig, msg, 100, slh_pk2) == CRYPTO_ERR_VERIFY,
          "slh256f wrong pk rejected");
    memset(slh_sig2, 0, SLH_SIG);
    CHECK(s->verify(slh_sig2, msg, 100, slh_pk) == CRYPTO_ERR_VERIFY,
          "slh256f zero sig rejected");

    /* NULL / overlap argument validation. */
    CHECK(s->sign(NULL, msg, 100, slh_sk) == CRYPTO_ERR_INVALID_ARG,
          "slh256f sign NULL sig");
    CHECK(s->sign(slh_sig, NULL, 100, slh_sk) == CRYPTO_ERR_INVALID_ARG,
          "slh256f sign NULL msg with length");
    CHECK(s->sign(slh_sig, msg, 100, NULL) == CRYPTO_ERR_INVALID_ARG,
          "slh256f sign NULL sk");
    CHECK(s->sign(slh_sig, slh_sig, 100, slh_sk) == CRYPTO_ERR_INVALID_ARG,
          "slh256f sign sig/msg overlap");
    CHECK(s->sign(slh_sig, msg, 100, slh_sig) == CRYPTO_ERR_INVALID_ARG,
          "slh256f sign sig/sk overlap");
    CHECK(s->verify(NULL, msg, 100, slh_pk) == CRYPTO_ERR_INVALID_ARG,
          "slh256f verify NULL sig");
    CHECK(s->verify(slh_sig, NULL, 100, slh_pk) == CRYPTO_ERR_INVALID_ARG,
          "slh256f verify NULL msg with length");
    CHECK(s->verify(slh_sig, msg, 100, NULL) == CRYPTO_ERR_INVALID_ARG,
          "slh256f verify NULL pk");
    CHECK(s->keygen(NULL, slh_sk) == CRYPTO_ERR_INVALID_ARG,
          "slh256f keygen NULL pk");
    CHECK(s->keygen(slh_pk, NULL) == CRYPTO_ERR_INVALID_ARG,
          "slh256f keygen NULL sk");
    CHECK(s->keygen(slh_pk, slh_pk) == CRYPTO_ERR_INVALID_ARG,
          "slh256f keygen overlap");
    /* Adjacent, non-overlapping buffers are legal (spans_overlap boundary). */
    CHECK(s->keygen(slh_adj_ks, slh_adj_ks + SLH_PK) == CRYPTO_OK,
          "slh256f keygen adjacent pk/sk");
    CHECK(s->sign(slh_adj, slh_adj + SLH_SIG, 100, slh_sk) == CRYPTO_OK,
          "slh256f sign adjacent sig/msg");
    CHECK(s->verify(slh_adj, slh_adj + SLH_SIG, 100, slh_pk) == CRYPTO_OK,
          "slh256f verify adjacent sig/msg");
    CHECK(s->sign(slh_sig, msg, 100, slh_sk) == CRYPTO_OK,
          "slh256f works after arg rejects");

    /* Many messages, alternating key pairs, a few signature bits flipped each. */
    for (i = 0; i < (int)(sizeof lens / sizeof lens[0]); i++) {
        for (j = 0; j < (int)lens[i] && j < 1024; j++)
            msg[j] = (uint8_t)(i * 31 + j * 7 + 3);
        rc = s->sign(slh_sig, msg, lens[i], i % 2 ? slh_sk2 : slh_sk);
        CHECK(rc == CRYPTO_OK, "slh256f multi sign");
        rc = s->verify(slh_sig, msg, lens[i], i % 2 ? slh_pk2 : slh_pk);
        CHECK(rc == CRYPTO_OK, "slh256f multi verify");
        for (t = 0; t < 2; t++) {
            slh_sig[(i * 7 + t * 997) % SLH_SIG] ^= 1;
            CHECK(s->verify(slh_sig, msg, lens[i],
                            i % 2 ? slh_pk2 : slh_pk) == CRYPTO_ERR_VERIFY,
                  "slh256f multi tampered verify");
            slh_sig[(i * 7 + t * 997) % SLH_SIG] ^= 1;
        }
    }
}

/*
 * ctx_init_ex is an extension of ctx_init, not a second path: with no values it
 * has to produce exactly the default context, and the parameter it sets has to
 * be honoured by the rest of the lifecycle. The per-component negative
 * behaviour of the wrapper functions is exercised where the components are
 * known (tests/foundation/test_blake.c); this is the family-wide statement
 * through the public descriptors.
 */
_Alignas(16) static uint8_t pex_a[512], pex_b[512];

static void param_init_ex_tests(void) {
    const crypto_algorithm *algs, *a;
    const crypto_param_value dup[2] = {
        { CRYPTO_PARAM_OUTPUT_SIZE, 32u }, { CRYPTO_PARAM_OUTPUT_SIZE, 32u }
    };
    crypto_param_value one = { CRYPTO_PARAM_OUTPUT_SIZE, 32u };
    uint8_t in[16], out_a[64], out_b[64], out_c[64];
    size_t n = 0, i, short_len;
    int rc, ran = 0;

    memset(in, 0x5A, sizeof in);
    algs = crypto_get_algorithms(&n);
    for (i = 0; i < n; i++) {
        a = &algs[i];
        if (a->type != CRYPTO_ALG_HASH || a->hash.ctx_init_ex == NULL) continue;
        ran++;
        CHECK(a->hash.ctx_init != NULL, "init_ex entry also carries ctx_init");
        CHECK(a->hash.context_size <= sizeof pex_a,
              "init_ex context fits the test buffer");
        if (a->hash.context_size > sizeof pex_a) continue;

        /* equivalence: no values is the default initialisation */
        memset(pex_a, 0xA5, sizeof pex_a);
        memset(pex_b, 0xA5, sizeof pex_b);
        rc = a->hash.ctx_init(pex_a);
        CHECK(rc == CRYPTO_OK, "init_ex entry ctx_init");
        rc = a->hash.ctx_init_ex(pex_b, NULL, 0u);
        CHECK(rc == CRYPTO_OK, "ctx_init_ex with no values");
        CHECK(a->hash.ctx_update(pex_a, in, sizeof in) == CRYPTO_OK &&
              a->hash.ctx_update(pex_b, in, sizeof in) == CRYPTO_OK &&
              a->hash.ctx_finalize(pex_a, out_a, a->hash.digest_size) == CRYPTO_OK &&
              a->hash.ctx_finalize(pex_b, out_b, a->hash.digest_size) == CRYPTO_OK &&
              memcmp(out_a, out_b, a->hash.digest_size) == 0,
              "ctx_init equals ctx_init_ex(NULL, 0)");
        CHECK(a->hash.hash(out_c, a->hash.digest_size, in, sizeof in) == CRYPTO_OK &&
              memcmp(out_a, out_c, a->hash.digest_size) == 0,
              "both initialisations equal the one-shot");

        /* negatives: nothing may be written to the context on the way out */
        memset(pex_b, 0xA5, sizeof pex_b);
        CHECK(a->hash.ctx_init_ex(pex_b, NULL, 1u) == CRYPTO_ERR_INVALID_ARG,
              "ctx_init_ex NULL values with a count");
        CHECK(a->hash.ctx_init_ex(pex_b, dup, 2u) == CRYPTO_ERR_INVALID_ARG,
              "ctx_init_ex repeated id");
        one.id = CRYPTO_PARAM_KEY_SIZE;
        one.value = 1u;
        CHECK(a->hash.ctx_init_ex(pex_b, &one, 1u) == CRYPTO_ERR_INVALID_ARG,
              "ctx_init_ex parameter the entry does not take");
        one.id = CRYPTO_PARAM_OUTPUT_SIZE;
        one.value = 0u;
        CHECK(a->hash.ctx_init_ex(pex_b, &one, 1u) == CRYPTO_ERR_OUTPUT_TOO_SMALL,
              "ctx_init_ex length 0");
        one.value = a->hash.max_output_size + 1u;
        CHECK(a->hash.ctx_init_ex(pex_b, &one, 1u) == CRYPTO_ERR_INVALID_ARG,
              "ctx_init_ex length past the window");
        CHECK(a->hash.ctx_update(pex_b, in, sizeof in) == CRYPTO_ERR_CONTEXT,
              "failed ctx_init_ex leaves the context uninitialised");

        /* the value chosen at initialisation is the one finalize has to give */
        if (a->hash.min_output_size < a->hash.digest_size) {
            short_len = a->hash.min_output_size;
            one.id = CRYPTO_PARAM_OUTPUT_SIZE;
            one.value = short_len;
            memset(pex_a, 0xA5, sizeof pex_a);
            memset(pex_b, 0xA5, sizeof pex_b);
            CHECK(a->hash.ctx_init_ex(pex_a, &one, 1u) == CRYPTO_OK &&
                  a->hash.ctx_update(pex_a, in, sizeof in) == CRYPTO_OK &&
                  a->hash.ctx_finalize(pex_a, out_a,
                                       a->hash.digest_size) ==
                      CRYPTO_ERR_INVALID_ARG,
                  "finalize with a length other than the initialised one");
            CHECK(a->hash.ctx_init_ex(pex_b, &one, 1u) == CRYPTO_OK &&
                  a->hash.ctx_update(pex_b, in, sizeof in) == CRYPTO_OK &&
                  a->hash.ctx_finalize(pex_b, out_b, short_len) == CRYPTO_OK &&
                  a->hash.hash(out_c, short_len, in, sizeof in) == CRYPTO_OK &&
                  memcmp(out_b, out_c, short_len) == 0,
                  "ctx_init_ex length reaches the digest");
            if (a->hash.ctx_reset != NULL) {
                CHECK(a->hash.ctx_reset(pex_b) == CRYPTO_OK &&
                      a->hash.ctx_update(pex_b, in, sizeof in) == CRYPTO_OK &&
                      a->hash.ctx_finalize(pex_b, out_c, short_len) == CRYPTO_OK &&
                      memcmp(out_b, out_c, short_len) == 0,
                      "ctx_reset replays the initialised length");
            }
        }
    }
#if CRYPTO_COMPOSITION_HAS_FOUNDATION
    CHECK(ran > 0, "foundation build offers ctx_init_ex");
#endif
}

int main(void) {
    registry_tests();
    param_init_ex_tests();
    mlkem_tests();
    mldsa_tests();
    slh_tests();
    sntrup_tests();
    printf(fails ? "TEST_CRYPTO_FAIL=%d\n" : "TEST_CRYPTO_ALL_PASS\n", fails);
    return fails != 0;
}
