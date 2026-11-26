# BFS paralelo em CUDA

Implementação sequencial (C) e paralela (CUDA) da busca em largura (BFS), com o
objetivo de reduzir o tempo de execução e analisar o comportamento da aplicação na GPU.

## Sumário

1. [Preparar o ambiente](#1-preparar-o-ambiente)
   1. [Google Colab](#11-google-colab)
   2. [Linux ou WSL](#12-linux-ou-wsl)
      1. [Instalar](#121-instalar)
      2. [Conferir a instalação](#122-conferir-a-instalação)
2. [Como rodar](#2-como-rodar)
   1. [Comandos e parâmetros](#21-comandos-e-parâmetros)
   2. [Extra: gráfico](#22-extra-gráfico)
3. [Resultado](#3-resultado)
4. [Estrutura do projeto](#4-estrutura-do-projeto)
5. [Embasamento teórico](#5-embasamento-teórico)
   1. [O problema](#51-o-problema)
   2. [Tipo de grafo](#52-tipo-de-grafo)
   3. [Abordagem do BFS sequencial](#53-abordagem-do-bfs-sequencial)
   4. [O que é medido](#54-o-que-é-medido)
6. [Representação do grafo](#6-representação-do-grafo)

## 1. Preparar o ambiente

É preciso uma GPU NVIDIA e, para compilar, `gcc`, `make` e o CUDA Toolkit (`nvcc`).
Escolha **um** dos caminhos abaixo e faça uma vez por máquina.

### 1.1 Google Colab

Não precisa instalar nada: o Colab já tem `gcc`, `make` e `nvcc`.

### 1.2 Linux ou WSL

É preciso ter o driver da NVIDIA (no WSL, é o driver do Windows). No WSL, rode tudo
dentro do Ubuntu.

#### 1.2.1 Instalar

Instale as ferramentas e o CUDA Toolkit. No Linux, troque `wsl-ubuntu` pela sua
versão (`ubuntu2404`, `ubuntu2204`, `debian12`...):

```bash
DISTRO=wsl-ubuntu
sudo apt update
sudo apt install -y build-essential wget
wget https://developer.download.nvidia.com/compute/cuda/repos/$DISTRO/x86_64/cuda-keyring_1.1-1_all.deb
sudo dpkg -i cuda-keyring_1.1-1_all.deb
sudo apt update
sudo apt install -y cuda-toolkit
echo 'export PATH=/usr/local/cuda/bin:$PATH' >> ~/.bashrc
source ~/.bashrc
```

#### 1.2.2 Conferir a instalação

Os quatro comandos devem imprimir uma versão, sem erro:

```bash
nvidia-smi        # mostra a GPU; se falhar, o driver não está instalado
nvcc --version    # mostra a versão do CUDA; se falhar, refaça o passo do PATH
gcc --version
make --version
```

## 2. Como rodar

Rode os passos em ordem. Os passos 2 e 3 só precisam ser feitos uma vez.

No Colab, escolha um ambiente de execução com GPU (*Ambiente de execução → Alterar o
tipo de ambiente de execução*, por exemplo T4), envie o zip do projeto pela aba
*Arquivos* e extraia com `!unzip -q gpu-programming.zip`. Depois, use `%cd` no lugar
de `cd` e ponha `!` antes dos outros comandos (por exemplo, `!make`).

1. Entre na pasta do projeto:

   ```bash
   cd gpu-programming    # troque pelo caminho da pasta do projeto
   ```

2. Compile os programas (`bin/gen_graph` e `bin/bfs`):

   ```bash
   make
   ```

3. Gere os grafos de 2M, 8M e 16M vértices em `inputs/` (~1 min, ~1 GB em disco):

   ```bash
   make inputs
   ```

4. Rode o BFS sequencial, na CPU (~1 min):

   ```bash
   ./bin/bfs --impl seq inputs/*.bin
   ```

5. Rode o BFS em CUDA, na GPU (alguns segundos):

   ```bash
   ./bin/bfs --impl cuda inputs/*.bin
   ```

**O que sai.** Para cada grafo, o `bfs` imprime os níveis, o tempo, o checksum de
`level[]` e se a validação passou, e acrescenta uma linha a `results/bfs.csv`. As
duas versões estão certas quando o checksum do `seq` e o do `cuda` são iguais no
mesmo grafo.

### 2.1 Comandos e parâmetros

Parâmetros entre colchetes são opcionais.

**`make`**

| Comando | O que faz |
|---|---|
| `make` | Compila `bin/gen_graph` e `bin/bfs` para a GPU desta máquina |
| `make CUDA_ARCH=sm_75` | Compila para uma arquitetura escolhida (útil numa máquina sem GPU; `sm_75` é a T4) |
| `make inputs` | Gera os grafos padrão (2M, 8M e 16M vértices) em `inputs/` |
| `make run` | O mesmo que `bash scripts/run_seq.sh` |
| `make clean` | Apaga `bin/` |

**`./bin/gen_graph [n ...]`** gera um grafo aleatório conexo para cada `n` (número
de vértices, inteiro de 2 a 134217727) e grava em `inputs/graph_<n>_s42.bin`. Sem
argumentos, gera 2M, 8M e 16M vértices.

```bash
./bin/gen_graph 1000000           # um grafo de 1M vértices
./bin/gen_graph 500000 4000000    # dois grafos
```

**`./bin/bfs [--impl seq|cuda] graph.bin ...`** mede o BFS em cada arquivo `.bin`
(origem no vértice 0, 1 aquecimento + 5 repetições) e acrescenta uma linha por grafo
a `results/bfs.csv`.

| Parâmetro | Valores | Padrão |
|---|---|---|
| `--impl` | `seq` (CPU) ou `cuda` (GPU); vem antes dos arquivos | `seq` |
| `graph.bin ...` | Um ou mais grafos gerados pelo `gen_graph` | obrigatório |

O código de saída é 0 se tudo deu certo, 1 em erro de arquivo, memória ou GPU, e 2
se algum `level[]` não passou na validação.

```bash
./bin/bfs --impl cuda inputs/graph_2000000_s42.bin    # só um grafo
```

**`bash scripts/run_seq.sh`** e **`bash scripts/run_cuda.sh`** fazem os passos 2 a 4
(ou 2, 3 e 5) de uma vez: compilam, geram só os grafos padrão que ainda não existem e
medem o BFS em todos os `.bin` de `inputs/`.

### 2.2 Extra: gráfico

Opcional: o gráfico só lê o `results/bfs.csv`, que os passos acima já gravaram. Ele
precisa de Python 3 com `matplotlib`; o Colab já tem, e no Linux ou WSL instale com:

```bash
sudo apt install -y python3-matplotlib
```

Depois, gere `results/bfs.png`, com a medição mais recente de cada versão:

```bash
python3 scripts/plot_bfs.py
```

Para ler ou gravar outro arquivo, passe os caminhos: `python3 scripts/plot_bfs.py
[csv] [png]` (o padrão é `results/bfs.csv` e `results/bfs.png`).

## 3. Resultado

Mediana de 5 execuções. As duas versões produzem o mesmo `level[]` (mesmo checksum)
em todos os grafos; o gráfico mostra quantas vezes a GPU foi mais rápida.

![Tempo do BFS sequencial e em CUDA por número de vértices](results/bfs.png)

## 4. Estrutura do projeto

```
.
├── src/
│   ├── generator/     programa gen_graph: gera os grafos aleatórios conexos
│   ├── bfs/           programa bfs: o BFS sequencial e o em CUDA, escolhidos com --impl
│   ├── common/        o que os dois programas usam: o grafo em CSR e o cronômetro
│   └── evaluation/    mede, valida, imprime e registra cada execução do bfs
├── scripts/           gráfico (plot_bfs.py) e execução completa (run_seq.sh, run_cuda.sh)
├── inputs/            grafos gerados (.bin), fora do git
├── results/           bfs.csv (todas as medições) e bfs.png (gráfico)
└── bin/               programas compilados, criada pelo make, fora do git
```

## 5. Embasamento teórico

### 5.1 O problema

Dado um grafo e um vértice de origem (`source`, sempre o vértice 0), o BFS calcula a
distância mínima (em arestas) da origem até cada vértice. A saída é o vetor `level[]`:
`level[v]` é o nível de `v`, ou seja, sua distância até a origem. Esse vetor é único
para um grafo e uma origem, então as versões sequencial e CUDA devem produzir
exatamente o mesmo `level[]`.

### 5.2 Tipo de grafo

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

### 5.3 Abordagem do BFS sequencial

BFS síncrono por nível (`bfs_seq`): os vértices do nível *k* (a fronteira, *frontier*)
geram a fronteira do nível *k+1*. O custo é O(n + m). O laço por nível corresponde a um
lançamento de kernel por nível na versão CUDA, então as duas versões executam o mesmo
algoritmo. O número de níveis (`num_levels`) é o maior nível + 1.

### 5.4 O que é medido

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

## 6. Representação do grafo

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
