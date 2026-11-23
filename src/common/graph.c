#include "graph.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

/* O arquivo guarda os inteiros na ordem da máquina; os dois alvos (x86-64 no
 * WSL e no Colab) são little-endian, que é o que o formato especifica. */
#if __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
#error "graph file format is little-endian; big-endian hosts are not supported"
#endif

static const char     MAGIC[4]    = {'B', 'F', 'S', 'G'};
static const uint32_t VERSION     = 1;
static const long long HEADER_SIZE = 4 + 4 + 4 + 8 + 8 + 8;

static void graph_clear(Graph *g) { memset(g, 0, sizeof *g); }

void graph_free(Graph *g) {
    free(g->offsets);
    free(g->neighbors);
    graph_clear(g);
}

static int cmp_int32(const void *a, const void *b) {
    int32_t x = *(const int32_t *)a, y = *(const int32_t *)b;
    return (x > y) - (x < y);
}

/* Monta o CSR a partir de uma lista solta de arestas, em quatro fases:
 *   1. conta o grau de cada vértice em offsets[u + 1] (cada aresta conta para
 *      as duas pontas; laços são ignorados);
 *   2. soma acumulada: offsets[u] passa a ser o início da lista de u;
 *   3. preenche neighbors, com cursor[u] apontando a próxima posição livre de u;
 *   4. ordena cada lista e descarta vizinhos repetidos, reescrevendo offsets.
 * As fases 1 a 3 são uma counting sort, O(n + m): evita ordenar o vetor
 * inteiro de arestas; só as listas, de grau 8 a 16, passam pelo qsort. */
int graph_from_edges(int32_t n, int64_t num_edges, const int32_t *src,
                     const int32_t *dst, Graph *out) {
    graph_clear(out);
    if (n < 1 || num_edges < 0) {
        fprintf(stderr, "graph_from_edges: invalid size (n=%d, edges=%lld)\n",
                n, (long long)num_edges);
        return -1;
    }
    if (num_edges > INT32_MAX / 2) {
        fprintf(stderr, "graph_from_edges: %lld edges exceed the int32 arc limit\n",
                (long long)num_edges);
        return -1;
    }
    for (int64_t e = 0; e < num_edges; e++) {
        if (src[e] < 0 || src[e] >= n || dst[e] < 0 || dst[e] >= n) {
            fprintf(stderr, "graph_from_edges: edge %lld (%d,%d) outside [0,%d)\n",
                    (long long)e, src[e], dst[e], n);
            return -1;
        }
    }

    int32_t *offsets = calloc((size_t)n + 1, sizeof *offsets);
    int32_t *cursor = malloc(((size_t)n + 1) * sizeof *cursor);
    int32_t *neighbors = malloc(((size_t)(2 * num_edges) + 1) * sizeof *neighbors);
    if (!offsets || !cursor || !neighbors) {
        fprintf(stderr, "graph_from_edges: out of memory for n=%d, edges=%lld\n",
                n, (long long)num_edges);
        free(offsets); free(cursor); free(neighbors);
        return -1;
    }

    /* Fase 1: grau de cada vértice. */
    for (int64_t e = 0; e < num_edges; e++) {
        if (src[e] == dst[e]) continue;
        offsets[src[e] + 1]++;
        offsets[dst[e] + 1]++;
    }
    /* Fase 2: soma acumulada. */
    for (int32_t u = 0; u < n; u++) offsets[u + 1] += offsets[u];

    /* Fase 3: preenche as listas. */
    memcpy(cursor, offsets, ((size_t)n + 1) * sizeof *cursor);
    for (int64_t e = 0; e < num_edges; e++) {
        if (src[e] == dst[e]) continue;
        neighbors[cursor[src[e]]++] = dst[e];
        neighbors[cursor[dst[e]]++] = src[e];
    }
    free(cursor);

    /* Fase 4: ordena cada lista e depois compacta as repetições no próprio vetor.
     * offsets[u + 1] é lido antes de offsets[u] ser sobrescrito, então os
     * limites antigos continuam disponíveis. */
    int32_t write = 0, start = 0;
    for (int32_t u = 0; u < n; u++) {
        int32_t end = offsets[u + 1];
        qsort(neighbors + start, (size_t)(end - start), sizeof *neighbors, cmp_int32);
        offsets[u] = write;
        for (int32_t i = start; i < end; i++)
            if (i == start || neighbors[i] != neighbors[i - 1])
                neighbors[write++] = neighbors[i];
        start = end;
    }
    offsets[n] = write;

    int32_t *shrunk = realloc(neighbors, ((size_t)write + 1) * sizeof *neighbors);
    out->n = n;
    out->m = write / 2;
    out->offsets = offsets;
    out->neighbors = shrunk ? shrunk : neighbors;
    return 0;
}

static int write_all(FILE *f, const void *data, size_t size, size_t count) {
    return count == 0 || fwrite(data, size, count, f) == count;
}

