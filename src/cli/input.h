#ifndef PAGER_INPUT_H
#define PAGER_INPUT_H

#include "core/contracts.h"

// Declaração dos nomes das políticas de substituição de páginas suportadas pelo simulador.
extern const char *const policy_names[];

// Parseia os argumentos da linha de comando e preenche a estrutura Options com as opções de execução do simulador.
bool parse(int argc, char **argv, Options *options);

// Lê o arquivo de traço especificado em Options e preenche a estrutura Options com as referências de página.
bool read_trace(Options *options);

#endif
