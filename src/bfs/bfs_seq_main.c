/* bfs_seq: mede o BFS sequencial (origem = vértice 0) em arquivos de grafo e
 * acrescenta uma linha por grafo a results/seq.csv.
 * Uso: bfs_seq [graph.bin ...] [--reps R] [--save-levels] */
#include <dirent.h>
#include <errno.h>
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#include "bfs.h"
#include "common/timer.h"
#include "validate.h"

#define INPUT_DIR    "inputs"
#define RESULTS_DIR  "results"
#define CSV_PATH     RESULTS_DIR "/seq.csv"
#define CSV_HEADER   "timestamp,file,vertices,edges,seed,levels,reps,median_ms,min_ms,max_ms,valid"
#define SOURCE       0
#define DEFAULT_REPS 5
#define MAX_REPS     1000000L

enum { RUN_OK = 0, RUN_IO_ERROR = 1, RUN_INVALID = 2 };

typedef struct {
    double median, min, max;
} Timing;

static void usage(FILE *out) {
    fprintf(out,
            "usage: bfs_seq [graph.bin ...] [--reps R] [--save-levels]\n"
            "  graph.bin      graphs to run (default: every " INPUT_DIR "/*.bin)\n"
            "  --reps R       timed repetitions after one warm-up (default %d)\n"
            "  --save-levels  write level[] to " RESULTS_DIR "/<graph>.levels.bin\n",
            DEFAULT_REPS);
}

static int cmp_double(const void *a, const void *b) {
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

static int cmp_str(const void *a, const void *b) {
    return strcmp(*(char *const *)a, *(char *const *)b);
}

static const char *base_name(const char *path) {
    const char *slash = strrchr(path, '/');
    return slash ? slash + 1 : path;
}

static int has_bin_suffix(const char *name, size_t len) {
    return len > 4 && strcmp(name + len - 4, ".bin") == 0;
}

/* Lista os arquivos .bin de INPUT_DIR em ordem alfabética. Retorna a quantidade
 * (0 se o diretório não existe ou está vazio) ou -1 se faltar memória. */
static int list_inputs(char ***out) {
    *out = NULL;
    DIR *dir = opendir(INPUT_DIR);
    if (!dir) return 0;
    int count = 0, cap = 0;
    char **files = NULL;
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        size_t len = strlen(entry->d_name);
        if (!has_bin_suffix(entry->d_name, len)) continue;
        if (count == cap) {
            cap = cap ? 2 * cap : 8;
            char **grown = realloc(files, (size_t)cap * sizeof *files);
            if (!grown) break;
            files = grown;
        }
        files[count] = malloc(len + sizeof INPUT_DIR + 1);
        if (!files[count]) break;
        sprintf(files[count++], INPUT_DIR "/%s", entry->d_name);
    }
    int out_of_memory = entry != NULL;
    closedir(dir);
    if (out_of_memory) {
        for (int i = 0; i < count; i++) free(files[i]);
        free(files);
        return -1;
    }
    if (count > 1) qsort(files, (size_t)count, sizeof *files, cmp_str);
    *out = files;
    return count;
}

/* Uma execução de aquecimento e depois reps cronometradas; retorna mediana/mín/máx em ms. */
static Timing time_bfs(const Graph *g, int32_t *level, int32_t *queue, double *samples,
                       int reps, int32_t *num_levels) {
    bfs_seq(g, SOURCE, level, queue);
    for (int r = 0; r < reps; r++) {
        double t0 = now_ms();
        *num_levels = bfs_seq(g, SOURCE, level, queue);
        samples[r] = now_ms() - t0;
    }
    qsort(samples, (size_t)reps, sizeof *samples, cmp_double);
    Timing t = {
        .median = reps % 2 ? samples[reps / 2]
                           : (samples[reps / 2 - 1] + samples[reps / 2]) / 2.0,
        .min = samples[0],
        .max = samples[reps - 1],
    };
    return t;
}

