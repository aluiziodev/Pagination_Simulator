#ifndef PAGER_ENGINE_HPP
#define PAGER_ENGINE_HPP

#include "core/contracts.hpp"
#include "core/metrics.hpp"
#include "policies/policies.hpp"

#include <optional>
#include <vector>

namespace pager {

class Engine {
public:
    Engine(Trace trace, std::size_t frame_count, Policy policy);

    const Frames& frames() const noexcept { return frames_; }
    const Metrics& metrics() const noexcept { return metrics_; }

    // Mantém a ordem dos frames, inclusive as posições vazias.
    std::vector<std::optional<PageId>> page_ids() const;

    // Processa uma referência e retorna nullopt quando o traço termina.
    std::optional<StepResult> step();

private:
    void load(std::size_t index, Reference reference);
    StepResult finish_step(Reference reference, std::size_t index, AccessOutcome outcome,
                           std::optional<Eviction> eviction = std::nullopt);

    Trace trace_;
    Frames frames_;
    Policy policy_;
    Metrics metrics_;
    std::size_t position_ = 0;
};

}  // namespace pager

#endif