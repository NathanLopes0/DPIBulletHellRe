//
// A condicao de corrida (INF 310, o Vitor) valendo na luta: dois tiros do professor que chegam ao mesmo
// lugar ao mesmo tempo, perto do aluno e de rumos diferentes, se destroem. Um par de cada vez.
//

#include "Campo.h"

#include <algorithm>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF310.h"
#include "../../../Interface/Hud.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::CondicaoDeCorrida;

    /// As duas setas que chegam ao choque: o comprimento, o traco e a ponta (px).
    constexpr float kSeta = 46.0f;
    constexpr float kTraco = 3.0f;
    constexpr float kPonta = 11.0f;
    /// Quanto tempo (s) e ate onde (px) abre o choque.
    constexpr float kVidaDoChoque = 0.45f;
    constexpr float kChoque = 44.0f;
    /// O carimbo volta depois de tanto (s): os choques podem ser muitos.
    constexpr float kEntreCarimbos = 2.5f;

    class CondicaoDeCorrida final : public Poder {
    public:
        explicit CondicaoDeCorrida(Campo& campo) : mCarimbo(campo) {}

        void Atualizar(Campo& /*campo*/, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            mEspera = std::max(0.0f, mEspera - deltaTime);
            mDoCarimbo += deltaTime;
            for (Choque& b : mChoques) b.idade += deltaTime;
            mChoques.erase(std::remove_if(mChoques.begin(), mChoques.end(),
                                          [](const Choque& b) { return b.idade > kVidaDoChoque; }),
                           mChoques.end());
        }

        /// Antes das colisoes: o par que se encosta agora nao chega a acertar o aluno.
        void AntesDasColisoes(Campo& campo) override {
            if (mEspera > 0.0f) return;
            std::vector<BossProjectile*> soltos;
            std::vector<Tiro> tiros;
            for (BossProjectile* p : campo.TirosSoltos()) {
                // Os da classe dele passam por ele: nao ha o que barrar.
                if (p->Classe() >= 0 && p->Classe() == campo.aluno.Classe()) continue;
                const auto* colisor = p->GetComponent<CircleColliderComponent>();
                const auto* corpo = p->GetComponent<RigidBodyComponent>();
                soltos.push_back(p);
                tiros.push_back({colisor ? colisor->GetCenter() : p->GetPosition(), corpo ? corpo->GetVelocity() : Vector2::Zero,
                                 colisor ? colisor->GetRadius() : 0.0f});
            }
            const auto par = Par(campo.Centro(), tiros);
            if (!par) return;
            const Tiro& a = tiros[par->first];
            const Tiro& b = tiros[par->second];
            const Vector2 meio = (a.onde + b.onde) * 0.5f;
            soltos[par->first]->Kill();
            soltos[par->second]->Kill();
            mEspera = kEspera;
            Agiu();
            campo.batalha.Faiscar(meio, Hud::Faisca::Derrubada);
            mChoques.push_back({meio, Rumo(a.velocidade), Rumo(b.velocidade), 0.0f});
            if (mDoCarimbo >= kEntreCarimbos) {
                mDoCarimbo = 0.0f;
                mCarimbo.Bater("race", meio + Vector2(0.0f, -26.0f), campo.Cor());
                campo.Tocar("toque.wav", 30);
            }
        }

        void Desenhar(Campo& campo) override {
            // De onde cada um vinha sai uma seta para o meio: os dois queriam o mesmo lugar.
            DrawLinhasComponent& l = campo.Linhas();
            for (const Choque& b : mChoques) {
                const float u = b.idade / kVidaDoChoque;
                const SDL_Color cor = ComAlfa(campo.Cor(), 1.0f - u * u);
                for (const Vector2& rumo : {b.a, b.b}) {
                    const Vector2 ponta = b.onde - rumo * 5.0f;
                    Grossa(l, b.onde - rumo * kSeta, ponta - rumo * kPonta, kTraco, cor);
                    PontaDeSeta(l, ponta, rumo, kPonta, cor);
                }
                Clarao(l, b.onde, kChoque, u, campo.Cor());
            }
        }

        /// Cheia e acesa pronta para o proximo par; depois de um, enchendo.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return {mEspera <= 0.0f, 1.0f - mEspera / kEspera};
        }

        /// Encher (a redundancia, S12): a espera anda a fracao dela inteira.
        void Encher(Campo& /*campo*/, const float fracao) override {
            mEspera = std::max(0.0f, mEspera - fracao * kEspera);
        }

    private:
        static Vector2 Rumo(Vector2 velocidade) {
            velocidade.Normalize();
            return velocidade;
        }

        struct Choque {
            Vector2 onde;
            Vector2 a;   ///< os rumos dos dois
            Vector2 b;
            float idade = 0.0f;
        };

        Carimbo mCarimbo;
        float mEspera = 0.0f;
        float mDoCarimbo = kEntreCarimbos;
        std::vector<Choque> mChoques;
    };
}

    std::unique_ptr<Poder> CriarCondicaoDeCorrida(Campo& campo) { return std::make_unique<CondicaoDeCorrida>(campo); }
}
