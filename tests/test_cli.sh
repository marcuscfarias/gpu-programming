#!/usr/bin/env bash
# Command-line tests for bin/gen_graph and bin/bfs_seq. They run in a scratch
# directory so the repository's inputs/ and results/ are never touched.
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

# expect_exit <code> <command...>: runs the command, keeps its output in $OUT.
expect_exit() {
    local want=$1
    shift
    OUT="$("$@" 2>&1)"
    local got=$?
    [ "$got" -eq "$want" ] || fail "'$*' exited $got, expected $want. Output: $OUT"
}

# --- gen_graph ---------------------------------------------------------------
expect_exit 0 "$BIN/gen_graph" 1000
[ -f inputs/graph_1000_s42.bin ] || fail "gen_graph 1000 did not create inputs/graph_1000_s42.bin"

expect_exit 0 "$BIN/gen_graph" 1000
[[ "$OUT" == *skip* ]] || fail "existing graph was not skipped: $OUT"

expect_exit 0 "$BIN/gen_graph" 1000 --force
[[ "$OUT" != *skip* ]] || fail "--force still skipped: $OUT"

expect_exit 0 "$BIN/gen_graph" 1000 --seed 7
[ -f inputs/graph_1000_s7.bin ] || fail "--seed 7 did not create inputs/graph_1000_s7.bin"

for bad in 2M 0 1 -5 abc 99999999999; do
    expect_exit 1 "$BIN/gen_graph" "$bad"
done
expect_exit 1 "$BIN/gen_graph" 1000 --seed abc

listing="$(ls inputs | tr '\n' ' ')"
[ "$listing" = "graph_1000_s42.bin graph_1000_s7.bin " ] ||
    fail "inputs/ should hold only the two valid graphs, has: $listing"

# -----------------------------------------------------------------------------
if [ "$failures" -ne 0 ]; then
    echo "tests/test_cli.sh: $failures failure(s)" >&2
    exit 1
fi
echo "tests/test_cli.sh: OK"
