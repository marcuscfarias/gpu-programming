/* gen_graph: grava grafos aleatórios conexos em inputs/graph_<n>_s<seed>.bin.
 * Uso: gen_graph [n ...] [--seed S] [--force] */
#include <errno.h>
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "generator.h"
#include "common/timer.h"

#define INPUT_DIR    "inputs"
#define DEFAULT_SEED 42ULL
/* Maior n para o qual 2m cabe em int32 mesmo com grau 16. */
#define MAX_VERTICES 134217727L

static const int32_t DEFAULT_SIZES[] = {2000000, 8000000, 16000000};

static void usage(FILE *out) {
    fprintf(out,
            "usage: gen_graph [n ...] [--seed S] [--force]\n"
            "  n        vertex count, integer in [2, %ld]; default: 2000000 8000000 16000000\n"
            "  --seed   random seed (default %llu)\n"
            "  --force  regenerate graphs that already exist in " INPUT_DIR "/\n",
            MAX_VERTICES, DEFAULT_SEED);
}

static int parse_vertex_count(const char *arg, int32_t *out) {
    char *end;
    errno = 0;
    long value = strtol(arg, &end, 10);
    if (errno || end == arg || *end != '\0' || value < 2 || value > MAX_VERTICES) return -1;
    *out = (int32_t)value;
    return 0;
}

static int parse_seed(const char *arg, uint64_t *out) {
    char *end;
    errno = 0;
    unsigned long long value = strtoull(arg, &end, 10);
    if (errno || end == arg || *end != '\0' || arg[0] == '-') return -1;
    *out = value;
    return 0;
}

static int ensure_dir(const char *path) {
    if (mkdir(path, 0755) == 0 || errno == EEXIST) return 0;
    fprintf(stderr, "gen_graph: cannot create directory '%s': %s\n", path, strerror(errno));
    return -1;
}

/* Grava em <path>.tmp e depois renomeia, para que uma execução interrompida
 * nunca deixe um .bin parcial que o bfs_seq leria. */
static int generate_one(int32_t n, uint64_t seed, int force) {
    char path[256], tmp[272];
    snprintf(path, sizeof path, INPUT_DIR "/graph_%d_s%llu.bin", n, (unsigned long long)seed);
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    if (!force && access(path, F_OK) == 0) {
        printf("skip: %s already exists (use --force to regenerate)\n", path);
        return 0;
    }

    double t0 = now_ms();
    Graph g;
    if (generate_random_connected(n, seed, &g) != 0) return -1;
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
    static const struct option options[] = {
        {"seed", required_argument, NULL, 's'},
        {"force", no_argument, NULL, 'f'},
        {"help", no_argument, NULL, 'h'},
        {NULL, 0, NULL, 0},
    };
    uint64_t seed = DEFAULT_SEED;
    int force = 0, opt;
    while ((opt = getopt_long(argc, argv, "", options, NULL)) != -1) {
        switch (opt) {
        case 's':
            if (parse_seed(optarg, &seed) != 0) {
                fprintf(stderr, "gen_graph: invalid seed '%s'\n", optarg);
                return 1;
            }
            break;
        case 'f': force = 1; break;
        case 'h': usage(stdout); return 0;
        default: usage(stderr); return 1;
        }
    }

    /* Valida todos os tamanhos antes de gerar qualquer grafo. */
    int count = argc - optind;
    const int32_t *sizes = DEFAULT_SIZES;
    int32_t *parsed = NULL;
    if (count == 0) {
        count = (int)(sizeof DEFAULT_SIZES / sizeof DEFAULT_SIZES[0]);
    } else {
        parsed = malloc((size_t)count * sizeof *parsed);
        if (!parsed) return 1;
        for (int i = 0; i < count; i++) {
            if (parse_vertex_count(argv[optind + i], &parsed[i]) != 0) {
                fprintf(stderr, "gen_graph: invalid vertex count '%s' (expected an integer in [2, %ld])\n",
                        argv[optind + i], MAX_VERTICES);
                free(parsed);
                return 1;
            }
        }
        sizes = parsed;
    }

    int status = ensure_dir(INPUT_DIR) == 0 ? 0 : 1;
    for (int i = 0; i < count && status == 0; i++)
        if (generate_one(sizes[i], seed, force) != 0) status = 1;
    free(parsed);
    return status;
}
