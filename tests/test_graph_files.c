#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "bfs/graph_files.h"
#include "test_util.h"

#define TMP_DIR "bin/test_tmp_graph_files"

static void touch(const char *name) {
    char path[256];
    snprintf(path, sizeof path, TMP_DIR "/%s", name);
    FILE *f = fopen(path, "wb");
    CHECK(f != NULL);
    if (f) fclose(f);
}

static void remove_file(const char *name) {
    char path[256];
    snprintf(path, sizeof path, TMP_DIR "/%s", name);
    remove(path);
}

static void test_file_name(void) {
    CHECK(strcmp(graph_file_name("inputs/g.bin"), "g.bin") == 0);
    CHECK(strcmp(graph_file_name("a/b/g.bin"), "g.bin") == 0);
    CHECK(strcmp(graph_file_name("g.bin"), "g.bin") == 0);
}

static void test_stem_length(void) {
    CHECK(graph_file_stem_length("graph_1000_s42.bin") == strlen("graph_1000_s42"));
    CHECK(graph_file_stem_length("graph.dat") == strlen("graph.dat"));
    /* ".bin" sozinho não tem nome antes da extensão, então não é removida. */
    CHECK(graph_file_stem_length(".bin") == 4);
}

/* Só arquivos .bin entram, em ordem alfabética e com o diretório na frente. */
static void test_list_filters_and_sorts(void) {
    static const char *names[] = {"b.bin", "a.bin", "notes.txt", "c.bin.tmp", ".bin"};
    const int num_names = (int)(sizeof names / sizeof names[0]);
    mkdir(TMP_DIR, 0755);
    for (int i = 0; i < num_names; i++) touch(names[i]);

    char **files = NULL;
    int count = graph_files_list(TMP_DIR, &files);
    CHECK(count == 2);
    if (count == 2) {
        CHECK(strcmp(files[0], TMP_DIR "/a.bin") == 0);
        CHECK(strcmp(files[1], TMP_DIR "/b.bin") == 0);
    }
    graph_files_free(files, count);

    for (int i = 0; i < num_names; i++) remove_file(names[i]);
    rmdir(TMP_DIR);
}

static void test_list_missing_dir(void) {
    char **files = (char **)1;
    CHECK(graph_files_list("bin/does_not_exist_dir", &files) == 0);
    CHECK(files == NULL);
    graph_files_free(NULL, 0);
}

int main(void) {
    test_file_name();
    test_stem_length();
    test_list_filters_and_sorts();
    test_list_missing_dir();
    TEST_MAIN_END();
}
