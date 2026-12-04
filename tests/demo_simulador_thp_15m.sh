#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
make pager

trace=$(mktemp)
trap 'rm -f "$trace"' EXIT
awk -v total=15000000 '
    { linha[NR] = $0 }
    END {
        if (!NR) exit 1
        for (i = 0; i < total; i++) print linha[i % NR + 1]
    }
' trace/escritas.trace > "$trace"
./pager --algo lru --frames 3 --trace "$trace" --compare --repetitions 11
