/* Real -fstack-usage kind fixtures for the stack-bound controls (OQ-8 C+,
 * gate selftest). Compiled standalone into a temporary directory by
 * tests/test_stack_bound_negative.py; never added to any library target.
 *
 * The sink keeps every frame live: without it GCC dead-code-eliminates the
 * VLA and all three records collapse to "static" (verified during this
 * work). `stack_usage_dynamic_bounded` uses the constant-conditional VLA
 * shape from GCC's own stack-usage testsuite: the branches are literals, so
 * the frame range analysis can produce a bound, which a VRP-shaped bound on a
 * runtime-varying size expression does not (observed on GCC 16.2). The branch
 * sizes must stay above the compiler's vla-size-limit: at 128/256 GCC 16.2
 * collapses the conditional VLA to a static frame, at 200/400 it emits
 * dynamic,bounded (both observed).
 *
 * Expected records under GCC -O2 -fstack-usage (x86-64):
 *   stack_usage_static          static           exact size
 *   stack_usage_dynamic         dynamic          static part only
 *   stack_usage_dynamic_bounded dynamic,bounded  bound on the TOTAL frame
 */
#include <string.h>

extern void sink(void *, unsigned long);

void stack_usage_static(int x)
{
    char buf[64];
    buf[0] = (char)x;
    sink(buf, 64u);
}

void stack_usage_dynamic(long n)
{
    char buf[n];
    buf[0] = 1;
    sink(buf, (unsigned long)n);
}

void stack_usage_dynamic_bounded(int k)
{
    char buf[(k & 1) ? 200 : 400];
    memset(buf, 1, (k & 1) ? 200 : 400);
    sink(buf, (unsigned long)((k & 1) ? 200 : 400));
}
