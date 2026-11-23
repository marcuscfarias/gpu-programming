#ifndef VALIDATE_H
#define VALIDATE_H

#include "common/graph.h"

typedef enum {
    VALID_OK = 0,
    VALID_BAD_SOURCE, /* level[source] != 0 */
    VALID_UNREACHED,  /* some vertex has level < 0 (the graph is connected) */
    VALID_BAD_EDGE,   /* some edge joins levels more than 1 apart */
    VALID_NO_PARENT   /* some non-source vertex has no neighbor one level up */
} ValidateResult;

/* Together the four rules prove level[] is exactly the shortest distance.
 * On failure *bad_vertex (if not NULL) receives the first offending vertex. */
ValidateResult validate_levels(const Graph *g, int32_t source, const int32_t *level,
                               int32_t *bad_vertex);
const char    *validate_result_str(ValidateResult r);
/* FNV-1a 64 over the little-endian bytes of each level. */
uint64_t       levels_checksum(const int32_t *level, int32_t n);

#endif
