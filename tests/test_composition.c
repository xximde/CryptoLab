/* Registry-composition gate.
 *
 * The build configuration and the shipped registry have to be the same fact, not
 * two lists that agree. This suite reads the composition the build generated for
 * itself (crypto_composition.h, written from the records in
 * cmake/CryptoComposition.cmake) and asks the library what it actually offers:
 * every record that says it is built must be findable and report the family it
 * claims, every record that says it is off must be absent, and no entry may be
 * present that the composition does not name.
 *
 * It is registered in every configuration, including a minimal build: what it
 * asserts is the agreement, not any particular composition.
 */
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "crypto.h"

#include "crypto_composition.h"

static int fails;

static void check(int cond, const char *tag) {
    printf("%s %s\n", cond ? "PASS" : "FAIL", tag);
    if (!cond) {
        fails++;
    }
}

static void check_id(int cond, const char *tag, const char *id) {
    printf("%s %s %s\n", cond ? "PASS" : "FAIL", tag, id);
    if (!cond) {
        fails++;
    }
}

struct record {
    const char *name;
    crypto_algorithm_type type;
    int enabled;
};

int main(void) {
    /* One row per registry record, straight out of the generated composition. */
    static const struct record table[] = { CRYPTO_COMPOSITION_TABLE };
    const size_t ntable = sizeof table / sizeof table[0];
    const crypto_algorithm *algs;
    size_t count = 0;
    size_t i, j;
    int enabled_rows = 0;

    check(ntable == CRYPTO_COMPOSITION_RECORDS, "record table complete");

    algs = crypto_get_algorithms(&count);
    check(algs != NULL, "get_algorithms non-NULL");
    check(count == CRYPTO_COMPOSITION_COUNT, "registry count as configured");

    for (i = 0; i < ntable; i++) {
        const crypto_algorithm *a = crypto_get_alg(table[i].name);
        enabled_rows += table[i].enabled != 0;
        if (table[i].enabled) {
            check_id(a != NULL, "enabled record present:", table[i].name);
            check_id(a != NULL && a->type == table[i].type,
                     "family as recorded:", table[i].name);
            check_id(a != NULL && a->name != NULL
                         && strcmp(a->name, table[i].name) == 0,
                     "name round-trips:", table[i].name);
        } else {
            check_id(a == NULL, "disabled record absent:", table[i].name);
        }
    }

    check((size_t)enabled_rows == count, "enabled records equal registry size");

    /* Nothing in the registry that the composition does not name. */
    for (j = 0; j < count; j++) {
        int known = 0;
        for (i = 0; i < ntable; i++) {
            if (table[i].enabled && strcmp(table[i].name, algs[j].name) == 0) {
                known = 1;
                break;
            }
        }
        check_id(known, "registry entry is in the composition:", algs[j].name);
    }

    printf(fails ? "TEST_COMPOSITION_FAIL=%d\n" : "TEST_COMPOSITION_ALL_PASS\n",
           fails);
    return fails != 0;
}
