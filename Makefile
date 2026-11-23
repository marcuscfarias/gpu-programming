# Sequential BFS baseline. Build and test on Linux (WSL Ubuntu or Google Colab).
CC       = gcc
CPPFLAGS = -Isrc
CFLAGS   = -std=c11 -O3 -Wall -Wextra -D_GNU_SOURCE -MMD -MP
LDLIBS   = -lm

BIN = bin
OBJ = $(BIN)/obj

# src/common is shared; src/generator and src/bfs are independent programs that
# only depend on common. Each program links its own folder plus common, so an
# accidental include across them fails at link time. Every *.c except the
# *_main.c entry points is a library module.
module_objs    = $(patsubst src/%.c,$(OBJ)/%.o,$(filter-out %_main.c,$(wildcard src/$(1)/*.c)))
COMMON_OBJS    = $(call module_objs,common)
GENERATOR_OBJS = $(call module_objs,generator)
BFS_OBJS       = $(call module_objs,bfs)

APPS      = $(BIN)/gen_graph $(BIN)/bfs_seq
TEST_SRCS = $(wildcard tests/test_*.c)
TEST_BINS = $(patsubst tests/%.c,$(BIN)/%,$(TEST_SRCS))

.PHONY: all test inputs run clean
.SECONDARY:

all: $(APPS)

$(OBJ)/%.o: src/%.c
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(OBJ)/tests/%.o: tests/%.c
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BIN)/gen_graph: $(OBJ)/generator/gen_graph_main.o $(GENERATOR_OBJS) $(COMMON_OBJS)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

$(BIN)/bfs_seq: $(OBJ)/bfs/bfs_seq_main.o $(BFS_OBJS) $(COMMON_OBJS)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

# Tests may check one module against another (e.g. the generator's output
# through the BFS), so they link every module.
$(BIN)/test_%: $(OBJ)/tests/test_%.o $(COMMON_OBJS) $(GENERATOR_OBJS) $(BFS_OBJS)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

test: $(TEST_BINS) $(APPS)
	@set -e; for t in $(TEST_BINS); do ./$$t; done
	@bash tests/test_cli.sh

# Generates the default graph sizes (2M, 8M, 16M vertices) into inputs/.
inputs: $(BIN)/gen_graph
	./$(BIN)/gen_graph

# Build, generate the default inputs and benchmark them (same as the script).
run:
	bash scripts/run_seq.sh

clean:
	rm -rf $(BIN)

-include $(wildcard $(OBJ)/*/*.d)