static void print_frontiers(const int32_t *level, int32_t n, int32_t num_levels) {
    int64_t *sizes = calloc((size_t)num_levels, sizeof *sizes);
    if (!sizes) return;
    for (int32_t v = 0; v < n; v++)
        if (level[v] >= 0) sizes[level[v]]++;
    printf("  frontier per level:");
    for (int32_t l = 0; l < num_levels; l++) printf(" %lld", (long long)sizes[l]);
    printf("\n");
    free(sizes);
}

/* Linhas acrescentadas sob outro cabeçalho (por exemplo, de uma versão antiga)
 * misturariam layouts de coluna sem nenhum erro, então um arquivo existente
 * precisa ter exatamente o cabeçalho atual. */
static int csv_header_matches(FILE *f) {
    char first[256];
    rewind(f);
    if (!fgets(first, sizeof first, f)) return 0;
    first[strcspn(first, "\r\n")] = '\0';
    return strcmp(first, CSV_HEADER) == 0;
}

/* Retorna 0 em caso de sucesso, -1 (depois de imprimir o motivo) se a linha não foi gravada. */
static int append_csv(const char *path, const Graph *g, int32_t num_levels, int reps,
                      Timing t, int valid) {
    FILE *f = fopen(CSV_PATH, "a+");
    if (!f) {
        fprintf(stderr, "bfs_seq: cannot open '%s': %s\n", CSV_PATH, strerror(errno));
        return -1;
    }
    fseek(f, 0, SEEK_END);
    if (ftell(f) == 0) {
        fprintf(f, "%s\n", CSV_HEADER);
    } else if (!csv_header_matches(f)) {
        fprintf(stderr,
                "bfs_seq: '%s' has a different header (older format?); move it aside "
                "so a new one is created\n",
                CSV_PATH);
        fclose(f);
        return -1;
    }
    fseek(f, 0, SEEK_END);
    char stamp[32];
    time_t now = time(NULL);
    struct tm utc;
    gmtime_r(&now, &utc);
    strftime(stamp, sizeof stamp, "%Y-%m-%dT%H:%M:%SZ", &utc);
    fprintf(f, "%s,%s,%d,%lld,%llu,%d,%d,%.3f,%.3f,%.3f,%d\n", stamp, base_name(path), g->n,
            (long long)g->m, (unsigned long long)g->seed, num_levels, reps, t.median, t.min,
            t.max, valid);
    if (fclose(f) != 0) {
        fprintf(stderr, "bfs_seq: failed writing '%s': %s\n", CSV_PATH, strerror(errno));
        return -1;
    }
    return 0;
}

/* Retorna 0 em caso de sucesso, -1 (depois de imprimir o motivo) em caso de falha. */
static int save_levels(const char *path, const int32_t *level, int32_t n) {
    char out[512];
    const char *name = base_name(path);
    size_t len = strlen(name);
    if (has_bin_suffix(name, len)) len -= 4;
    snprintf(out, sizeof out, RESULTS_DIR "/%.*s.levels.bin", (int)len, name);
    FILE *f = fopen(out, "wb");
    int ok = f && fwrite(level, sizeof *level, (size_t)n, f) == (size_t)n;
    if (f && fclose(f) != 0) ok = 0;
    if (!ok) {
        fprintf(stderr, "bfs_seq: cannot write '%s': %s\n", out, strerror(errno));
        return -1;
    }
    printf("  levels saved to %s\n", out);
    return 0;
}

