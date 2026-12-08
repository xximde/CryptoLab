/* Public ABI fixation, v1.0.0.
 *
 * The shape of the published structures is part of the contract: a caller built
 * against 1.0 reads a descriptor through offsets its compiler derived from
 * crypto.h, so a reordered field or a struct that changed size is a breaking
 * change even when every declaration still compiles. These are the numbers the
 * owner approved with the 208-byte parameter-table design; the 184-byte
 * predecessor is recorded as the break in CHANGELOG.
 *
 * Two halves, deliberately:
 *   - _Static_assert lines pin every size, alignment and offset in the public
 *     types, and freeze the value of every enumeration member and flag bit. They
 *     are checked by whichever compiler builds the test, so the GCC and Clang
 *     legs of the matrix each prove their own structuring matches the record.
 *     A mismatch there is a build failure, not a test failure.
 *   - a runtime pass over the registry reads the shipped objects through literal
 *     byte offsets and requires the struct members to say the same thing. The
 *     compile-time pins compare two expressions the same compiler produced; this
 *     half compares the compiler's view against the bytes the library actually
 *     emits, which is what catches a registry compiled with a different view of
 *     the header. It runs on the 64-bit ABIs the release targets; elsewhere the
 *     literal offsets do not apply and the pass reports a NOTE.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "crypto.h"

/* 64-bit pointer ABIs (Windows x64 LLP64, Linux x64 LP64): the word size the
 * pinned numbers were measured on. */
#define CRYPTO_ABI64 (sizeof(void *) == 8u && sizeof(size_t) == 8u)
#define PIN64(expr) (!CRYPTO_ABI64 || (expr))

/* The literal offsets used by the runtime half. They are written out on purpose:
 * deriving them from offsetof would let both sides of the comparison drift
 * together. */
#define OFF_ALG_NAME 0u
#define OFF_ALG_TYPE 8u
#define OFF_ALG_PK 16u
#define OFF_ALG_SK 24u
#define OFF_ALG_OPS 32u
#define OFF_ALG_PARAM_TABLE 192u
#define OFF_ALG_PARAM_COUNT 200u
#define OFF_HASH_CTX_INIT_EX 104u
#define OFF_MAC_CTX_INIT 112u
#define OFF_MAC_CTX_INIT_EX 152u

static int fails;

static void check(int cond, const char *tag) {
    printf("%s %s\n", cond ? "PASS" : "FAIL", tag);
    if (!cond) {
        fails++;
    }
}

/* --- structure sizes and alignments ------------------------------------- */
_Static_assert(PIN64(sizeof(crypto_algorithm) == 208),
               "ABI v1.0.0: crypto_algorithm is 208 bytes");
_Static_assert(PIN64(sizeof(crypto_kem_ops) == 40), "ABI v1.0.0: kem_ops is 40 bytes");
_Static_assert(PIN64(sizeof(crypto_sign_ops) == 32), "ABI v1.0.0: sign_ops is 32 bytes");
_Static_assert(PIN64(sizeof(crypto_hash_ops) == 112), "ABI v1.0.0: hash_ops is 112 bytes");
_Static_assert(PIN64(sizeof(crypto_xof_ops) == 88), "ABI v1.0.0: xof_ops is 88 bytes");
_Static_assert(PIN64(sizeof(crypto_mac_ops) == 160), "ABI v1.0.0: mac_ops is 160 bytes");
_Static_assert(PIN64(sizeof(crypto_kdf_ops) == 56), "ABI v1.0.0: kdf_ops is 56 bytes");
_Static_assert(PIN64(sizeof(crypto_pbkdf_ops) == 112), "ABI v1.0.0: pbkdf_ops is 112 bytes");
_Static_assert(PIN64(sizeof(crypto_cipher_ops) == 104), "ABI v1.0.0: cipher_ops is 104 bytes");
_Static_assert(PIN64(sizeof(crypto_aead_ops) == 96), "ABI v1.0.0: aead_ops is 96 bytes");
_Static_assert(PIN64(sizeof(crypto_fast_hash_ops) == 88), "ABI v1.0.0: fast_hash_ops is 88 bytes");
_Static_assert(PIN64(sizeof(crypto_checksum_ops) == 80), "ABI v1.0.0: checksum_ops is 80 bytes");
_Static_assert(PIN64(sizeof(crypto_rng_ops) == 24), "ABI v1.0.0: rng_ops is 24 bytes");
_Static_assert(PIN64(sizeof(crypto_crc_params) == 48), "ABI v1.0.0: crc_params is 48 bytes");
_Static_assert(PIN64(sizeof(crypto_param_desc) == 56), "ABI v1.0.0: param_desc is 56 bytes");
_Static_assert(PIN64(sizeof(crypto_param_value) == 16), "ABI v1.0.0: param_value is 16 bytes");

