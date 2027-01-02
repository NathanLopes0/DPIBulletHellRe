//
// A nota que o aluno ganha perguntando de perto.
//

#include "SomaDePerto.h"

#include <algorithm>

namespace SomaDePerto {

    int Somar(Estado& e, const float ganho) {
        if (ganho <= 0.0f) return 0;
        e.total += ganho;
        e.desde = 0.0f;
        e.pulo = 1.0f;
        if (e.total < kEntreToques * static_cast<float>(e.toques)) return 0;
        // Um ganho grande passa de varias marcas de uma vez, e toca uma so.
        while (e.total >= kEntreToques * static_cast<float>(e.toques)) ++e.toques;
        return std::min(e.toques, kTons);
    }

    void Avancar(Estado& e, const float dt) {
        if (!Visivel(e)) return;
        e.desde += dt;
        e.pulo = std::max(0.0f, e.pulo - kApagaPulo * dt);
        if (e.desde >= kEspera + kSome) e = Estado{};
    }

    bool Visivel(const Estado& e) { return e.total > 0.0f; }

    float Escala(const Estado& e) {
        if (!Visivel(e)) return 0.0f;
        const float some = std::clamp((e.desde - kEspera) / kSome, 0.0f, 1.0f);
        return (kParado + (1.0f - kParado) * e.pulo) * (1.0f - some);
    }
}
