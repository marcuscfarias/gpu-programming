#ifndef GENERATOR_H
#define GENERATOR_H

#include "common/graph.h"

/* Random connected graph on n vertices. Draws the target average degree d
 * uniformly in [8, 16] (first draw after seeding, so it does not depend on n),
 * builds a random spanning tree to guarantee connectivity, then adds uniform
 * random edges up to llround(n*d/2) in total. The draw order is fixed: changing
 * it changes every generated graph. Returns 0 on success, -1 on error. */
int generate_random_connected(int32_t n, uint64_t seed, Graph *out);

#endif
