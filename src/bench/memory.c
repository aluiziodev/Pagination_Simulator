#define _GNU_SOURCE
#include "bench/memory.h"
#include <stdint.h>
#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>

// Funções para criar, inspecionar e liberar regiões de memória, com suporte a páginas enormes (THP) ou páginas normais.
const char *region_mechanism(bool huge) {
    return huge ? "mmap + MADV_HUGEPAGE (THP)" : "mmap + MADV_NOHUGEPAGE";
}

// Cria uma região de memória com o tamanho especificado, alinhada a 2 MiB, 
// e aplica a política de aconselhamento de páginas (THP ou não).
bool region_create(Region *r, size_t size, bool huge) {
    const size_t alignment = 2 * 1024 * 1024;
    long base_page = sysconf(_SC_PAGESIZE);
    if (base_page <= 0 || alignment % (size_t)base_page != 0) {
        fputs("Tamanho de página incompatível com o alinhamento de 2 MiB.\n", stderr);
        return false;
    }

    size_t page = (size_t)base_page;
    size_t mapped = (size + page - 1) / page * page;
    if (mapped > SIZE_MAX - alignment - page) {
        fputs("Tamanho da região excede o limite de endereçamento.\n", stderr);
        return false;
    }

    // Guardas inacessíveis isolam o VMA para a leitura de smaps.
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
    return true;
}

// Libera a região de memória, desfazendo o mapeamento e limpando a estrutura.
void region_release(Region *r) {
    if (r->reservation && munmap(r->reservation, r->reserved) < 0) perror("munmap");
    *r = (Region){0};
}
