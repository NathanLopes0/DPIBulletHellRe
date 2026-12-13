//
// As regras dos poderes da INF 332 (INF332.h).
//

#include "INF332.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace Aprendizados {

    bool Divisao::SeDivide(const int n) { return n >= 0 && n % kCadaQuantas == kCadaQuantas - 1; }

    std::pair<Vector2, Vector2> Divisao::Filhas(const Vector2 rumo) {
        const float c = std::cos(kAbertura);
        const float s = std::sin(kAbertura);
        return {Vector2(rumo.x * c - rumo.y * s, rumo.x * s + rumo.y * c),
                Vector2(rumo.x * c + rumo.y * s, -rumo.x * s + rumo.y * c)};
    }

    bool Guloso::Gulosa(const int n) { return n >= 0 && n % kCadaQuantas == kCadaQuantas - 1; }

    int Guloso::Alvo(const Vector2 duvida, const std::vector<Vector2>& derrubaveis) {
        int melhor = -1;
        float perto = kVista * kVista;
        for (std::size_t k = 0; k < derrubaveis.size(); ++k) {
            const float d = (derrubaveis[k] - duvida).LengthSq();
            if (d <= perto) {
                perto = d;
                melhor = static_cast<int>(k);
            }
        }
        return melhor;
    }

    Amortizada::Conta Amortizada::Passar(Conta c, const bool andando, const float dt) {
        if (andando) {
            if (c.gastando <= 0.0f && c.moedas > 0) {
                --c.moedas;
                c.gastando = kPorMoeda;
            }
            c.gastando = std::max(0.0f, c.gastando - dt);
            return c;
        }
        c.juntando += dt;
        while (c.juntando >= kJuntar) {
            c.juntando -= kJuntar;
            if (c.moedas < kMoedas) ++c.moedas;
        }
        if (c.moedas >= kMoedas) c.juntando = 0.0f;
        return c;
    }

    bool Amortizada::Corre(const Conta& c) { return c.gastando > 0.0f; }

    NRainhas::Tabuleiro NRainhas::Solucao(const int vez) {
        return vez % 2 == 0 ? Tabuleiro{1, 3, 0, 2} : Tabuleiro{2, 0, 3, 1};
    }

    bool NRainhas::SeAtacam(const Tabuleiro& t) {
        for (int a = 0; a < kN; ++a) {
            for (int b = a + 1; b < kN; ++b) {
                const int ca = t[static_cast<std::size_t>(a)];
                const int cb = t[static_cast<std::size_t>(b)];
                if (ca == cb || std::abs(ca - cb) == b - a) return true;
            }
        }
        return false;
    }

    bool NRainhas::NaMira(const Tabuleiro& t, const Vector2 p, const float folga) {
        const float lado = static_cast<float>(kN) * kCasa;
        if (p.x < 0.0f || p.y < 0.0f || p.x > lado || p.y > lado) return false;
        const float diagonal = folga * 1.41421356f;
        for (int linha = 0; linha < kN; ++linha) {
            const float qx = (static_cast<float>(t[static_cast<std::size_t>(linha)]) + 0.5f) * kCasa;
            const float qy = (static_cast<float>(linha) + 0.5f) * kCasa;
            const float dx = p.x - qx;
            const float dy = p.y - qy;
            if (std::fabs(dx) <= folga || std::fabs(dy) <= folga) return true;
            if (std::fabs(dx - dy) <= diagonal || std::fabs(dx + dy) <= diagonal) return true;
        }
        return false;
    }

    float Particao::Desliza(const float x, const float acima, const float pivo, const float dt) {
        if (acima < 0.0f || acima > kFaixa) return x;
        const float d = x - pivo;
        if (std::fabs(d) >= kCorredor) return x;
        if (d > 0.0f) return std::min(x + kDesliza * dt, pivo + kCorredor);
        return std::max(x - kDesliza * dt, pivo - kCorredor);
    }
}
