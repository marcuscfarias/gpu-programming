#ifndef RANDOMGENERATOR_H
#define RANDOMGENERATOR_H

#include <stdint.h>

/* xoshiro256** seeded through splitmix64. Implemented here instead of using
 * rand() so the same seed yields the same graph on every platform. */
typedef struct {
    uint64_t s[4];
} RandomGenerator;

void     randomgenerator_seed(RandomGenerator *r, uint64_t seed);
uint64_t randomgenerator_next(RandomGenerator *r);
/* Uniform in [0, bound) without modulo bias (Lemire). bound must be > 0. */
uint64_t randomgenerator_bounded(RandomGenerator *r, uint64_t bound);
/* Uniform in [0, 1) with 53 bits of precision. */
double   randomgenerator_double(RandomGenerator *r);

#endif
