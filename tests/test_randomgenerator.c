#include <math.h>

#include "generator/randomgenerator.h"
#include "test_util.h"

/* Os valores de referência vêm de uma implementação independente em Python,
 * cujo splitmix64(0) = 0xe220a8397b1dcdaf bate com o vetor de teste publicado. */
static void test_next_matches_reference(void) {
    RandomGenerator r;
    randomgenerator_seed(&r, 42);
    CHECK(randomgenerator_next(&r) == 0x15780b2e0c2ec716ULL);
    CHECK(randomgenerator_next(&r) == 0x6104d9866d113a7eULL);
    CHECK(randomgenerator_next(&r) == 0xae17533239e499a1ULL);
}

static void test_bounded_matches_reference(void) {
    const uint64_t expected[] = {83, 378, 680, 924, 991};
    RandomGenerator r;
    randomgenerator_seed(&r, 42);
    for (int i = 0; i < 5; i++) CHECK(randomgenerator_bounded(&r, 1000) == expected[i]);
}

static void test_double_matches_reference(void) {
    RandomGenerator r;
    randomgenerator_seed(&r, 42);
    double d = 8.0 + 8.0 * randomgenerator_double(&r);
    CHECK(fabs(d - 8.670903768479057) < 1e-12);
}

static void test_bounded_stays_in_range(void) {
    RandomGenerator r;
    randomgenerator_seed(&r, 1);
    int in_range = 1;
    for (int i = 0; i < 100000; i++)
        if (randomgenerator_bounded(&r, 7) >= 7) in_range = 0;
    CHECK(in_range);
}

int main(void) {
    test_next_matches_reference();
    test_bounded_matches_reference();
    test_double_matches_reference();
    test_bounded_stays_in_range();
    TEST_MAIN_END();
}
