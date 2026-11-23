# BFS paralelo em CUDA

Implementação sequencial (C) e paralela (CUDA) da busca em largura (BFS), com o
objetivo de reduzir o tempo de execução e analisar o comportamento da aplicação na GPU.

## Sumário

1. [Considerações iniciais](#1-considerações-iniciais)
   1. [O problema](#11-o-problema)
   2. [Tipo de grafo](#12-tipo-de-grafo)
   3. [Abordagem do BFS sequencial](#13-abordagem-do-bfs-sequencial)
   4. [O que é medido](#14-o-que-é-medido)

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