/*
 * Registry-presence predicate for the Foundation test suites.
 *
 * A suite is registered when this composition still contains the entries it
 * drives, but a suite table may name an ID that belongs to another family or to
 * a single algorithm switched off at level 2. The answer of "must this ID be in
 * the registry?" then comes from the generated composition table -- the same one
 * the library's registry is built from -- instead of a second copy of the
 * condition list in test code.
 */
#ifndef TF_COMPOSITION_H
#define TF_COMPOSITION_H

#include <stddef.h>
#include <string.h>

#include "crypto.h"
#include "crypto_composition.h"

static int tf_alg_present(const char *id)
{
    static const struct { const char *id; crypto_algorithm_type type; int on; }
        rows[] = { CRYPTO_COMPOSITION_TABLE };
    size_t i;

    for (i = 0u; i < sizeof rows / sizeof rows[0]; i++) {
        if (strcmp(rows[i].id, id) == 0) {
            return rows[i].on;
        }
    }
    return 0;
}

#endif /* TF_COMPOSITION_H */
