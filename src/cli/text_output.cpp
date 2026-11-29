#include "cli/text_output.hpp"

#include <iomanip>
#include <string>

namespace pager::cli {
    namespace {

        //Conteudo dos frames (Se vazio vira .)
        std::string frame_contents(const Frames& frames) {
            std::string conteudo = "[";

            for (std::size_t i = 0; i < frames.size(); ++i) {
                if (i != 0) conteudo += ' ';
                conteudo += frames[i] ? std::to_string(frames[i]->page) : ".";
            }

            return conteudo + ']';
        }

    }  

    
    void print_summary(std::ostream& output, std::string_view algorithm, const Metrics& metrics, const Frames& frames) {

        output << "Algoritmo: " << algorithm << '\n'
            << "Frames: " << frames.size() << '\n'
            << "Referências: " << metrics.references << '\n'
            << "Faltas de página: " << metrics.faults << '\n'
            << "Taxa de faltas: " << std::fixed << std::setprecision(2)
            << metrics.fault_rate_percent() << "%\n"
            << "Evicções: " << metrics.evictions << '\n'
            << "Escritas em disco: " << metrics.disk_writes << '\n'
            << "Conjunto residente final:\n"
            << "frame_ids:";


        for (std::size_t i = 0; i < frames.size(); ++i) output << ' ' << i;

        output << "\npage_ids: ";

        
        for (std::size_t i = 0; i < frames.size(); ++i) {
            if (i != 0) output << ' ';
            if (frames[i]) {
                output << frames[i]->page;
            } else {
                output << '.';
            }
        }
        output << '\n';
    }


    void print_verbose_step(std::ostream& output, const StepResult& result, const Frames& frames) {

        output << result.position + 1 << "  ref=" << result.reference.page;

        if (result.reference.type == AccessType::Write) output << " W";
        output << "  " << frame_contents(frames) << "  " << (result.outcome == AccessOutcome::Hit ? "acerto" : "falta");

        if (result.eviction) {
            output << " (remove " << result.eviction->page;
            if (result.eviction->wrote_to_disk) output << ", escrita em disco";
            output << ')';
        }

        output << '\n';
    }

}  
