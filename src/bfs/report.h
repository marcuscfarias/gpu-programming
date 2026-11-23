#ifndef REPORT_H
#define REPORT_H

#include "benchmark.h"
#include "common/graph.h"
#include "validate.h"

/* Imprime no stdout o resumo de uma execução: tamanho do grafo, tamanho da
 * fronteira (frontier) de cada nível, tempos, checksum e resultado da
 * validação. level tem g->n posições. */
void report_run(const char *graph_name, const Graph *g, const Benchmark *b,
                const int32_t *level, uint64_t checksum, ValidateResult vr);

#endif