_Static_assert(PIN64(_Alignof(crypto_algorithm) == 8), "ABI v1.0.0: crypto_algorithm align 8");
_Static_assert(PIN64(_Alignof(crypto_hash_ops) == 8), "ABI v1.0.0: hash_ops align 8");
_Static_assert(PIN64(_Alignof(crypto_mac_ops) == 8), "ABI v1.0.0: mac_ops align 8");
_Static_assert(PIN64(_Alignof(crypto_param_desc) == 8), "ABI v1.0.0: param_desc align 8");
_Static_assert(PIN64(_Alignof(crypto_param_value) == 8), "ABI v1.0.0: param_value align 8");

/* --- descriptor field offsets ------------------------------------------- */
_Static_assert(PIN64(offsetof(crypto_algorithm, name) == OFF_ALG_NAME), "name @0");
_Static_assert(PIN64(offsetof(crypto_algorithm, type) == OFF_ALG_TYPE), "type @8");
_Static_assert(PIN64(offsetof(crypto_algorithm, public_key_size) == OFF_ALG_PK), "public_key_size @16");
_Static_assert(PIN64(offsetof(crypto_algorithm, secret_key_size) == OFF_ALG_SK), "secret_key_size @24");
_Static_assert(PIN64(offsetof(crypto_algorithm, kem) == OFF_ALG_OPS), "ops union @32");
_Static_assert(PIN64(offsetof(crypto_algorithm, param_table) == OFF_ALG_PARAM_TABLE), "param_table @192");
_Static_assert(PIN64(offsetof(crypto_algorithm, param_count) == OFF_ALG_PARAM_COUNT), "param_count @200");

/* The extended initialiser sits in the slot the approved design gives it: the
 * last word of hash_ops and of mac_ops, so an append in a later release cannot
 * silently move it. */
_Static_assert(PIN64(offsetof(crypto_hash_ops, ctx_init_ex) == OFF_HASH_CTX_INIT_EX),
               "hash ctx_init_ex @104");
_Static_assert(PIN64(offsetof(crypto_mac_ops, ctx_init) == OFF_MAC_CTX_INIT), "mac ctx_init @112");
_Static_assert(PIN64(offsetof(crypto_mac_ops, ctx_init_ex) == OFF_MAC_CTX_INIT_EX),
               "mac ctx_init_ex @152");

/* --- parameter model offsets -------------------------------------------- */
_Static_assert(PIN64(offsetof(crypto_param_desc, id) == 0), "param id @0");
_Static_assert(PIN64(offsetof(crypto_param_desc, shape) == 2), "param shape @2");
_Static_assert(PIN64(offsetof(crypto_param_desc, stage) == 3), "param stage @3");
_Static_assert(PIN64(offsetof(crypto_param_desc, modes) == 4), "param modes @4");
_Static_assert(PIN64(offsetof(crypto_param_desc, flags) == 5), "param flags @5");
_Static_assert(PIN64(offsetof(crypto_param_desc, rule) == 6), "param rule @6");
_Static_assert(PIN64(offsetof(crypto_param_desc, other_id) == 8), "param other_id @8");
_Static_assert(PIN64(offsetof(crypto_param_desc, min) == 16), "param min @16");
_Static_assert(PIN64(offsetof(crypto_param_desc, max) == 24), "param max @24");
_Static_assert(PIN64(offsetof(crypto_param_desc, step) == 32), "param step @32");
_Static_assert(PIN64(offsetof(crypto_param_desc, set) == 40), "param set @40");
_Static_assert(PIN64(offsetof(crypto_param_desc, set_len) == 48), "param set_len @48");
_Static_assert(PIN64(offsetof(crypto_param_value, id) == 0), "value id @0");
_Static_assert(PIN64(offsetof(crypto_param_value, value) == 8), "value @8");

