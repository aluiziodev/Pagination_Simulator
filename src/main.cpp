#include "cli/input.hpp"
#include "core/engine.hpp"
#include "cli/output.hpp"

#include <exception>
#include <iostream>
#include <stdexcept>

int main(int argc, char* argv[]) {
    try {
        const auto options = pager::cli::parse_arguments(argc, argv);
        auto trace = pager::cli::read_trace(options.trace_path);
        const auto total_references = trace.size();

        pager::Engine engine(std::move(trace), options.frame_count, options.policy);
        pager::cli::run_output(engine, total_references, options.mode, pager::cli::policy_name(options.policy), std::cin, std::cout);

    } catch (const std::invalid_argument& error) {
        std::cerr << '\n' << error.what() << '\n' 
                  << "Use: " << argv[0]
                  << " --algo <ALGO> --frames <N> --trace <arquivo> [--verbose | --visual]\n\n";
        return 1;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
