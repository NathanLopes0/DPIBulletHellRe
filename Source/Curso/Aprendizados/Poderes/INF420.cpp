//
// As regras dos poderes da INF 420, o Julio (INF420.h).
//

#include "INF420.h"

#include <algorithm>
#include <cmath>

namespace Aprendizados {

    // ---- Os agentes ----

    Vector2 Agentes::Lugar(const int k, const float t) {
        const float lado = (k % 2 == 0) ? -1.0f : 1.0f;
        const float fase = static_cast<float>(k) * Math::Pi;
        return Vector2(lado * kAoLado + 4.0f * std::sin(t * 2.1f + fase), -14.0f + 6.0f * std::sin(t * 3.3f + fase));
    }

    float Agentes::Tamanho(const float t, const float duracao) {
        const float nascer = std::clamp(t / kNascer, 0.0f, 1.0f);
        const float sair = std::clamp((duracao - t) / kNascer, 0.0f, 1.0f);
        return std::min(nascer, sair);
    }

    int Agentes::Pensando(const float desde) {
        return std::clamp(static_cast<int>(std::floor(desde / kEntreTiros * 4.0f)), 0, 3);
    }

    // ---- A retropropagacao ----

    bool Retropropagacao::Volta(const float t, const float ultimo) {
        return ultimo < 0.0f || t - ultimo >= kRecarga;
    }

    Recarga Retropropagacao::EmT(const float t, const float ultimo) {
        if (ultimo < 0.0f) return {false, 1.0f};
        const float desde = t - ultimo;
        if (desde < kVidaDoFio) return {true, std::clamp(1.0f - desde / kVidaDoFio, 0.0f, 1.0f)};
        return Enchendo(ultimo + kVidaDoFio, ultimo + kRecarga, t);
    }

    // ---- O gradiente descendente ----

    float Gradiente::Relevo(const Vector2 onde, const std::vector<Vector2>& tiros) {
        float relevo = 0.0f;
        for (const Vector2& tiro : tiros) {
            const float d = (onde - tiro).Length();
            if (d >= kAlcance) continue;
            const float u = 1.0f - d / kAlcance;
            relevo += u * u;
        }
        return relevo;
    }

    Vector2 Gradiente::Declive(const Vector2 onde, const std::vector<Vector2>& tiros) {
        // Cada tiro perto empurra para longe dele, com a derivada do morro dele, 2 (1 - d / R) / R -
        // aqui vezes R / 2, para o tamanho ser a inclinacao.
        Vector2 declive(0.0f, 0.0f);
        for (const Vector2& tiro : tiros) {
            const Vector2 longe = onde - tiro;
            const float d = longe.Length();
            if (d >= kAlcance || d < 0.001f) continue;
            declive += longe * ((1.0f - d / kAlcance) / d);
        }
        return declive;
    }

    Vector2 Gradiente::Descida(const Vector2 onde, const std::vector<Vector2>& tiros) {
        Vector2 descida = Declive(onde, tiros);
        // Equilibrados em volta (ou nenhum), nao ha para onde descer.
        if (descida.LengthSq() < 1e-6f) return Vector2(0.0f, 0.0f);
        descida.Normalize();
        return descida;
    }

    float Gradiente::Inclinacao(const Vector2 onde, const std::vector<Vector2>& tiros) {
        return std::min(1.0f, Declive(onde, tiros).Length());
    }

    float Gradiente::NoRumo(const Vector2 escorregao, const Vector2 rumo, const float rapidez, const bool embalado) {
        const float muda = Vector2::Dot(escorregao, rumo);
        if (muda > 0.0f) return embalado ? muda : 0.0f;
        return std::max(muda, -(1.0f - kPreciso) * rapidez);
    }

    Vector2 Gradiente::Escorregao(const Vector2 onde, const std::vector<Vector2>& tiros) {
        return Descida(onde, tiros) * (kEscorregao * Inclinacao(onde, tiros));
    }

    // ---- Os guardrails ----

    bool Guardrails::Encosta(const Vector2 centro, const Vector2 onde, const float raio) {
        const float alcance = kRaio + std::max(0.0f, raio);
        return (onde - centro).LengthSq() <= alcance * alcance;
    }

    int Guardrails::Trecho(const Vector2 centro, const Vector2 onde) {
        float a = std::atan2(onde.y - centro.y, onde.x - centro.x);
        if (a < 0.0f) a += Math::TwoPi;
        const int k = static_cast<int>(std::floor(a / (Math::TwoPi / static_cast<float>(kTrechos))));
        return std::clamp(k, 0, kTrechos - 1);
    }

    // ---- A alucinacao ----

    bool Alucinacao::Falso(const int n) {
        return n >= 0 && n % 3 == 0;
    }

    float Alucinacao::Desdobrado(const float t) {
        return std::clamp(t / kDesdobrar, 0.0f, 1.0f);
    }

    // ---- O aprendizado por reforco ----

    float Reforco::Onda(const int recompensa) { return kOnda + kPorAcerto * static_cast<float>(recompensa); }

    int Reforco::Recompensa(const int tiros) { return std::clamp(tiros / kTiros, 0, kTeto); }
}
