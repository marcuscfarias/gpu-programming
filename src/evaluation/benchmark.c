#include "benchmark.h"

#include <stdlib.h>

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

Benchmark benchmark_bfs(BfsFunction bfs, const Graph *g, int32_t source, int reps,
                        int32_t *level, void *work, double *samples) {
    Benchmark b = {.reps = reps, .num_levels = -1};      /* resultado; -1 até dar certo */

    if (bfs(g, source, level, work) < 0) return b;       /* aquecimento; falhou: para */
    for (int r = 0; r < reps; r++) {                     /* reps execuções medidas */
        double t0 = now_ms();                            /* marca o início */
        int32_t levels = bfs(g, source, level, work);    /* roda o BFS */
        samples[r] = now_ms() - t0;                      /* tempo desta execução, em ms */
        if (levels < 0) { b.num_levels = -1; return b; } /* falhou: não há medição */
        b.num_levels = levels;                           /* guarda nº de níveis */
    }
    b.timing = timing_summarize(samples, reps);          /* mediana, mínimo e máximo */
    return b;                                            /* níveis, repetições e tempos */
}
