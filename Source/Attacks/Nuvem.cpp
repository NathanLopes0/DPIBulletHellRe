//
// A nuvem do Vitor: o fork da fase 3 passa por ela.
//

#include "Nuvem.h"

#include <algorithm>

namespace Nuvem {

    namespace {
        float Suave(const float u) {
            const float v = std::clamp(u, 0.0f, 1.0f);
            return v * v * (3.0f - 2.0f * v);
        }
    }

    bool Visivel(const Fork& f, const float t, const bool nasceuDentro) {
        if (t >= f.abre) return true;
        return !nasceuDentro && t < f.entra;
    }

    float Saida(const Fork& f, const float t) {
        if (t <= f.abre) return 0.0f;
        if (t >= f.sai) return 1.0f;
        return Suave((t - f.abre) / (f.sai - f.abre));
    }

    float Crescimento(const Fork& f, const float t) {
        if (t <= f.junta) return 0.0f;
        if (t >= f.entra) return 1.0f;
        return Suave((t - f.junta) / (f.entra - f.junta));
    }
}
