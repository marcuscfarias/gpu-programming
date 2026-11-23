#ifndef RANDOMGENERATOR_H
#define RANDOMGENERATOR_H

#include <stdint.h>

/* xoshiro256** inicializado via splitmix64. Implementado aqui em vez de usar
 * rand() para que a mesma semente gere o mesmo grafo em qualquer plataforma. */
typedef struct {
    uint64_t s[4];
} RandomGenerator;

void     randomgenerator_seed(RandomGenerator *r, uint64_t seed);
uint64_t randomgenerator_next(RandomGenerator *r);
/* Uniforme em [0, bound) sem o viés do módulo (Lemire). bound > 0. */
uint64_t randomgenerator_bounded(RandomGenerator *r, uint64_t bound);
/* Uniforme em [0, 1) com 53 bits de precisão. */
double   randomgenerator_double(RandomGenerator *r);

#endif
