//
// O estado morto (INF 331, o Vladimir) valendo na luta: a cada 14 s, o professor cai no estado morto do
// automato, de onde nada sai - por 1,5 s, nenhum tiro dele nasce. O que nasceria some ao nascer, como no
// LIMIT, e os que ja estavam no campo seguem.
//

#include "Campo.h"

#include <algorithm>
#include <unordered_map>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF331.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::EstadoMorto;

    /// O x de cada tiro que nao nasceu fica este tempo (s).
    constexpr float kVidaDoX = 0.35f;
    /// O raio da volta em si mesmo, em cima do estado (px).
    constexpr float kVolta = 9.0f;

    class EstadoMorto final : public Poder {
    public:
        explicit EstadoMorto(Campo& campo) : mCarimbo(campo), mRotulo(campo.Texto(14, 80)) {
            mRotulo->SetText("morto");
            mRotulo->SetColor(ParaVector3(Campo::Cor()));
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            for (Barrado& b : mBarrados) b.idade += deltaTime;
            mBarrados.erase(std::remove_if(mBarrados.begin(), mBarrados.end(),
                                           [](const Barrado& b) { return b.idade > kVidaDoX; }),
                            mBarrados.end());
            const float t = Agora();
            const int vezes = kRitmo.Vezes(t);
            if (vezes > mVezes) {
                mVezes = vezes;
                mComecando = true;
                mCarimbo.Bater("estado morto", campo.Centro() + Vector2(0.0f, -50.0f), Campo::Cor());
            }
            if (!kRitmo.Agindo(t)) mIdades.clear();
        }

        /// Depois de tudo andar no quadro, antes das colisoes: o tiro que nasceu agora some antes de
        /// acertar alguem.
        void AntesDasColisoes(Campo& campo) override {
            if (!kRitmo.Agindo(Agora())) return;
            const std::vector<BossProjectile*> soltos = campo.TirosSoltos();
            for (BossProjectile* p : soltos) {
                // Novo: nao estava no quadro passado, ou o pool o reciclou (a idade voltou).
                const auto antes = mIdades.find(p);
                const bool novo = !mComecando && (antes == mIdades.end() || p->TempoDeVida() < antes->second);
                if (!novo) continue;
                const auto* colisor = p->GetComponent<CircleColliderComponent>();
                mBarrados.push_back({colisor ? colisor->GetCenter() : p->GetPosition(), 0.0f});
                p->Kill();
            }
            mComecando = false;
            mIdades.clear();
            for (BossProjectile* p : soltos) {
                if (p->GetState() == ActorState::Active) mIdades[p] = p->TempoDeVida();
            }
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            for (const Barrado& b : mBarrados) {
                const SDL_Color cor = ComAlfa(Campo::Cor(), 1.0f - b.idade / kVidaDoX);
                l.Acrescentar(b.onde + Vector2(-6.0f, -6.0f), b.onde + Vector2(6.0f, 6.0f), cor);
                l.Acrescentar(b.onde + Vector2(-6.0f, 6.0f), b.onde + Vector2(6.0f, -6.0f), cor);
            }
            // O estado em volta do professor, com a volta em si mesmo em cima e o rotulo ao lado.
            const Boss* professor = kRitmo.Agindo(Agora()) ? campo.ProfessorMaisPerto(campo.Centro()) : nullptr;
            mRotulo->SetIsVisible(professor != nullptr);
            if (!professor) return;
            const auto* colisor = professor->GetComponent<CircleColliderComponent>();
            const Vector2 centro = colisor ? colisor->GetCenter() : professor->GetPosition();
            const float raio = (colisor ? colisor->GetRadius() : 40.0f) + 10.0f;
            const SDL_Color cor = Campo::Cor(220);
            Circulo(l, centro, raio, cor, 28);
            const Vector2 volta = centro + Vector2(0.0f, -raio - kVolta + 3.0f);
            Circulo(l, volta, kVolta, cor, 12);
            // A ponta da volta, chegando no estado pela direita.
            const Vector2 ponta = centro + Vector2(5.0f, -raio);
            l.Acrescentar(ponta, ponta + Vector2(1.0f, -6.0f), cor);
            l.Acrescentar(ponta, ponta + Vector2(6.0f, -2.0f), cor);
            mRotulo->GetOwner()->SetPosition(volta + Vector2(kVolta + 26.0f, -4.0f));
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return kRitmo.EmT(Agora());
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &kRitmo; }

    private:
        Carimbo mCarimbo;
        DrawTextComponent* mRotulo = nullptr;
        int mVezes = 0;
        /// No primeiro quadro da vez, os tiros que ja estao no campo nao nascem.
        bool mComecando = false;
        /// A idade de cada tiro no quadro passado.
        std::unordered_map<const BossProjectile*, float> mIdades;
        struct Barrado {
            Vector2 onde;
            float idade = 0.0f;
        };
        std::vector<Barrado> mBarrados;
    };
}

    std::unique_ptr<Poder> CriarEstadoMorto(Campo& campo) { return std::make_unique<EstadoMorto>(campo); }
}
