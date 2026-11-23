#ifndef RNG_H
#define RNG_H

#include <stdint.h>

/* xoshiro256** seeded through splitmix64. Implemented here instead of using
 * rand() so the same seed yields the same graph on every platform. */
typedef struct {
    uint64_t s[4];
} Rng;

void     rng_seed(Rng *r, uint64_t seed);
uint64_t rng_next(Rng *r);
/* Uniform in [0, bound) without modulo bias (Lemire). bound must be > 0. */
uint64_t rng_bounded(Rng *r, uint64_t bound);
/* Uniform in [0, 1) with 53 bits of precision. */
double   rng_double(Rng *r);

#endif
