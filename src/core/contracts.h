#ifndef PAGER_CONTRACTS_H
#define PAGER_CONTRACTS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Poliicas de substituição de páginas suportadas pelo simulador.
typedef enum { FIFO, LRU, OPT, CLOCK, NRU, LFU, MFU } Policy;

// Politicas de saída suportadas pelo simulador.
typedef enum { SUMMARY, VERBOSE, VISUAL } Mode;

/* Estrutura que representa uma referência de página, 
contendo o número da página e se a operação é de escrita.*/
typedef struct { 
    uint64_t page; 
    bool write; } 
Reference;

// Estrutura que representa as opções de execução do simulador,
typedef struct {
    Reference *trace;
    size_t count, capacity, frames;
    size_t repetitions; // Zero na simulação comum, positivo na comparação com THP. 
    Policy policy;
    Mode mode;
    const char *path;
} Options;

// Estrutura que representa um frame de memória, contendo informações sobre a página carregada.
typedef struct {
    uint64_t page;
    size_t loaded, last, frequency; /* frequency == 0 indica frame livre */
    bool referenced, dirty;
} Frame;

#endif
