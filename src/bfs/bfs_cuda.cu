/* BFS em CUDA, abordagem A: síncrono por nível, como o bfs_seq. O host lança um
 * kernel por nível com uma thread por vértice; só as threads cujo vértice está
 * no nível atual percorrem os vizinhos. O fim de cada kernel é a barreira entre
 * níveis, o que garante o mesmo level[] do sequencial. */
#include "bfs.h"

#include <cstdio>
#include <cstdlib>

#include <cuda_runtime.h>

#define BLOCK_SIZE 256

/* Espaço de trabalho: o grafo e os vetores do BFS, todos na memória da GPU. */
struct CudaWork {
    int32_t  n;
    int32_t *offsets;    /* n + 1 posições */
    int32_t *neighbors;  /* 2m posições */
    int32_t *level;      /* n posições */
    int32_t *changed;    /* 1 se o kernel descobriu algum vértice */
};

/* Imprime o erro com a etapa em que aconteceu e diz se houve erro. */
static bool failed(cudaError_t err, const char *step) {
    if (err == cudaSuccess) return false;
    fprintf(stderr, "bfs_cuda: %s: %s\n", step, cudaGetErrorString(err));
    return true;
}

__global__ void bfs_level_vertex(const int32_t *offsets, const int32_t *neighbors,
                                 int32_t *level, int32_t n, int32_t depth,
                                 int32_t *changed) {
    int32_t v = blockIdx.x * blockDim.x + threadIdx.x;      /* uma thread por vértice */
    if (v >= n || level[v] != depth) return;                /* fora da fronteira */
    int32_t start = offsets[v], end = offsets[v + 1];
    for (int32_t i = start; i < end; i++) {
        int32_t w = neighbors[i];
        if (level[w] == -1) {
            /* Várias threads podem achar o mesmo w ao mesmo tempo, mas todas
             * escrevem depth + 1: a corrida não muda o resultado, então não
             * precisa de operação atômica. O mesmo vale para changed. */
            level[w] = depth + 1;
            *changed = 1;
        }
    }
}

void bfs_cuda_release(void *work) {
    CudaWork *w = static_cast<CudaWork *>(work);
    if (!w) return;
    cudaFree(w->offsets);                                   /* cudaFree(NULL) não faz nada */
    cudaFree(w->neighbors);
    cudaFree(w->level);
    cudaFree(w->changed);
    free(w);
}

void *bfs_cuda_prepare(const Graph *g) {
    CudaWork *w = static_cast<CudaWork *>(calloc(1, sizeof *w));
    if (!w) {
        fprintf(stderr, "bfs_cuda: out of memory for the workspace\n");
        return NULL;
    }
    w->n = g->n;
    const size_t offsets_bytes = ((size_t)g->n + 1) * sizeof(int32_t);
    const size_t neighbors_bytes = (size_t)g->offsets[g->n] * sizeof(int32_t);
    /* aloca a VRAM e copia o grafo uma única vez; as execuções só o leem */
    if (failed(cudaMalloc(&w->offsets, offsets_bytes), "allocate offsets") ||
        failed(cudaMalloc(&w->neighbors, neighbors_bytes), "allocate neighbors") ||
        failed(cudaMalloc(&w->level, (size_t)g->n * sizeof(int32_t)), "allocate level") ||
        failed(cudaMalloc(&w->changed, sizeof(int32_t)), "allocate changed") ||
        failed(cudaMemcpy(w->offsets, g->offsets, offsets_bytes, cudaMemcpyHostToDevice),
               "copy offsets to the GPU") ||
        failed(cudaMemcpy(w->neighbors, g->neighbors, neighbors_bytes, cudaMemcpyHostToDevice),
               "copy neighbors to the GPU")) {
        bfs_cuda_release(w);
        return NULL;
    }
    return w;
}

int32_t bfs_cuda(const Graph *g, int32_t source, int32_t *level, void *work) {
    (void)g;                                                /* o grafo já está em work */
    CudaWork *w = static_cast<CudaWork *>(work);
    const size_t level_bytes = (size_t)w->n * sizeof(int32_t);
    const int32_t zero = 0;
    /* reinicia level[] na GPU: -1 em tudo (bytes 0xFF) e 0 na origem */
    if (failed(cudaMemset(w->level, 0xFF, level_bytes), "reset level") ||
        failed(cudaMemcpy(w->level + source, &zero, sizeof zero, cudaMemcpyHostToDevice),
               "mark the source"))
        return -1;

    const int32_t blocks = (w->n + BLOCK_SIZE - 1) / BLOCK_SIZE;
    int32_t depth = 0, changed = 1;
    while (changed) {                                       /* um kernel por nível */
        changed = 0;
        if (failed(cudaMemcpy(w->changed, &changed, sizeof changed, cudaMemcpyHostToDevice),
                   "reset changed"))
            return -1;
        bfs_level_vertex<<<blocks, BLOCK_SIZE>>>(w->offsets, w->neighbors, w->level, w->n,
                                                  depth, w->changed);
        /* a cópia de changed espera o kernel terminar: é a barreira entre níveis */
        if (failed(cudaGetLastError(), "launch the level kernel") ||
            failed(cudaMemcpy(&changed, w->changed, sizeof changed, cudaMemcpyDeviceToHost),
                   "read changed"))
            return -1;
        depth++;
    }
    if (failed(cudaMemcpy(level, w->level, level_bytes, cudaMemcpyDeviceToHost),
               "copy level back"))
        return -1;
    return depth;                                           /* o último kernel não achou ninguém */
}
