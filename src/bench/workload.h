#ifndef PAGER_WORKLOAD_H
#define PAGER_WORKLOAD_H

#include "bench/bench.h"

// Estrutura que representa a carga de trabalho do benchmark, 
// incluindo o padrão de referência, tamanho da memória, número de acessos e outras configurações.
typedef struct {
    Pattern pattern;
    size_t size, count, stride, window, start;
    uint64_t seed;
} Workload;


// Estrutura que representa um acesso de memória, 
// incluindo o deslocamento e se é uma operação de escrita.
typedef struct {
    size_t offset;
    bool write;
} Access;

Workload workload_plan(const BenchOptions *o);
Access workload_access(const Workload *work, size_t index);
uint64_t workload_run(const Workload *work, volatile unsigned char *data);

#endif
