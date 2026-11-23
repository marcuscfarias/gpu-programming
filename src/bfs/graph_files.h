#ifndef GRAPH_FILES_H
#define GRAPH_FILES_H

#include <stddef.h>

/* Lista os arquivos .bin de dir em ordem alfabética, cada um como
 * "dir/nome.bin". Retorna a quantidade (0 se dir não existe ou está vazio) ou
 * -1 se faltar memória. A lista é liberada com graph_files_free. */
int  graph_files_list(const char *dir, char ***out);
/* Aceita files == NULL. */
void graph_files_free(char **files, int count);

/* Nome do arquivo sem os diretórios: "inputs/g.bin" -> "g.bin". */
const char *graph_file_name(const char *path);
/* Tamanho de name sem a extensão .bin (o tamanho inteiro se não houver). */
size_t      graph_file_stem_length(const char *name);

#endif
