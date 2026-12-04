#include "cli/output.h"
#include "cli/input.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

static double rate(const Engine *e) {
    return e->position ? 100.0 * e->faults / e->position : 0;
}

static void pages(const Engine *e) {
    for (size_t i = 0; i < e->options->frames; i++) {
        if (i) putchar(' ');
        if (e->memory[i].frequency) printf("%" PRIu64, e->memory[i].page);
        else putchar('.');
    }
}

void print_summary(const Engine *e) {
    printf("Algoritmo: %s\nFrames: %zu\nReferências: %zu\nFaltas de página: %zu\n"
           "Taxa de faltas: %.2f%%\nEvicções: %zu\nEscritas em disco: %zu\n"
           "Conjunto residente final:\nframe_ids:", policy_names[e->options->policy],
           e->options->frames, e->position, e->faults, rate(e), e->evictions, e->writes);
    for (size_t i = 0; i < e->options->frames; i++) printf(" %zu", i);
    printf("\npage_ids: ");
    pages(e);
    putchar('\n');
}

static void verbose(const Engine *e, Step step) {
    Reference ref = e->options->trace[e->position - 1];
    printf("%zu  ref=%" PRIu64 "%s  [", e->position, ref.page, ref.write ? " W" : "");
    pages(e);
    printf("]  %s", step.hit ? "acerto" : "falta");
    if (step.removed.frequency)
        printf(" (remove %" PRIu64 "%s)", step.removed.page, step.removed.dirty ? ", escrita em disco" : "");
    putchar('\n');
}

static void screen(const Engine *e, Step step, bool color) {
    size_t total = e->options->count;
    if (color) printf("\033[2J\033[H");
    printf("\n=== Simulação visual | %s | passo %zu/%zu ===\n",
           policy_names[e->options->policy], e->position, total);
    if (!e->position) puts("Estado inicial: todos os frames estão vazios.");
    else {
        Reference ref = e->options->trace[e->position - 1];
        printf("Referência: página %" PRIu64 " (%s) | %s | frame %zu\n", ref.page,
               ref.write ? "escrita" : "leitura", step.hit ? "ACERTO" : "FALTA", step.frame);
        if (step.hit) puts("Nenhuma página entrou ou saiu.");
        else if (step.removed.frequency)
            printf("Entrou: %" PRIu64 " | Saiu: %" PRIu64 "%s\n", ref.page,
                   step.removed.page, step.removed.dirty ? " (escrita em disco)" : "");
        else printf("Entrou: %" PRIu64 " | Saiu: —\n", ref.page);
    }
    puts("\nMemória física:");
    for (size_t i = 0; i < e->options->frames; i++) {
        Frame f = e->memory[i];
        printf("  frame %zu | ", i);
        if (f.frequency)
            printf("página %s%" PRIu64 "%s%s | R=%d M=%d freq=%zu",
                   color && f.dirty ? "\033[1;33m" : "", f.page, f.dirty ? "*" : "",
                   color && f.dirty ? "\033[0m" : "", f.referenced, f.dirty, f.frequency);
        else putchar('.');
        puts(e->position && i == step.frame ? "  <-- acesso" : "");
    }
    printf("\nProgresso: %zu/%zu\n%s\nEstatísticas até este passo\n"
           "  Referências: %zu | Faltas: %zu | Taxa: %.2f%%\n"
           "  Evicções: %zu | Escritas em disco: %zu\n%s",
           e->position, total, color ? "\033[1;36m" : "", e->position,
           e->faults, rate(e), e->evictions, e->writes, color ? "\033[0m" : "");
    printf("\nComandos: a=avançar, v=voltar, f=executar até o fim, q=sair (teclas diretas)\n> ");
    fflush(stdout);
}

static void visual(Engine *e) {
    struct termios saved;
    bool direct = isatty(STDIN_FILENO) && tcgetattr(STDIN_FILENO, &saved) == 0;
    if (direct) {
        struct termios settings = saved;
        settings.c_lflag &= ~(ICANON | ECHO);
        settings.c_cc[VMIN] = 1;
        settings.c_cc[VTIME] = 0;
        direct = tcsetattr(STDIN_FILENO, TCSANOW, &settings) == 0;
    }
    size_t total = e->options->count, capacity = 0;
    char *line = NULL;
    Step step = {0};
    if (!total) {
        puts("=== Resultado final ===");
        print_summary(e);
    }
    for (;;) {
        screen(e, step, isatty(STDOUT_FILENO));
        int key;
        if (direct) key = getchar();
        else {
            ssize_t len = getline(&line, &capacity, stdin);
            if (len < 0) break;
            if (len && line[len-1] == '\n') len--;
            key = len == 1 ? line[0] : 0;
        }
        if (key == EOF || key == 'q') break;
        size_t target = e->position;
        if (key == 'v') {
            if (!target) continue;
            target--;
            /* Reproduz o prefixo para restaurar inclusive o ponteiro de Clock. */
            memset(e->memory, 0, e->options->frames * sizeof(Frame));
            *e = (Engine){.options = e->options, .memory = e->memory};
        } else if (key == 'a') target += target < total;
        else if (key == 'f') target = total;
        else {
            puts("Comando inválido. Use a, v, f ou q.");
            continue;
        }
        bool finishing = target == total && e->position < total;
        while (e->position < target) step = advance(e);
        if (finishing) {
            puts("\n=== Resultado final ===");
            print_summary(e);
        }
    }
    free(line);
    if (direct) tcsetattr(STDIN_FILENO, TCSANOW, &saved);
}

void run(Engine *e) {
    if (e->options->mode == VISUAL) {
        visual(e);
        return;
    }
    while (e->position < e->options->count) {
        Step step = advance(e);
        if (e->options->mode == VERBOSE) verbose(e, step);
    }
    print_summary(e);
}
