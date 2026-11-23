#!/usr/bin/env bash
# Pipeline sequencial completo com os padrões: compila, gera os grafos de
# 2M/8M/16M em inputs/ (os que já existem são pulados), mede o BFS em cada
# entrada e acrescenta as medições a results/seq.csv. Sai com o código do bfs_seq.
set -euo pipefail
cd "$(dirname "$0")/.."

make
./bin/gen_graph
./bin/bfs_seq
