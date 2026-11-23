#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bfs/bfs.h"
#include "generator/generator.h"
#include "test_util.h"

static int all_reached(const Graph *g) {
    int32_t *level = malloc((size_t)g->n * sizeof *level);
    int32_t *queue = malloc((size_t)g->n * sizeof *queue);
    bfs_seq(g, 0, level, queue);
    int ok = 1;
    for (int32_t v = 0; v < g->n; v++)
        if (level[v] < 0) ok = 0;
    free(level);
    free(queue);
    return ok;
}

/* Sem laços, listas estritamente crescentes (sem repetições), u->v sse v->u. */
static int is_simple_and_symmetric(const Graph *g) {
    for (int32_t u = 0; u < g->n; u++) {
        for (int32_t i = g->offsets[u]; i < g->offsets[u + 1]; i++) {
            int32_t v = g->neighbors[i];
            if (v == u) return 0;
            if (i > g->offsets[u] && g->neighbors[i - 1] >= v) return 0;
            int32_t lo = g->offsets[v], hi = g->offsets[v + 1];
            int found = 0;
            for (int32_t j = lo; j < hi && !found; j++) found = g->neighbors[j] == u;
            if (!found) return 0;
        }
    }
    return 1;
}

static void test_connected_simple(void) {
    Graph g;
    CHECK(generate_random_connected(1000, 42, &g) == 0);
    CHECK(all_reached(&g));
    CHECK(is_simple_and_symmetric(&g));
    graph_free(&g);
}

static void test_degree_range(void) {
    Graph g;
    CHECK(generate_random_connected(1000, 42, &g) == 0);
    CHECK(fabs(g.avg_degree - 8.670903768479057) < 1e-12);
    double real = 2.0 * (double)g.m / g.n;
    CHECK(real >= 7.5 && real <= 16.0);
    CHECK(g.seed == 42);
    graph_free(&g);
}

static int files_equal(const char *a, const char *b) {
    FILE *fa = fopen(a, "rb"), *fb = fopen(b, "rb");
    int equal = fa && fb;
    while (equal) {
        int ca = fgetc(fa), cb = fgetc(fb);
        if (ca != cb) equal = 0;
        if (ca == EOF || cb == EOF) break;
    }
    if (fa) fclose(fa);
    if (fb) fclose(fb);
    return equal;
}

static void test_deterministic(void) {
    Graph a, b;
    CHECK(generate_random_connected(1000, 42, &a) == 0);
    CHECK(generate_random_connected(1000, 42, &b) == 0);
    CHECK(graph_write(&a, "bin/test_tmp_a.bin") == 0);
    CHECK(graph_write(&b, "bin/test_tmp_b.bin") == 0);
    CHECK(files_equal("bin/test_tmp_a.bin", "bin/test_tmp_b.bin"));
    remove("bin/test_tmp_a.bin");
    remove("bin/test_tmp_b.bin");
    graph_free(&a);
    graph_free(&b);
}

static void test_seed_changes_graph(void) {
    Graph a, b;
    CHECK(generate_random_connected(1000, 42, &a) == 0);
    CHECK(generate_random_connected(1000, 7, &b) == 0);
    CHECK(fabs(b.avg_degree - 13.604611857437517) < 1e-12);
    CHECK(a.m != b.m || memcmp(a.neighbors, b.neighbors,
                               (size_t)(2 * a.m) * sizeof *a.neighbors) != 0);
    graph_free(&a);
    graph_free(&b);
}

static void test_degree_independent_of_n(void) {
    Graph a, b;
    CHECK(generate_random_connected(1000, 42, &a) == 0);
    CHECK(generate_random_connected(5000, 42, &b) == 0);
    CHECK(a.avg_degree == b.avg_degree);
    graph_free(&a);
    graph_free(&b);
}

static void test_tiny_n(void) {
    Graph g;
    CHECK(generate_random_connected(2, 42, &g) == 0);
    CHECK(g.m == 1);
    CHECK(all_reached(&g));
    graph_free(&g);
    CHECK(generate_random_connected(1, 42, &g) == -1);
    CHECK(generate_random_connected(0, 42, &g) == -1);
}

int main(void) {
    test_connected_simple();
    test_degree_range();
    test_deterministic();
    test_seed_changes_graph();
    test_degree_independent_of_n();
    test_tiny_n();
    TEST_MAIN_END();
}
