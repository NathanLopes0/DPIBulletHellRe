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

    // ---- O neuronio ----

    int Neuronio::Peso(const float folga, const float faixa) {
        if (faixa <= 0.0f) return kMaior;
        const int terco = static_cast<int>(std::floor(std::max(0.0f, folga) / faixa * static_cast<float>(kMaior)));
        return std::max(1, kMaior - terco);
    }

    void Neuronio::Corpo::ComecarDeUm() {
        mRepouso = 1;
        mSoma = std::max(mSoma, mRepouso);
    }

    bool Neuronio::Corpo::Somar(const int peso) {
        if (Refratario()) return false;
        mSoma += peso;
        if (mSoma < kLimiar) return false;
        mSoma = mRepouso;
        mDescanso.Comecar();
        return true;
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
        return n >= 0 && n % kUmEmCada == 0;
    }

    float Alucinacao::Opacidade(const float t) {
        return 1.0f - (1.0f - kDesbotado) * std::clamp(t / kDesbotar, 0.0f, 1.0f);
    }

    float Alucinacao::LuzDoContorno(const float t) {
        return kPulsoFraco + (1.0f - kPulsoFraco) * (0.5f + 0.5f * std::cos(Math::TwoPi * t / kPulso));
    }

    // ---- O aprendizado por reforco ----

    float Reforco::Onda(const int recompensa) { return kOnda + kPorAcerto * static_cast<float>(recompensa); }

    int Reforco::Recompensa(const int tiros) { return std::clamp(tiros / kTiros, 0, kTeto); }

    // ---- O lote ----

    int Lote::Quantas(const float fracao) {
        return std::clamp(static_cast<int>(std::floor(fracao * static_cast<float>(kMaximo) + 1.0e-3f)), 0, kMaximo);
    }

    Vector2 Lote::Lugar(const int k) {
        constexpr int kLinhas = kMaximo / kColunas;
        return Vector2((static_cast<float>(k % kColunas) - 0.5f * static_cast<float>(kColunas - 1)) * kCelula,
                       (static_cast<float>(k / kColunas) - 0.5f * static_cast<float>(kLinhas - 1)) * kCelula);
    }
}
