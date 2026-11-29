#include "core/engine.hpp"

#include <stdexcept>
#include <utility>
#include <variant>

namespace pager {

Engine::Engine(Trace trace, std::size_t frame_count, Policy policy)
    : trace_(std::move(trace)), frames_(frame_count), policy_(std::move(policy)) {
    if (frame_count == 0) {
        throw std::invalid_argument("O motor exige pelo menos um frame.");
    }
}

std::vector<std::optional<PageId>> Engine::page_ids() const {
    std::vector<std::optional<PageId>> pages;
    pages.reserve(frames_.size());
    for (const auto& frame : frames_) {
        pages.push_back(frame ? std::optional<PageId>{frame->page} : std::nullopt);
    }
    return pages;
}

std::optional<StepResult> Engine::step() {
    if (position_ == trace_.size()) {
        return std::nullopt;
    }

    const Reference reference = trace_[position_];
    const bool is_write = reference.type == AccessType::Write;
    std::size_t first_free = frames_.size();

    // Guarda o menor frame livre enquanto procura a página nos demais frames.
    for (std::size_t index = 0; index < frames_.size(); ++index) {
        auto& frame = frames_[index];
        if (!frame) {
            if (first_free == frames_.size()) {
                first_free = index;
            }
        } else if (frame->page == reference.page) {
            frame->last_access = position_;
            ++frame->frequency;
            frame->referenced = true;
            // Uma leitura posterior preserva a modificação até a página sair da memória.
            frame->modified |= is_write;
            return finish_step(reference, index, AccessOutcome::Hit);
        }
    }

    if (first_free != frames_.size()) {
        load(first_free, reference);
        return finish_step(reference, first_free, AccessOutcome::Load);
    }

    const auto victim = std::visit(
        [this](auto& policy) { return policy.select_victim(frames_, trace_, position_); },
        policy_);
    const auto& resident = frames_.at(victim).value();
    const Eviction eviction{resident.page, resident.modified};
    load(victim, reference);
    return finish_step(reference, victim, AccessOutcome::Replacement, eviction);
}

void Engine::load(std::size_t index, Reference reference) {
    frames_[index] = ResidentPage{
        reference.page, position_, position_, 1, true, reference.type == AccessType::Write
    };
}

StepResult Engine::finish_step(Reference reference, std::size_t index, AccessOutcome outcome,
                               std::optional<Eviction> eviction) {
    if (auto* nru = std::get_if<Nru>(&policy_)) {
        nru->after_access(frames_, position_);
    }
    const StepResult result{position_++, reference, index, outcome, eviction};
    metrics_.record(result);
    return result;
}

}  // namespace pager