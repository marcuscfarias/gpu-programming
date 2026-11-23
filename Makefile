# Sequential BFS baseline. Build and test on Linux (WSL Ubuntu or Google Colab).
CC     = gcc
CFLAGS = -std=c11 -O3 -Wall -Wextra -D_GNU_SOURCE -MMD -MP
LDLIBS = -lm

BIN = bin
OBJ = $(BIN)/obj

# Every src/*.c except the *_main.c entry points is a library module shared by
# the executables and the tests.
LIB_SRCS  = $(filter-out %_main.c,$(wildcard src/*.c))
LIB_OBJS  = $(patsubst src/%.c,$(OBJ)/%.o,$(LIB_SRCS))
APP_SRCS  = $(wildcard src/*_main.c)
APPS      = $(patsubst src/%_main.c,$(BIN)/%,$(APP_SRCS))
TEST_SRCS = $(wildcard tests/test_*.c)
TEST_BINS = $(patsubst tests/%.c,$(BIN)/%,$(TEST_SRCS))

.PHONY: all test inputs run clean
.SECONDARY:

all: $(APPS)

$(OBJ)/%.o: src/%.c | $(OBJ)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ)/%.o: tests/%.c | $(OBJ)
	$(CC) $(CFLAGS) -Isrc -c $< -o $@

$(BIN)/%: $(OBJ)/%_main.o $(LIB_OBJS)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

$(BIN)/test_%: $(OBJ)/test_%.o $(LIB_OBJS)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

$(OBJ):
	mkdir -p $@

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

-include $(wildcard $(OBJ)/*.d)
