/* bfs_seq: mede o BFS sequencial (origem = vértice 0) em arquivos de grafo e
 * acrescenta uma linha por grafo a results/seq.csv.
 * Uso: bfs_seq [graph.bin ...] [--reps R] [--save-levels] */
#include <errno.h>
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>

#include "benchmark.h"
#include "graph_files.h"
#include "report.h"
#include "results.h"
#include "validate.h"

#define INPUT_DIR    "inputs"
#define SOURCE       0
#define DEFAULT_REPS 5
#define MAX_REPS     1000000L

/* Também são os códigos de saída do programa. */
enum { RUN_OK = 0, RUN_IO_ERROR = 1, RUN_INVALID = 2 };

typedef struct {
    int reps;
    int save_levels;
} Options;

static void usage(FILE *out) {
    fprintf(out,
            "usage: bfs_seq [graph.bin ...] [--reps R] [--save-levels]\n"
            "  graph.bin      graphs to run (default: every " INPUT_DIR "/*.bin)\n"
            "  --reps R       timed repetitions after one warm-up (default %d)\n"
            "  --save-levels  write level[] to " RESULTS_DIR "/<graph>.levels.bin\n",
            DEFAULT_REPS);
}

static int parse_reps(const char *arg, int *out) {
    char *end;
    errno = 0;
    long value = strtol(arg, &end, 10);
    if (errno || end == arg || *end != '\0' || value < 1 || value > MAX_REPS) return -1;
    *out = (int)value;
    return 0;
}

/* Retorna -1 para seguir executando, ou o código de saída se o programa deve
 * terminar (--help ou opção inválida). */
static int parse_options(int argc, char **argv, Options *opts) {
    static const struct option options[] = {
        {"reps", required_argument, NULL, 'r'},
        {"save-levels", no_argument, NULL, 'l'},
        {"help", no_argument, NULL, 'h'},
        {NULL, 0, NULL, 0},
    };
    *opts = (Options){.reps = DEFAULT_REPS, .save_levels = 0};
    int opt;
    while ((opt = getopt_long(argc, argv, "", options, NULL)) != -1) {
        switch (opt) {
        case 'r':
            if (parse_reps(optarg, &opts->reps) != 0) {
                fprintf(stderr, "bfs_seq: invalid --reps '%s' (expected an integer in [1, %ld])\n",
                        optarg, MAX_REPS);
                return 1;
            }
            break;
        case 'l': opts->save_levels = 1; break;
        case 'h': usage(stdout); return 0;
        default: usage(stderr); return 1;
        }
    }
    return -1;
}

/* Lê o grafo, mede, valida e registra o resultado. Retorna um código RUN_*. */
static int run_one(const char *path, const Options *opts) {
    Graph g;
    if (graph_read(path, &g) != 0) return RUN_IO_ERROR;
    int32_t *level = malloc((size_t)g.n * sizeof *level);
    int32_t *queue = malloc((size_t)g.n * sizeof *queue);
    double *samples = malloc((size_t)opts->reps * sizeof *samples);
    if (!level || !queue || !samples) {
        fprintf(stderr, "bfs_seq: out of memory for '%s' (n=%d)\n", path, g.n);
        free(level); free(queue); free(samples); graph_free(&g);
        return RUN_IO_ERROR;
    }

    Benchmark b = benchmark_bfs(&g, SOURCE, opts->reps, level, queue, samples);
    int32_t bad = -1;
    ValidateResult vr = validate_levels(&g, SOURCE, level, &bad);
    const char *name = graph_file_name(path);
    report_run(name, &g, &b, level, levels_checksum(level, g.n), vr);
    if (vr != VALID_OK)
        fprintf(stderr, "bfs_seq: '%s' failed validation at vertex %d: %s\n", path, bad,
                validate_result_str(vr));

    /* Uma medição que não foi registrada é erro de I/O; um resultado inválido
     * tem precedência para nunca ser reportado como mero problema de I/O. */
    int write_failed = results_append_csv(name, &g, &b, vr == VALID_OK) != 0;
    if (opts->save_levels && results_save_levels(name, level, g.n) != 0) write_failed = 1;
    free(level);
    free(queue);
    free(samples);
    graph_free(&g);
    if (vr != VALID_OK) return RUN_INVALID;
    return write_failed ? RUN_IO_ERROR : RUN_OK;
}

int main(int argc, char **argv) {
    Options opts;
    int exit_code = parse_options(argc, argv, &opts);
    if (exit_code >= 0) return exit_code;

    char **listed = NULL;
    char **files = argv + optind;
    int count = argc - optind;
    if (count == 0) {
        count = graph_files_list(INPUT_DIR, &listed);
        if (count < 0) {
            fprintf(stderr, "bfs_seq: out of memory listing " INPUT_DIR "/\n");
            return 1;
        }
        if (count == 0) {
            fprintf(stderr, "bfs_seq: no graphs found in " INPUT_DIR "/ (run bin/gen_graph first)\n");
            return 1;
        }
        files = listed;
    }
    if (results_create_dir() != 0) {
        graph_files_free(listed, count);
        return 1;
    }

    int any_invalid = 0, any_io = 0;
    for (int i = 0; i < count; i++) {
        int rc = run_one(files[i], &opts);
        any_invalid |= rc == RUN_INVALID;
        any_io |= rc == RUN_IO_ERROR;
    }
    graph_files_free(listed, count);
    return any_invalid ? RUN_INVALID : any_io ? RUN_IO_ERROR : RUN_OK;
}
