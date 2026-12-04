#ifndef PAGER_BENCH_H
#define PAGER_BENCH_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Enumeração que representa os padrões de referência de página suportados pelo benchmark.
typedef enum { SEQUENTIAL, PAGE_STRIDE, LOCAL, SPARSE } Pattern;

// Estrutura que representa as opções de execução do benchmark, incluindo o padrão de referência, tamanho da memória, número de repetições e outras configurações.
typedef struct {
    Pattern pattern;
    size_t size, repetitions, page_size, huge_size;
    uint64_t seed;
    bool huge, visual, compare, tlb;
} BenchOptions;

extern const char *const pattern_names[];
void bench_usage(const char *program);
bool bench_parse(int argc, char **argv, BenchOptions *options);
int benchmark(const BenchOptions *options);

#endif
