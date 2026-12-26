//
// As regras dos poderes da INF 332 (INF332.h).
//

#include "INF332.h"

#include "../Alvos.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>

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
        return Alvos::MaisPerto(duvida, derrubaveis, kVista);
    }

    namespace {
        /// De que lado da reta de 'a' a 'b' esta 'c': positivo, negativo, ou zero em cima dela.
        float Vira(const Vector2 a, const Vector2 b, const Vector2 c) {
            return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
        }

        float AteOLado(const Vector2 a, const Vector2 b, const Vector2 c) {
            const Vector2 lado = b - a;
            const float inteiro = lado.LengthSq();
            const float u = inteiro > 0.0f ? std::clamp(Vector2::Dot(c - a, lado) / inteiro, 0.0f, 1.0f) : 0.0f;
            return (c - (a + lado * u)).Length();
        }
    }

    std::vector<Vector2> FechoConvexo::Fecho(std::vector<Vector2> pontos) {
        std::sort(pontos.begin(), pontos.end(),
                  [](const Vector2& a, const Vector2& b) { return a.x < b.x || (a.x == b.x && a.y < b.y); });
        pontos.erase(std::unique(pontos.begin(), pontos.end(),
                                 [](const Vector2& a, const Vector2& b) { return a.x == b.x && a.y == b.y; }),
                     pontos.end());
        if (pontos.size() < 3) return pontos;
        // Meia volta da esquerda para a direita, e a outra na volta.
        std::vector<Vector2> fecho;
        std::size_t antes = 0;
        const auto juntar = [&](const Vector2& ponto) {
            while (fecho.size() >= antes + 2 && Vira(fecho[fecho.size() - 2], fecho.back(), ponto) <= 0.0f) fecho.pop_back();
            fecho.push_back(ponto);
        };
        for (const Vector2& ponto : pontos) juntar(ponto);
        fecho.pop_back();
        antes = fecho.size();
        for (auto it = pontos.rbegin(); it != pontos.rend(); ++it) juntar(*it);
        fecho.pop_back();
        return fecho;
    }

    bool FechoConvexo::Dentro(const std::vector<Vector2>& fecho, const Vector2 onde, const float margem) {
        if (fecho.empty()) return false;
        bool dentro = fecho.size() >= 3;
        for (std::size_t k = 0; k < fecho.size(); ++k) {
            const Vector2& a = fecho[k];
            const Vector2& b = fecho[(k + 1) % fecho.size()];
            if (AteOLado(a, b, onde) <= margem) return true;
            if (Vira(a, b, onde) < 0.0f) dentro = false;
        }
        return dentro;
    }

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

    std::vector<std::size_t> Mochila::Encher(const Vector2 aluno, const std::vector<Vector2>& tiros, const int cabem) {
        return Alvos::OsMaisPerto(aluno, tiros, std::numeric_limits<float>::infinity(), cabem);
    }

    BuscaBinaria::Trecho BuscaBinaria::Busca::Passo(const float x, const float esquerda, const float direita) {
        if (mPassos <= 0 || mPassos >= kPassos || !mTrecho.Tem(x)) {
            mTrecho = {esquerda, direita};
            mPassos = 0;
        }
        ++mPassos;
        const float meio = mTrecho.Meio();
        Trecho fora = mTrecho;
        (x < meio ? fora.lo : fora.hi) = meio;
        (x < meio ? mTrecho.hi : mTrecho.lo) = meio;
        return fora;
    }
}
