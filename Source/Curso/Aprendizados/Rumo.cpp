//
// Para onde o aluno anda (Rumo.h).
//

#include "Rumo.h"

#include <cmath>

namespace Aprendizados::Rumo {

    int Direcao(const Vector2 velocidade) {
        if (velocidade.LengthSq() < kParado * kParado) return 0;
        const float angulo = std::atan2(velocidade.y, velocidade.x);
        const auto setor = static_cast<int>(std::lround(angulo / (Math::Pi / 4.0f)));
        return ((setor % 8) + 8) % 8 + 1;
    }
}
