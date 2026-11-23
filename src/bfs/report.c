#include "report.h"

#include <stdio.h>
#include <stdlib.h>

/* A fronteira do nível l é o conjunto de vértices com level == l; seu tamanho
 * mostra quanto paralelismo cada nível oferece à versão CUDA. */
static void print_frontier_sizes(const int32_t *level, int32_t n, int32_t num_levels) {
    int64_t *sizes = calloc((size_t)num_levels, sizeof *sizes);
    if (!sizes) {
        fprintf(stderr, "bfs_seq: out of memory for %d frontier sizes\n", num_levels);
        return;
    }
    for (int32_t v = 0; v < n; v++)
        if (level[v] >= 0) sizes[level[v]]++;
    printf("  frontier per level:");
    for (int32_t l = 0; l < num_levels; l++) printf(" %lld", (long long)sizes[l]);
    printf("\n");
    free(sizes);
}

void report_run(const char *graph_name, const Graph *g, const Benchmark *b,
                const int32_t *level, uint64_t checksum, ValidateResult vr) {
    printf("%s: n=%d edges=%lld levels=%d\n", graph_name, g->n, (long long)g->m,
           b->num_levels);
    print_frontier_sizes(level, g->n, b->num_levels);
    printf("  time (ms): median=%.3f min=%.3f max=%.3f (%d reps + 1 warm-up)\n",
           b->timing.median_ms, b->timing.min_ms, b->timing.max_ms, b->reps);
    printf("  checksum=0x%016llx validation=%s\n", (unsigned long long)checksum,
           validate_result_str(vr));
}
