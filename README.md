# BFS paralelo em CUDA

Implementação sequencial (C) e paralela (CUDA) da busca em largura (BFS), com o
objetivo de reduzir o tempo de execução e analisar o comportamento da aplicação na GPU.

## Sumário

1. [Considerações iniciais](#1-considerações-iniciais)
   1. [O problema](#11-o-problema)
   2. [Tipo de grafo](#12-tipo-de-grafo)
   3. [Abordagem do BFS sequencial](#13-abordagem-do-bfs-sequencial)
   4. [O que é medido](#14-o-que-é-medido)
2. [Representação do grafo](#2-representação-do-grafo)

## 1. Considerações iniciais

### 1.1 O problema

Dado um grafo e um vértice de origem, o BFS calcula a distância mínima (em arestas) da
origem até cada vértice. A saída é o vetor `nivel[v]`, que é único para um grafo e uma
origem: as versões sequencial e CUDA devem produzir exatamente o mesmo vetor.

### 1.2 Tipo de grafo

| Característica | Escolha |
|---|---|
| Direção e pesos | Não direcionado, sem pesos |
| Laços e arestas repetidas | Não existem |
| Conectividade | 100% conexo |
| Família | Aleatório, grau médio sorteado entre 8 e 16 |
| Representação | CSR (Compressed Sparse Row) |
| Tamanhos dos testes | 2M, 8M e 16M vértices |

O gerador recebe só o número de vértices. Uma semente fixa garante o mesmo grafo em
qualquer máquina.

### 1.3 Abordagem do BFS sequencial

BFS síncrono por nível: os vértices do nível *k* (a fronteira) geram a fronteira do
nível *k+1*. O custo é O(n + m). O laço por nível corresponde a um lançamento de kernel
por nível na versão CUDA, então as duas versões executam o mesmo algoritmo.

### 1.4 O que é medido

- **Tempo total:** só o BFS, com o grafo já em memória (sem leitura de arquivo nem
  validação). 1 aquecimento + 5 execuções; reporta-se a mediana.
- **Corretude:** toda execução passa por um validador do vetor `nivel[]`.

## 2. Representação do grafo

O grafo é a matriz de adjacência em CSR: `A[u][v] = 1` se existe a aresta {u, v}, e
só as células iguais a 1 são guardadas, linha por linha. Cada linha é a lista de
vizinhos de um vértice.

```
    0 ─── 1 ─── 3          col:  0  1  2  3  4      vizinhos
     \   /      │          0:  [ 0, 1, 1, 0, 0 ]    1 2
      \ /       │          1:  [ 1, 0, 1, 1, 0 ]    0 2 3
       2 ────── 4          2:  [ 1, 1, 0, 0, 1 ]    0 1 4
                           3:  [ 0, 1, 0, 0, 1 ]    1 4
                           4:  [ 0, 0, 1, 1, 0 ]    2 3

índice:      0  1   2  3  4   5  6  7   8  9   10 11
neighbors = [1, 2,  0, 2, 3,  0, 1, 4,  1, 4,  2, 3]   (2m entradas)
             └v0┘   └──v1──┘  └──v2──┘  └v3┘   └v4┘

offsets   = [0, 2, 5, 8, 10, 12]                       (n+1 entradas)
```

Os vizinhos de `v` ficam em `neighbors[offsets[v] .. offsets[v+1] - 1]`; por exemplo,
os do vértice 1 estão nas posições 2 a 4 (0, 2 e 3). Cada aresta aparece duas vezes
(u→v e v→u), e cada lista fica em ordem crescente.