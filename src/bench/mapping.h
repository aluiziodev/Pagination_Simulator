#ifndef PAGER_BENCH_MAPPING_H
#define PAGER_BENCH_MAPPING_H

#include "bench/memory.h"

// Estrutura que representa o mapeamento de uma região de memória, 
// incluindo informações sobre páginas enormes e swap.
typedef struct {
    bool known;
    size_t huge_bytes, swap_bytes;
} Mapping;

Mapping region_inspect(const Region *region);
bool mapping_valid(Mapping m, bool huge, bool advised);

#endif
