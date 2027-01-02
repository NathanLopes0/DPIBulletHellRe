//
// As balas de caramelo do Mauro.
//

#include "Caramelo.h"
#include "../Interface/Conforto.h"

#include <algorithm>
#include <array>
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

    std::optional<Vector2> DaExtra(const std::string& fase, const int etapa) {
        static const std::array<Vector2, 5> transporte = {Vector2(0.375f, 0.62f), Vector2(0.625f, 0.62f), Vector2(0.875f, 0.62f),
                                                          Vector2(0.625f, 0.62f), Vector2(0.375f, 0.62f)};
        static const std::array<Vector2, 5> dualidade = {Vector2(0.3f, 0.7f), Vector2(0.5f, 0.7f), Vector2(0.25f, 0.5f),
                                                         Vector2(0.7f, 0.6f), Vector2(0.3f, 0.7f)};
        if (etapa < 0 || etapa >= static_cast<int>(transporte.size())) return std::nullopt;
        if (fase == kFaseDoTransporte) return transporte[static_cast<std::size_t>(etapa)];
        if (fase == kFaseDaDualidade) return dualidade[static_cast<std::size_t>(etapa)];
        return std::nullopt;
    }

    int Vale(const float guardado) { return std::clamp(static_cast<int>(guardado / kCusto), 0, kRecheada); }

    float Quanto(const float guardado) { return std::clamp(guardado / kCusto, 0.0f, 1.0f); }

    Vector2 NoAr(const Vector2 de, const Vector2 para, const float t) {
        const float u = std::clamp(t / kVoo, 0.0f, 1.0f);
        return de + (para - de) * u - Vector2(0.0f, kArco * 4.0f * u * (1.0f - u));
    }

    bool Aparece(const float t, const float espera) {
        if (t >= espera) return false;
        const float falta = espera - t;
        return falta > kPisca || Conforto::Pisca(falta, 0.2f, 0.12f);
    }
}
