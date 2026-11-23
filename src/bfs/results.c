#include "results.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#include "graph_files.h"

#define CSV_HEADER \
    "timestamp,file,vertices,edges,seed,levels,reps,median_ms,min_ms,max_ms,valid"

int results_create_dir(void) {
    if (mkdir(RESULTS_DIR, 0755) == 0 || errno == EEXIST) return 0;
    fprintf(stderr, "bfs_seq: cannot create '%s': %s\n", RESULTS_DIR, strerror(errno));
    return -1;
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

static void utc_timestamp(char *out, size_t size) {
    time_t now = time(NULL);
    struct tm utc;
    gmtime_r(&now, &utc);
    strftime(out, size, "%Y-%m-%dT%H:%M:%SZ", &utc);
}

int results_append_csv(const char *graph_name, const Graph *g, const Benchmark *b, int valid) {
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
    utc_timestamp(stamp, sizeof stamp);
    fprintf(f, "%s,%s,%d,%lld,%llu,%d,%d,%.3f,%.3f,%.3f,%d\n", stamp, graph_name, g->n,
            (long long)g->m, (unsigned long long)g->seed, b->num_levels, b->reps,
            b->timing.median_ms, b->timing.min_ms, b->timing.max_ms, valid);
    if (fclose(f) != 0) {
        fprintf(stderr, "bfs_seq: failed writing '%s': %s\n", CSV_PATH, strerror(errno));
        return -1;
    }
    return 0;
}

int results_save_levels(const char *graph_name, const int32_t *level, int32_t n) {
    char path[512];
    snprintf(path, sizeof path, RESULTS_DIR "/%.*s.levels.bin",
             (int)graph_file_stem_length(graph_name), graph_name);
    FILE *f = fopen(path, "wb");
    int ok = f && fwrite(level, sizeof *level, (size_t)n, f) == (size_t)n;
    if (f && fclose(f) != 0) ok = 0;
    if (!ok) {
        fprintf(stderr, "bfs_seq: cannot write '%s': %s\n", path, strerror(errno));
        return -1;
    }
    printf("  levels saved to %s\n", path);
    return 0;
}
