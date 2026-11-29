#include "cli/output.hpp"

#include <cassert>
#include <sstream>
#include <string>
#include <vector>

using namespace pager;

namespace {
std::size_t occurrences(const std::string& text, const std::string& fragment) {
    std::size_t count = 0;
    std::size_t at = 0;
    while ((at = text.find(fragment, at)) != std::string::npos) {
        ++count;
        at += fragment.size();
    }
    return count;
}

std::vector<std::string> sections(const std::string& text, const std::string& heading) {
    std::vector<std::string> result;
    std::size_t at = 0;
    while ((at = text.find(heading, at)) != std::string::npos) {
        const std::size_t end = text.find("\n> ", at);
        assert(end != std::string::npos);
        result.push_back(text.substr(at, end - at));
        at = end + 3;
    }
    return result;
}
}

int main() {
    const Trace trace = {{7}, {0}, {7}, {1, AccessType::Write}, {2}};
    const std::string expected_end =
        "Referências: 5\nFaltas de página: 4\nTaxa de faltas: 80.00%\n"
        "Evicções: 2\nEscritas em disco: 0\n";

    Engine visual_engine(trace, 2, Fifo{});
    std::istringstream commands("v\na\na\nv\na\nf\nv\na\na\nq\n");
    std::ostringstream visual_output;
    cli::run_output(visual_engine, trace.size(), cli::OutputMode::Visual,
                    "FIFO", commands, visual_output);
    const std::string visual = visual_output.str();
    assert(occurrences(visual, "passo 0/5") == 2);
    assert(occurrences(visual, "passo 1/5") == 2);
    assert(occurrences(visual, "passo 2/5") == 2);
    assert(occurrences(visual, "passo 5/5") == 3);
    assert(occurrences(visual, "Referência: página 7 (leitura) | FALTA | frame 0") == 2);
    assert(occurrences(visual, "Referência: página 0 (leitura) | FALTA | frame 1") == 2);
    assert(visual.find("Referência: página 1 (escrita) | FALTA") != std::string::npos);
    assert(visual.find("Entrou: 2 | Saiu: 0") != std::string::npos);
    assert(visual.find("frame 0 | página 1* | R=1 M=1") != std::string::npos);
    assert(visual.find("frame 1 | página 2") != std::string::npos);
    assert(occurrences(visual, expected_end) == 2);
    assert(visual_engine.metrics().references == trace.size());
    const auto step_two = sections(visual, "=== Simulação visual | FIFO | passo 2/5 ===");
    const auto step_four = sections(visual, "=== Simulação visual | FIFO | passo 4/5 ===");
    const auto step_five = sections(visual, "=== Simulação visual | FIFO | passo 5/5 ===");
    assert(step_two.size() == 2 && step_two[0] == step_two[1]);
    assert(step_four.size() == 1);
    assert(step_four[0].find("Referências: 4 | Faltas: 3") != std::string::npos);
    assert(step_four[0].find("Evicções: 1 | Escritas em disco: 0") != std::string::npos);
    assert(step_five.size() == 3 && step_five[0] == step_five[1] &&
           step_five[1] == step_five[2]);
    assert(step_five[0].find("Referências: 5 | Faltas: 4") != std::string::npos);
    assert(step_five[0].find("Evicções: 2 | Escritas em disco: 0") != std::string::npos);

    Engine summary_engine(trace, 2, Fifo{});
    std::istringstream no_input;
    std::ostringstream summary_output;
    cli::run_output(summary_engine, trace.size(), cli::OutputMode::Summary,
                    "FIFO", no_input, summary_output);
    assert(summary_output.str().find(expected_end) != std::string::npos);

    Engine verbose_engine(trace, 2, Fifo{});
    std::ostringstream verbose_output;
    cli::run_output(verbose_engine, trace.size(), cli::OutputMode::Verbose,
                    "FIFO", no_input, verbose_output);
    assert(verbose_output.str().find("2  ref=0  [7 0]  falta\n") != std::string::npos);
    assert(step_two[0].find("frame 0 | página 7") != std::string::npos);
    assert(step_two[0].find("frame 1 | página 0") != std::string::npos);

    Engine empty_engine({}, 4, Fifo{});
    std::istringstream quit("q\n");
    std::ostringstream empty_output;
    cli::run_output(empty_engine, 0, cli::OutputMode::Visual,
                    "FIFO", quit, empty_output);
    assert(empty_output.str().find("Taxa de faltas: 0.00%") != std::string::npos);
    assert(empty_output.str().find("frame 3 | .") != std::string::npos);
}
