#include "bfs.h"

#include <stdio.h>

int32_t bfs_seq(const Graph *g, int32_t source, int32_t *level, int32_t *queue) {
    //printf("bfs_seq: n=%d source=%d\n", g->n, source);
    for (int32_t v = 0; v < g->n; v++)                  /* para cada vértice: */
        level[v] = -1;                                  /* marca como não visitado */
    
    /*printf("offsets:");
    for (int32_t v = 0; v <= g->n; v++)
        printf(" %d", g->offsets[v]);
    printf("\n");

    printf("neighbors:");
    for (int32_t i = 0; i < g->offsets[g->n]; i++)
        printf(" %d", g->neighbors[i]);
    printf("\n");*/

    level[source] = 0;                                  /* a origem está no nível 0 */
    queue[0] = source;                                  /* e é a única da 1ª fronteira */
    int32_t head = 0, tail = 1, depth = 0;              /* início, fim da fila e nível atual */
    
    while (head < tail) {                               /* enquanto a fronteira não for vazia: */
        const int32_t end = tail;                       /* fronteira atual = queue[head..end) */
        //printf("level %d: %d vertices\n", depth, end - head);
        while (head < end) {                            /* para cada vértice da fronteira: */
            const int32_t v = queue[head];              /* pega o vértice v */
            for (int32_t i = g->offsets[v]; i < g->offsets[v + 1]; i++) { /* vizinhos de v */
                const int32_t w = g->neighbors[i];      /* pega o vizinho w */
                if (level[w] < 0) {                     /* w ainda não foi visitado? */
                    level[w] = depth + 1;               /* fica no próximo nível */
                    queue[tail++] = w;                  /* entra na próxima fronteira */
                }
            }
            head++;                                     /* avança para o próximo da fila */
        }
        depth++;                                        /* terminou o nível; passa ao próximo */
    }
    //printf("bfs_seq: %d levels, %d vertices reached\n", depth, tail);
    return depth;                                       /* número de níveis */
}
