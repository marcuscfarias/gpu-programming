#include <math.h>

#include "rng.h"
#include "test_util.h"

/* Reference values come from an independent Python implementation; its
 * splitmix64(0) = 0xe220a8397b1dcdaf matches the published test vector. */
static void test_next_matches_reference(void) {
    Rng r;
    rng_seed(&r, 42);
    CHECK(rng_next(&r) == 0x15780b2e0c2ec716ULL);
    CHECK(rng_next(&r) == 0x6104d9866d113a7eULL);
    CHECK(rng_next(&r) == 0xae17533239e499a1ULL);
}

static void test_bounded_matches_reference(void) {
    const uint64_t expected[] = {83, 378, 680, 924, 991};
    Rng r;
    rng_seed(&r, 42);
    for (int i = 0; i < 5; i++) CHECK(rng_bounded(&r, 1000) == expected[i]);
}

static void test_double_matches_reference(void) {
    Rng r;
    rng_seed(&r, 42);
    double d = 8.0 + 8.0 * rng_double(&r);
    CHECK(fabs(d - 8.670903768479057) < 1e-12);
}

static void test_bounded_stays_in_range(void) {
    Rng r;
    rng_seed(&r, 1);
    int in_range = 1;
    for (int i = 0; i < 100000; i++)
        if (rng_bounded(&r, 7) >= 7) in_range = 0;
    CHECK(in_range);
}

int main(void) {
    test_next_matches_reference();
    test_bounded_matches_reference();
    test_double_matches_reference();
    test_bounded_stays_in_range();
    TEST_MAIN_END();
}
