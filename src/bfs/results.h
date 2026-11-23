#ifndef RESULTS_H
#define RESULTS_H

#include "benchmark.h"
#include "common/graph.h"

#define RESULTS_DIR "results"
#define CSV_PATH    RESULTS_DIR "/seq.csv"

/* Todas as funções retornam 0 em caso de sucesso e -1 em caso de erro, depois
 * de imprimir o motivo no stderr. */

/* Cria RESULTS_DIR se ainda não existir. */
int results_create_dir(void);

/* Acrescenta uma linha a CSV_PATH, criando o arquivo com o cabeçalho se
 * necessário. Recusa um arquivo cujo cabeçalho seja de outro formato. */
int results_append_csv(const char *graph_name, const Graph *g, const Benchmark *b, int valid);

/* Grava level[0..n) em RESULTS_DIR/<grafo>.levels.bin (int32 little-endian). */
int results_save_levels(const char *graph_name, const int32_t *level, int32_t n);

#endif
