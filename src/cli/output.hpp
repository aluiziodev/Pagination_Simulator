#ifndef PAGER_CLI_OUTPUT_HPP
#define PAGER_CLI_OUTPUT_HPP

#include "cli/input.hpp"
#include "core/engine.hpp"

#include <iosfwd>
#include <string_view>

namespace pager::cli {
    std::string_view policy_name(const Policy& policy) noexcept;

    // Executa o motor no modo escolhido e escreve a saída no terminal.
    void run_output(Engine& engine, std::size_t total_references, OutputMode mode, std::string_view algorithm, std::istream& input, std::ostream& output);
} 

#endif
