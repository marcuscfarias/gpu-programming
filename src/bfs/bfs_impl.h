#ifndef BFS_IMPL_H
#define BFS_IMPL_H

#include "common/graph.h"
#include "evaluation/benchmark.h"

/* Uma implementação do BFS que a main pode escolher com --impl. O espaço de
 * trabalho (work) é preparado fora da medição e passado a cada execução. */
typedef struct {
    const char *name;                   /* valor de --impl e da coluna impl */
    void *(*prepare)(const Graph *g);   /* aloca o work fora da medição; NULL em erro */
    BfsFunction run;
    void (*release)(void *work);        /* aceita NULL */
} BfsImpl;

/* A implementação com esse nome, ou NULL se não existir. */
const BfsImpl *bfs_impl_find(const char *name);

#endif
