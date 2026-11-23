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
    Benchmark b = {.reps = reps};
    /* Aquecimento: a primeira execução paga as faltas de página de level e
     * queue e o primeiro acesso ao grafo, custos que não são do BFS em si. */
    bfs_seq(g, source, level, queue);
    for (int r = 0; r < reps; r++) {
        double t0 = now_ms();
        b.num_levels = bfs_seq(g, source, level, queue);
        samples[r] = now_ms() - t0;
    }
    b.timing = timing_summarize(samples, reps);
    return b;
}
