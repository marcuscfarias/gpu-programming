#include "validate.h"

#include <stdlib.h>

static ValidateResult fail(ValidateResult r, int32_t v, int32_t *bad_vertex) {
    if (bad_vertex) *bad_vertex = v;
    return r;
}

ValidateResult validate_levels(const Graph *g, int32_t source, const int32_t *level,
                               int32_t *bad_vertex) {
    if (level[source] != 0) return fail(VALID_BAD_SOURCE, source, bad_vertex);

    for (int32_t v = 0; v < g->n; v++)
        if (level[v] < 0) return fail(VALID_UNREACHED, v, bad_vertex);

    /* Regra 4: sem arestas de atalho, nenhum nível passa da distância real. */
    for (int32_t u = 0; u < g->n; u++)
        for (int32_t i = g->offsets[u]; i < g->offsets[u + 1]; i++)
            if (abs(level[u] - level[g->neighbors[i]]) > 1)
                return fail(VALID_BAD_EDGE, u, bad_vertex);

    /* Regra 3: todo nível é sustentado por um caminho real, então nenhum fica
     * abaixo da distância real. */
    for (int32_t v = 0; v < g->n; v++) {
        if (v == source) continue;
        int has_parent = 0;
        for (int32_t i = g->offsets[v]; i < g->offsets[v + 1] && !has_parent; i++)
            has_parent = level[g->neighbors[i]] == level[v] - 1;
        if (!has_parent) return fail(VALID_NO_PARENT, v, bad_vertex);
    }
    return VALID_OK;
}

const char *validate_result_str(ValidateResult r) {
    switch (r) {
    case VALID_OK:         return "ok";
    case VALID_BAD_SOURCE: return "source level is not 0";
    case VALID_UNREACHED:  return "vertex not reached";
    case VALID_BAD_EDGE:   return "edge joins levels more than 1 apart";
    case VALID_NO_PARENT:  return "vertex has no neighbor on the previous level";
    }
    return "unknown validation result";
}

uint64_t levels_checksum(const int32_t *level, int32_t n) {
    uint64_t h = 0xcbf29ce484222325ULL;
    for (int32_t v = 0; v < n; v++) {
        uint32_t x = (uint32_t)level[v];
        for (int b = 0; b < 4; b++) {
            h ^= (x >> (8 * b)) & 0xffu;
            h *= 0x100000001b3ULL;
        }
    }
    return h;
}
