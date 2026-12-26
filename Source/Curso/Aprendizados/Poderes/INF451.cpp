//
// As regras puras dos poderes da INF 451 (o Goulart). Ver INF451.h.
//

#include "INF451.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace Aprendizados {

    bool Swap::Saiu(const float distancia, const float raio, const float alcance) { return distancia - raio > alcance; }

    bool Swap::Disco::Guardar(const float t) {
        if (Quantos() >= kCabem) return false;
        mEntradas.push_back(t);
        return true;
    }

    int Swap::Disco::Voltam(const float t) {
        int voltam = 0;
        while (!mEntradas.empty() && t - mEntradas.front() >= kVolta) {
            mEntradas.pop_front();
            ++voltam;
        }
        return voltam;
    }

    int Swap::Disco::Esvaziar() {
        const int eram = Quantos();
        mEntradas.clear();
        return eram;
    }

    std::optional<float> Kill9::Chega(const Vector2 ate, const Vector2 velocidade, const float perto) {
        // |ate + velocidade * t| = perto: a menor raiz.
        const float c = ate.LengthSq() - perto * perto;
        if (c <= 0.0f) return 0.0f;
        const float a = velocidade.LengthSq();
        const float b = Vector2::Dot(ate, velocidade);
        const float d = b * b - a * c;
        if (b >= 0.0f || a < 1.0e-4f || d < 0.0f) return std::nullopt;
        return (-b - std::sqrt(d)) / a;
    }

    std::optional<std::size_t> Kill9::Alvo(const Vector2 aluno, const Vector2 andando, const float raio,
                                           const std::vector<Tiro>& tiros) {
        std::optional<std::size_t> alvo;
        float antes = kHorizonte;
        for (std::size_t i = 0; i < tiros.size(); ++i) {
            const Tiro& tiro = tiros[i];
            const std::optional<float> t = Chega(tiro.onde - aluno, tiro.velocidade - andando, raio + tiro.raio + kFolga);
            if (!t || *t > antes || (alvo && *t == antes)) continue;
            antes = *t;
            alvo = i;
        }
        return alvo;
    }

    int RoundRobin::DaVez(const float desde) {
        if (desde <= 0.0f) return 0;
        return static_cast<int>(std::floor(desde / kQuantum)) % kGrupos;
    }

    void Sleep::Sono::Dormir(const float dt) {
        // O que uma conexao pos acima do que o foco guarda, fica.
        if (mGuardados < kMaximo) mGuardados = std::min(kMaximo, mGuardados + std::max(0.0f, dt));
    }

    void Sleep::Sono::Somar(const float segundos) {
        mGuardados = std::min(kTeto, mGuardados + std::max(0.0f, segundos));
    }

    float Sleep::Sono::Acordar() {
        const float dormiu = std::exchange(mGuardados, 0.0f);
        return dormiu >= kMinimo ? dormiu : 0.0f;
    }
}
