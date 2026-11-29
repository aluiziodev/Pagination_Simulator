#include "policies/policies.hpp"

namespace pager {

// Remove a página com a carga mais antiga.
std::size_t Fifo::select_victim(const Frames& frames, const Trace&, std::size_t) const {
    std::size_t victim = 0;
    for (std::size_t i = 1; i < frames.size(); ++i) {
        if (frames[i]->loaded_at < frames[victim]->loaded_at) {
            victim = i;
        }
    }
    return victim;
}

// Remove a página cujo último acesso é o mais antigo.
std::size_t Lru::select_victim(const Frames& frames, const Trace&, std::size_t) const {
    std::size_t victim = 0;
    for (std::size_t i = 1; i < frames.size(); ++i) {
        const auto& cand = *frames[i];
        const auto& best = *frames[victim];
        if (cand.last_access < best.last_access ||
            (cand.last_access == best.last_access && cand.loaded_at < best.loaded_at)) {
            victim = i;
        }
    }
    return victim;
}

// Prioriza a página de uso futuro mais distante. Em empate, sai a de carga mais antiga.
std::size_t Opt::select_victim(const Frames& frames, const Trace& trace,
                               std::size_t position) const {
    std::size_t victim = 0;
    std::size_t victim_next = 0;
    bool first = true;

    for (std::size_t i = 0; i < frames.size(); ++i) {
        const auto& page = *frames[i];

        std::size_t next = trace.size();  // sem acesso futuro
        for (std::size_t j = position + 1; j < trace.size(); ++j) {
            if (trace[j].page == page.page) {
                next = j;
                break;
            }
        }

        if (first || next > victim_next ||
            (next == victim_next && page.loaded_at < frames[victim]->loaded_at)) {
            victim = i;
            victim_next = next;
            first = false;
        }
    }
    return victim;
}

// A varredura dá segunda chance às páginas com R ligado e deixa o ponteiro após a vítima.
std::size_t Clock::select_victim(Frames& frames, const Trace&, std::size_t) {
    while (true) {
        auto& page = *frames[hand_];
        if (page.referenced) {
            page.referenced = false;
            hand_ = (hand_ + 1) % frames.size();
        } else {
            const std::size_t victim = hand_;
            hand_ = (hand_ + 1) % frames.size();
            return victim;
        }
    }
}

// A menor classe tem prioridade. Dentro da classe, sai a página de carga mais antiga.
std::size_t Nru::select_victim(const Frames& frames, const Trace&, std::size_t) const {
    std::size_t victim = 0;
    int victim_class = 2 * frames[0]->referenced + frames[0]->modified;

    for (std::size_t i = 1; i < frames.size(); ++i) {
        const auto& page = *frames[i];
        const int cls = 2 * page.referenced + page.modified;
        if (cls < victim_class ||
            (cls == victim_class && page.loaded_at < frames[victim]->loaded_at)) {
            victim = i;
            victim_class = cls;
        }
    }
    return victim;
}

// A limpeza de R ocorre após cada quarta referência. A posição do traço começa em zero.
void Nru::after_access(Frames& frames, std::size_t position) const {
    if ((position + 1) % 4 != 0) {
        return;
    }
    for (auto& frame : frames) {
        if (frame) {
            frame->referenced = false;
        }
    }
}

// Remove a página com menos acessos desde a carga.
std::size_t Lfu::select_victim(const Frames& frames, const Trace&, std::size_t) const {
    std::size_t victim = 0;
    for (std::size_t i = 1; i < frames.size(); ++i) {
        const auto& cand = *frames[i];
        const auto& best = *frames[victim];
        if (cand.frequency < best.frequency ||
            (cand.frequency == best.frequency && cand.loaded_at < best.loaded_at)) {
            victim = i;
        }
    }
    return victim;
}

// Remove a página com mais acessos desde a carga.
std::size_t Mfu::select_victim(const Frames& frames, const Trace&, std::size_t) const {
    std::size_t victim = 0;
    for (std::size_t i = 1; i < frames.size(); ++i) {
        const auto& cand = *frames[i];
        const auto& best = *frames[victim];
        if (cand.frequency > best.frequency ||
            (cand.frequency == best.frequency && cand.loaded_at < best.loaded_at)) {
            victim = i;
        }
    }
    return victim;
}

}  // namespace pager