#include "bfs.h"

int32_t bfs_seq(const Graph *g, int32_t source, int32_t *level, int32_t *queue) {
    for (int32_t v = 0; v < g->n; v++) level[v] = -1;

    /* One queue walked in slices: [head, end) is the current level's frontier
     * and everything appended past end forms the next one. The outer loop is
     * the one that becomes one kernel launch per level in the CUDA version. */
    level[source] = 0;
    queue[0] = source;
    int32_t head = 0, tail = 1, depth = 0;
    while (head < tail) {
        const int32_t end = tail;
        for (; head < end; head++) {
            const int32_t v = queue[head];
            for (int32_t i = g->offsets[v]; i < g->offsets[v + 1]; i++) {
                const int32_t w = g->neighbors[i];
                if (level[w] < 0) {
                    level[w] = depth + 1;
                    queue[tail++] = w;
                }
            }
        }
        depth++;
    }
    return depth;
}
