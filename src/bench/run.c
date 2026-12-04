#include "bench/mapping.h"
#include "bench/visual.h"
#include "bench/tlb.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <sys/utsname.h>

typedef struct {
    bool huge;
    Region region;
    Mapping before, after;
    double setup_ns, median_ns, *samples;
    uint64_t checksum;
} Measurement;

static bool timestamp(struct timespec *t) {
    if (clock_gettime(CLOCK_MONOTONIC, t) == 0) return true;
    perror("clock_gettime");
    return false;
}

static double elapsed_ns(struct timespec start, struct timespec end) {
    return (end.tv_sec - start.tv_sec) * 1e9 + (end.tv_nsec - start.tv_nsec);
}

static bool prepare(Measurement *m, const BenchOptions *o, const Workload *work) {
    m->samples = calloc(o->repetitions, sizeof(*m->samples));
    if (!m->samples) { perror("Amostras"); return false; }
    struct timespec start, end;
    if (!timestamp(&start) || !region_create(&m->region, o, m->huge) || !timestamp(&end)) return false;
    m->setup_ns = elapsed_ns(start, end);
    m->before = region_inspect(&m->region);
    workload_run(work, m->region.data);
    return true;
}

static bool sample(Measurement *m, const Workload *work, size_t i) {
    struct timespec start, end;
    if (!timestamp(&start)) return false;
    uint64_t sum = workload_run(work, m->region.data);
    if (!timestamp(&end)) return false;
    m->samples[i] = elapsed_ns(start, end);
    m->checksum = m->checksum * UINT64_C(31) + sum;
    return true;
}

static int compare_ns(const void *a, const void *b) {
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

static bool confirmed(const Measurement *m) {
    return mapping_valid(m->before, m->huge, m->region.advised) &&
           mapping_valid(m->after, m->huge, m->region.advised);
}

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
           "Loop (mínimo / máximo): %.0f / %.0f ns\nChecksum: %" PRIu64 "\n",
           m->setup_ns, m->median_ns, m->samples[0], m->samples[n - 1], m->checksum);
}

static void machine_info(void) {
    struct utsname u;
    if (uname(&u) == 0) printf("Máquina: %s (%s)\nKernel: %s %s\n", u.nodename, u.machine, u.sysname, u.release);
    FILE *cpu = fopen("/proc/cpuinfo", "r");
    char *line = NULL;
    size_t cap = 0;
    const char *model = "indisponível";
    while (cpu && getline(&line, &cap, cpu) >= 0) {
        char *colon = strchr(line, ':');
        if (!colon) continue;
        size_t key_length = (size_t)(colon - line);
        while (key_length && (line[key_length - 1] == ' ' || line[key_length - 1] == '\t')) key_length--;
        line[key_length] = '\0';
        if (!strcmp(line, "model name") || !strcmp(line, "Hardware") || !strcmp(line, "cpu")) {
            char *value = colon + 1 + strspn(colon + 1, " \t");
            value[strcspn(value, "\r\n")] = '\0';
            model = value;
            break;
        }
    }
    printf("CPU: %s\n", model);
    free(line);
    if (cpu) fclose(cpu);
}

int benchmark(const BenchOptions *o) {
    Workload work = workload_plan(o);
    if (o->visual && !bench_preview(o, &work)) return 0;
    machine_info();
    printf("Workload: %s\nBuffer: %zu bytes\nOperações por repetição: %zu\n"
           "Semente: %" PRIu64 "\nRepetições: %zu\nPágina normal: %zu bytes | Alinhamento huge: %zu bytes\n",
           pattern_names[o->pattern], o->size, work.count, o->seed, o->repetitions, o->page_size, o->huge_size);
    Measurement modes[2] = {{.huge = o->huge}, {.huge = true}};
    size_t count = o->compare ? 2 : 1;
    bool ok = true;
    for (size_t j = 0; ok && j < count; j++) ok = prepare(&modes[j], o, &work);
    for (size_t i = 0; ok && i < o->repetitions; i++) {
        size_t first = i % count;
        ok = sample(&modes[first], &work, i);
        if (ok && o->compare) ok = sample(&modes[1 - first], &work, i);
    }
    if (ok) {
        for (size_t j = 0; j < count; j++) report(&modes[j], o->repetitions);
        if (o->compare) {
            if (confirmed(&modes[0]) && confirmed(&modes[1]) &&
                modes[0].checksum == modes[1].checksum && modes[0].median_ns > 0)
                printf("Ganho percentual (normal vs. huge): %+.2f%%\n",
                       100 * (modes[0].median_ns - modes[1].median_ns) / modes[0].median_ns);
            else puts("Comparação indisponível para este par de medições.");
        }
    }
    for (size_t j = 0; j < count; j++) {
        if (ok && o->tlb) report_tlb(&work, modes[j].region.data, modes[j].huge);
        region_release(&modes[j].region);
        free(modes[j].samples);
    }
    return ok ? 0 : 1;
}
