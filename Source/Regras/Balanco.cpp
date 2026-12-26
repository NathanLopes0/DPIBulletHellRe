//
// O balanco do corpo.
//

#include "Balanco.h"

#include <algorithm>
#include <cmath>

void Balanco::Passar(const float dt, const float paraOLado, const float andou) {
    if (dt <= 0.0f) return;
    const bool salto = andou > kSalto;
    const float fracao = salto ? 0.0f : std::clamp(paraOLado / dt / mMedidas.rapidezCheia, -1.0f, 1.0f);
    // A exponencial, e nao uma fracao fixa por quadro: em qualquer taxa de quadros o movimento e o mesmo.
    mInclinacao += (fracao * mMedidas.inclinacao - mInclinacao) * (1.0f - std::exp(-dt / mMedidas.demora));
    mRecuo *= std::exp(-dt / mMedidas.volta);
    mParado = andou > 0.01f ? 0.0f : mParado + dt;
}

float Balanco::Respiro() const {
    if (mParado < kEsperaDoRespiro) return 0.0f;
    return std::fmod(mParado - kEsperaDoRespiro, kCiclo) < kCiclo / 2.0f ? 0.0f : mMedidas.respiro;
}
