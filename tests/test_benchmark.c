#include <stdlib.h>

#include "bfs/bfs.h"
#include "evaluation/benchmark.h"
#include "test_util.h"

static void test_summary_odd_count(void) {
    double samples[] = {5.0, 1.0, 3.0};
    Timing t = timing_summarize(samples, 3);
    CHECK(t.median_ms == 3.0);
    CHECK(t.min_ms == 1.0);
    CHECK(t.max_ms == 5.0);
}

/* Com quantidade par, a mediana é a média dos dois valores centrais. */
static void test_summary_even_count(void) {
    double samples[] = {4.0, 1.0, 2.0, 8.0};
    Timing t = timing_summarize(samples, 4);
    CHECK(t.median_ms == 3.0);
    CHECK(t.min_ms == 1.0);
    CHECK(t.max_ms == 8.0);
}

static void test_summary_single_sample(void) {
    double samples[] = {2.5};
    Timing t = timing_summarize(samples, 1);
    CHECK(t.median_ms == 2.5 && t.min_ms == 2.5 && t.max_ms == 2.5);
}

static void test_benchmark_keeps_last_result(void) {
    const int32_t src[] = {0, 1, 2}, dst[] = {1, 2, 3};
    Graph g;
    CHECK(graph_from_edges(4, 3, src, dst, &g) == 0);
    int32_t level[4], queue[4];
    double samples[3];
    Benchmark b = benchmark_bfs(bfs_seq, &g, 0, 3, level, queue, samples);
    CHECK(b.reps == 3);
    CHECK(b.num_levels == 4);
    CHECK(level[0] == 0 && level[1] == 1 && level[2] == 2 && level[3] == 3);
    CHECK(b.timing.min_ms >= 0.0);
    CHECK(b.timing.min_ms <= b.timing.median_ms && b.timing.median_ms <= b.timing.max_ms);
    graph_free(&g);
}

int main(void) {
    test_summary_odd_count();
    test_summary_even_count();
    test_summary_single_sample();
    test_benchmark_keeps_last_result();
    TEST_MAIN_END();
}
