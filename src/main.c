#include "bench/bench.h"
#include "cli/input.h"
#include "cli/output.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
    Options options = {0};
    if (!parse(argc, argv, &options)) {
        fprintf(stderr, "Use: %s --algo <ALGO> --frames <N> --trace <arquivo> "
                "[--verbose | --visual | --compare [--repetitions N]]\n\n", argv[0]);
        return 1;
    }
    if (!read_trace(&options)) {
        free(options.trace);
        return 1;
    }
    if (options.repetitions) {
        int status = compare_simulation(&options);
        free(options.trace);
        return status;
    }
    Engine engine = {.options = &options, .memory = calloc(options.frames, sizeof(Frame))};
    if (engine.memory) run(&engine);
    else fputs("Memória insuficiente.\n", stderr);
    int status = engine.memory ? 0 : 1;
    free(engine.memory);
    free(options.trace);
    return status;
}
