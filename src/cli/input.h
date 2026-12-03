#ifndef PAGER_INPUT_H
#define PAGER_INPUT_H

#include "core/contracts.h"

extern const char *const policy_names[];
bool parse(int argc, char **argv, Options *options);
bool read_trace(Options *options);

#endif
