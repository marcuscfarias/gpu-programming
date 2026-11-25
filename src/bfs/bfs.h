#ifndef BFS_H
#define BFS_H

#include "common/graph.h"

/* bfs_cuda.cu é compilado como C++ pelo nvcc; a ligação C deixa os nomes
 * iguais dos dois lados. */
#ifdef __cplusplus
extern "C" {
#endif

int32_t bfs_seq(const Graph *g, int32_t source, int32_t *level, int32_t *queue);

/* BFS na GPU, abordagem A: um kernel por nível, uma thread por vértice.
 * bfs_cuda_prepare aloca a VRAM e copia o grafo uma vez, fora da medição, e
 * devolve o work (NULL em erro). bfs_cuda reinicia level[] na GPU, roda os
 * níveis e copia level[] para o host; devolve o número de níveis, ou -1 em
 * erro. Erros CUDA são impressos no stderr. bfs_cuda_release aceita NULL. */
void   *bfs_cuda_prepare(const Graph *g);
int32_t bfs_cuda(const Graph *g, int32_t source, int32_t *level, void *work);
void    bfs_cuda_release(void *work);

#ifdef __cplusplus
}
#endif

#endif
