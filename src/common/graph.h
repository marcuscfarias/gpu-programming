#ifndef GRAPH_H
#define GRAPH_H

#include <stdint.h>

/* Undirected, unweighted graph in CSR form. Each edge {u, v} is stored as the
 * arcs u->v and v->u; every adjacency list is sorted ascending. */
typedef struct {
    int32_t  n;
    int64_t  m;          /* undirected edges, after dropping loops/duplicates */
    double   avg_degree; /* target degree drawn by the generator (0 if built by hand) */
    uint64_t seed;
    int32_t *offsets;    /* n + 1 entries */
    int32_t *neighbors;  /* 2m entries */
} Graph;

/* All functions return 0 on success and -1 on error, after printing the reason
 * to stderr. On error *out is left empty (safe to graph_free). */

/* Symmetrizes the edge list, drops self-loops, sorts each adjacency list and
 * removes duplicate edges. src/dst hold num_edges endpoints in [0, n). */
int  graph_from_edges(int32_t n, int64_t num_edges, const int32_t *src,
                      const int32_t *dst, Graph *out);
int  graph_write(const Graph *g, const char *path);
int  graph_read(const char *path, Graph *out);
void graph_free(Graph *g);

/* 1 if every vertex is reachable from vertex 0, 0 if not, -1 if out of memory.
 * A plain traversal kept apart from the benchmarked BFS so the generator does
 * not depend on the code it produces inputs for. */
int  graph_is_connected(const Graph *g);

#endif
