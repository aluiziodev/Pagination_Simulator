#include "bench/bench.h"
#include "bench/mapping.h"
#include "cli/output.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

// Estrutura que representa uma medição de desempenho do simulador,
// incluindo informações sobre a região de memória, tempo de execução e resultados do simulador.
typedef struct {
    bool huge;
    Region region;
    Mapping before, after;
    double setup_ns, median_ns, *samples;
    Options simulation;
    Engine engine;
} Measurement;

// Função auxiliar para obter o timestamp atual em nanosegundos.
static bool timestamp(struct timespec *t) {
    if (clock_gettime(CLOCK_MONOTONIC, t) == 0) return true;
    perror("clock_gettime");
    return false;
}

// Função auxiliar para calcular o tempo decorrido em nanosegundos entre dois timestamps.
static double elapsed_ns(struct timespec start, struct timespec end) {
    return (end.tv_sec - start.tv_sec) * 1e9 + (end.tv_nsec - start.tv_nsec);
}

// Cada passagem do simulador parte de frames vazios, inclusive após o aquecimento. 
static bool run_pass(Measurement *m, double *sample_ns) {
    memset(m->engine.memory, 0, m->simulation.frames * sizeof(Frame));
    m->engine = (Engine){.options = &m->simulation, .memory = m->engine.memory};
    struct timespec start, end;
    if (sample_ns && !timestamp(&start)) return false;
    while (m->engine.position < m->simulation.count) advance(&m->engine);
    if (sample_ns) {
        if (!timestamp(&end)) return false;
        *sample_ns = elapsed_ns(start, end);
    }
    return true;
}

// Prepara a medição, alocando amostras e criando a região de memória,
static bool prepare(Measurement *m, const Options *sim, size_t size) {
    m->samples = calloc(sim->repetitions, sizeof(*m->samples));
    if (!m->samples) { perror("Amostras"); return false; }
    struct timespec start, end;
    if (!timestamp(&start) || !region_create(&m->region, size, m->huge)) return false;

    // O primeiro toque preenche a região com os frames e o traço do simulador. 
    Frame *frames = (Frame *)m->region.data;
    memset(frames, 0, sim->frames * sizeof(Frame));
    m->simulation = *sim;
    m->simulation.trace = (Reference *)(frames + sim->frames);
    m->simulation.capacity = sim->count;
    if (sim->count) memcpy(m->simulation.trace, sim->trace, sim->count * sizeof(Reference));
    m->engine = (Engine){.options = &m->simulation, .memory = frames};

    if (!timestamp(&end)) return false;
    m->setup_ns = elapsed_ns(start, end);
    m->before = region_inspect(&m->region);
    return run_pass(m, NULL);
}

// Compara duas simulações do simulador, verificando se os resultados são idênticos.
static bool same_simulation(const Engine *a, const Engine *b) {
    if (a->position != b->position || a->faults != b->faults || a->evictions != b->evictions ||
        a->writes != b->writes || a->hand != b->hand) return false;
    for (size_t i = 0; i < a->options->frames; i++) {
        const Frame *x = &a->memory[i], *y = &b->memory[i];
        if (x->page != y->page || x->loaded != y->loaded || x->last != y->last ||
            x->frequency != y->frequency || x->referenced != y->referenced || x->dirty != y->dirty)
            return false;
    }
    return true;
}

// Função auxiliar para comparar dois valores de tempo em nanosegundos, usada para ordenação.
static int compare_ns(const void *a, const void *b) {
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

// Verifica se a medição foi confirmada, ou seja, se o mapeamento da região de memória é válido antes e depois da execução do simulador.
static bool confirmed(const Measurement *m) {
    return mapping_valid(m->before, m->huge, m->region.advised) &&
           mapping_valid(m->after, m->huge, m->region.advised);
}

// Imprime informações sobre o mapeamento da região de memória, incluindo se as páginas enormes foram confirmadas e a quantidade de bytes usados.
static void print_mapping(const char *when, Mapping info) {
    if (info.known)
        printf("Huge Pages confirmadas (%s): %zu bytes | swap: %zu bytes\n",
               when, info.huge_bytes, info.swap_bytes);
    else printf("Huge Pages (%s): verificação indisponível em /proc/self/smaps\n", when);
}

static void report(Measurement *m, size_t n) {
    m->after = region_inspect(&m->region);
    qsort(m->samples, n, sizeof(*m->samples), compare_ns);
    m->median_ns = (m->samples[(n - 1) / 2] + m->samples[n / 2]) / 2;
    printf("\nModo solicitado: %s\nMecanismo: %s\n", m->huge ? "huge" : "normal", region_mechanism(m->huge));
    print_mapping("início", m->before);
    print_mapping("fim", m->after);
    if (!confirmed(m))
        puts("Aviso: modo solicitado sem confirmação ou com swap. Medição inválida para comparação.");
    printf("Preparação e first-touch: %.0f ns\nLoop (mediana): %.1f ns\n"
           "Loop (mínimo / máximo): %.0f / %.0f ns\n",
           m->setup_ns, m->median_ns, m->samples[0], m->samples[n - 1]);
    print_summary(&m->engine);
}

// Compara duas simulações do simulador, executando o benchmark com e sem páginas enormes (THP) e verificando se os resultados são idênticos.
int compare_simulation(const Options *sim) {
    if (sim->frames > PTRDIFF_MAX / sizeof(Frame) ||
        sim->count > (PTRDIFF_MAX - sim->frames * sizeof(Frame)) / sizeof(Reference)) {
        fputs("O traço e os frames excedem o limite de endereçamento.\n", stderr);
        return 1;
    }
    size_t size = sim->frames * sizeof(Frame) + sim->count * sizeof(Reference);
    printf("Simulação de paginação\n"
           "Região de frames e referências: %zu bytes\nRepetições por modo: %zu\n",
           size, sim->repetitions);

    Measurement modes[2] = {{.huge = false}, {.huge = true}};
    Measurement *normal = &modes[0], *huge = &modes[1];
    bool ok = prepare(normal, sim, size) && prepare(huge, sim, size);
    for (size_t i = 0; ok && i < sim->repetitions; i++) {
        Measurement *first = &modes[i % 2], *second = &modes[1 - i % 2];
        ok = run_pass(first, &first->samples[i]) && run_pass(second, &second->samples[i]);
        if (ok && !same_simulation(&normal->engine, &huge->engine)) {
            fprintf(stderr, "Resultados divergentes na repetição %zu.\n", i + 1);
            ok = false;
        }
    }
    if (ok) {
        report(normal, sim->repetitions);
        report(huge, sim->repetitions);
        puts("Resultados do simulador idênticos nas duas configurações.");
        if (sim->count && normal->median_ns > 0 && confirmed(normal) && confirmed(huge))
            printf("Ganho percentual (normal vs. huge): %+.2f%%\n",
                   100 * (normal->median_ns - huge->median_ns) / normal->median_ns);
        else puts("Comparação indisponível para este par de medições.");
    }
    for (size_t j = 0; j < 2; j++) {
        region_release(&modes[j].region);
        free(modes[j].samples);
    }
    return ok ? 0 : 1;
}
