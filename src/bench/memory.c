#define _GNU_SOURCE
#include "bench/memory.h"
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>

const char *region_mechanism(bool huge) {
    return huge ? "mmap + MADV_HUGEPAGE (THP)" : "mmap + MADV_NOHUGEPAGE";
}

bool region_create(Region *r, const BenchOptions *o, bool huge) {
    size_t page = o->page_size, alignment = o->huge_size;
    size_t mapped = (o->size + page - 1) / page * page;
    if (mapped > SIZE_MAX - alignment - page) {
        fputs("Tamanho da região excede o limite de endereçamento.\n", stderr);
        return false;
    }
    /* Guardas inacessíveis isolam o VMA para a leitura de smaps. */
    size_t reserved = mapped + alignment + page;
    unsigned char *base = mmap(NULL, reserved, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (base == MAP_FAILED) { perror("mmap"); return false; }
    unsigned char *data = base + (alignment - (uintptr_t)base % alignment);
    *r = (Region){.reservation = base, .data = data, .reserved = reserved, .mapped = mapped};
    if (mprotect(data, mapped, PROT_READ | PROT_WRITE) < 0) {
        perror("mprotect");
        region_release(r);
        return false;
    }
    r->advised = madvise(data, mapped, huge ? MADV_HUGEPAGE : MADV_NOHUGEPAGE) == 0;
    if (!r->advised) perror(region_mechanism(huge));
    memset(data, 1, o->size);
    return true;
}

void region_release(Region *r) {
    if (r->reservation && munmap(r->reservation, r->reserved) < 0) perror("munmap");
    *r = (Region){0};
}
