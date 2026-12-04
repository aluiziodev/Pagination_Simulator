#include "bench/bench.h"
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

const char *const pattern_names[] = {"sequencial", "pagina", "localizado", "esparso"};

// Função que exibe a mensagem de uso do benchmark, incluindo as opções disponíveis e seus formatos esperados.
void bench_usage(const char *program) {
    fprintf(stderr, "Uso: %s --benchmark [--workload sequencial|pagina|localizado|esparso]\n"
            "  [--size N[B|KiB|MiB|GiB]] [--repetitions N] [--seed N] [--huge | --compare] [--visual] [--tlb]\n"
            "  [--page-size tamanho] [--huge-page-size tamanho]\n", program);
}


// Função auxiliar que verifica se uma string representa uma quantidade válida, 
// possivelmente com um sufixo de unidade (B, KiB, MiB, GiB), e converte para um valor numérico.
static bool quantity(const char *value, bool bytes, uintmax_t limit, uintmax_t *result) {
    char *end;
    if (*value < '0' || *value > '9') return false;
    errno = 0;
    uintmax_t n = strtoumax(value, &end, 10);
    uintmax_t scale = 1;
    if (bytes && !strcmp(end, "KiB")) scale = 1024;
    else if (bytes && !strcmp(end, "MiB")) scale = 1024 * 1024;
    else if (bytes && !strcmp(end, "GiB")) scale = 1024 * 1024 * 1024;
    else if (*end && !(bytes && !strcmp(end, "B"))) return false;
    if (errno || n > limit / scale) return false;
    *result = n * scale;
    return true;
}

// Função que analisa os argumentos da linha de comando e 
// preenche a estrutura BenchOptions com as opções de execução do benchmark.
bool bench_parse(int argc, char **argv, BenchOptions *o) {
    enum { BENCH, HUGE, VIS, COMPARE, TLB, WORK, SIZE, REPS, SEED, PAGE, HPAGE, COUNT };
    const char *const flags[] = {"--benchmark", "--huge", "--visual", "--compare", "--tlb", "--workload", "--size",
                                 "--repetitions", "--seed", "--page-size", "--huge-page-size"};
    bool seen[COUNT] = {false};
    long base = sysconf(_SC_PAGESIZE);
    if (base <= 0) return false;
    *o = (BenchOptions){.size = 32 * 1024 * 1024, .repetitions = 7, .seed = 1,
                        .page_size = (size_t)base, .huge_size = 2 * 1024 * 1024};
    for (int i = 1; i < argc; i++) {
        int k = 0;
        while (k < COUNT && strcmp(argv[i], flags[k])) k++;
        if (k == COUNT || seen[k]) {
            fprintf(stderr, "Opção desconhecida ou repetida: %s\n", argv[i]);
            return false;
        }
        seen[k] = true;
        if (k <= TLB) continue; // Opções sem valor.
        if (++i == argc) {
            fprintf(stderr, "Valor ausente para %s\n", flags[k]);
            return false;
        }
        if (k == WORK) {
            size_t patterns = sizeof(pattern_names) / sizeof(*pattern_names);
            size_t p = 0;
            while (p < patterns && strcmp(argv[i], pattern_names[p])) p++;
            if (p == patterns) {
                fprintf(stderr, "Workload desconhecido: %s\n", argv[i]);
                return false;
            }
            o->pattern = (Pattern)p;
            continue;
        }
        uintmax_t n;
        bool bytes = k == SIZE || k == PAGE || k == HPAGE;
        uintmax_t limit = k == SEED ? UINT64_MAX : PTRDIFF_MAX;
        if (!quantity(argv[i], bytes, limit, &n) || (k != SEED && !n)) {
            fprintf(stderr, "Valor inválido para %s: %s\n", flags[k], argv[i]);
            return false;
        }
        switch (k) {
        case SIZE: o->size = n; break;
        case REPS: o->repetitions = n; break;
        case SEED: o->seed = n; break;
        case PAGE: o->page_size = n; break;
        case HPAGE: o->huge_size = n; break;
        }
    }
    if (o->page_size != (size_t)base || o->huge_size <= o->page_size ||
        (o->huge_size & (o->huge_size - 1))) {
        fprintf(stderr, "Use página normal de %ld bytes e página huge maior, potência de dois.\n", base);
        return false;
    }
    o->huge = seen[HUGE];
    o->visual = seen[VIS];
    o->compare = seen[COMPARE];
    o->tlb = seen[TLB];
    if (o->compare && o->huge) {
        fputs("Use --compare ou --huge.\n", stderr);
        return false;
    }
    return seen[BENCH];
}
