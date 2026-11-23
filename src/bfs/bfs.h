#ifndef BFS_H
#define BFS_H

#include "common/graph.h"

/* Level-synchronous BFS. Fills level[0..n) with the distance (in edges) from
 * source, or -1 for unreachable vertices; the -1 initialization is done here
 * so it is part of the timed region. queue must hold n entries and is
 * allocated by the caller, keeping allocation out of the timed region.
 * Returns the number of levels (largest level + 1). */
int32_t bfs_seq(const Graph *g, int32_t source, int32_t *level, int32_t *queue);

#endif
