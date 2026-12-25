//
// As balas de caramelo do Mauro.
//

#include "Caramelo.h"

#include <algorithm>
#include <cmath>

namespace Caramelo {

    Vector2 Lugar(const std::vector<Vector2>& candidatos, const std::vector<Vector2>& alunos) {
        Vector2 melhor;
        float maisLonge = -1.0f;
        for (const Vector2& c : candidatos) {
            float perto = kLongeDoAluno;
            for (const Vector2& a : alunos) perto = std::min(perto, (a - c).Length());
            if (perto <= maisLonge) continue;
            maisLonge = perto;
            melhor = c;
        }
        return melhor;
    }

    float Quanto(const float guardado) { return std::clamp(guardado / kCusto, 0.0f, 1.0f); }

    Vector2 NoAr(const Vector2 de, const Vector2 para, const float t) {
        const float u = std::clamp(t / kVoo, 0.0f, 1.0f);
        return de + (para - de) * u - Vector2(0.0f, kArco * 4.0f * u * (1.0f - u));
    }

    bool Aparece(const float t, const float espera) {
        if (t >= espera) return false;
        const float falta = espera - t;
        return falta > kPisca || std::fmod(falta, 0.2f) < 0.12f;
    }
}
