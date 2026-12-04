#include "bench/mapping.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

// Funções para inspecionar o mapeamento de uma região de memória, 
// verificando se as páginas estão sendo usadas corretamente e se há swap.
Mapping region_inspect(const Region *r) {
    FILE *smaps = fopen("/proc/self/smaps", "r");
    Mapping m = {0};
    if (!smaps) { perror("/proc/self/smaps"); return m; }
    uintptr_t start = (uintptr_t)r->data, end = start + r->mapped, next = start;
    bool inside = false, saw_huge = false, saw_swap = false, complete = true;
    char *line = NULL;
    size_t cap = 0;

    while (getline(&line, &cap, smaps) >= 0) {
        uintptr_t lo, hi;
        size_t kb;
        if (sscanf(line, "%" SCNxPTR "-%" SCNxPTR, &lo, &hi) == 2) {
            if (inside && !(saw_huge && saw_swap)) { complete = false; break; }
            if (lo >= end) break;
            inside = hi > start;
            if (!inside) continue;
            if (lo != next || hi <= lo || hi > end) { complete = false; break; }
            next = hi;
            saw_huge = saw_swap = false;
        } else if (inside && sscanf(line, "AnonHugePages: %zu kB", &kb) == 1) {
            m.huge_bytes += kb * 1024;
            saw_huge = true;
        } else if (inside && sscanf(line, "Swap: %zu kB", &kb) == 1) {
            m.swap_bytes += kb * 1024;
            saw_swap = true;
        }
    }

    m.known = complete && !ferror(smaps) && next == end && saw_huge && saw_swap;
    free(line);
    fclose(smaps);
    return m;
}

// Verifica se o mapeamento da região de memória é válido.
bool mapping_valid(Mapping m, bool huge, bool advised) {
    return advised && m.known && !m.swap_bytes && ((m.huge_bytes > 0) == huge);
}
