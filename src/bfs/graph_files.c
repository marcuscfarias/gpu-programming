#include "graph_files.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GRAPH_EXTENSION     ".bin"
#define GRAPH_EXTENSION_LEN (sizeof GRAPH_EXTENSION - 1)

static int has_graph_extension(const char *name, size_t len) {
    return len > GRAPH_EXTENSION_LEN &&
           strcmp(name + len - GRAPH_EXTENSION_LEN, GRAPH_EXTENSION) == 0;
}

static int cmp_str(const void *a, const void *b) {
    return strcmp(*(char *const *)a, *(char *const *)b);
}

const char *graph_file_name(const char *path) {
    const char *slash = strrchr(path, '/');
    return slash ? slash + 1 : path;
}

size_t graph_file_stem_length(const char *name) {
    size_t len = strlen(name);
    return has_graph_extension(name, len) ? len - GRAPH_EXTENSION_LEN : len;
}

void graph_files_free(char **files, int count) {
    if (!files) return;
    for (int i = 0; i < count; i++) free(files[i]);
    free(files);
}

/* Acrescenta "dir/name" a files, dobrando a capacidade quando necessário.
 * Retorna 0, ou -1 se faltar memória (files continua válido). */
static int append_path(char ***files, int *count, int *cap, const char *dir,
                       const char *name) {
    if (*count == *cap) {
        int new_cap = *cap ? 2 * *cap : 8;
        char **grown = realloc(*files, (size_t)new_cap * sizeof **files);
        if (!grown) return -1;
        *files = grown;
        *cap = new_cap;
    }
    size_t size = strlen(dir) + 1 + strlen(name) + 1;
    char *path = malloc(size);
    if (!path) return -1;
    snprintf(path, size, "%s/%s", dir, name);
    (*files)[(*count)++] = path;
    return 0;
}

int graph_files_list(const char *dir, char ***out) {
    *out = NULL;
    DIR *d = opendir(dir);
    if (!d) return 0;
    char **files = NULL;
    int count = 0, cap = 0, out_of_memory = 0;
    struct dirent *entry;
    while (!out_of_memory && (entry = readdir(d)) != NULL) {
        if (has_graph_extension(entry->d_name, strlen(entry->d_name)))
            out_of_memory = append_path(&files, &count, &cap, dir, entry->d_name) != 0;
    }
    closedir(d);
    if (out_of_memory) {
        graph_files_free(files, count);
        return -1;
    }
    /* readdir não garante ordem; ordenar deixa a sequência de execução e as
     * linhas do CSV reproduzíveis. */
    if (count > 1) qsort(files, (size_t)count, sizeof *files, cmp_str);
    *out = files;
    return count;
}
