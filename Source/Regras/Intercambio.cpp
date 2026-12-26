//
// O Programa de Intercambio do Vladimir - para onde cada aluno vai, e quando.
//

#include "Intercambio.h"

#include <algorithm>

namespace Intercambio {

std::vector<Vector2> Destinos(const std::vector<Vector2>& posicoes, const float largura) {

    std::vector<Vector2> destinos;
    if (posicoes.empty()) return destinos;

    if (posicoes.size() == 1) {
        destinos.emplace_back(largura - posicoes[0].x, posicoes[0].y);
        return destinos;
    }

    destinos.reserve(posicoes.size());
    for (size_t i = 0; i < posicoes.size(); ++i) {
        destinos.push_back(posicoes[(i + 1) % posicoes.size()]);
    }
    return destinos;
}

bool Valido(const Relogio& r) {
    return r.aCada > 0.0f && r.aviso >= 0.0f && r.aviso < r.aCada;
}

bool Avancar(Relogio& r, const float deltaTime) {
    if (!Valido(r)) return false;

    r.t += deltaTime;
    if (r.t < r.aCada) return false;

    r.t -= r.aCada;
    return true;
}

bool Avisando(const Relogio& r) {
    return Valido(r) && r.t >= r.aCada - r.aviso;
}

float Proximidade(const Relogio& r, const float preparo) {
    if (!Valido(r) || preparo <= 0.0f) return 0.0f;
    const float janela = std::min(preparo, r.aCada);
    return std::clamp(1.0f - (r.aCada - r.t) / janela, 0.0f, 1.0f);
}

float Pulso(const float proximidade) {
    // Cinco batidas, com a fase no quadrado: a ultima passa em bem menos tempo que a primeira.
    constexpr float kBatidas = 5.0f;
    const float p = std::clamp(proximidade, 0.0f, 1.0f);
    return 0.5f - 0.5f * Math::Cos(Math::TwoPi * (kBatidas - 0.5f) * p * p);
}

Vector2 NoCaminho(const Vector2& de, const Vector2& ate, const float altura, const float u) {
    return Vector2(de.x + (ate.x - de.x) * u, de.y + (ate.y - de.y) * u - 4.0f * altura * u * (1.0f - u));
}

}
