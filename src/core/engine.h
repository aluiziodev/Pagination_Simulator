#ifndef PAGER_ENGINE_H
#define PAGER_ENGINE_H

#include "core/contracts.h"

// Estrutura que representa o estado do simulador de memória virtual, 
// incluindo as opções de execução, a memória física e estatísticas de execução.
typedef struct {
    const Options *options;
    Frame *memory;
    size_t position, hand, faults, evictions, writes;
} Engine;

// Estrutura que representa o resultado de um passo do simulador,
typedef struct {
    size_t frame;
    bool hit;
    Frame removed;
} Step;

Step advance(Engine *engine);

#endif
