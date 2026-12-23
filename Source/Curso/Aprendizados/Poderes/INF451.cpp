//
// As regras puras dos poderes da INF 451 (o Goulart). Ver INF451.h.
//

#include "INF451.h"

#include <cmath>

#include "../../../Regras/Raspao.h"

namespace Aprendizados {

    bool Swap::Saiu(const float distancia, const float raio) { return distancia - raio > Raspao::kAlcance; }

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

    int TrocaDeContexto::Lado(const Vector2 aluno, const std::vector<Vector2>& tiros) {
        int esquerda = 0;
        int direita = 0;
        float perto = -1.0f;
        float xDoPerto = aluno.x;
        for (const Vector2& t : tiros) {
            const float d = (t - aluno).LengthSq();
            if (d > kVizinhos * kVizinhos) continue;
            (t.x < aluno.x ? esquerda : direita) += 1;
            if (perto < 0.0f || d < perto) {
                perto = d;
                xDoPerto = t.x;
            }
        }
        if (esquerda != direita) return esquerda < direita ? -1 : 1;
        return xDoPerto > aluno.x ? -1 : 1;
    }

    bool TrocaDeContexto::Armado(const float t, const float ultimo) {
        return ultimo < 0.0f ? t >= kEspera : t - ultimo >= kEspera;
    }

    Recarga TrocaDeContexto::EmT(const float t, const float ultimo) {
        if (Armado(t, ultimo)) return {true, 1.0f};
        const float de = ultimo < 0.0f ? 0.0f : ultimo;
        return Enchendo(de, de + kEspera, t);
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
}
