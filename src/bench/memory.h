#ifndef PAGER_BENCH_MEMORY_H
#define PAGER_BENCH_MEMORY_H

#include "bench/bench.h"

// Estrutura que representa uma região de memória alocada para o benchmark,
// incluindo o ponteiro de reserva, o ponteiro para os dados, o tamanho reservado e mapeado, e se a região foi aconselhada para páginas enormes.
typedef struct {
    void *reservation;
    unsigned char *data;
    size_t reserved, mapped;
    bool advised;
} Region;

const char *region_mechanism(bool huge);
bool region_create(Region *region, const BenchOptions *o, bool huge);
void region_release(Region *region);

#endif
