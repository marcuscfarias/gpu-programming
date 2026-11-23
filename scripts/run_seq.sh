#!/usr/bin/env bash
# Full sequential pipeline with the defaults: build, generate the 2M/8M/16M
# graphs into inputs/ (existing ones are skipped), then benchmark every input
# and append the measurements to results/seq.csv. Exits with bfs_seq's code.
set -euo pipefail
cd "$(dirname "$0")/.."

make
./bin/gen_graph
./bin/bfs_seq
