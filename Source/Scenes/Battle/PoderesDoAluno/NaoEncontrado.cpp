//
// O 404 (INF 321, o Lucas) valendo na luta: a cada 15 s, por 1,5 s, o aluno e 404 Not Found - os tiros
// do professor passam por ele sem acertar.
//

#include "Campo.h"

#include <algorithm>
#include <array>
#include <vector>

#include "../Battle.h"
#include "../ProjectileManager.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF321.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::NaoEncontrado;

    /// O "?" onde um tiro passou fica na tela este tempo (s).
    constexpr float kVidaDaInterrogacao = 0.4f;
    /// O lugar vazio em volta do aluno, tracejado: o raio (px), os tracos e quanto gira (rad/s).
    constexpr float kVazio = 36.0f;
    /// A altura do 404, em cima do aluno (px).
    constexpr float kRotulo = 28.0f;
    constexpr int kTracos = 12;
    constexpr float kGira = 1.6f;

    /// Um "?" em traco grosso.
    void Interrogacao(DrawLinhasComponent& l, const Vector2 c, const SDL_Color cor) {
        const std::array<Vector2, 6> pontos{Vector2(-6.0f, -9.0f), Vector2(-3.0f, -14.0f), Vector2(5.0f, -14.0f),
                                            Vector2(8.0f, -9.0f),  Vector2(0.0f, -3.0f),   Vector2(0.0f, 3.0f)};
        for (std::size_t k = 0; k + 1 < pontos.size(); ++k) Grossa(l, c + pontos[k], c + pontos[k + 1], 2.5f, cor);
        Grossa(l, c + Vector2(0.0f, 7.0f), c + Vector2(0.0f, 10.0f), 2.5f, cor);
    }

    class NaoEncontrado final : public Poder {
    public:
        explicit NaoEncontrado(Campo& campo)
            : mCarimbo(campo), m404(campo.Texto(22, 70)),
              mLugar(campo.Reservar(Campo::Lado::EmCima, 50.0f, kRotulo, Campo::Vez::SoAoAgir)) {
            campo.EmVolta(kVazio);
            m404->SetText("404");
            m404->SetColor(ParaVector3(campo.Cor()));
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
                mCarimbo.Bater("Not Found", campo.LugarDoCarimbo(), campo.Cor());
            }
        }

        /// Antes das colisoes, na vez: o tiro que encosta no aluno ja e lembrado como se tivesse acertado
        /// e raspado (Player::FoiAcertadoPor, Raspou) - Colisoes o deixa passar, sem dano, e o que
        /// atravessou nao vale raspao. O que so passa na faixa raspa como sempre: o aluno desviou dele. O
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
                if (!colisor->Intersect(*outro)) continue;
                Player& aluno = campo.aluno;
                if (!aluno.JaFoiAcertadoPor(p.get(), p->TempoDeVida())) {
                    mPassaram.push_back({outro->GetCenter(), 0.0f});
                    // Util uma vez por vez, e nao por tiro.
                    if (mUtilNaVez != mVezes) Agiu();
                    mUtilNaVez = mVezes;
                }
                aluno.FoiAcertadoPor(p.get(), p->TempoDeVida());
                aluno.Raspou(p.get(), p->TempoDeVida());
            }
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            for (const Passou& p : mPassaram) {
                const float u = p.idade / kVidaDaInterrogacao;
                l.Clarear(p.onde, 26.0f, ComAlfa(campo.Cor(), 0.5f * (1.0f - u)));
                Interrogacao(l, p.onde, ComAlfa(kBranco, 1.0f - u));
            }
            const bool fora = kRitmo.Agindo(Agora()) && mVezes > 0;
            const std::optional<Vector2> lugar = campo.Onde(mLugar);
            m404->SetIsVisible(fora && lugar);
            if (!fora) return;
            // O aluno so em contorno, no meio do lugar vazio, e o 404 em cima.
            const Vector2 c = campo.Centro();
            Contorno(l, c, campo.Cor(200));
            l.Clarear(c, kVazio * 1.3f, campo.Cor(70));
            const float gira = kGira * Agora();
            for (int k = 0; k < kTracos; ++k) {
                const float a0 = gira + Math::TwoPi * static_cast<float>(k) / static_cast<float>(kTracos);
                const float a1 = a0 + 0.55f * Math::TwoPi / static_cast<float>(kTracos);
                Grossa(l, c + Vector2(Math::Cos(a0), Math::Sin(a0)) * kVazio,
                       c + Vector2(Math::Cos(a1), Math::Sin(a1)) * kVazio, 2.5f, campo.Cor(210));
            }
            if (lugar) m404->GetOwner()->SetPosition(*lugar - Vector2(0.0f, 0.5f * kRotulo));
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return kRitmo.EmT(Agora());
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &kRitmo; }

    private:
        Carimbo mCarimbo;
        DrawTextComponent* m404 = nullptr;
        Campo::Reserva mLugar;
        int mVezes = 0;
        int mUtilNaVez = 0;
        struct Passou {
            Vector2 onde;
            float idade = 0.0f;
        };
        std::vector<Passou> mPassaram;
    };
}

    std::unique_ptr<Poder> CriarNaoEncontrado(Campo& campo) { return std::make_unique<NaoEncontrado>(campo); }
}
