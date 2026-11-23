#!/usr/bin/env bash
# Testes de linha de comando de bin/gen_graph e bin/bfs_seq. Rodam em um
# diretório temporário para nunca mexer em inputs/ e results/ do repositório.
set -u

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BIN="$ROOT/bin"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
cd "$WORK"

failures=0
fail() {
    echo "tests/test_cli.sh: FAIL: $*" >&2
    failures=$((failures + 1))
}

# expect_exit <código> <comando...>: executa o comando e guarda a saída em $OUT.
expect_exit() {
    local want=$1
    shift
    OUT="$("$@" 2>&1)"
    local got=$?
    [ "$got" -eq "$want" ] || fail "'$*' exited $got, expected $want. Output: $OUT"
}

# --- gen_graph ---------------------------------------------------------------
expect_exit 0 "$BIN/gen_graph" 1000 1500
[ -f inputs/graph_1000_s42.bin ] || fail "gen_graph did not create inputs/graph_1000_s42.bin"
[ -f inputs/graph_1500_s42.bin ] || fail "gen_graph did not create inputs/graph_1500_s42.bin"

# Sem --force: rodar de novo regera, nunca pula.
expect_exit 0 "$BIN/gen_graph" 1000
[[ "$OUT" == *generated* ]] || fail "existing graph should be regenerated: $OUT"

for bad in 2M 0 1 -5 abc 99999999999 --seed --force; do
    expect_exit 1 "$BIN/gen_graph" "$bad"
done
expect_exit 1 "$BIN/gen_graph" 1000 --seed 7
[[ "$OUT" != *generated* ]] || fail "sizes must all be validated before generating: $OUT"

listing="$(ls inputs | tr '\n' ' ')"
[ "$listing" = "graph_1000_s42.bin graph_1500_s42.bin " ] ||
    fail "inputs/ should hold only the two valid graphs, has: $listing"

# --- bfs_seq -----------------------------------------------------------------
CSV=results/seq.csv
HEADER="timestamp,file,vertices,edges,seed,levels,reps,median_ms,min_ms,max_ms,valid"
csv_field() { sed -n "${1}p" "$CSV" | cut -d, -f"$2"; } # <linha> <coluna>
checksum_of() { grep -o 'checksum=0x[0-9a-f]*' <<< "$1"; }

expect_exit 0 "$BIN/bfs_seq"
[ "$(sed -n 1p "$CSV" 2>/dev/null)" = "$HEADER" ] || fail "CSV header missing or wrong"
[ "$(wc -l < "$CSV")" -eq 3 ] || fail "default run should add one line per graph in inputs/"
[ "$(csv_field 2 2)" = graph_1000_s42.bin ] || fail "graphs should run in name order"
for line in 2 3; do
    [ "$(csv_field $line 11)" = 1 ] || fail "line $line should be valid"
    [ "$(csv_field $line 6)" -gt 1 ] || fail "line $line should have more than one level"
done

expect_exit 0 "$BIN/bfs_seq" inputs/graph_1000_s7.bin --reps 3
first_checksum="$(checksum_of "$OUT")"
[ "$(wc -l < "$CSV")" -eq 4 ] || fail "selected file should add exactly one line"
[ "$(csv_field 4 7)" = 3 ] || fail "--reps 3 not recorded"
expect_exit 0 "$BIN/bfs_seq" inputs/graph_1000_s7.bin --reps 1
[ -n "$first_checksum" ] && [ "$first_checksum" = "$(checksum_of "$OUT")" ] ||
    fail "same graph gave different checksums"
sed -i '$d' "$CSV"

expect_exit 1 "$BIN/bfs_seq" inputs/graph_1000_s42.bin nope.bin
[[ "$OUT" == *nope.bin* ]] || fail "missing file should be named in the error: $OUT"
[ "$(wc -l < "$CSV")" -eq 5 ] || fail "valid file should still run when another one is missing"

expect_exit 0 "$BIN/bfs_seq" --save-levels inputs/graph_1000_s42.bin
[ "$(stat -c %s results/graph_1000_s42.levels.bin 2>/dev/null)" = 4000 ] ||
    fail "--save-levels should write n int32 values"

expect_exit 1 "$BIN/bfs_seq" --reps 0

mkdir empty && cd empty
expect_exit 1 "$BIN/bfs_seq"
[[ "$OUT" == *"no graphs found"* ]] || fail "empty inputs/ should be reported: $OUT"
cd ..

mkdir readonly && cd readonly
mkdir inputs results
cp ../inputs/graph_1000_s42.bin inputs/
chmod 555 results
expect_exit 1 "$BIN/bfs_seq"
[[ "$OUT" == *seq.csv* ]] || fail "unwritable results/ should be reported: $OUT"
expect_exit 1 "$BIN/bfs_seq" --save-levels
chmod 755 results
cd ..

# Um CSV com outro layout de colunas não pode receber linhas novas.
mkdir oldcsv && cd oldcsv
mkdir inputs results
cp ../inputs/graph_1000_s42.bin inputs/
echo "timestamp,file,n,m,avg_degree" > results/seq.csv
expect_exit 1 "$BIN/bfs_seq"
[[ "$OUT" == *header* ]] || fail "CSV with another header should be reported: $OUT"
[ "$(wc -l < results/seq.csv)" -eq 1 ] || fail "CSV with another header should be left untouched"
cd ..

# -----------------------------------------------------------------------------
if [ "$failures" -ne 0 ]; then
    echo "tests/test_cli.sh: $failures failure(s)" >&2
    exit 1
fi
echo "tests/test_cli.sh: OK"
