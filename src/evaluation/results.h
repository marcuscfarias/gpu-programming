#ifndef RESULTS_H
#define RESULTS_H

#include "benchmark.h"
#include "common/graph.h"

#define RESULTS_DIR "results"

/* Todas as funções retornam 0 em caso de sucesso e -1 em caso de erro, depois
 * de imprimir o motivo no stderr. */

/* Cria RESULTS_DIR se ainda não existir. */
int results_create_dir(void);

/* Acrescenta uma linha a csv_path, criando o arquivo com o cabeçalho se
 * necessário. impl é o nome da implementação ("seq", "cuda"), na 2ª coluna,
 * para que todas as medições fiquem na mesma tabela. */
int results_append_csv(const char *csv_path, const char *impl, const char *graph_name,
                       const Graph *g, const Benchmark *b, uint64_t checksum, int valid);

#endif