static int run_one(const char *path, int reps, int keep_levels) {
    Graph g;
    if (graph_read(path, &g) != 0) return RUN_IO_ERROR;
    int32_t *level = malloc((size_t)g.n * sizeof *level);
    int32_t *queue = malloc((size_t)g.n * sizeof *queue);
    double *samples = malloc((size_t)reps * sizeof *samples);
    if (!level || !queue || !samples) {
        fprintf(stderr, "bfs_seq: out of memory for '%s' (n=%d)\n", path, g.n);
        free(level); free(queue); free(samples); graph_free(&g);
        return RUN_IO_ERROR;
    }

    int32_t num_levels = 0;
    Timing t = time_bfs(&g, level, queue, samples, reps, &num_levels);
    int32_t bad = -1;
    ValidateResult vr = validate_levels(&g, SOURCE, level, &bad);
    uint64_t checksum = levels_checksum(level, g.n);

    printf("%s: n=%d edges=%lld levels=%d\n", base_name(path), g.n, (long long)g.m, num_levels);
    print_frontiers(level, g.n, num_levels);
    printf("  time (ms): median=%.3f min=%.3f max=%.3f (%d reps + 1 warm-up)\n", t.median,
           t.min, t.max, reps);
    printf("  checksum=0x%016llx validation=%s\n", (unsigned long long)checksum,
           validate_result_str(vr));
    if (vr != VALID_OK)
        fprintf(stderr, "bfs_seq: '%s' failed validation at vertex %d: %s\n", path, bad,
                validate_result_str(vr));

    /* Uma medição que não foi registrada é erro de I/O; um resultado inválido
     * tem precedência para nunca ser reportado como mero problema de I/O. */
    int write_failed = append_csv(path, &g, num_levels, reps, t, vr == VALID_OK) != 0;
    if (keep_levels && save_levels(path, level, g.n) != 0) write_failed = 1;
    free(level);
    free(queue);
    free(samples);
    graph_free(&g);
    if (vr != VALID_OK) return RUN_INVALID;
    return write_failed ? RUN_IO_ERROR : RUN_OK;
}

static int parse_reps(const char *arg, int *out) {
    char *end;
    errno = 0;
    long value = strtol(arg, &end, 10);
    if (errno || end == arg || *end != '\0' || value < 1 || value > MAX_REPS) return -1;
    *out = (int)value;
    return 0;
}

int main(int argc, char **argv) {
    static const struct option options[] = {
        {"reps", required_argument, NULL, 'r'},
        {"save-levels", no_argument, NULL, 'l'},
        {"help", no_argument, NULL, 'h'},
        {NULL, 0, NULL, 0},
    };
    int reps = DEFAULT_REPS, keep_levels = 0, opt;
    while ((opt = getopt_long(argc, argv, "", options, NULL)) != -1) {
        switch (opt) {
        case 'r':
            if (parse_reps(optarg, &reps) != 0) {
                fprintf(stderr, "bfs_seq: invalid --reps '%s' (expected an integer in [1, %ld])\n",
                        optarg, MAX_REPS);
                return 1;
            }
            break;
        case 'l': keep_levels = 1; break;
        case 'h': usage(stdout); return 0;
        default: usage(stderr); return 1;
        }
    }

    char **listed = NULL;
    char **files = argv + optind;
    int count = argc - optind;
    if (count == 0) {
        count = list_inputs(&listed);
        if (count < 0) {
            fprintf(stderr, "bfs_seq: out of memory listing " INPUT_DIR "/\n");
            return 1;
        }
        if (count == 0) {
            fprintf(stderr, "bfs_seq: no graphs found in " INPUT_DIR "/ (run bin/gen_graph first)\n");
            return 1;
        }
        files = listed;
    }
    if (mkdir(RESULTS_DIR, 0755) != 0 && errno != EEXIST) {
        fprintf(stderr, "bfs_seq: cannot create '%s': %s\n", RESULTS_DIR, strerror(errno));
        return 1;
    }

    int any_invalid = 0, any_io = 0;
    for (int i = 0; i < count; i++) {
        int rc = run_one(files[i], reps, keep_levels);
        any_invalid |= rc == RUN_INVALID;
        any_io |= rc == RUN_IO_ERROR;
    }
    for (int i = 0; listed && i < count; i++) free(listed[i]);
    free(listed);
    return any_invalid ? 2 : any_io ? 1 : 0;
}
