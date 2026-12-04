#include "cli/input.h"
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *const policy_names[] = {"FIFO","LRU","Ótimo","Clock","NRU","LFU","MFU"};

// Função auxiliar para verificar se uma string representa um número inteiro válido dentro de um limite.
static bool number(const char *s, uintmax_t limit, uintmax_t *out) {
    if (*s < '0' || *s > '9') return false;
    char *end;
    errno = 0;
    *out = strtoumax(s, &end, 10);
    return !errno && !*end && *out <= limit;
}

// Função auxiliar para exibir mensagens de erro formatadas.
static bool error(const char *message, const char *value) {
    fprintf(stderr, "\n%s%s\n", message, value);
    return false;
}

// Função para analisar os argumentos da linha de comando e preencher a estrutura Options com as opções de execução do simulador.
bool parse(int argc, char **argv, Options *o) {
    const char *const keys[] = {"fifo","lru","opt","clock","nru","lfu","mfu"};
    bool selected = false, compare = false;

    for (int i = 1; i < argc; i++) {
        const char *flag = argv[i];
        if (!strcmp(flag, "--compare")) {
            if (compare) return error("Argumento repetido: ", flag);
            compare = true;
            continue;
        }

        // Verifica se o argumento é --verbose ou --visual e define o modo de saída correspondente.
        if (!strcmp(flag, "--verbose") || !strcmp(flag, "--visual")) {
            if (o->mode != SUMMARY) return error("Use --verbose ou --visual.", "");
            o->mode = !strcmp(flag, "--visual") ? VISUAL : VERBOSE;
            continue;
        }

        if (strcmp(flag,"--algo") && strcmp(flag,"--frames") && strcmp(flag,"--trace") &&
            strcmp(flag,"--repetitions"))
            return error("Argumento desconhecido: ", flag);

        if (++i == argc) return error("Valor ausente para ", flag);

        const char *value = argv[i];
        if (!strcmp(flag, "--repetitions") && !o->repetitions) {
            uintmax_t n;
            if (!number(value, PTRDIFF_MAX / sizeof(double), &n) || !n)
                return error("--repetitions exige uma quantidade positiva de amostras.", "");
            o->repetitions = n;
            continue;
        }

        // Verifica se o argumento é --algo e se uma política já foi selecionada. 
        // Se não, procura a política correspondente na lista de chaves.
        if (!strcmp(flag,"--algo") && !selected) {
            size_t p = 0;

            while (p < sizeof(keys)/sizeof(*keys) && strcmp(keys[p], value)) p++;

            if (p == sizeof(keys)/sizeof(*keys)) return error("Algoritmo inválido: ", value);

            o->policy = (Policy)p;
            selected = true;

        } 
        else if (!strcmp(flag,"--frames") && !o->frames) {
            uintmax_t n;
            if (!number(value, SIZE_MAX, &n) || !n) return error("--frames deve ser um inteiro maior ou igual a 1.", "");
            o->frames = n;
        } 
        else if (!strcmp(flag,"--trace") && !o->path) {
            if (!*value) return error("--trace exige um caminho de arquivo.", "");
            o->path = value;
        } 
        else return error("Argumento repetido: ", flag);
    }
    if (!compare && o->repetitions) return error("--repetitions requer --compare.", "");
    if (compare && o->mode != SUMMARY) return error("--compare requer execução em lote.", "");
    if (compare && !o->repetitions) o->repetitions = 7;
    return (selected && o->frames && o->path) || error("--algo, --frames e --trace são obrigatórios.", "");
}

// Função para ler o arquivo de traço especificado em Options e preencher a 
// estrutura Options com as referências de página.
bool read_trace(Options *o) {
    FILE *file = fopen(o->path, "r");

    if (!file) {
        fprintf(stderr, "Não foi possível abrir o traço: %s\n", o->path);
        return false;
    }

    char *line = NULL;
    size_t size = 0, lineno = 0;
    const char *ws = " \t\r\n\v\f";
    bool ok = true;
    ssize_t length;

    while ((length = getline(&line, &size, file)) >= 0) {
        lineno++;
        bool embedded_null = memchr(line, 0, length) != NULL;
        char *page = strtok(line, ws);

        if (page && *page == '#') continue;
        if (!page && !embedded_null) continue;

        char *access = strtok(NULL, ws);
        uintmax_t id;
        if (embedded_null || !number(page, UINT64_MAX, &id) ||
            (access && strcmp(access,"R") && strcmp(access,"W")) || strtok(NULL, ws)) {
            fprintf(stderr, "%s: linha %zu: referência inválida. Esperado: página [R|W].\n", o->path, lineno);
            ok = false;
            break;
        }
        if (o->count == o->capacity) {
            size_t capacity = o->capacity ? o->capacity * 2 : 64;
            Reference *refs = capacity > o->capacity && capacity <= SIZE_MAX / sizeof(*refs)
                ? realloc(o->trace, capacity * sizeof(*refs)) : NULL;
            if (!refs) {
                fputs("Memória insuficiente.\n", stderr);
                ok = false;
                break;
            }
            o->trace = refs;
            o->capacity = capacity;
        }
        o->trace[o->count++] = (Reference){id, access && *access == 'W'};
    }
    if (ok && !feof(file)) {
        fprintf(stderr, "Erro ao ler o traço: %s\n", o->path);
        ok = false;
    }
    free(line);
    fclose(file);
    return ok;
}
