#include <stdio.h>
#include <string.h>

#include "common/graph.h"
#include "test_util.h"

#define TMP_PATH "bin/test_tmp_graph.bin"

static int arrays_equal(const int32_t *a, const int32_t *b, int64_t len) {
    return memcmp(a, b, (size_t)len * sizeof(int32_t)) == 0;
}

static void test_build_dedup(void) {
    const int32_t src[] = {0, 1, 0, 2, 1};
    const int32_t dst[] = {1, 0, 1, 2, 3};
    Graph g;
    CHECK(graph_from_edges(4, 5, src, dst, &g) == 0);
    const int32_t offsets[] = {0, 1, 3, 3, 4};
    const int32_t neighbors[] = {1, 0, 3, 1};
    CHECK(g.n == 4);
    CHECK(g.m == 2);
    CHECK(arrays_equal(g.offsets, offsets, 5));
    CHECK(arrays_equal(g.neighbors, neighbors, 4));
    graph_free(&g);
}

static void test_symmetric_sorted(void) {
    const int32_t src[] = {4, 0, 2, 5, 1, 3};
    const int32_t dst[] = {0, 3, 5, 1, 4, 2};
    Graph g;
    CHECK(graph_from_edges(6, 6, src, dst, &g) == 0);
    CHECK(g.m == 6);
    int symmetric = 1, sorted = 1;
    for (int32_t u = 0; u < g.n; u++) {
        for (int32_t i = g.offsets[u]; i < g.offsets[u + 1]; i++) {
            int32_t v = g.neighbors[i];
            if (i > g.offsets[u] && g.neighbors[i - 1] >= v) sorted = 0;
            int found = 0;
            for (int32_t j = g.offsets[v]; j < g.offsets[v + 1]; j++)
                if (g.neighbors[j] == u) found = 1;
            if (!found) symmetric = 0;
        }
    }
    CHECK(symmetric);
    CHECK(sorted);
    graph_free(&g);
}

static void test_rejects_bad_ids(void) {
    const int32_t src[] = {0};
    const int32_t dst[] = {5};
    Graph g;
    CHECK(graph_from_edges(4, 1, src, dst, &g) == -1);
}

static void build_sample(Graph *g) {
    const int32_t src[] = {0, 1, 2};
    const int32_t dst[] = {1, 2, 0};
    graph_from_edges(3, 3, src, dst, g);
    g->avg_degree = 9.5;
    g->seed = 1234;
}

static void test_roundtrip(void) {
    Graph g, r;
    build_sample(&g);
    CHECK(graph_write(&g, TMP_PATH) == 0);
    CHECK(graph_read(TMP_PATH, &r) == 0);
    CHECK(r.n == g.n);
    CHECK(r.m == g.m);
    CHECK(r.avg_degree == g.avg_degree);
    CHECK(r.seed == g.seed);
    CHECK(arrays_equal(r.offsets, g.offsets, g.n + 1));
    CHECK(arrays_equal(r.neighbors, g.neighbors, 2 * g.m));
    graph_free(&g);
    graph_free(&r);
}

static void test_read_bad_magic(void) {
    Graph g, r;
    build_sample(&g);
    graph_write(&g, TMP_PATH);
    graph_free(&g);
    FILE *f = fopen(TMP_PATH, "r+b");
    fwrite("XXXX", 1, 4, f);
    fclose(f);
    CHECK(graph_read(TMP_PATH, &r) == -1);
}

static void test_read_truncated(void) {
    Graph g, r;
    build_sample(&g);
    graph_write(&g, TMP_PATH);
    graph_free(&g);
    FILE *f = fopen(TMP_PATH, "rb");
    char buf[256];
    size_t len = fread(buf, 1, sizeof buf, f);
    fclose(f);
    f = fopen(TMP_PATH, "wb");
    fwrite(buf, 1, len - 10, f);
    fclose(f);
    CHECK(graph_read(TMP_PATH, &r) == -1);
}

static void test_read_missing(void) {
    Graph r;
    CHECK(graph_read("bin/does_not_exist.bin", &r) == -1);
}

/* Um cabeçalho corrompido com m enorme deve ser recusado antes de qualquer
 * conta de tamanho: 2*m e 8*m estourariam e deixariam a checagem passar. */
static void test_read_huge_m(void) {
    FILE *f = fopen(TMP_PATH, "wb");
    const uint32_t version = 1;
    const int32_t n = 1, offsets[2] = {0, 0};
    const int64_t m = (int64_t)1 << 62;
    const double d = 8.0;
    const uint64_t seed = 42;
    fwrite("BFSG", 1, 4, f);
    fwrite(&version, sizeof version, 1, f);
    fwrite(&n, sizeof n, 1, f);
    fwrite(&m, sizeof m, 1, f);
    fwrite(&d, sizeof d, 1, f);
    fwrite(&seed, sizeof seed, 1, f);
    fwrite(offsets, sizeof offsets[0], 2, f);
    fclose(f);
    Graph r;
    CHECK(graph_read(TMP_PATH, &r) == -1);
}

static void test_is_connected(void) {
    Graph g;
    const int32_t path_src[] = {0, 1, 2}, path_dst[] = {1, 2, 3};
    CHECK(graph_from_edges(4, 3, path_src, path_dst, &g) == 0);
    CHECK(graph_is_connected(&g) == 1);
    graph_free(&g);

    /* {0,1} e {2,3} são componentes separados. */
    const int32_t split_src[] = {0, 2}, split_dst[] = {1, 3};
    CHECK(graph_from_edges(4, 2, split_src, split_dst, &g) == 0);
    CHECK(graph_is_connected(&g) == 0);
    graph_free(&g);

    CHECK(graph_from_edges(1, 0, NULL, NULL, &g) == 0);
    CHECK(graph_is_connected(&g) == 1);
    graph_free(&g);
}

int main(void) {
    test_build_dedup();
    test_symmetric_sorted();
    test_rejects_bad_ids();
    test_roundtrip();
    test_read_bad_magic();
    test_read_truncated();
    test_read_missing();
    test_read_huge_m();
    test_is_connected();
    remove(TMP_PATH);
    TEST_MAIN_END();
}
