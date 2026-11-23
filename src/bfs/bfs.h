#ifndef BFS_H
#define BFS_H

#include "common/graph.h"

int32_t bfs_seq(const Graph *g, int32_t source, int32_t *level, int32_t *queue);

#endif
