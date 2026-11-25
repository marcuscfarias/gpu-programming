# BFS paralelo em CUDA

Implementação sequencial (C) e paralela (CUDA) da busca em largura (BFS), com o
objetivo de reduzir o tempo de execução e analisar o comportamento da aplicação na GPU.

## Sumário

1. [Como rodar](#1-como-rodar)
2. [Resultado](#2-resultado)
3. [Estrutura do projeto](#3-estrutura-do-projeto)
4. [Embasamento teórico](#4-embasamento-teórico)
   1. [O problema](#41-o-problema)
   2. [Tipo de grafo](#42-tipo-de-grafo)
   3. [Abordagem do BFS sequencial](#43-abordagem-do-bfs-sequencial)
   4. [O que é medido](#44-o-que-é-medido)
5. [Representação do grafo](#5-representação-do-grafo)

## 1. Como rodar

Requisitos: Linux (ou WSL no Windows, ou Google Colab), `gcc`, `make`, o CUDA Toolkit
(`nvcc`) e uma GPU NVIDIA. Python com `matplotlib` só é preciso para o gráfico.

Na pasta do projeto (a pasta extraída do zip):

```bash
make                                  # compila bin/gen_graph e bin/bfs
make inputs                           # gera os grafos de 2M, 8M e 16M vértices em inputs/ (~1 GB)
./bin/bfs --impl seq  inputs/*.bin    # BFS sequencial (CPU)
./bin/bfs --impl cuda inputs/*.bin    # BFS em CUDA (GPU)
python3 scripts/plot_bfs.py           # gráfico em results/bfs.png
```

Cada execução imprime níveis, tempo, checksum e validação de cada grafo, e acrescenta
uma linha a `results/bfs.csv`; o gráfico usa a medição mais recente de cada versão.
O código é compilado para GPUs `sm_75` (Turing) ou mais novas; para outra arquitetura,
use `make CUDA_ARCH=sm_XX`. `make test` roda os testes.

## 2. Resultado

Mediana de 5 execuções, numa NVIDIA RTX 2060. As duas versões produzem o mesmo
`level[]` (mesmo checksum) em todos os grafos.

![Tempo do BFS sequencial e em CUDA por número de vértices](results/bfs.png)

| Vértices | Sequencial (CPU) | CUDA (GPU) | Speedup |
|---|---|---|---|
| 2M | 328,38 ms | 13,75 ms | 24× |
| 8M | 2.503,47 ms | 66,08 ms | 38× |
| 16M | 6.373,65 ms | 136,23 ms | 47× |

## 3. Estrutura do projeto

```
.
├── Makefile           make (compila), make inputs (gera os grafos), make test
├── src/
│   ├── common/        o grafo em CSR: leitura e escrita do .bin, cronômetro
│   ├── generator/     gen_graph: gera os grafos aleatórios conexos
│   ├── bfs/           bfs: a main (--impl), o BFS sequencial (bfs_seq.c) e em CUDA (bfs_cuda.cu)
│   └── evaluation/    mede, valida, imprime e registra cada execução
├── tests/             testes de unidade (C) e da linha de comando (test_cli.sh)
├── scripts/           run_seq.sh e run_cuda.sh (compilam, geram e medem) e plot_bfs.py
├── inputs/            grafos gerados (.bin), fora do git
└── results/           bfs.csv (todas as medições) e bfs.png (gráfico)
```

## 4. Embasamento teórico

### 4.1 O problema

Dado um grafo e um vértice de origem (`source`, sempre o vértice 0), o BFS calcula a
distância mínima (em arestas) da origem até cada vértice. A saída é o vetor `level[]`:
`level[v]` é o nível de `v`, ou seja, sua distância até a origem. Esse vetor é único
para um grafo e uma origem, então as versões sequencial e CUDA devem produzir
exatamente o mesmo `level[]`.

### 4.2 Tipo de grafo

| Característica | Escolha |
|---|---|
| Direção e pesos | Não direcionado, sem pesos |
| Laços e arestas repetidas | Não existem |
| Conectividade | 100% conexo |
| Família | Aleatório, grau médio (`avg_degree`) sorteado entre 8 e 16 |
| Representação | CSR (Compressed Sparse Row) |
| Tamanhos dos testes | 2M, 8M e 16M vértices |

O gerador (`gen_graph`) recebe o número de vértices `n`. A semente (`SEED`, 42) é
fixa, então o mesmo `n` gera o mesmo grafo em qualquer máquina.

### 4.3 Abordagem do BFS sequencial

BFS síncrono por nível (`bfs_seq`): os vértices do nível *k* (a fronteira, *frontier*)
geram a fronteira do nível *k+1*. O custo é O(n + m). O laço por nível corresponde a um
lançamento de kernel por nível na versão CUDA, então as duas versões executam o mesmo
algoritmo. O número de níveis (`num_levels`) é o maior nível + 1.

### 4.4 O que é medido

- **Tempo:** só o BFS, com o grafo já em memória (sem leitura de arquivo nem
  validação). 1 aquecimento (*warm-up*) + 5 repetições (`REPS`); reporta-se a
  mediana (`median_ms`), além do mínimo e do máximo. Na versão CUDA, o grafo é
  copiado para a GPU uma vez, fora da medição; o tempo inclui reiniciar `level[]`
  na GPU, os kernels e a cópia de `level[]` de volta para a RAM.
- **Corretude:** toda execução passa pelo validador de `level[]` (`validate_levels`),
  e o checksum de `level[]` permite comparar as versões sequencial e CUDA.

O programa `bfs` escolhe a versão com `--impl seq|cuda` (`seq` é o padrão). Cada
grafo medido vira uma linha em `results/bfs.csv`, a mesma tabela para as duas
versões, com as colunas
`timestamp,impl,file,n,m,avg_degree,seed,levels,reps,median_ms,min_ms,max_ms,checksum,valid`;
`impl` diz qual versão rodou.

## 5. Representação do grafo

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
