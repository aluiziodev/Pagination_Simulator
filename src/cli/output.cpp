#include "cli/output.hpp"

#include "cli/text_output.hpp"

#include <algorithm>
#include <array>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#if defined(__unix__) || defined(__APPLE__)
#include <termios.h>
#include <unistd.h>
#endif

namespace pager::cli {
    namespace {

        struct Snapshot {
            StepResult result;
            Frames frames;
            Metrics metrics;
        };

        // Habilita a leitura sem Enter e restaura o terminal ao sair do modo visual.
        class SingleKeyInput {
        public:
            explicit SingleKeyInput(std::istream& input) : input_(input) {
                #if defined(__unix__) || defined(__APPLE__)
                        if (&input_ == &std::cin && ::isatty(STDIN_FILENO) &&
                            ::tcgetattr(STDIN_FILENO, &original_settings_) == 0) {
                            termios settings = original_settings_;
                            settings.c_lflag &= static_cast<tcflag_t>(~(ICANON | ECHO));
                            settings.c_cc[VMIN] = 1;
                            settings.c_cc[VTIME] = 0;
                            terminal_mode_enabled_ =
                                ::tcsetattr(STDIN_FILENO, TCSANOW, &settings) == 0;
                        }
                #endif
            }

            ~SingleKeyInput() {
                #if defined(__unix__) || defined(__APPLE__)
                        if (terminal_mode_enabled_) {
                            ::tcsetattr(STDIN_FILENO, TCSANOW, &original_settings_);
                        }
                #endif
            }

            bool read(std::string& command) {
                #if defined(__unix__) || defined(__APPLE__)
                        if (terminal_mode_enabled_) {
                            char key = '\0';
                            if (::read(STDIN_FILENO, &key, 1) != 1) {
                                return false;
                            }

                            command.assign(1, key);
                            return true;
                        }
                #endif

                return static_cast<bool>(std::getline(input_, command));
            }

        private:
            std::istream& input_;

            #if defined(__unix__) || defined(__APPLE__)
                termios original_settings_{};
                bool terminal_mode_enabled_ = false;
            #endif
        };


        bool is_interactive_output(std::ostream& output) {
            #if defined(__unix__) || defined(__APPLE__)
                return &output == &std::cout && ::isatty(STDOUT_FILENO);
            #else
                (void)output;
                return false;
            #endif
        }

        void clear_screen(std::ostream& output) {
            output << "\033[2J\033[H" << std::flush;
        }




        void show_metrics(std::ostream& output, const Metrics& metrics, bool use_color) {
            const auto original_flags = output.flags();
            const auto original_precision = output.precision();

            if (use_color) {
                output << "\033[1;36m";
            }
            output << "\nEstatísticas até este passo\n";
            output << "  Referências: " << metrics.references
                << " | Faltas: " << metrics.faults
                << " | Taxa: " << std::fixed << std::setprecision(2)
                << metrics.fault_rate_percent() << "%\n"
                << "  Evicções: " << metrics.evictions
                << " | Escritas em disco: " << metrics.disk_writes << '\n';
            if (use_color) {
                output << "\033[0m";
            }

            output.flags(original_flags);
            output.precision(original_precision);
        }

