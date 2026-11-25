#include <stdlib.h>
#include <string.h>

#include "bfs/bfs.h"
#include "evaluation/validate.h"
#include "test_util.h"

static Graph make_graph(int32_t n, int64_t num_edges, const int32_t *src,
                        const int32_t *dst) {
    Graph g;
    CHECK(graph_from_edges(n, num_edges, src, dst, &g) == 0);
    return g;
}

/* Executa o BFS, confere os níveis e o número de níveis esperados e se o
 * validador aceita o resultado. */
static void expect_bfs(const Graph *g, int32_t source, const int32_t *expected,
                       int32_t expected_levels) {
    int32_t *level = malloc((size_t)g->n * sizeof *level);
    int32_t *queue = malloc((size_t)g->n * sizeof *queue);
    CHECK(bfs_seq(g, source, level, queue) == expected_levels);
    CHECK(memcmp(level, expected, (size_t)g->n * sizeof *level) == 0);
    CHECK(validate_levels(g, source, level, NULL) == VALID_OK);
    free(level);
    free(queue);
}

static void test_path(void) {
    const int32_t s[] = {0, 1, 2, 3}, d[] = {1, 2, 3, 4};
    Graph g = make_graph(5, 4, s, d);
    expect_bfs(&g, 0, (const int32_t[]){0, 1, 2, 3, 4}, 5);
    expect_bfs(&g, 2, (const int32_t[]){2, 1, 0, 1, 2}, 3);
    graph_free(&g);
}

static void test_star(void) {
    const int32_t s[] = {0, 0, 0, 0, 0}, d[] = {1, 2, 3, 4, 5};
    Graph g = make_graph(6, 5, s, d);
    expect_bfs(&g, 3, (const int32_t[]){1, 2, 2, 0, 2, 2}, 3);
    graph_free(&g);
}

static void test_cycle(void) {
    const int32_t s[] = {0, 1, 2, 3, 4, 5}, d[] = {1, 2, 3, 4, 5, 0};
    Graph g = make_graph(6, 6, s, d);
    expect_bfs(&g, 0, (const int32_t[]){0, 1, 2, 3, 2, 1}, 4);
    graph_free(&g);
}

static void test_complete_k5(void) {
    int32_t s[10], d[10], e = 0;
    for (int32_t u = 0; u < 5; u++)
        for (int32_t v = u + 1; v < 5; v++) { s[e] = u; d[e] = v; e++; }
    Graph g = make_graph(5, 10, s, d);
    expect_bfs(&g, 4, (const int32_t[]){1, 1, 1, 1, 0}, 2);
    graph_free(&g);
}

static void test_single_vertex(void) {
    Graph g = make_graph(1, 0, NULL, NULL);
    expect_bfs(&g, 0, (const int32_t[]){0}, 1);
    graph_free(&g);
}

static void test_two_vertices(void) {
    const int32_t s[] = {0}, d[] = {1};
    Graph g = make_graph(2, 1, s, d);
    expect_bfs(&g, 1, (const int32_t[]){1, 0}, 2);
    graph_free(&g);
}

static void test_validator_rejects_wrong_levels(void) {
    const int32_t ts[] = {0, 1, 2}, td[] = {1, 2, 0};
    Graph tri = make_graph(3, 3, ts, td);
    int32_t bad = -1;
    CHECK(validate_levels(&tri, 0, (const int32_t[]){1, 1, 1}, &bad) == VALID_BAD_SOURCE);
    CHECK(validate_levels(&tri, 0, (const int32_t[]){0, 1, -1}, &bad) == VALID_UNREACHED);
    CHECK(bad == 2);
    /* [0,1,2] passa nas regras 1 a 3, mas a aresta 0-2 é um atalho. */
    CHECK(validate_levels(&tri, 0, (const int32_t[]){0, 1, 2}, &bad) == VALID_BAD_EDGE);
    CHECK(bad == 0 || bad == 2);
    graph_free(&tri);

    const int32_t ps[] = {0, 1}, pd[] = {1, 2};
    Graph path = make_graph(3, 2, ps, pd);
    CHECK(validate_levels(&path, 0, (const int32_t[]){0, 1, 1}, &bad) == VALID_NO_PARENT);
    CHECK(bad == 2);
    graph_free(&path);
}

static void test_checksum(void) {
    CHECK(levels_checksum((const int32_t[]){0, 1, 1, 2, 2, 3}, 6) == 0x3b2fbef3e10d5c26ULL);
    CHECK(levels_checksum((const int32_t[]){0, 1, 1, 2, 2, 4}, 6) == 0x1b4a62ca3200ad51ULL);
}

int main(void) {
    test_path();
    test_star();
    test_cycle();
    test_complete_k5();
    test_single_vertex();
    test_two_vertices();
    test_validator_rejects_wrong_levels();
    test_checksum();
    TEST_MAIN_END();
}
