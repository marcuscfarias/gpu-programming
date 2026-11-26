#!/usr/bin/env bash
# Pipeline CUDA completo: compila, gera em inputs/ só os grafos de
# 2M/8M/16M que ainda não existem, mede o BFS na GPU em todos os .bin de inputs/ e
# acrescenta as medições a results/bfs.csv. Sai com o código do bfs.
set -euo pipefail
cd "$(dirname "$0")/.."

make
for n in 2000000 8000000 16000000; do
    [ -f "inputs/graph_${n}_s42.bin" ] || ./bin/gen_graph "$n"
done
./bin/bfs --impl cuda inputs/*.bin
