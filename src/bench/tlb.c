#define _GNU_SOURCE
#include "bench/tlb.h"
#include <errno.h>
#include <inttypes.h>
#include <linux/perf_event.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>
#include <unistd.h>

void report_tlb(const Workload *work, unsigned char *data, bool huge) {
    printf("perf_event_open | dTLB-load-misses:u | %s | uma passagem extra: ",
           huge ? "huge" : "normal");
    struct perf_event_attr event = {
        .size = sizeof(event), .type = PERF_TYPE_HW_CACHE,
        .config = PERF_COUNT_HW_CACHE_DTLB | (PERF_COUNT_HW_CACHE_OP_READ << 8) |
                  (PERF_COUNT_HW_CACHE_RESULT_MISS << 16),
        .disabled = 1, .pinned = 1, .exclude_kernel = 1, .exclude_hv = 1,
        .read_format = PERF_FORMAT_TOTAL_TIME_RUNNING,
    };
    int fd = syscall(SYS_perf_event_open, &event, 0, -1, -1, PERF_FLAG_FD_CLOEXEC);
    if (fd < 0) { printf("indisponível (%s)\n", strerror(errno)); return; }
    if (ioctl(fd, PERF_EVENT_IOC_ENABLE, 0) < 0) {
        printf("indisponível (%s)\n", strerror(errno));
    } else {
        workload_run(work, data);
        struct { uint64_t misses, running; } count;
        if (ioctl(fd, PERF_EVENT_IOC_DISABLE, 0) < 0)
            printf("indisponível (%s)\n", strerror(errno));
        else if (read(fd, &count, sizeof(count)) == sizeof(count) && count.running)
            printf("%" PRIu64 " misses\n", count.misses);
        else puts("indisponível (contador sem leitura válida)");
    }
    close(fd);
}
