#include "bench/visual.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void page_range(const char *name, size_t offset, size_t size) {
    size_t first = offset - offset % size;
    printf("Página %s %zu: [0x%zx, 0x%zx]\n", name, offset / size, first, first + size - 1);
}

bool bench_preview(const BenchOptions *o, const Workload *work) {
    size_t i = 0, capacity = 0;
    char *line = NULL;
    bool run = false;
    for (;;) {
        Access a = workload_access(work, i);
        printf("\nOperação %zu/%zu | offset 0x%zx | %s | 1 byte\n", i + 1, work->count,
               a.offset, a.write ? "W (escrita)" : "R (leitura)");
        page_range("normal", a.offset, o->page_size);
        page_range("huge", a.offset, o->huge_size);
        puts("Comando + Enter: a=avançar, v=voltar, f=iniciar benchmark, q=sair");
        fflush(stdout);
        if (getline(&line, &capacity, stdin) < 0) break;
        line[strcspn(line, "\r\n")] = '\0';
        if (!strcmp(line, "q")) break;
        if (!strcmp(line, "f")) { run = true; break; }
        if (!strcmp(line, "a")) i += i + 1 < work->count;
        else if (!strcmp(line, "v")) i -= i > 0;
        else puts("Comando inválido.");
    }
    free(line);
    return run;
}