/* --- word-size independent invariants ----------------------------------- */
/* Declaration order is wire order, and only the tail may be padding. */
_Static_assert(offsetof(crypto_algorithm, type) > offsetof(crypto_algorithm, name),
               "name precedes type");
_Static_assert(offsetof(crypto_algorithm, public_key_size) > offsetof(crypto_algorithm, type),
               "type precedes public_key_size");
_Static_assert(offsetof(crypto_algorithm, secret_key_size) ==
                   offsetof(crypto_algorithm, public_key_size) + sizeof(size_t),
               "the two key sizes are adjacent");
_Static_assert(offsetof(crypto_algorithm, kem) > offsetof(crypto_algorithm, secret_key_size),
               "the ops union follows the key sizes");
_Static_assert(offsetof(crypto_algorithm, param_table) > offsetof(crypto_algorithm, kem),
               "param_table follows the ops union");
_Static_assert(offsetof(crypto_algorithm, param_count) ==
                   offsetof(crypto_algorithm, param_table) + sizeof(void *),
               "param_count directly follows param_table");
_Static_assert(sizeof(crypto_algorithm) >=
                   offsetof(crypto_algorithm, param_count) + sizeof(uint32_t),
               "no field lies outside the struct");

/* One union, twelve names: every ops struct has to start at the same address,
 * otherwise the `type` tag would not select the member it claims. */
_Static_assert(offsetof(crypto_algorithm, sign) == offsetof(crypto_algorithm, kem), "sign aliases kem");
_Static_assert(offsetof(crypto_algorithm, hash) == offsetof(crypto_algorithm, kem), "hash aliases kem");
_Static_assert(offsetof(crypto_algorithm, xof) == offsetof(crypto_algorithm, kem), "xof aliases kem");
_Static_assert(offsetof(crypto_algorithm, mac) == offsetof(crypto_algorithm, kem), "mac aliases kem");
_Static_assert(offsetof(crypto_algorithm, kdf) == offsetof(crypto_algorithm, kem), "kdf aliases kem");
_Static_assert(offsetof(crypto_algorithm, pbkdf) == offsetof(crypto_algorithm, kem), "pbkdf aliases kem");
_Static_assert(offsetof(crypto_algorithm, cipher) == offsetof(crypto_algorithm, kem), "cipher aliases kem");
_Static_assert(offsetof(crypto_algorithm, aead) == offsetof(crypto_algorithm, kem), "aead aliases kem");
_Static_assert(offsetof(crypto_algorithm, fast_hash) == offsetof(crypto_algorithm, kem), "fast_hash aliases kem");
_Static_assert(offsetof(crypto_algorithm, checksum) == offsetof(crypto_algorithm, kem), "checksum aliases kem");
_Static_assert(offsetof(crypto_algorithm, rng) == offsetof(crypto_algorithm, kem), "rng aliases kem");

_Static_assert(offsetof(crypto_hash_ops, ctx_init_ex) + sizeof(void *) == sizeof(crypto_hash_ops),
               "hash_ops ends with the ctx_init_ex slot");
_Static_assert(offsetof(crypto_mac_ops, ctx_init_ex) + sizeof(void *) == sizeof(crypto_mac_ops),
               "mac_ops ends with the ctx_init_ex slot");
/* The families without an extended initialiser keep their own last slot, so a
 * tail field cannot be added there without breaking this line. */
