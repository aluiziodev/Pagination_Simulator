#include "bench/bench.h"
#include "cli/input.h"
#include "cli/output.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Arquivo de entrada 
int main(int argc, char **argv) {
    for (int i = 1; i < argc; i++) {
        // Ignora o argumento do traço, que será lido posteriormente.
        if (!strcmp(argv[i], "--trace") && i + 1 < argc) { i++; continue; }
        // Caso o usuário queira executar o benchmark, chama a função correspondente.
        if (!strcmp(argv[i], "--benchmark")) {
            BenchOptions bench;
            if (bench_parse(argc, argv, &bench)) return benchmark(&bench);
            bench_usage(argv[0]);
            return 1;
        }
    }
    // Caso contrário, executa o simulador de memória virtual.
    Options options = {0};
    if (!parse(argc, argv, &options)) {
        fprintf(stderr, "Use: %s --algo <ALGO> --frames <N> --trace <arquivo> [--verbose | --visual]\n\n", argv[0]);
        bench_usage(argv[0]);
        return 1;
    }
    if (!read_trace(&options)) {
        free(options.trace);
        return 1;
    }
    Engine engine = {.options = &options, .memory = calloc(options.frames, sizeof(Frame))};
    if (engine.memory) run(&engine);
    else fputs("Memória insuficiente.\n", stderr);
    int status = engine.memory ? 0 : 1;
    free(engine.memory);
    free(options.trace);
    return status;
}
