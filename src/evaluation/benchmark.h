#ifndef BENCHMARK_H
#define BENCHMARK_H

#include "common/graph.h"

/* Assinatura comum das implementações do BFS: preenche level e devolve o número
 * de níveis, ou -1 em caso de erro (com o motivo já impresso no stderr). work é
 * o espaço de trabalho que a implementação preparou fora da medição (a fila,
 * no sequencial; os ponteiros da GPU, no CUDA). */
typedef int32_t (*BfsFunction)(const Graph *g, int32_t source, int32_t *level,
                               void *work);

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
 * level tem n posições e samples tem reps; o chamador aloca level e prepara work
 * para que nenhuma alocação entre na medição. Ao final, level guarda o resultado
 * da última execução. Se alguma execução falhar, para na hora e devolve
 * num_levels = -1. reps > 0. */
Benchmark benchmark_bfs(BfsFunction bfs, const Graph *g, int32_t source, int reps,
                        int32_t *level, void *work, double *samples);

/* Ordena samples[0..count) e resume em mediana, mínimo e máximo. count > 0. */
Timing timing_summarize(double *samples, int count);

#endif
