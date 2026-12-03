#!/usr/bin/env sh
set -eu
cd "$(dirname "$0")/.."
make pager
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
./pager --algo lru --frames 3 --trace trace/silberschatz2001.trace > "$work/summary"
diff -u - "$work/summary" <<'EXPECTED'
Algoritmo: LRU
Frames: 3
Referências: 20
Faltas de página: 12
Taxa de faltas: 60.00%
Evicções: 9
Escritas em disco: 0
Conjunto residente final:
frame_ids: 0 1 2
page_ids: 1 0 7
EXPECTED

printf '3\n3\n2 W\n3\n5 W\n' > "$work/trace"
./pager --algo lru --frames 2 --trace "$work/trace" --verbose > "$work/verbose"
grep -Fx '1  ref=3  [3 .]  falta' "$work/verbose"
grep -Fx '2  ref=3  [3 .]  acerto' "$work/verbose"
grep -Fx '5  ref=5 W  [3 5]  falta (remove 2, escrita em disco)' "$work/verbose"

printf '7\n0\n7\n1 W\n2\n' > "$work/trace"
printf 'v\na\na\nv\na\nf\nv\na\na\nq\n' |
    ./pager --algo fifo --frames 2 --trace "$work/trace" --visual > "$work/visual"
awk '
/^=== Simulação visual/ {sub(/ ===$/, "", $0); step = $NF; screen = ""; active = 1}
active {screen = screen $0 "\n"}
active && /^Comandos:/ {
    if (step in previous && previous[step] != screen) exit 1
    previous[step] = screen
    count[step]++
    active = 0
}
END {
    if (count["0/5"] != 2 || count["1/5"] != 2 || count["2/5"] != 2 ||
        count["4/5"] != 1 || count["5/5"] != 3) exit 1
    if (previous["4/5"] !~ /Referências: 4 \| Faltas: 3/ ||
        previous["5/5"] !~ /Evicções: 2 \| Escritas em disco: 0/) exit 1
}' "$work/visual"
grep -F 'Entrou: 2 | Saiu: 0' "$work/visual" >/dev/null
grep -F 'frame 0 | página 1* | R=1 M=1' "$work/visual" >/dev/null
test "$(grep -c 'Resultado final' "$work/visual")" = 2
printf 'q\n' | ./pager --algo fifo --frames 4 --trace /dev/null --visual > "$work/empty"
grep -Fx 'Taxa de faltas: 0.00%' "$work/empty"
grep -Fx 'page_ids: . . . .' "$work/empty"
printf 'Testes da interface passaram.\n'
