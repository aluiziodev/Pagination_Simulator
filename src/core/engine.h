#ifndef PAGER_ENGINE_H
#define PAGER_ENGINE_H

#include "core/contracts.h"

typedef struct {
    const Options *options;
    Frame *memory;
    size_t position, hand, faults, evictions, writes;
} Engine;
typedef struct {
    size_t frame;
    bool hit;
    Frame removed;
} Step;

Step advance(Engine *engine);

#endif
