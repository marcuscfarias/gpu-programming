/* gen_graph: grava grafos aleatórios conexos em inputs/graph_<n>_s<seed>.bin.
 * Uso: gen_graph [n ...] */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "generator.h"
#include "common/timer.h"

#define INPUT_DIR    "inputs"
#define SEED         42ULL
/* Maior n para o qual 2m cabe em int32 mesmo com grau 16. */
#define MAX_VERTICES 134217727L

static const int32_t DEFAULT_SIZES[] = {2000000, 8000000, 16000000};

static int parse_vertex_count(const char *arg, int32_t *out) {
    char *end;
    errno = 0;
    long value = strtol(arg, &end, 10);
    if (errno || end == arg || *end != '\0' || value < 2 || value > MAX_VERTICES) return -1;
    *out = (int32_t)value;
    return 0;
}

static int ensure_dir(const char *path) {
    if (mkdir(path, 0755) == 0 || errno == EEXIST) return 0;
    fprintf(stderr, "gen_graph: cannot create directory '%s': %s\n", path, strerror(errno));
    return -1;
}

/* Grava em <path>.tmp e depois renomeia, para que uma execução interrompida
 * nunca deixe um .bin parcial que o bfs_seq leria. */
static int generate_one(int32_t n) {
    char path[256], tmp[272];
    snprintf(path, sizeof path, INPUT_DIR "/graph_%d_s%llu.bin", n, (unsigned long long)SEED);
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    double t0 = now_ms();
    Graph g;
    if (generate_random_connected(n, SEED, &g) != 0) return -1;
    double gen_s = (now_ms() - t0) / 1e3;
    int rc = graph_write(&g, tmp);
    if (rc == 0 && rename(tmp, path) != 0) {
        fprintf(stderr, "gen_graph: cannot rename '%s' to '%s': %s\n", tmp, path, strerror(errno));
        rc = -1;
    }
    if (rc != 0) {
        remove(tmp);
    } else {
        printf("generated %s: n=%d m=%lld target_degree=%.3f avg_degree=%.3f time=%.2fs\n",
               path, g.n, (long long)g.m, g.avg_degree, 2.0 * (double)g.m / g.n, gen_s);
    }
    graph_free(&g);
    return rc;
}

int main(int argc, char **argv) {
    /* Valida todos os tamanhos antes de gerar qualquer grafo. */
    int count = argc - 1;
    const int32_t *sizes = DEFAULT_SIZES;
    int32_t *parsed = NULL;
    if (count == 0) {
        count = (int)(sizeof DEFAULT_SIZES / sizeof DEFAULT_SIZES[0]);
    } else {
        parsed = malloc((size_t)count * sizeof *parsed);
        if (!parsed) return 1;
        for (int i = 0; i < count; i++) {
            if (parse_vertex_count(argv[1 + i], &parsed[i]) != 0) {
                fprintf(stderr, "gen_graph: invalid vertex count '%s' (expected an integer in [2, %ld])\n",
                        argv[1 + i], MAX_VERTICES);
                free(parsed);
                return 1;
            }
        }
        sizes = parsed;
    }

    int status = ensure_dir(INPUT_DIR) == 0 ? 0 : 1;
    for (int i = 0; i < count && status == 0; i++)
        if (generate_one(sizes[i]) != 0) status = 1;
    free(parsed);
    return status;
}