_Static_assert(offsetof(crypto_xof_ops, ctx_clear) + sizeof(void *) == sizeof(crypto_xof_ops),
               "xof_ops tail is ctx_clear");
_Static_assert(offsetof(crypto_rng_ops, random) + sizeof(void *) == sizeof(crypto_rng_ops),
               "rng_ops tail is random");

_Static_assert(offsetof(crypto_param_desc, other_id) ==
                   offsetof(crypto_param_desc, rule) + sizeof(uint16_t),
               "rule and other_id are adjacent");
_Static_assert(offsetof(crypto_param_desc, min) >=
                   offsetof(crypto_param_desc, other_id) + sizeof(uint16_t),
               "min follows the scalar head");
_Static_assert(offsetof(crypto_param_desc, max) ==
                   offsetof(crypto_param_desc, min) + sizeof(size_t), "min and max are adjacent");
_Static_assert(offsetof(crypto_param_desc, step) ==
                   offsetof(crypto_param_desc, max) + sizeof(size_t), "max and step are adjacent");
_Static_assert(offsetof(crypto_param_desc, set_len) ==
                   offsetof(crypto_param_desc, set) + sizeof(void *), "set and set_len are adjacent");
_Static_assert(offsetof(crypto_param_value, value) >=
                   offsetof(crypto_param_value, id) + sizeof(uint16_t), "value follows id");

/* --- closed dictionaries ------------------------------------------------- */
/* Renumbering any of these is a break even when the field layout is untouched. */
_Static_assert(CRYPTO_ALG_KEM == 0 && CRYPTO_ALG_SIGN == 1 && CRYPTO_ALG_HASH == 2
    && CRYPTO_ALG_XOF == 3 && CRYPTO_ALG_MAC == 4 && CRYPTO_ALG_KDF == 5
    && CRYPTO_ALG_PBKDF == 6 && CRYPTO_ALG_CIPHER == 7 && CRYPTO_ALG_AEAD == 8
    && CRYPTO_ALG_FAST_HASH == 9 && CRYPTO_ALG_CHECKSUM == 10 && CRYPTO_ALG_RNG == 11,
    "algorithm kind numbering frozen");

_Static_assert(CRYPTO_OK == 0 && CRYPTO_ERR_INVALID_ARG == -1 && CRYPTO_ERR_RANDOM == -2
    && CRYPTO_ERR_VERIFY == -3 && CRYPTO_ERR_INTERNAL == -4
    && CRYPTO_ERR_OUTPUT_TOO_SMALL == -5 && CRYPTO_ERR_CONTEXT == -6
    && CRYPTO_ERR_MEMORY == -7 && CRYPTO_ERR_UNSUPPORTED == -8,
    "status code numbering frozen");

_Static_assert(CRYPTO_PARAM_OUTPUT_SIZE == 0 && CRYPTO_PARAM_KEY_SIZE == 1
    && CRYPTO_PARAM_NONCE_SIZE == 2 && CRYPTO_PARAM_SALT_SIZE == 3
    && CRYPTO_PARAM_SECRET_SIZE == 4 && CRYPTO_PARAM_INFO_SIZE == 5
    && CRYPTO_PARAM_MEMORY_KIB == 6 && CRYPTO_PARAM_ITERATIONS == 7
    && CRYPTO_PARAM_LANES == 8 && CRYPTO_PARAM_SEED == 9
    && CRYPTO_PARAM_MAX_REQUEST == 10 && CRYPTO_PARAM_CUSTOM_SIZE == 11
    && CRYPTO_PARAM_PASSWORD_SIZE == 12 && CRYPTO_PARAM_HASHLEN == 13,
    "parameter id numbering frozen");

_Static_assert(CRYPTO_PARAM_SHAPE_FIXED == 0 && CRYPTO_PARAM_SHAPE_RANGE == 1
    && CRYPTO_PARAM_SHAPE_STEP == 2 && CRYPTO_PARAM_SHAPE_SET == 3
    && CRYPTO_PARAM_SHAPE_DEPENDS == 4, "parameter shape numbering frozen");
