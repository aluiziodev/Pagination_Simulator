#include "bench/workload.h"

// Função que gera um plano de carga de trabalho com base nas opções do benchmark.
Workload workload_plan(const BenchOptions *o) {
    Workload w = {.pattern = o->pattern, .size = o->size, .stride = 1, .seed = o->seed};
    if (w.pattern == PAGE_STRIDE) w.stride = o->page_size;
    if (w.pattern == SPARSE) w.stride = o->huge_size / 4;
    w.count = 1 + (w.size - 1) / w.stride;
    if (w.pattern == LOCAL) {
        w.window = w.size < o->page_size ? w.size : o->page_size;
        w.start = w.seed % (w.size - w.window + 1);
    }
    return w;
}

// Mistura determinística SplitMix64 para escolher um byte por faixa esparsa. 
static uint64_t mix(uint64_t x) {
    x = (x ^ (x >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
    x = (x ^ (x >> 27)) * UINT64_C(0x94d049bb133111eb);
    return x ^ (x >> 31);
}

// Função que calcula o deslocamento e se é uma operação de escrita 
// para um acesso específico na carga de trabalho.
Access workload_access(const Workload *w, size_t i) {
    size_t offset = i * w->stride;
    if (w->pattern == LOCAL) offset = w->start + i % w->window;
    if (w->pattern == SPARSE) {
        size_t remaining = w->size - offset;
        size_t width = remaining < w->stride ? remaining : w->stride;
        offset += mix(w->seed + i + UINT64_C(0x9e3779b97f4a7c15)) % width;
    }
    return (Access){.offset = offset, .write = ((i + w->seed) & 3) == 0};
}

// Função que executa a carga de trabalho, realizando os acessos de memória e 
// retornando a soma dos valores lidos.
uint64_t workload_run(const Workload *w, volatile unsigned char *data) {
    uint64_t sum = 0;
    for (size_t i = 0; i < w->count; i++) {
        Access a = workload_access(w, i);
        if (a.write) data[a.offset] = (unsigned char)(i + w->seed);
        else sum += data[a.offset];
    }
    return sum;
}
