//
// O 404 (INF 321, o Lucas) valendo na luta: a cada 15 s, por 1,5 s, o aluno e 404 Not Found - os tiros
// do professor passam por ele sem acertar nem raspar.
//

#include "Campo.h"

#include <algorithm>
#include <vector>

#include "../Battle.h"
#include "../ProjectileManager.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Regras/Raspao.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::NaoEncontrado;

    /// O "?" onde um tiro passou fica na tela este tempo (s).
    constexpr float kVidaDaInterrogacao = 0.4f;

    /// Um "?" em traco.
    void Interrogacao(DrawLinhasComponent& l, const Vector2 c, const SDL_Color cor) {
        l.Acrescentar(c + Vector2(-4.0f, -6.0f), c + Vector2(-2.0f, -9.0f), cor);
        l.Acrescentar(c + Vector2(-2.0f, -9.0f), c + Vector2(3.0f, -9.0f), cor);
        l.Acrescentar(c + Vector2(3.0f, -9.0f), c + Vector2(5.0f, -6.0f), cor);
        l.Acrescentar(c + Vector2(5.0f, -6.0f), c + Vector2(0.0f, -2.0f), cor);
        l.Acrescentar(c + Vector2(0.0f, -2.0f), c + Vector2(0.0f, 2.0f), cor);
        l.Acrescentar(c + Vector2(0.0f, 5.0f), c + Vector2(0.0f, 7.0f), cor);
    }

    class NaoEncontrado final : public Poder {
    public:
        explicit NaoEncontrado(Campo& campo) : mCarimbo(campo), m404(campo.Texto(16, 50)) {
            m404->SetText("404");
            m404->SetColor(ParaVector3(Campo::Cor()));
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            for (Passou& p : mPassaram) p.idade += deltaTime;
            mPassaram.erase(std::remove_if(mPassaram.begin(), mPassaram.end(),
                                           [](const Passou& p) { return p.idade > kVidaDaInterrogacao; }),
                            mPassaram.end());
            const int vezes = kRitmo.Vezes(Agora());
            if (vezes > mVezes) {
                mVezes = vezes;
                mCarimbo.Bater("Not Found", campo.Centro() + Vector2(0.0f, -70.0f), Campo::Cor());
            }
        }

        /// Antes das colisoes, na vez: o tiro que encosta ou raspa ja e lembrado como se tivesse acertado
        /// e raspado (Player::FoiAcertadoPor, Raspou) - Colisoes o deixa passar, sem dano nem raspao. O
        /// escudo (Player::Proteger) nao serve: ele apaga os tiros.
        void AntesDasColisoes(Campo& campo) override {
            if (!kRitmo.Agindo(Agora()) || mVezes == 0) return;
            const auto* colisor = campo.aluno.GetComponent<CircleColliderComponent>();
            ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
            if (!colisor || !gerente) return;
            for (const auto& p : gerente->GetBossProjectiles()) {
                if (!p || p->GetState() != ActorState::Active || p->Enfeite() || p->Abrigo() || p->Falso()) continue;
                const auto* outro = p->GetComponent<CircleColliderComponent>();
                if (!outro) continue;
                const bool encosta = colisor->Intersect(*outro);
                if (!encosta && !Raspao::NaFaixa(colisor->GetCenter(), colisor->GetRadius(), outro->GetCenter(),
                                                 outro->GetRadius())) continue;
                Player& aluno = campo.aluno;
                if (encosta && !aluno.JaFoiAcertadoPor(p.get(), p->TempoDeVida())) {
                    mPassaram.push_back({outro->GetCenter(), 0.0f});
                }
                aluno.FoiAcertadoPor(p.get(), p->TempoDeVida());
                aluno.Raspou(p.get(), p->TempoDeVida());
            }
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            for (const Passou& p : mPassaram) Interrogacao(l, p.onde, ComAlfa(kBranco, 1.0f - p.idade / kVidaDaInterrogacao));
            const bool fora = kRitmo.Agindo(Agora()) && mVezes > 0;
            m404->SetIsVisible(fora);
            if (!fora) return;
            // O aluno so em contorno, e o 404 em cima.
            const Vector2 c = campo.Centro();
            Contorno(l, c, Campo::Cor(200));
            m404->GetOwner()->SetPosition(c + Vector2(0.0f, -46.0f));
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return kRitmo.EmT(Agora());
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &kRitmo; }

    private:
        Carimbo mCarimbo;
        DrawTextComponent* m404 = nullptr;
        int mVezes = 0;
        struct Passou {
            Vector2 onde;
            float idade = 0.0f;
        };
        std::vector<Passou> mPassaram;
    };
}

    std::unique_ptr<Poder> CriarNaoEncontrado(Campo& campo) { return std::make_unique<NaoEncontrado>(campo); }
}
