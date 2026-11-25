/* Confere o BFS em CUDA contra o sequencial: mesmo número de níveis e o mesmo
 * level[]. Precisa de uma GPU. */
#include <stdlib.h>
#include <string.h>

#include "bfs/bfs.h"
#include "generator/generator.h"
#include "test_util.h"

static Graph make_graph(int32_t n, int64_t num_edges, const int32_t *src,
                        const int32_t *dst) {
    Graph g;
    CHECK(graph_from_edges(n, num_edges, src, dst, &g) == 0);
    return g;
}

/* Roda o CUDA com um work já preparado e confere contra o sequencial. */
static void expect_same_with_work(const Graph *g, int32_t source, void *work) {
    int32_t *expected = malloc((size_t)g->n * sizeof *expected);
    int32_t *queue = malloc((size_t)g->n * sizeof *queue);
    int32_t *level = malloc((size_t)g->n * sizeof *level);
    int32_t expected_levels = bfs_seq(g, source, expected, queue);
    CHECK(bfs_cuda(g, source, level, work) == expected_levels);
    CHECK(memcmp(level, expected, (size_t)g->n * sizeof *level) == 0);
    free(expected); free(queue); free(level);
}

static void expect_same_as_seq(const Graph *g, int32_t source) {
    void *work = bfs_cuda_prepare(g);
    CHECK(work != NULL);
    if (work) expect_same_with_work(g, source, work);
    bfs_cuda_release(work);
}

static void test_small_graphs(void) {
    const int32_t ps[] = {0, 1, 2, 3}, pd[] = {1, 2, 3, 4};
    Graph path = make_graph(5, 4, ps, pd);
    expect_same_as_seq(&path, 0);
    expect_same_as_seq(&path, 2);
    graph_free(&path);

    const int32_t ss[] = {0, 0, 0, 0, 0}, sd[] = {1, 2, 3, 4, 5};
    Graph star = make_graph(6, 5, ss, sd);
    expect_same_as_seq(&star, 3);
    graph_free(&star);

    const int32_t cs[] = {0, 1, 2, 3, 4, 5}, cd[] = {1, 2, 3, 4, 5, 0};
    Graph cycle = make_graph(6, 6, cs, cd);
    expect_same_as_seq(&cycle, 0);
    graph_free(&cycle);

    int32_t ks[10], kd[10], e = 0;
    for (int32_t u = 0; u < 5; u++)
        for (int32_t v = u + 1; v < 5; v++) { ks[e] = u; kd[e] = v; e++; }
    Graph k5 = make_graph(5, 10, ks, kd);
    expect_same_as_seq(&k5, 4);
    graph_free(&k5);
}

static void test_single_vertex(void) {
    Graph g = make_graph(1, 0, NULL, NULL);
    void *work = bfs_cuda_prepare(&g);
    CHECK(work != NULL);
    int32_t level[1] = {7};
    CHECK(bfs_cuda(&g, 0, level, work) == 1);
    CHECK(level[0] == 0);
    bfs_cuda_release(work);
    graph_free(&g);
}

static void test_unreachable_stays_minus_one(void) {
    const int32_t s[] = {0}, d[] = {1};
    Graph g = make_graph(4, 1, s, d);
    void *work = bfs_cuda_prepare(&g);
    CHECK(work != NULL);
    int32_t level[4];
    CHECK(bfs_cuda(&g, 0, level, work) == 2);
    CHECK(level[0] == 0 && level[1] == 1 && level[2] == -1 && level[3] == -1);
    bfs_cuda_release(work);
    graph_free(&g);
}

/* Vários blocos e n que não é múltiplo de 256. */
static void test_random_graphs(void) {
    const int32_t sizes[] = {1000, 100001};
    for (int i = 0; i < 2; i++) {
        Graph g;
        CHECK(generate_random_connected(sizes[i], 42, &g) == 0);
        expect_same_as_seq(&g, 0);
        graph_free(&g);
    }
}

/* O benchmark reaproveita o work: cada execução tem que reiniciar level[]. */
static void test_reuses_work_with_new_source(void) {
    const int32_t s[] = {0, 1, 2, 3}, d[] = {1, 2, 3, 4};
    Graph g = make_graph(5, 4, s, d);
    void *work = bfs_cuda_prepare(&g);
    CHECK(work != NULL);
    int32_t level[5];
    CHECK(bfs_cuda(&g, 0, level, work) == 5);
    CHECK(bfs_cuda(&g, 2, level, work) == 3);
    CHECK(level[0] == 2 && level[1] == 1 && level[2] == 0 && level[3] == 1 && level[4] == 2);
    bfs_cuda_release(work);
    graph_free(&g);
}

int main(void) {
    test_small_graphs();
    test_single_vertex();
    test_unreachable_stays_minus_one();
    test_random_graphs();
    test_reuses_work_with_new_source();
    TEST_MAIN_END();
}
