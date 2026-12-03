#ifndef PAGER_CONTRACTS_H
#define PAGER_CONTRACTS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum { FIFO, LRU, OPT, CLOCK, NRU, LFU, MFU } Policy;
typedef enum { SUMMARY, VERBOSE, VISUAL } Mode;
typedef struct { uint64_t page; bool write; } Reference;
typedef struct {
    Reference *trace;
    size_t count, capacity, frames;
    Policy policy;
    Mode mode;
    const char *path;
} Options;
typedef struct {
    uint64_t page;
    size_t loaded, last, frequency; /* frequency == 0 indica frame livre */
    bool referenced, dirty;
} Frame;

#endif
