// Implementações mínimas para testar a interface antes da integração das políticas reais.
// Este arquivo deve ser vinculado apenas aos testes de CLI, nunca ao executável pager.
#include "policies/policies.hpp"

namespace pager {
namespace {
std::size_t oldest(const Frames& frames) {
    std::size_t victim = 0;
    for (std::size_t i = 1; i < frames.size(); ++i) {
        if (frames[i]->loaded_at < frames[victim]->loaded_at) victim = i;
    }
    return victim;
}
}

std::size_t Fifo::select_victim(const Frames& f, const Trace&, std::size_t) const {
    return oldest(f);
}
std::size_t Lru::select_victim(const Frames& f, const Trace&, std::size_t) const {
    std::size_t victim = 0;
    for (std::size_t i = 1; i < f.size(); ++i) {
        if (f[i]->last_access < f[victim]->last_access) victim = i;
    }
    return victim;
}
std::size_t Opt::select_victim(const Frames& f, const Trace&, std::size_t) const {
    return oldest(f);
}
std::size_t Clock::select_victim(Frames& f, const Trace&, std::size_t) {
    return oldest(f);
}
std::size_t Nru::select_victim(const Frames& f, const Trace&, std::size_t) const {
    return oldest(f);
}
void Nru::after_access(Frames&, std::size_t) const {}
std::size_t Lfu::select_victim(const Frames& f, const Trace&, std::size_t) const {
    return oldest(f);
}
std::size_t Mfu::select_victim(const Frames& f, const Trace&, std::size_t) const {
    return oldest(f);
}
}
