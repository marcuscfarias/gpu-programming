#include "generator.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "bfs.h"
#include "rng.h"

#define MIN_DEGREE 8.0
#define MAX_DEGREE 16.0

static int is_connected(const Graph *g) {
    int32_t *level = malloc((size_t)g->n * sizeof *level);
    int32_t *queue = malloc((size_t)g->n * sizeof *queue);
    int connected = level && queue;
    if (connected) {
        bfs_seq(g, 0, level, queue);
        for (int32_t v = 0; v < g->n && connected; v++) connected = level[v] >= 0;
    } else {
        fprintf(stderr, "generator: out of memory for the connectivity check\n");
    }
    free(level);
    free(queue);
    return connected;
}

/* Spanning tree over a random permutation: each vertex links to a random
 * earlier vertex in the permutation, so every vertex is reachable. */
static int add_spanning_tree(Rng *rng, int32_t n, int32_t *src, int32_t *dst) {
    int32_t *perm = malloc((size_t)n * sizeof *perm);
    if (!perm) return -1;
    for (int32_t i = 0; i < n; i++) perm[i] = i;
    for (int32_t i = n - 1; i > 0; i--) {
        int32_t j = (int32_t)rng_bounded(rng, (uint64_t)i + 1);
        int32_t t = perm[i];
        perm[i] = perm[j];
        perm[j] = t;
    }
    for (int32_t i = 1; i < n; i++) {
        src[i - 1] = perm[i];
        dst[i - 1] = perm[rng_bounded(rng, (uint64_t)i)];
    }
    free(perm);
    return 0;
}

int generate_random_connected(int32_t n, uint64_t seed, Graph *out) {
    out->offsets = out->neighbors = NULL;
    if (n < 2) {
        fprintf(stderr, "generator: n must be at least 2 (got %d)\n", n);
        return -1;
    }

    Rng rng;
    rng_seed(&rng, seed);
    const double d = MIN_DEGREE + (MAX_DEGREE - MIN_DEGREE) * rng_double(&rng);
    const int64_t num_edges = llround((double)n * d / 2.0);
    if (2 * num_edges > INT32_MAX) {
        fprintf(stderr, "generator: n=%d with degree %.2f needs %lld arcs, above the int32 limit\n",
                n, d, (long long)(2 * num_edges));
        return -1;
    }

    int32_t *src = malloc((size_t)num_edges * sizeof *src);
    int32_t *dst = malloc((size_t)num_edges * sizeof *dst);
    if (!src || !dst || add_spanning_tree(&rng, n, src, dst) != 0) {
        fprintf(stderr, "generator: out of memory for %lld edges\n", (long long)num_edges);
        free(src);
        free(dst);
        return -1;
    }
    for (int64_t e = n - 1; e < num_edges; e++) {
        int32_t u = (int32_t)rng_bounded(&rng, (uint64_t)n);
        int32_t v = (int32_t)rng_bounded(&rng, (uint64_t)n - 1);
        if (v >= u) v++; /* uniform over v != u, so no self-loops */
        src[e] = u;
        dst[e] = v;
    }

    int rc = graph_from_edges(n, num_edges, src, dst, out);
    free(src);
    free(dst);
    if (rc != 0) return -1;
    out->avg_degree = d;
    out->seed = seed;

    if (!is_connected(out)) {
        fprintf(stderr, "generator: graph with n=%d, seed=%llu is not connected\n", n,
                (unsigned long long)seed);
        graph_free(out);
        return -1;
    }
    return 0;
}
