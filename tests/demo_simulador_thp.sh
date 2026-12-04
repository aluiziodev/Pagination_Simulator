#!/bin/sh
# Ensaio da apresentação: repete o traço de escritas mantendo a ordem de R/W.
set -eu
cd "$(dirname "$0")/.."
make pager
trace=$(mktemp)
trap 'rm -f "$trace"' EXIT
awk '{ linha[NR] = $0 } END {
    for (r = 0; r < 131072; r++)
        for (i = 1; i <= NR; i++) print linha[i]
}' trace/escritas.trace > "$trace"
./pager --algo lru --frames 3 --trace "$trace" --compare --repetitions 11
