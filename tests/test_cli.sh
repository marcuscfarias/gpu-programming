#!/usr/bin/env bash
# Testes de linha de comando de bin/gen_graph e bin/bfs. Rodam em um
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

# --- bfs ---------------------------------------------------------------------
CSV=results/bfs.csv
HEADER="timestamp,impl,file,n,m,avg_degree,seed,levels,reps,median_ms,min_ms,max_ms,checksum,valid"
csv_field() { sed -n "${1}p" "$CSV" | cut -d, -f"$2"; } # <linha> <coluna>
checksum_of() { grep -o 'checksum=0x[0-9a-f]*' <<< "$1"; }

expect_exit 1 "$BIN/bfs"
[[ "$OUT" == *usage* ]] || fail "no arguments should print usage: $OUT"
[ ! -e results ] || fail "no arguments should not create results/"

expect_exit 0 "$BIN/bfs" inputs/*.bin
[ "$(sed -n 1p "$CSV" 2>/dev/null)" = "$HEADER" ] || fail "CSV header missing or wrong"
[ "$(wc -l < "$CSV")" -eq 3 ] || fail "should add one line per graph"
[ "$(csv_field 2 3)" = graph_1000_s42.bin ] || fail "CSV should hold the file name without directories"
[ "$(csv_field 2 2)" = seq ] || fail "CSV should record the implementation, got $(csv_field 2 2)"
for line in 2 3; do
    [ "$(csv_field $line 14)" = 1 ] || fail "line $line should be valid"
    [ "$(csv_field $line 8)" -gt 1 ] || fail "line $line should have more than one level"
    [ "$(csv_field $line 9)" = 5 ] || fail "line $line should record 5 reps"
done
[[ "$OUT" == *"frontier per level"* ]] || fail "report should show frontier sizes: $OUT"
[ "$(csv_field 3 13)" = "$(checksum_of "$OUT" | tail -1 | cut -d= -f2)" ] ||
    fail "CSV checksum should match the printed one"
avg="$(csv_field 2 6)"; n="$(csv_field 2 4)"; m="$(csv_field 2 5)"
[ "$avg" = "$(awk -v n="$n" -v m="$m" 'BEGIN { printf "%.2f", 2 * m / n }')" ] ||
    fail "avg_degree should be 2m/n, got $avg"
# Duas casas decimais: com três, "6.400" seria lido como milhar em português.
for col in 6 10 11 12; do
    [[ "$(csv_field 2 $col)" =~ ^[0-9]+\.[0-9]{2}$ ]] ||
        fail "column $col should have 2 decimals, got $(csv_field 2 $col)"
done

expect_exit 0 "$BIN/bfs" inputs/graph_1500_s42.bin
first_checksum="$(checksum_of "$OUT")"
expect_exit 0 "$BIN/bfs" inputs/graph_1500_s42.bin
[ -n "$first_checksum" ] && [ "$first_checksum" = "$(checksum_of "$OUT")" ] ||
    fail "same graph gave different checksums"

# --impl cuda: mesma tabela, mesmo checksum do seq no mesmo grafo.
expect_exit 0 "$BIN/bfs" --impl cuda inputs/graph_1500_s42.bin
last="$(wc -l < "$CSV")"
[ "$(csv_field "$last" 2)" = cuda ] || fail "cuda run should record impl=cuda, got $(csv_field "$last" 2)"
[ "$(csv_field "$last" 14)" = 1 ] || fail "cuda run should be valid"
[ "$first_checksum" = "$(checksum_of "$OUT")" ] ||
    fail "cuda checksum $(checksum_of "$OUT") should match seq $first_checksum"

# Sem GPU visível o preparo falha: sai com 1, diz qual grafo e não grava linha.
lines_before="$(wc -l < "$CSV")"
expect_exit 1 env CUDA_VISIBLE_DEVICES= "$BIN/bfs" --impl cuda inputs/graph_1000_s42.bin
[[ "$OUT" == *graph_1000_s42.bin* ]] || fail "cuda failure should name the graph: $OUT"
[ "$(wc -l < "$CSV")" -eq "$lines_before" ] || fail "cuda failure should not record a row"

lines_before="$(wc -l < "$CSV")"
expect_exit 1 "$BIN/bfs" inputs/graph_1000_s42.bin nope.bin
[[ "$OUT" == *nope.bin* ]] || fail "missing file should be named in the error: $OUT"
[ "$(wc -l < "$CSV")" -eq $((lines_before + 1)) ] ||
    fail "valid file should still run when another one is missing"

# Opção desconhecida: falha alto e não roda nenhum grafo.
lines_before="$(wc -l < "$CSV")"
expect_exit 1 "$BIN/bfs" --reps 3 inputs/graph_1000_s42.bin
[[ "$OUT" == *--reps* ]] || fail "unknown option should be reported: $OUT"
[ "$(wc -l < "$CSV")" -eq "$lines_before" ] || fail "unknown option should not run any graph"

# --impl escolhe a implementação; seq é o padrão.
expect_exit 1 "$BIN/bfs" --impl
[[ "$OUT" == *usage* ]] || fail "--impl without a value should print usage: $OUT"
expect_exit 1 "$BIN/bfs" --impl xyz inputs/graph_1000_s42.bin
[[ "$OUT" == *"unknown implementation"* ]] || fail "invalid --impl should be reported: $OUT"
[ "$(wc -l < "$CSV")" -eq "$lines_before" ] || fail "invalid --impl should not run any graph"
expect_exit 0 "$BIN/bfs" --impl seq inputs/graph_1000_s42.bin

mkdir readonly && cd readonly
mkdir results
chmod 555 results
expect_exit 1 "$BIN/bfs" ../inputs/graph_1000_s42.bin
[[ "$OUT" == *bfs.csv* ]] || fail "unwritable results/ should be reported: $OUT"
chmod 755 results
cd ..

# -----------------------------------------------------------------------------
if [ "$failures" -ne 0 ]; then
    echo "tests/test_cli.sh: $failures failure(s)" >&2
    exit 1
fi
echo "tests/test_cli.sh: OK"
