#include "cli/text_output.hpp"

#include <cassert>
#include <sstream>
#include <string>

using namespace pager;

int main() {
    {
        const Frames frames = {ResidentPage{1, 0, 0}, ResidentPage{0, 1, 1},
                               ResidentPage{7, 2, 2}};
        const Metrics metrics{20, 12, 9, 0};
        std::ostringstream output;
        cli::print_summary(output, "LRU", metrics, frames);
        assert(output.str() ==
               "Algoritmo: LRU\nFrames: 3\nReferências: 20\n"
               "Faltas de página: 12\nTaxa de faltas: 60.00%\n"
               "Evicções: 9\nEscritas em disco: 0\n"
               "Conjunto residente final:\nframe_ids: 0 1 2\npage_ids: 1 0 7\n");
    }
    {
        const Frames frames(2);
        const Metrics metrics{};
        std::ostringstream output;
        cli::print_summary(output, "FIFO", metrics, frames);
        assert(output.str().find("Taxa de faltas: 0.00%") != std::string::npos);
        assert(output.str().find("page_ids: . .\n") != std::string::npos);
    }
    {
        Frames frames = {ResidentPage{3, 0, 0}, std::nullopt};
        std::ostringstream output;
        cli::print_verbose_step(output, StepResult{0, {3}, 0, AccessOutcome::Load, {}}, frames);
        assert(output.str() == "1  ref=3  [3 .]  falta\n");

        output.str("");
        output.clear();
        cli::print_verbose_step(output, StepResult{1, {3}, 0, AccessOutcome::Hit, {}}, frames);
        assert(output.str() == "2  ref=3  [3 .]  acerto\n");

        frames[1] = ResidentPage{5, 2, 2, 1, true, true};
        output.str("");
        output.clear();
        cli::print_verbose_step(output,
                                StepResult{2, {5, AccessType::Write}, 1,
                                           AccessOutcome::Replacement, Eviction{2, true}}, frames);
        assert(output.str() ==
               "3  ref=5 W  [3 5]  falta (remove 2, escrita em disco)\n");
    }
}
