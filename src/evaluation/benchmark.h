#ifndef BENCHMARK_H
#define BENCHMARK_H

#include "common/graph.h"

/* Assinatura comum das implementações do BFS: preenche level, usa queue como
 * fila de trabalho e devolve o número de níveis. */
typedef int32_t (*BfsFunction)(const Graph *g, int32_t source, int32_t *level,
                               int32_t *queue);

/* Resumo, em milissegundos, das execuções cronometradas. */
typedef struct {
    double median_ms, min_ms, max_ms;
} Timing;

typedef struct {
    int     reps;       /* execuções cronometradas, sem contar o aquecimento */
    int32_t num_levels; /* número de níveis devolvido pelo BFS */
    Timing  timing;
} Benchmark;

/* Executa bfs uma vez para aquecer e depois reps vezes cronometradas.
 * level e queue têm n posições e samples tem reps; o chamador aloca todos para
 * que nenhuma alocação entre na medição. Ao final, level guarda o resultado da
 * última execução. reps > 0. */
Benchmark benchmark_bfs(BfsFunction bfs, const Graph *g, int32_t source, int reps,
                        int32_t *level, int32_t *queue, double *samples);

/* Ordena samples[0..count) e resume em mediana, mínimo e máximo. count > 0. */
Timing timing_summarize(double *samples, int count);

#endif