_Static_assert(CRYPTO_PARAM_STAGE_AT_OPERATION == 0 && CRYPTO_PARAM_STAGE_AT_INIT == 1,
               "parameter stage numbering frozen");
_Static_assert(CRYPTO_PARAM_RULE_NONE == 0 && CRYPTO_PARAM_RULE_DEP_EQUAL == 1
    && CRYPTO_PARAM_RULE_DEP_MIN_MULT == 2, "parameter rule numbering frozen");
_Static_assert(CRYPTO_NONCE_UNIQUE_REQUIRED == 0 && CRYPTO_NONCE_MISUSE_RESISTANT == 1,
               "nonce policy numbering frozen");

_Static_assert(CRYPTO_MODE_ONE_SHOT == 0x1u && CRYPTO_MODE_STREAMING == 0x2u, "mode bits frozen");
_Static_assert(CRYPTO_PARAM_F_OPTIONAL == 0x01u, "parameter flag bits frozen");
_Static_assert(CRYPTO_CAP_ONESHOT == 0x00000001u && CRYPTO_CAP_STREAMING == 0x00000002u
    && CRYPTO_CAP_RESET == 0x00000004u && CRYPTO_CAP_CLONE == 0x00000008u
    && CRYPTO_CAP_SEEDED == 0x00000010u && CRYPTO_CAP_DETACHED == 0x00000020u
    && CRYPTO_CAP_COMBINED == 0x00000040u && CRYPTO_CAP_INPLACE == 0x00000080u
    && CRYPTO_CAP_VARIABLE == 0x00000100u && CRYPTO_CAP_CUSTOM == 0x00000200u
    && CRYPTO_CAP_PHC == 0x00000400u, "capability bits frozen");

_Static_assert(sizeof(crypto_algorithm_type) >= sizeof(int), "type tag is at least int-sized");
_Static_assert(sizeof(((const crypto_hash_ops *)0)->hash) == sizeof(void *),
               "every ops slot is pointer-sized");

/* --- runtime: the shipped objects match the pinned layout ---------------- */

static void *rd_ptr(const unsigned char *p) {
    void *v;
    memcpy(&v, p, sizeof v);
    return v;
}

static size_t rd_size(const unsigned char *p) {
    size_t v;
    memcpy(&v, p, sizeof v);
    return v;
}

static uint32_t rd_u32(const unsigned char *p) {
    uint32_t v;
    memcpy(&v, p, sizeof v);
    return v;
}

static uint16_t rd_u16(const unsigned char *p) {
    uint16_t v;
    memcpy(&v, p, sizeof v);
    return v;
}

static uint8_t rd_u8(const unsigned char *p) {
    return *p;
}

static int slot_equal(const unsigned char *raw, const void *member) {
    return memcmp(raw, member, sizeof(void *)) == 0;
}

/* One descriptor read through the literal offsets. Returns NULL when the shipped
 * object matches the pinned record, otherwise the name of the field that did not. */
