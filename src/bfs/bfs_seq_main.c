/* bfs_seq: mede o BFS sequencial (origem = vértice 0) em arquivos de grafo e
 * acrescenta uma linha por grafo a results/seq.csv.
 * Uso: bfs_seq graph.bin ... */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bfs.h"
#include "evaluation/benchmark.h"
#include "evaluation/report.h"
#include "evaluation/results.h"
#include "evaluation/validate.h"

#define SOURCE 0
#define REPS   5
#define CSV_PATH RESULTS_DIR "/seq.csv"

/* Também são os códigos de saída do programa. */
enum { RUN_OK = 0, RUN_IO_ERROR = 1, RUN_INVALID = 2 };

/* Adapta bfs_seq à BfsFunction: o espaço de trabalho do sequencial é a fila. */
static int32_t run_seq(const Graph *g, int32_t source, int32_t *level, void *work) {
    return bfs_seq(g, source, level, work);
}

/* Nome do arquivo sem os diretórios: "inputs/g.bin" -> "g.bin". */
static const char *file_name(const char *path) {
    const char *slash = strrchr(path, '/');
    return slash ? slash + 1 : path;
}

/* Lê o grafo, mede, valida e registra o resultado. Retorna um código RUN_*. */
static int run_one(const char *path) {
    /* Fase 1: lê o grafo do arquivo e aloca level e queue fora da medição. */
    Graph g;                                                /* grafo em CSR */
    if (graph_read(path, &g) != 0) return RUN_IO_ERROR;     /* .bin -> memória */
    int32_t *level = malloc((size_t)g.n * sizeof *level);   /* saída: nível de cada vértice */
    int32_t *queue = malloc((size_t)g.n * sizeof *queue);   /* fila de trabalho do BFS */
    double samples[REPS];                                   /* tempo de cada repetição */
    if (!level || !queue) {                                 /* faltou memória: */
        fprintf(stderr, "bfs_seq: out of memory for '%s' (n=%d)\n", path, g.n);
        free(level); free(queue); graph_free(&g);           /* libera o que alocou */
        return RUN_IO_ERROR;                                /* e desiste deste grafo */
    }

    /* Fase 2: roda o BFS e mede o tempo. */
    /* 1 aquecimento + REPS execuções cronometradas; preenche level e samples */
    Benchmark b = benchmark_bfs(run_seq, &g, SOURCE, REPS, level, queue, samples);
    if (b.num_levels < 0) {                                 /* a execução falhou: */
        fprintf(stderr, "bfs_seq: '%s' failed to run\n", path);
        free(level); free(queue); graph_free(&g);           /* libera o que alocou */
        return RUN_IO_ERROR;                                /* e desiste deste grafo */
    }

    /* Fase 3: avalia — valida level[] e imprime o relatório. */
    int32_t bad = -1;                                       /* vértice que falhou, se algum */
    ValidateResult vr = validate_levels(&g, SOURCE, level, &bad); /* confere level[] */
    const char *name = file_name(path);                     /* "inputs/g.bin" -> "g.bin" */
    uint64_t checksum = levels_checksum(level, g.n);        /* resumo de level[] */
    /* imprime tamanho, fronteira por nível, tempo, checksum e validação */
    report_run(name, &g, &b, level, checksum, vr);
    if (vr != VALID_OK)                                     /* resultado errado: diz onde */
        fprintf(stderr, "bfs_seq: '%s' failed validation at vertex %d: %s\n", path, bad,
                validate_result_str(vr));

    /* Fase 4: registra a medição no CSV e libera a memória. Uma medição que
     * não foi registrada é erro de I/O; um resultado inválido tem precedência
     * para nunca ser reportado como mero problema de I/O. */
    /* acrescenta uma linha a results/seq.csv; guarda se a escrita falhou */
    int write_failed =
        results_append_csv(CSV_PATH, name, &g, &b, checksum, vr == VALID_OK) != 0;
    free(level);                                            /* libera os vetores do BFS */
    free(queue);
    graph_free(&g);                                         /* libera o grafo */
    if (vr != VALID_OK) return RUN_INVALID;                 /* inválido vence */
    return write_failed ? RUN_IO_ERROR : RUN_OK;            /* senão, I/O ou ok */
}

int main(int argc, char **argv) {
    /* Fase 1: confere os argumentos. */
    if (argc < 2) {
        fprintf(stderr, "usage: bfs_seq graph.bin ...\n");
        return RUN_IO_ERROR;
    }

    /* Fase 2: prepara a pasta results/. */
    if (results_create_dir() != 0) return RUN_IO_ERROR;

    /* Fase 3: roda cada grafo e junta os códigos de saída; inválido tem
     * precedência sobre erro de I/O. */
    int any_invalid = 0, any_io = 0;                /* algum grafo falhou? */
    for (int i = 1; i < argc; i++) {                /* cada argumento é um .bin */
        int rc = run_one(argv[i]);                  /* lê, mede, avalia e registra */
        any_invalid |= rc == RUN_INVALID;           /* marca resultado errado */
        any_io |= rc == RUN_IO_ERROR;               /* marca erro de arquivo/memória */
    }
    /* código de saída: 2 se algum inválido, senão 1 se algum erro de I/O, senão 0 */
    return any_invalid ? RUN_INVALID : any_io ? RUN_IO_ERROR : RUN_OK;
}
