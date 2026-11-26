#include <string.h>

#include "bfs/bfs_impl.h"
#include "test_util.h"

static void test_finds_seq(void) {
    const BfsImpl *impl = bfs_impl_find("seq");
    CHECK(impl != NULL);
    CHECK(impl && strcmp(impl->name, "seq") == 0);
}

static void test_unknown_name_is_null(void) {
    CHECK(bfs_impl_find("xyz") == NULL);
}

/* prepare, run e release do seq funcionam juntos num caminho de 4 vértices. */
static void test_seq_runs_through_the_table(void) {
    const int32_t src[] = {0, 1, 2}, dst[] = {1, 2, 3};
    Graph g;
    CHECK(graph_from_edges(4, 3, src, dst, &g) == 0);
    const BfsImpl *impl = bfs_impl_find("seq");
    void *work = impl->prepare(&g);
    CHECK(work != NULL);
    int32_t level[4];
    CHECK(impl->run(&g, 0, level, work) == 4);
    CHECK(level[0] == 0 && level[1] == 1 && level[2] == 2 && level[3] == 3);
    impl->release(work);
    graph_free(&g);
}

int main(void) {
    test_finds_seq();
    test_unknown_name_is_null();
    test_seq_runs_through_the_table();
    TEST_MAIN_END();
}
