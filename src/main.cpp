#include "cli/input.hpp"
#include "core/engine.hpp"

#include <exception>
#include <iostream>
#include <stdexcept>

int main(int argc, char* argv[]) {
    try {
        const auto options = pager::cli::parse_arguments(argc, argv);
        auto trace = pager::cli::read_trace(options.trace_path);

        pager::Engine engine(std::move(trace), options.frame_count, options.policy);
        while (engine.step()) {
        }

        const auto& m = engine.metrics();
        std::cout << "referencias: " << m.references << '\n'
                  << "faltas: " << m.faults << '\n'
                  << "taxa: " << m.fault_rate_percent() << "%\n"
                  << "evicoes: " << m.evictions << '\n'
                  << "escritas em disco: " << m.disk_writes << '\n';
    } catch (const std::invalid_argument& error) {
        std::cerr << error.what() << '\n'
                  << "Uso: " << argv[0]
                  << " --algo <ALGO> --frames <N> --trace <arquivo> [--verbose | --visual]\n";
        return 1;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}