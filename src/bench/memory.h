#ifndef PAGER_BENCH_MEMORY_H
#define PAGER_BENCH_MEMORY_H

#include <stdbool.h>
#include <stddef.h>

// Reserva completa e intervalo útil para os frames e referências. 
typedef struct {
    void *reservation;
    unsigned char *data;
    size_t reserved, mapped;
    bool advised;
} Region;

const char *region_mechanism(bool huge);
bool region_create(Region *region, size_t size, bool huge);
void region_release(Region *region);

#endif
