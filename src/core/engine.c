#include "core/engine.h"

// Função auxiliar que calcula a prioridade de um frame 
// com base na política de substituição de páginas selecionada.
static size_t priority(const Engine *e, const Frame *f) {
    const Options *o = e->options;
    switch (o->policy) {
    case LRU: return f->last;
    case NRU: return 2 * f->referenced + f->dirty;
    case LFU: return f->frequency;
    case MFU: return SIZE_MAX - f->frequency;
    case OPT:
        for (size_t j = e->position + 1; j < o->count; j++)
            if (o->trace[j].page == f->page) return o->count - j;
        return 0;
    default: return f->loaded;
    }
}

// Função auxiliar que seleciona um frame para substituição com base na política de substituição de páginas.
static size_t victim(Engine *e) {
    size_t n = e->options->frames;
    if (e->options->policy == CLOCK) {
        while (e->memory[e->hand].referenced) {
            e->memory[e->hand].referenced = false;
            e->hand = (e->hand + 1) % n;
        }
        size_t index = e->hand;
        e->hand = (index + 1) % n;
        return index;
    }
    size_t best = 0, lowest = priority(e, &e->memory[0]);
    for (size_t i = 1; i < n; i++) {
        size_t score = priority(e, &e->memory[i]);
        if (score < lowest || (score == lowest && e->memory[i].loaded < e->memory[best].loaded)) {
            best = i;
            lowest = score;
        }
    }
    return best;
}

// Função que avança o simulador de memória virtual em um passo, 
// processando a referência de página atual e atualizando o estado do simulador.
Step advance(Engine *e) {
    Reference ref = e->options->trace[e->position];
    size_t i = 0, n = e->options->frames;

    while (i < n && e->memory[i].frequency && e->memory[i].page != ref.page) i++;

    Step step = {0};

    // Se a página não está na memória, seleciona um frame para substituição.
    if (i == n) {
        i = victim(e);
        step.removed = e->memory[i];
        e->evictions++;
        e->writes += step.removed.dirty;
    } 
    // Caso contrário, verifica se houve um acerto de página.
    else step.hit = e->memory[i].frequency != 0;

    step.frame = i;
    Frame *f = &e->memory[i];

    if (!step.hit) {
        *f = (Frame){.page = ref.page, .loaded = e->position};
        e->faults++;
    }

    f->last = e->position++;
    f->frequency++;
    f->referenced = true;
    f->dirty |= ref.write;
    if (e->options->policy == NRU && e->position % 4 == 0)
        for (size_t j = 0; j < n; j++) e->memory[j].referenced = false;
    return step;
}
