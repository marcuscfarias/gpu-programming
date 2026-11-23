#ifndef VALIDATE_H
#define VALIDATE_H

#include "common/graph.h"

typedef enum {
    VALID_OK = 0,
    VALID_BAD_SOURCE, /* level[source] != 0 */
    VALID_UNREACHED,  /* algum vértice tem level < 0 (o grafo é conexo) */
    VALID_BAD_EDGE,   /* alguma aresta liga níveis que diferem em mais de 1 */
    VALID_NO_PARENT   /* vértice fora a origem sem vizinho no nível anterior */
} ValidateResult;

/* Juntas, as quatro regras provam que level[] é exatamente a menor distância.
 * Em caso de falha, *bad_vertex (se não for NULL) recebe o primeiro vértice
 * que viola uma regra. */
ValidateResult validate_levels(const Graph *g, int32_t source, const int32_t *level,
                               int32_t *bad_vertex);
const char    *validate_result_str(ValidateResult r);
/* FNV-1a de 64 bits sobre os bytes little-endian de cada nível. */
uint64_t       levels_checksum(const int32_t *level, int32_t n);

#endif