int graph_write(const Graph *g, const char *path) {
    FILE *f = fopen(path, "wb");
    if (!f) {
        fprintf(stderr, "graph_write: cannot open '%s': %s\n", path, strerror(errno));
        return -1;
    }
    int ok = write_all(f, MAGIC, 1, 4) && write_all(f, &VERSION, sizeof VERSION, 1) &&
             write_all(f, &g->n, sizeof g->n, 1) && write_all(f, &g->m, sizeof g->m, 1) &&
             write_all(f, &g->avg_degree, sizeof g->avg_degree, 1) &&
             write_all(f, &g->seed, sizeof g->seed, 1) &&
             write_all(f, g->offsets, sizeof *g->offsets, (size_t)g->n + 1) &&
             write_all(f, g->neighbors, sizeof *g->neighbors, (size_t)(2 * g->m));
    if (fclose(f) != 0) ok = 0;
    if (!ok) {
        fprintf(stderr, "graph_write: failed writing '%s': %s\n", path, strerror(errno));
        return -1;
    }
    return 0;
}

static int read_all(FILE *f, void *data, size_t size, size_t count) {
    return count == 0 || fread(data, size, count, f) == count;
}

static int fail_read(const char *path, const char *reason, FILE *f, Graph *g) {
    fprintf(stderr, "graph_read: '%s': %s\n", path, reason);
    if (f) fclose(f);
    graph_free(g);
    return -1;
}

/* Recusa arquivos cujos vetores CSR poderiam fazer o BFS ler fora dos limites. */
static int csr_is_consistent(const Graph *g) {
    if (g->offsets[0] != 0 || g->offsets[g->n] != 2 * g->m) return 0;
    for (int32_t u = 0; u < g->n; u++)
        if (g->offsets[u] > g->offsets[u + 1]) return 0;
    for (int64_t i = 0; i < 2 * g->m; i++)
        if (g->neighbors[i] < 0 || g->neighbors[i] >= g->n) return 0;
    return 1;
}

int graph_read(const char *path, Graph *out) {
    graph_clear(out);
    struct stat st;
    if (stat(path, &st) != 0) return fail_read(path, strerror(errno), NULL, out);
    FILE *f = fopen(path, "rb");
    if (!f) return fail_read(path, strerror(errno), NULL, out);

    char magic[4];
    uint32_t version;
    if (!read_all(f, magic, 1, 4) || !read_all(f, &version, sizeof version, 1) ||
        !read_all(f, &out->n, sizeof out->n, 1) || !read_all(f, &out->m, sizeof out->m, 1) ||
        !read_all(f, &out->avg_degree, sizeof out->avg_degree, 1) ||
        !read_all(f, &out->seed, sizeof out->seed, 1))
        return fail_read(path, "file too short for the header", f, out);
    if (memcmp(magic, MAGIC, 4) != 0)
        return fail_read(path, "not a graph file (bad magic, expected \"BFSG\")", f, out);
    if (version != VERSION)
        return fail_read(path, "unsupported format version", f, out);
    if (out->n < 1 || out->m < 0 || out->m > INT32_MAX / 2)
        return fail_read(path, "header has invalid n or m", f, out);

    long long expected = HEADER_SIZE + 4LL * (out->n + 1LL) + 8LL * out->m;
    if ((long long)st.st_size != expected) {
        char reason[128];
        snprintf(reason, sizeof reason, "size is %lld bytes, header implies %lld (truncated?)",
                 (long long)st.st_size, expected);
        return fail_read(path, reason, f, out);
    }

    out->offsets = malloc(((size_t)out->n + 1) * sizeof *out->offsets);
    out->neighbors = malloc(((size_t)(2 * out->m) + 1) * sizeof *out->neighbors);
    if (!out->offsets || !out->neighbors)
        return fail_read(path, "out of memory", f, out);
    if (!read_all(f, out->offsets, sizeof *out->offsets, (size_t)out->n + 1) ||
        !read_all(f, out->neighbors, sizeof *out->neighbors, (size_t)(2 * out->m)))
        return fail_read(path, "read error", f, out);
    fclose(f);
    if (!csr_is_consistent(out))
        return fail_read(path, "corrupted CSR arrays", NULL, out);
    return 0;
}

int graph_is_connected(const Graph *g) {
    unsigned char *seen = calloc((size_t)g->n, sizeof *seen);
    int32_t *stack = malloc((size_t)g->n * sizeof *stack);
    if (!seen || !stack) {
        fprintf(stderr, "graph_is_connected: out of memory for n=%d\n", g->n);
        free(seen);
        free(stack);
        return -1;
    }
    int32_t top = 0, reached = 1;
    seen[0] = 1;
    stack[top++] = 0;
    while (top > 0) {
        const int32_t u = stack[--top];
        for (int32_t i = g->offsets[u]; i < g->offsets[u + 1]; i++) {
            const int32_t v = g->neighbors[i];
            if (!seen[v]) {
                seen[v] = 1;
                reached++;
                stack[top++] = v;
            }
        }
    }
    free(seen);
    free(stack);
    return reached == g->n;
}
