/* bfs_seq: mede o BFS sequencial (origem = vértice 0) em arquivos de grafo e
 * acrescenta uma linha por grafo a results/seq.csv.
 * Uso: bfs_seq graph.bin ... */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "benchmark.h"
#include "report.h"
#include "results.h"
#include "validate.h"

#define SOURCE 0
#define REPS   5

/* Também são os códigos de saída do programa. */
enum { RUN_OK = 0, RUN_IO_ERROR = 1, RUN_INVALID = 2 };

/* Nome do arquivo sem os diretórios: "inputs/g.bin" -> "g.bin". */
static const char *file_name(const char *path) {
    const char *slash = strrchr(path, '/');
    return slash ? slash + 1 : path;
}

/* Lê o grafo, mede, valida e registra o resultado. Retorna um código RUN_*. */
static int run_one(const char *path) {
    Graph g;
    if (graph_read(path, &g) != 0) return RUN_IO_ERROR;
    int32_t *level = malloc((size_t)g.n * sizeof *level);
    int32_t *queue = malloc((size_t)g.n * sizeof *queue);
    double samples[REPS];
    if (!level || !queue) {
        fprintf(stderr, "bfs_seq: out of memory for '%s' (n=%d)\n", path, g.n);
        free(level); free(queue); graph_free(&g);
        return RUN_IO_ERROR;
    }

    Benchmark b = benchmark_bfs(&g, SOURCE, REPS, level, queue, samples);
    int32_t bad = -1;
    ValidateResult vr = validate_levels(&g, SOURCE, level, &bad);
    const char *name = file_name(path);
    report_run(name, &g, &b, level, levels_checksum(level, g.n), vr);
    if (vr != VALID_OK)
        fprintf(stderr, "bfs_seq: '%s' failed validation at vertex %d: %s\n", path, bad,
                validate_result_str(vr));

    /* Uma medição que não foi registrada é erro de I/O; um resultado inválido
     * tem precedência para nunca ser reportado como mero problema de I/O. */
    int write_failed = results_append_csv(name, &g, &b, vr == VALID_OK) != 0;
    free(level);
    free(queue);
    graph_free(&g);
    if (vr != VALID_OK) return RUN_INVALID;
    return write_failed ? RUN_IO_ERROR : RUN_OK;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: bfs_seq graph.bin ...\n");
        return RUN_IO_ERROR;
    }
    if (results_create_dir() != 0) return RUN_IO_ERROR;

    int any_invalid = 0, any_io = 0;
    for (int i = 1; i < argc; i++) {
        int rc = run_one(argv[i]);
        any_invalid |= rc == RUN_INVALID;
        any_io |= rc == RUN_IO_ERROR;
    }
    return any_invalid ? RUN_INVALID : any_io ? RUN_IO_ERROR : RUN_OK;
}
