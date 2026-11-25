# BFS paralelo em CUDA

Implementação sequencial (C) e paralela (CUDA) da busca em largura (BFS), com o
objetivo de reduzir o tempo de execução e analisar o comportamento da aplicação na GPU.

## Sumário

1. [Como rodar](#1-como-rodar)
   1. [O que é preciso](#11-o-que-é-preciso)
   2. [Instalar (uma vez por máquina)](#12-instalar-uma-vez-por-máquina)
   3. [Conferir a instalação](#13-conferir-a-instalação)
   4. [Compilar e rodar](#14-compilar-e-rodar)
2. [Resultado](#2-resultado)
3. [Estrutura do projeto](#3-estrutura-do-projeto)
4. [Embasamento teórico](#4-embasamento-teórico)
   1. [O problema](#41-o-problema)
   2. [Tipo de grafo](#42-tipo-de-grafo)
   3. [Abordagem do BFS sequencial](#43-abordagem-do-bfs-sequencial)
   4. [O que é medido](#44-o-que-é-medido)
5. [Representação do grafo](#5-representação-do-grafo)

## 1. Como rodar

### 1.1 O que é preciso

- Uma GPU NVIDIA com o driver da NVIDIA instalado.
- Linux (Ubuntu ou Debian), Windows com WSL, ou o Google Colab.
- Cerca de 1 GB livre em disco para os grafos.
- Programas: `gcc`, `make`, CUDA Toolkit (`nvcc`) e, só para o gráfico, Python 3 com
  `matplotlib`. A seção 1.2 mostra como instalar cada um.

### 1.2 Instalar (uma vez por máquina)

Escolha **um** dos caminhos abaixo.

**Google Colab (nada a instalar).** Em *Ambiente de execução → Alterar o tipo de
ambiente de execução*, escolha uma GPU (por exemplo, T4). O Colab já tem `gcc`,
`make`, `nvcc` e `matplotlib`. Envie o zip pela aba *Arquivos* e, numa célula:

```bash
!unzip -q gpu-programming.zip      # troque pelo nome do seu zip
%cd gpu-programming                # troque pelo nome da pasta extraída
```

Depois rode os comandos da seção 1.4, cada um com `!` na frente (por exemplo,
`!make`).

**Windows (WSL).** Instale o driver da NVIDIA normalmente no Windows (não instale
driver dentro do WSL). No PowerShell como administrador, instale o Ubuntu e reinicie:

```powershell
wsl --install -d Ubuntu
```

Abra o Ubuntu e instale as ferramentas e o CUDA Toolkit pelo repositório da NVIDIA
para WSL:

```bash
sudo apt update
sudo apt install -y build-essential python3-matplotlib wget
wget https://developer.download.nvidia.com/compute/cuda/repos/wsl-ubuntu/x86_64/cuda-keyring_1.1-1_all.deb
sudo dpkg -i cuda-keyring_1.1-1_all.deb
sudo apt update
sudo apt install -y cuda-toolkit
echo 'export PATH=/usr/local/cuda/bin:$PATH' >> ~/.bashrc
source ~/.bashrc
```

**Linux (Ubuntu ou Debian).** Se o driver da NVIDIA ainda não estiver instalado
(`nvidia-smi` não funciona), instale e reinicie:

```bash
sudo apt update
sudo apt install -y build-essential python3-matplotlib wget
sudo ubuntu-drivers install        # só no Ubuntu; depois, reinicie a máquina
```

Para o CUDA Toolkit, use os mesmos comandos do WSL a partir do `wget`, trocando
`wsl-ubuntu` no endereço pela sua versão (`ubuntu2404`, `ubuntu2204`, `debian12`...).
A lista completa está em <https://developer.nvidia.com/cuda-downloads>.

### 1.3 Conferir a instalação

```bash
nvidia-smi        # mostra a GPU; se falhar, o driver não está instalado
nvcc --version    # mostra a versão do CUDA; se falhar, refaça a linha do PATH
gcc --version
make --version
```

### 1.4 Compilar e rodar

Extraia o zip, abra um terminal na pasta extraída e rode:

```bash
make                                  # compila bin/gen_graph e bin/bfs para a GPU desta máquina
make inputs                           # gera os grafos de 2M, 8M e 16M vértices em inputs/ (~1 min, ~1 GB)
./bin/bfs --impl seq  inputs/*.bin    # BFS sequencial na CPU (~1 min)
./bin/bfs --impl cuda inputs/*.bin    # BFS em CUDA na GPU (alguns segundos)
python3 scripts/plot_bfs.py           # gera o gráfico results/bfs.png
```

Para cada grafo, o `bfs` imprime os níveis, o tempo, o checksum de `level[]` e se a
validação passou, e acrescenta uma linha a `results/bfs.csv`. As versões estão certas
quando o checksum do `seq` e o do `cuda` são iguais no mesmo grafo. O gráfico usa a
medição mais recente de cada versão. `make test` roda os testes automáticos.

## 2. Resultado

Mediana de 5 execuções. As duas versões produzem o mesmo `level[]` (mesmo checksum)
em todos os grafos; o gráfico mostra quantas vezes a GPU foi mais rápida.

![Tempo do BFS sequencial e em CUDA por número de vértices](results/bfs.png)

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
