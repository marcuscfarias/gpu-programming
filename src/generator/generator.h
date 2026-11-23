#ifndef GENERATOR_H
#define GENERATOR_H

#include "common/graph.h"

/* Grafo aleatório conexo com n vértices. Sorteia o grau médio-alvo d de forma
 * uniforme em [8, 16] (primeiro sorteio após a semente, então não depende de
 * n), monta uma árvore geradora aleatória para garantir a conectividade e
 * depois acrescenta arestas aleatórias uniformes até llround(n*d/2) no total.
 * A ordem dos sorteios é fixa: mudá-la muda todo grafo gerado. Retorna 0 em
 * caso de sucesso, -1 em caso de erro. */
int generate_random_connected(int32_t n, uint64_t seed, Graph *out);

#endif
