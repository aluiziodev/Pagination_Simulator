#ifndef PAGER_BENCH_TLB_H
#define PAGER_BENCH_TLB_H

#include "bench/workload.h"

void report_tlb(const Workload *work, unsigned char *data, bool huge);

#endif
