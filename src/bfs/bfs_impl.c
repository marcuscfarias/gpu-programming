#include "bfs_impl.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bfs.h"

/* O espaço de trabalho do sequencial é a fila, com n posições. */
static void *seq_prepare(const Graph *g) {
    int32_t *queue = malloc((size_t)g->n * sizeof *queue);
    if (!queue) fprintf(stderr, "bfs_seq: out of memory for the queue (n=%d)\n", g->n);
    return queue;
}

static int32_t seq_run(const Graph *g, int32_t source, int32_t *level, void *work) {
    return bfs_seq(g, source, level, work);
}

static const BfsImpl IMPLEMENTATIONS[] = {
    {"seq", seq_prepare, seq_run, free},
    {"cuda", bfs_cuda_prepare, bfs_cuda, bfs_cuda_release},
};

const BfsImpl *bfs_impl_find(const char *name) {
    for (size_t i = 0; i < sizeof IMPLEMENTATIONS / sizeof *IMPLEMENTATIONS; i++)
        if (strcmp(IMPLEMENTATIONS[i].name, name) == 0) return &IMPLEMENTATIONS[i];
    return NULL;
}
