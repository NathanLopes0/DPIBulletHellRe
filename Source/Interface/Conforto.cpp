//
// O conforto visual: menos tremor, menos clarao, menos pisca-pisca.
//

#include "Conforto.h"

#include <algorithm>
#include <cmath>

namespace {
    bool gReduzido = false;
    constexpr float kVolta = 6.28318530718f;
}

namespace Conforto {

    bool Reduzido() { return gReduzido; }
    void Definir(const bool reduzido) { gReduzido = reduzido; }

    float Tremor(const float forca) { return gReduzido ? 0.0f : forca; }

    float Clarao(const float opacidade) { return gReduzido ? opacidade * kSobraDoClarao : opacidade; }

    bool Pisca(const float t, const float ciclo, const float aceso) {
        if (!gReduzido || ciclo >= kCicloMinimo) return std::fmod(t, ciclo) < aceso;
        return std::fmod(t, kCicloMinimo) < aceso * (kCicloMinimo / ciclo);
    }

    float Metade(const float segundos) {
        return gReduzido ? std::max(segundos, kCicloMinimo / 2.0f) : segundos;
    }

    float TrocasPorSegundo(const float trocas) {
        return gReduzido ? std::min(trocas, 2.0f / kCicloMinimo) : trocas;
    }

    float Pulso(const float radianosPorSegundo) {
        return gReduzido ? std::min(radianosPorSegundo, kVolta / kCicloMinimo) : radianosPorSegundo;
    }

    bool Firme(const bool aceso) { return gReduzido || aceso; }
}
