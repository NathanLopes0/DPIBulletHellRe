//
// Os guardrails (INF 420, o Julio) valendo na luta: a grade em volta do aluno barra tres tiros.
//

#include "Campo.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF420.h"
#include "../../../Interface/Hud.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Guardrails;

    /// O cinza do aco da grade (o trecho que barra acende em branco).
    constexpr SDL_Color kAco{205, 214, 228, 255};
    /// A grade cai neste tempo (s): no fim da vez, ou barrados os tres.
    constexpr float kQueda = 0.25f;
    /// O contador sao os olhos-de-gato da grade de estrada: ambar, um do outro assim na faixa (rad).
    constexpr SDL_Color kAmbar{255, 186, 64, 255};
    constexpr float kEntreLampadas = 0.25f;

    class Guardrails final : public Poder {
    public:
        explicit Guardrails(Campo& campo) : mCarimbo(campo) { campo.EmVolta(kRaio); }

        void Atualizar(Campo& /*campo*/, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            for (Barrado& b : mBarrados) b.idade += deltaTime;
            mBarrados.erase(std::remove_if(mBarrados.begin(), mBarrados.end(),
                                           [](const Barrado& b) { return b.idade > kAceso; }),
                            mBarrados.end());
            const float t = Agora();
            const int vezes = kRitmo.Vezes(t);
            if (vezes > mVezes) {
                // Sobem, inteiros.
                mVezes = vezes;
                mRestam = kBarreiras;
                mCaiu.reset();
            }
        }

        void AntesDasColisoes(Campo& campo) override {
            if (!EmPe(campo)) return;
            const Vector2 centro = campo.Centro();
            for (BossProjectile* p : campo.TirosSoltos()) {
                const auto* colisor = p->GetComponent<CircleColliderComponent>();
                if (!colisor || !Encosta(centro, colisor->GetCenter(), colisor->GetRadius())) continue;
                // Barrou: o tiro some, o trecho acende e sai o carimbo.
                const Vector2 onde = colisor->GetCenter();
                p->Kill();
                Agiu();
                campo.batalha.Faiscar(onde, Hud::Faisca::Dissolvido);
                campo.Avisar(Campo::Feito::Barrou, onde);
                mBarrados.push_back({Trecho(centro, onde), 0.0f});
                Vector2 fora = onde - centro;
                if (fora.LengthSq() < 1.0f) fora = Vector2(0.0f, -1.0f);
                fora.Normalize();
                mCarimbo.Bater("bloqueado", centro + fora * (kRaio + 22.0f), kAco);
                campo.Tocar("destrancou.wav", 50);
                if (--mRestam > 0) continue;
                // Barrados os tres, caem antes da hora.
                mCaiu = Agora();
                break;
            }
        }

        void Desenhar(Campo& campo) override {
            if (mVezes == 0) return;
            const float t = Agora();
            const bool emPe = EmPe(campo);
            // Caindo - no fim da vez, ou barrados os tres -, a grade afunda e some.
            const float fim = mCaiu ? *mCaiu : kRitmo.Comeco(mVezes - 1) + kRitmo.duracao;
            const float caindo = emPe ? 0.0f : std::clamp(1.0f - (t - fim) / kQueda, 0.0f, 1.0f);
            if (!emPe && caindo <= 0.0f) return;
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 c = campo.Centro();
            const float desde = t - kRitmo.Comeco(mVezes - 1);
            const float altura = emPe ? std::min(1.0f, desde / kSubida) : caindo;
            const float raio = kRaio * (0.75f + 0.25f * altura);
            const SDL_Color aco = ComAlfa(kAco, 0.35f + 0.55f * altura);

            // A grade de protecao de estrada: a faixa dupla em volta e os postes, um entre dois trechos.
            const float passo = Math::TwoPi / static_cast<float>(kTrechos);
            for (int k = 0; k < kTrechos; ++k) {
                const float a0 = passo * static_cast<float>(k);
                const float a1 = passo * static_cast<float>(k + 1);
                const Vector2 d0(Math::Cos(a0), Math::Sin(a0));
                const Vector2 d1(Math::Cos(a1), Math::Sin(a1));
                const bool aceso = std::any_of(mBarrados.begin(), mBarrados.end(), [k](const Barrado& b) { return b.trecho == k; });
                const SDL_Color cor = aceso ? kBranco : aco;
                for (const float r : {raio, raio - 5.0f}) l.Acrescentar(c + d0 * r, c + d1 * r, cor);
                if (aceso) l.Acrescentar(c + d0 * (raio - 2.5f), c + d1 * (raio - 2.5f), cor);
                // O poste: do chao da faixa um pouco para fora dela.
                l.Acrescentar(c + d0 * (raio - 8.0f), c + d0 * (raio + 3.0f), aco);
            }
            // O contador: tres olhos-de-gato na faixa, no alto da grade - fora dela, embaixo a moldura
            // do campo os cobre com o aluno no chao, e em cima esta o titulo da VM do snapshot. Cada
            // tiro barrado apaga um. Cheios de traco, e nao com Preencher: os preenchidos saem antes
            // das linhas, e a faixa os cobriria.
            for (int k = 0; k < kBarreiras; ++k) {
                const float a = -Math::Pi / 2.0f + kEntreLampadas * static_cast<float>(k - 1);
                const Vector2 p = c + Vector2(Math::Cos(a), Math::Sin(a)) * (raio - 2.5f);
                if (k >= mRestam) {
                    Retangulo(l, p - Vector2(2.5f, 2.5f), p + Vector2(2.5f, 2.5f), ComAlfa(aco, 0.6f));
                    continue;
                }
                const SDL_Color ambar = ComAlfa(kAmbar, 0.4f + 0.6f * altura);
                for (int y = -2; y <= 2; ++y) {
                    l.Acrescentar(p + Vector2(-2.5f, static_cast<float>(y)), p + Vector2(2.5f, static_cast<float>(y)), ambar);
                }
            }
        }

        /// Esperando, enche ate a proxima vez; de pe, acesa, esvaziando - e, caidos antes da hora,
        /// enchendo de novo ate a proxima.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            const float t = Agora();
            if (mCaiu) return Aprendizados::Enchendo(*mCaiu, kRitmo.Comeco(mVezes), t);
            return kRitmo.EmT(t);
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &kRitmo; }

    private:
        Carimbo mCarimbo;
        int mVezes = 0;
        /// Quantos tiros ainda barram nesta vez.
        int mRestam = 0;
        /// Quando caiu, se caiu antes da hora nesta vez.
        std::optional<float> mCaiu;
        struct Barrado {
            int trecho = 0;
            float idade = 0.0f;
        };
        std::vector<Barrado> mBarrados;

        [[nodiscard]] bool EmPe(const Campo& /*campo*/) const {
            return kRitmo.Agindo(Agora()) && !mCaiu && mRestam > 0;
        }
    };
}

    std::unique_ptr<Poder> CriarGuardrails(Campo& campo) { return std::make_unique<Guardrails>(campo); }
}