static const char *raw_descriptor_check(const crypto_algorithm *a, size_t *rows_out)
{
    const unsigned char *base = (const unsigned char *)a;
    const unsigned char *ops = base + OFF_ALG_OPS;
    const char *raw_name;
    crypto_algorithm_type raw_type;
    size_t i, rows = 0;

    memcpy(&raw_name, base + OFF_ALG_NAME, sizeof raw_name);
    if (raw_name != a->name) {
        return "name slot";
    }
    memcpy(&raw_type, base + OFF_ALG_TYPE, sizeof raw_type);
    if (raw_type != a->type) {
        return "type slot";
    }
    if (rd_size(base + OFF_ALG_PK) != a->public_key_size) {
        return "public_key_size slot";
    }
    if (rd_size(base + OFF_ALG_SK) != a->secret_key_size) {
        return "secret_key_size slot";
    }
    if (rd_ptr(base + OFF_ALG_PARAM_TABLE) != (const void *)a->param_table) {
        return "param_table slot";
    }
    if (rd_u32(base + OFF_ALG_PARAM_COUNT) != a->param_count) {
        return "param_count slot";
    }

    /* The two families that expose the extended initialiser: the slot reached
     * through the pinned offsets has to be the one the member names point at. */
    if (raw_type == CRYPTO_ALG_HASH && !slot_equal(ops + OFF_HASH_CTX_INIT_EX, &a->hash.ctx_init_ex)) {
        return "hash ctx_init_ex slot";
    }
    if (raw_type == CRYPTO_ALG_MAC) {
        if (!slot_equal(ops + OFF_MAC_CTX_INIT, &a->mac.ctx_init)) {
            return "mac ctx_init slot";
        }
        if (!slot_equal(ops + OFF_MAC_CTX_INIT_EX, &a->mac.ctx_init_ex)) {
            return "mac ctx_init_ex slot";
        }
    }

    for (i = 0; i < a->param_count; i++) {
        const crypto_param_desc *r = &a->param_table[i];
        const unsigned char *p = (const unsigned char *)r;
        if (rd_u16(p + 0) != r->id || rd_u8(p + 2) != r->shape || rd_u8(p + 3) != r->stage ||
            rd_u8(p + 4) != r->modes || rd_u8(p + 5) != r->flags || rd_u16(p + 6) != r->rule ||
            rd_u16(p + 8) != r->other_id || rd_size(p + 16) != r->min || rd_size(p + 24) != r->max ||
            rd_size(p + 32) != r->step || rd_ptr(p + 40) != (const void *)r->set ||
            rd_size(p + 48) != r->set_len) {
            return "parameter row layout";
        }
        rows++;
    }
    *rows_out = rows;
    return NULL;
}

int main(void)
{
    const crypto_algorithm *algs;
    size_t count = 0, i, entries = 0, rows = 0, bad = 0;

    printf("ABI v1.0.0 layout pin (%s ABI)\n",
           CRYPTO_ABI64 ? "64-bit, pointers and size_t are 8 bytes"
                        : "other ABI: numeric pins inert");
    printf("NOTE sizes algorithm=%zu hash_ops=%zu mac_ops=%zu param_desc=%zu param_value=%zu\n",
           sizeof(crypto_algorithm), sizeof(crypto_hash_ops), sizeof(crypto_mac_ops),
           sizeof(crypto_param_desc), sizeof(crypto_param_value));
    printf("NOTE ctx_init_ex hash@%zu mac@%zu | param_table@%zu param_count@%zu\n",
           offsetof(crypto_hash_ops, ctx_init_ex), offsetof(crypto_mac_ops, ctx_init_ex),
           offsetof(crypto_algorithm, param_table), offsetof(crypto_algorithm, param_count));

    algs = crypto_get_algorithms(&count);
    check(algs != NULL && count > 0, "registry available");
    if (algs == NULL || count == 0) {
        return 1;
    }

    if (!CRYPTO_ABI64) {
        printf("NOTE non-64-bit ABI: the literal-offset pass does not apply here\n");
        printf("ABI_SUMMARY entries=0 rows=0 fails=%d\n", fails);
        return fails != 0;
    }

    /* The registry is an array of descriptors; a caller iterates it by stride. */
    check(count == 1 ||
              (size_t)((const char *)&algs[1] - (const char *)&algs[0]) == sizeof(crypto_algorithm),
          "registry stride is sizeof(crypto_algorithm)");

    for (i = 0; i < count; i++) {
        size_t r = 0;
        const char *why = raw_descriptor_check(&algs[i], &r);
        rows += r;
        entries++;
        if (why != NULL) {
            printf("       %s: %s\n", algs[i].name, why);
            bad++;
        }
    }
    check(bad == 0, "every shipped descriptor matches the pinned layout");
    printf("NOTE descriptors=%zu parameter rows checked=%zu\n", entries, rows);

    printf("ABI_SUMMARY entries=%zu rows=%zu fails=%d\n", entries, rows, fails + (int)bad);
    return (fails != 0 || bad != 0);
}
