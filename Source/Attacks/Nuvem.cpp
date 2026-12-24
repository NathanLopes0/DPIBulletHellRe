//
// A nuvem do Vitor: o fork da fase 3 passa por ela.
//

#include "Nuvem.h"

#include <algorithm>

#include "../Motor/Math.h"

namespace Nuvem {

    namespace {
    }

    bool Visivel(const Fork& f, const float t, const bool nasceuDentro) {
        if (t >= f.abre) return true;
        return !nasceuDentro && t < f.entra;
    }

    float Saida(const Fork& f, const float t) {
        if (t <= f.abre) return 0.0f;
        if (t >= f.sai) return 1.0f;
        return Math::Suave((t - f.abre) / (f.sai - f.abre));
    }

    float Crescimento(const Fork& f, const float t) {
        if (t <= f.junta) return 0.0f;
        if (t >= f.entra) return 1.0f;
        return Math::Suave((t - f.junta) / (f.entra - f.junta));
    }
}
