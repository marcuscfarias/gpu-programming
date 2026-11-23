#ifndef BFS_H
#define BFS_H

#include "common/graph.h"

/* BFS síncrono por nível. Preenche level[0..n) com a distância (em arestas)
 * de source até cada vértice, ou -1 para os inalcançáveis; a inicialização com
 * -1 é feita aqui para fazer parte da região cronometrada. queue tem n
 * posições e é alocada pelo chamador, deixando a alocação fora da medição.
 * Retorna o número de níveis (maior nível + 1). */
int32_t bfs_seq(const Graph *g, int32_t source, int32_t *level, int32_t *queue);

#endif
