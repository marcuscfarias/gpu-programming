# BFS sequencial e em CUDA. Compile e teste no Linux (WSL Ubuntu ou Google Colab)
# com o CUDA Toolkit instalado e uma GPU NVIDIA.
CC       = gcc
CPPFLAGS = -Isrc
CFLAGS   = -std=c11 -O3 -Wall -Wextra -D_GNU_SOURCE -MMD -MP
LDLIBS   = -lm

# native compila para a GPU desta máquina, para rodar em qualquer placa NVIDIA.
# Para compilar numa máquina sem GPU, escolha a arquitetura: make CUDA_ARCH=sm_75.
NVCC      ?= nvcc
CUDA_ARCH ?= native
NVCCFLAGS  = -O3 -arch=$(CUDA_ARCH)

BIN = bin
OBJ = $(BIN)/obj

# src/common e src/evaluation são compartilhados; src/generator e src/bfs são
# programas independentes. common tem o grafo; evaluation mede, valida, imprime e
# registra uma execução do BFS e recebe a implementação por parâmetro, então
# não depende de nenhum programa. Cada programa liga a própria pasta mais o que
# usa do compartilhado, então um include acidental entre programas falha na
# ligação. Todo *.c exceto os pontos de entrada *_main.c, e todo *.cu, é um
# módulo de biblioteca.
module_objs     = $(patsubst src/%.c,$(OBJ)/%.o,$(filter-out %_main.c,$(wildcard src/$(1)/*.c))) \
                  $(patsubst src/%.cu,$(OBJ)/%.o,$(wildcard src/$(1)/*.cu))
COMMON_OBJS     = $(call module_objs,common)
GENERATOR_OBJS  = $(call module_objs,generator)
BFS_OBJS        = $(call module_objs,bfs)
EVALUATION_OBJS = $(call module_objs,evaluation)

APPS      = $(BIN)/gen_graph $(BIN)/bfs
TEST_SRCS = $(wildcard tests/test_*.c)
TEST_BINS = $(patsubst tests/%.c,$(BIN)/%,$(TEST_SRCS))

.PHONY: all test inputs run clean
.SECONDARY:

all: $(APPS)

$(OBJ)/%.o: src/%.c
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(OBJ)/%.o: src/%.cu
	@mkdir -p $(@D)
	$(NVCC) $(CPPFLAGS) $(NVCCFLAGS) -MMD -MP -c $< -o $@

$(OBJ)/tests/%.o: tests/%.c
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BIN)/gen_graph: $(OBJ)/generator/gen_graph_main.o $(GENERATOR_OBJS) $(COMMON_OBJS)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

# Quem liga src/bfs leva o código CUDA, então é ligado pelo nvcc, que acrescenta
# a cudart e o runtime de C++. O gerador não depende da GPU e continua no gcc.
$(BIN)/bfs: $(OBJ)/bfs/bfs_main.o $(BFS_OBJS) $(EVALUATION_OBJS) $(COMMON_OBJS)
	$(NVCC) $(NVCCFLAGS) $^ -o $@ $(LDLIBS)

# Os testes podem conferir um módulo com outro (por exemplo, a saída do gerador
# passando pelo BFS), então ligam todos os módulos (e, por isso, usam o nvcc).
$(BIN)/test_%: $(OBJ)/tests/test_%.o $(COMMON_OBJS) $(GENERATOR_OBJS) $(BFS_OBJS) \
              $(EVALUATION_OBJS)
	$(NVCC) $(NVCCFLAGS) $^ -o $@ $(LDLIBS)

test: $(TEST_BINS) $(APPS)
	@set -e; for t in $(TEST_BINS); do ./$$t; done
	@bash tests/test_cli.sh

# Gera os tamanhos padrão de grafo (2M, 8M e 16M vértices) em inputs/.
inputs: $(BIN)/gen_graph
	./$(BIN)/gen_graph

# Compila, gera as entradas padrão e mede o BFS nelas (o mesmo que o script).
run:
	bash scripts/run_seq.sh

clean:
	rm -rf $(BIN)

-include $(wildcard $(OBJ)/*/*.d)
