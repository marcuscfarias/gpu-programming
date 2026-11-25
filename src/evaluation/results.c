#include "results.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#define CSV_HEADER \
    "timestamp,impl,file,n,m,avg_degree,seed,levels,reps,median_ms,min_ms,max_ms,checksum,valid"

int results_create_dir(void) {
    if (mkdir(RESULTS_DIR, 0755) == 0 || errno == EEXIST) return 0;
    fprintf(stderr, "results: cannot create '%s': %s\n", RESULTS_DIR, strerror(errno));
    return -1;
}

static void utc_timestamp(char *out, size_t size) {
    time_t now = time(NULL);
    struct tm utc;
    gmtime_r(&now, &utc);
    strftime(out, size, "%Y-%m-%dT%H:%M:%SZ", &utc);
}

int results_append_csv(const char *csv_path, const char *impl, const char *graph_name,
                       const Graph *g, const Benchmark *b, uint64_t checksum, int valid) {
    FILE *f = fopen(csv_path, "a");
    if (!f) {
        fprintf(stderr, "results: cannot open '%s': %s\n", csv_path, strerror(errno));
        return -1;
    }
    fseek(f, 0, SEEK_END);
    if (ftell(f) == 0) fprintf(f, "%s\n", CSV_HEADER);
    char stamp[32];
    utc_timestamp(stamp, sizeof stamp);
    /* avg_degree é o grau médio real (2m/n), não o grau-alvo do gerador. Duas
     * casas decimais: com três, "6.400" seria lido como milhar em português. */
    fprintf(f, "%s,%s,%s,%d,%lld,%.2f,%llu,%d,%d,%.2f,%.2f,%.2f,0x%016llx,%d\n", stamp,
            impl, graph_name, g->n, (long long)g->m, 2.0 * (double)g->m / g->n,
            (unsigned long long)g->seed, b->num_levels, b->reps, b->timing.median_ms,
            b->timing.min_ms, b->timing.max_ms, (unsigned long long)checksum, valid);
    if (fclose(f) != 0) {
        fprintf(stderr, "results: failed writing '%s': %s\n", csv_path, strerror(errno));
        return -1;
    }
    return 0;
}
