#include "bfs.h"

int32_t bfs_seq(const Graph *g, int32_t source, int32_t *level, int32_t *queue) {
    
    for (int32_t v = 0; v < g->n; v++) 
        level[v] = -1;

    /* Uma única fila percorrida em fatias: [head, end) é a fronteira do nível
     * atual, e tudo o que é acrescentado depois de end forma a próxima. O laço
     * externo é o que vira um lançamento de kernel por nível na versão CUDA. */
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
