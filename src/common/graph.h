#ifndef GRAPH_H
#define GRAPH_H

#include <stdint.h>

/* Grafo não direcionado e sem pesos em formato CSR. Cada aresta {u, v} é
 * guardada como os arcos u->v e v->u; toda lista de adjacência fica em ordem
 * crescente. */
typedef struct {
    int32_t  n;
    int64_t  m;          /* arestas não direcionadas, já sem laços e repetições */
    double   avg_degree; /* grau-alvo sorteado pelo gerador (0 se montado à mão) */
    uint64_t seed;
    int32_t *offsets;    /* n + 1 posições */
    int32_t *neighbors;  /* 2m posições */
} Graph;

/* Todas as funções retornam 0 em caso de sucesso e -1 em caso de erro, depois
 * de imprimir o motivo no stderr. Em caso de erro, *out fica vazio (pode ser
 * passado a graph_free). */

/* Simetriza a lista de arestas, descarta laços, ordena cada lista de
 * adjacência e remove arestas repetidas. src/dst guardam num_edges extremos
 * em [0, n). */
int  graph_from_edges(int32_t n, int64_t num_edges, const int32_t *src,
                      const int32_t *dst, Graph *out);
int  graph_write(const Graph *g, const char *path);
int  graph_read(const char *path, Graph *out);
void graph_free(Graph *g);

/* 1 se todo vértice é alcançável a partir do vértice 0, 0 se não, -1 se
 * faltar memória. É uma travessia simples, separada do BFS medido, para que o
 * gerador não dependa do código para o qual ele produz as entradas. */
int  graph_is_connected(const Graph *g);

#endif