        void show_visual(std::ostream& output, std::string_view algorithm, std::size_t total, std::size_t cursor, const std::vector<Snapshot>& historico, bool use_color) {
            
            output << "\n=== Simulação visual | " << algorithm << " | passo " << cursor << '/' << total << " ===\n";

            if (cursor == 0) {
                output << "Estado inicial: todos os frames estão vazios.\n";
            } else {
                

                const auto& result = historico[cursor].result;
                const char* access_type = result.reference.type == AccessType::Write ? "escrita" : "leitura";
                const char* outcome = result.outcome == AccessOutcome::Hit ? "ACERTO" : "FALTA";

                output  << "Referência: página " << result.reference.page << " (" << access_type
                        << ") | " << outcome << " | frame " << result.frame << '\n';

                if (result.outcome == AccessOutcome::Load) {
                    output << "Entrou: " << result.reference.page << " | Saiu: —\n";
                } else if (result.eviction) {

                    output  << "Entrou: " << result.reference.page
                            << " | Saiu: " << result.eviction->page;
                    if (result.eviction->wrote_to_disk) {
                        output << " (escrita em disco)";
                    }
                    output << '\n';

                } else {
                    output << "Nenhuma página entrou ou saiu.\n";
                }
            }


            const Frames& frames = historico[cursor].frames;
            output << "\nMemória física:\n";
            for (std::size_t i = 0; i < frames.size(); ++i) {
                output << "  frame " << i << " | ";
                if (frames[i]) {
                    output << "página ";
                    if (frames[i]->modified && use_color) {
                        output << "\033[1;33m";
                    }
                    output << frames[i]->page;
                    if (frames[i]->modified) {
                        output << '*';
                    }
                    if (frames[i]->modified && use_color) {
                        output << "\033[0m";
                    }
                    output << " | R=" << frames[i]->referenced
                            << " M=" << frames[i]->modified
                            << " freq=" << frames[i]->frequency;
                } else {
                    output << '.';
                }

                if (cursor != 0 && i == historico[cursor].result.frame) {
                    output << "  <-- acesso";
                }
                output << '\n';
            }

            output << "\nProgresso: " << cursor << '/' << total << '\n';
            show_metrics(output, historico[cursor].metrics, use_color);

            output << "\nComandos: a=avançar, v=voltar, f=executar até o fim, q=sair" << " (teclas diretas)\n> " << std::flush;
        }



        void run_visual(Engine& engine, std::size_t total, std::string_view algorithm, std::istream& input, std::ostream& output) {

            std::vector<Snapshot> historico;
            historico.push_back(Snapshot{StepResult{}, engine.frames(), Metrics{}});

            std::size_t cursor = 0;
            if (total == 0) {
                output << "=== Resultado final ===\n";
                print_summary(output, algorithm, engine.metrics(), engine.frames());
            }

            SingleKeyInput commands(input);
            const bool refresh_screen = is_interactive_output(output);

            while (true) {
                if (refresh_screen) {
                    clear_screen(output);
                }
                show_visual(output, algorithm, total, cursor, historico, refresh_screen);

                std::string command;
                if (!commands.read(command) || command == "q") {
                    break;
                }

                if (command == "v") {
                    if (cursor > 0) {
                        --cursor;
                    }
                    continue;
                }

                if (command != "a" && command != "f") {
                    output << "Comando inválido. Use a, v, f ou q.\n";
                    continue;
                }

                const std::size_t target = command == "f" ? total : std::min(total, cursor + 1);
                const bool was_at_end = cursor == total;

                while (cursor < target) {
                    // Ao revisitar um passo, usa a cópia salva para preservar o estado do motor.
                    if (cursor == historico.size() - 1) {
                        const auto result = engine.step();
                        if (!result) {
                            break;
                        }
                        historico.push_back(Snapshot{*result, engine.frames(), engine.metrics()});
                    }
                    ++cursor;
                }

                if (cursor == total && !was_at_end) {
                    output << "\n=== Resultado final ===\n";
                    print_summary(output, algorithm, engine.metrics(), engine.frames());
                }
            }
        }

    }  

    std::string_view policy_name(const Policy& policy) noexcept {
        constexpr std::array<std::string_view, 7> names = { "FIFO", "LRU", "Ótimo", "Clock", "NRU", "LFU", "MFU" };
        return names[policy.index()];
    }

    //Roda o programa de acordo com o tipo desejado
    void run_output(Engine& engine, std::size_t total_references, OutputMode mode, std::string_view algorithm, std::istream& input, std::ostream& output) {
        
        if (mode == OutputMode::Visual) {
            run_visual(engine, total_references, algorithm, input, output);
            return;
        }

        while (const auto result = engine.step()) {
            if (mode == OutputMode::Verbose) {
                print_verbose_step(output, *result, engine.frames());
            }
        }

        print_summary(output, algorithm, engine.metrics(), engine.frames());
    }

}  
