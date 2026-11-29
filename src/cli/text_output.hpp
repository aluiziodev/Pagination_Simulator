#ifndef PAGER_CLI_TEXT_OUTPUT_HPP
#define PAGER_CLI_TEXT_OUTPUT_HPP

#include "core/contracts.hpp"
#include "core/metrics.hpp"

#include <iosfwd>
#include <string_view>

namespace pager::cli {

    // printa o resultado da execução
    void print_summary(std::ostream& output, std::string_view algorithm, const Metrics& metrics, const Frames& frames);

    // printa o resultado de cada passo da execução
    void print_verbose_step(std::ostream& output, const StepResult& result, const Frames& frames);

}  

#endif
