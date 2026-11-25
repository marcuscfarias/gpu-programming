/* bfs: mede o BFS (origem = vértice 0) em arquivos de grafo com a implementação
 * escolhida e acrescenta uma linha por grafo a results/bfs.csv.
 * Uso: bfs [--impl seq|cuda] graph.bin ...   (seq é o padrão) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bfs_impl.h"
#include "evaluation/benchmark.h"
#include "evaluation/report.h"
#include "evaluation/results.h"
#include "evaluation/validate.h"

#define SOURCE 0
#define REPS   5
#define CSV_PATH RESULTS_DIR "/bfs.csv"   /* uma tabela para todas as implementações */
#define DEFAULT_IMPL "seq"
#define USAGE "usage: bfs [--impl seq|cuda] graph.bin ...\n"

/* Também são os códigos de saída do programa. */
enum { RUN_OK = 0, RUN_IO_ERROR = 1, RUN_INVALID = 2 };

/* Nome do arquivo sem os diretórios: "inputs/g.bin" -> "g.bin". */
static const char *file_name(const char *path) {
    const char *slash = strrchr(path, '/');
    return slash ? slash + 1 : path;
}

/* Lê o grafo, mede, valida e registra o resultado. Retorna um código RUN_*. */
static int run_one(const BfsImpl *impl, const char *path) {
    /* Fase 1: lê o grafo do arquivo e prepara level e o work fora da medição. */
    Graph g;                                                /* grafo em CSR */
    if (graph_read(path, &g) != 0) return RUN_IO_ERROR;     /* .bin -> memória */
    int32_t *level = malloc((size_t)g.n * sizeof *level);   /* saída: nível de cada vértice */
    double samples[REPS];                                   /* tempo de cada repetição */
    if (!level) {                                           /* faltou memória: */
        fprintf(stderr, "bfs: out of memory for '%s' (n=%d)\n", path, g.n);
        graph_free(&g);                                     /* libera o que alocou */
        return RUN_IO_ERROR;                                /* e desiste deste grafo */
    }
    void *work = impl->prepare(&g);                         /* fila (seq) ou grafo na GPU (cuda) */
    if (!work) {                                            /* o preparo já disse o motivo; */
        fprintf(stderr, "bfs: '%s' failed to prepare --impl %s\n", path, impl->name); /* e o grafo */
        free(level); graph_free(&g);
        return RUN_IO_ERROR;
    }

    /* Fase 2: roda o BFS e mede o tempo. */
    /* 1 aquecimento + REPS execuções cronometradas; preenche level e samples */
    Benchmark b = benchmark_bfs(impl->run, &g, SOURCE, REPS, level, work, samples);
    impl->release(work);                                    /* o work não é mais usado */
    if (b.num_levels < 0) {                                 /* a execução falhou: */
        fprintf(stderr, "bfs: '%s' failed to run with --impl %s\n", path, impl->name);
        free(level); graph_free(&g);                        /* libera o que alocou */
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
        fprintf(stderr, "bfs: '%s' failed validation at vertex %d: %s\n", path, bad,
                validate_result_str(vr));

    /* Fase 4: registra a medição no CSV e libera a memória. Uma medição que
     * não foi registrada é erro de I/O; um resultado inválido tem precedência
     * para nunca ser reportado como mero problema de I/O. */
    /* acrescenta uma linha ao CSV; guarda se a escrita falhou */
    int write_failed =
        results_append_csv(CSV_PATH, impl->name, name, &g, &b, checksum, vr == VALID_OK) != 0;
    free(level);                                            /* libera o vetor de saída */
    graph_free(&g);                                         /* libera o grafo */
    if (vr != VALID_OK) return RUN_INVALID;                 /* inválido vence */
    return write_failed ? RUN_IO_ERROR : RUN_OK;            /* senão, I/O ou ok */
}

/* Lê "--impl X" do início dos argumentos. Devolve a implementação e, em
 * *first_file, o índice do primeiro arquivo; NULL (com o motivo no stderr) se
 * os argumentos estiverem errados. Nenhum grafo roda antes desta checagem. */
static const BfsImpl *parse_args(int argc, char **argv, int *first_file) {
    const char *impl_name = DEFAULT_IMPL;                   /* sem --impl: seq */
    int i = 1;
    if (i < argc && strcmp(argv[i], "--impl") == 0) {       /* --impl X */
        if (i + 1 >= argc) { fprintf(stderr, USAGE); return NULL; }
        impl_name = argv[i + 1];
        i += 2;
    }
    if (i >= argc) { fprintf(stderr, USAGE); return NULL; } /* nenhum arquivo */
    for (int k = i; k < argc; k++)                          /* opção desconhecida? */
        if (strncmp(argv[k], "--", 2) == 0) {
            fprintf(stderr, "bfs: unknown option '%s'\n" USAGE, argv[k]);
            return NULL;
        }
    const BfsImpl *impl = bfs_impl_find(impl_name);
    if (!impl) {
        fprintf(stderr, "bfs: unknown implementation '%s' (use seq or cuda)\n", impl_name);
        return NULL;
    }
    *first_file = i;
    return impl;
}

int main(int argc, char **argv) {
    /* Fase 1: confere os argumentos. */
    int first_file = 0;
    const BfsImpl *impl = parse_args(argc, argv, &first_file);
    if (!impl) return RUN_IO_ERROR;

    /* Fase 2: prepara a pasta results/. */
    if (results_create_dir() != 0) return RUN_IO_ERROR;

    /* Fase 3: roda cada grafo e junta os códigos de saída; inválido tem
     * precedência sobre erro de I/O. */
    int any_invalid = 0, any_io = 0;                /* algum grafo falhou? */
    for (int i = first_file; i < argc; i++) {       /* cada argumento é um .bin */
        int rc = run_one(impl, argv[i]);            /* lê, mede, avalia e registra */
        any_invalid |= rc == RUN_INVALID;           /* marca resultado errado */
        any_io |= rc == RUN_IO_ERROR;               /* marca erro de arquivo/memória */
    }
    /* código de saída: 2 se algum inválido, senão 1 se algum erro de I/O, senão 0 */
    return any_invalid ? RUN_INVALID : any_io ? RUN_IO_ERROR : RUN_OK;
}
