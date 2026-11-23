#include "benchmark.h"

#include <stdlib.h>

#include "bfs.h"
#include "common/timer.h"

static int cmp_double(const void *a, const void *b) {
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

Timing timing_summarize(double *samples, int count) {
    qsort(samples, (size_t)count, sizeof *samples, cmp_double);
    Timing t = {
        .median_ms = count % 2 ? samples[count / 2]
                               : (samples[count / 2 - 1] + samples[count / 2]) / 2.0,
        .min_ms = samples[0],
        .max_ms = samples[count - 1],
    };
    return t;
}

Benchmark benchmark_bfs(const Graph *g, int32_t source, int reps, int32_t *level,
                        int32_t *queue, double *samples) {
    Benchmark b = {.reps = reps};                        /* resultado; guarda quantas repetições */
   
    bfs_seq(g, source, level, queue);                    /* aquecimento, sem cronometrar */
    for (int r = 0; r < reps; r++) {                     /* reps execuções medidas */
        double t0 = now_ms();                            /* marca o início */
        b.num_levels = bfs_seq(g, source, level, queue); /* roda o BFS; guarda nº de níveis */
        samples[r] = now_ms() - t0;                      /* tempo desta execução, em ms */
    }
    b.timing = timing_summarize(samples, reps);          /* mediana, mínimo e máximo */
    return b;                                            /* níveis, repetições e tempos */
}
