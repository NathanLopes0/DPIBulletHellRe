//
// O LIMIT (INF 220, o Thiago) valendo na luta: por um tempo, o professor nao passa de 16 tiros no campo
// - o que nasceria a mais some ao nascer.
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
#include "../../../Curso/Aprendizados/Poderes/INF220.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Limit;

    class Limit final : public Poder {
    public:
        explicit Limit(Campo& campo) : mCarimbo(campo), mPlaca(campo.Texto(14, 120)) {
            mPlaca->SetText("LIMIT " + std::to_string(kLimite));
            mPlaca->SetColor(ParaVector3(Campo::Cor()));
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
                mCarimbo.Bater("LIMIT " + std::to_string(kLimite), campo.Centro() + Vector2(0.0f, -50.0f), Campo::Cor());
            }
            if (!kRitmo.Agindo(t)) mIdades.clear();
        }

        /// Depois de tudo andar no quadro, antes das colisoes: o tiro que nasceu agora e passaria do
        /// limite some antes de acertar alguem.
        void AntesDasColisoes(Campo& campo) override {
            if (!kRitmo.Agindo(Agora())) return;
            const std::vector<BossProjectile*> soltos = campo.TirosSoltos();
            std::vector<BossProjectile*> nascendo;
            int jaNoCampo = 0;
            for (BossProjectile* p : soltos) {
                // Novo: nao estava no quadro passado, ou o pool o reciclou (a idade voltou).
                const auto antes = mIdades.find(p);
                const bool novo = !mComecando && (antes == mIdades.end() || p->TempoDeVida() < antes->second);
                if (novo) nascendo.push_back(p);
                else ++jaNoCampo;
            }
            mComecando = false;
            const auto passam = static_cast<size_t>(Passam(jaNoCampo, static_cast<int>(nascendo.size())));
            for (size_t k = passam; k < nascendo.size(); ++k) {
                BossProjectile* p = nascendo[k];
                const auto* colisor = p->GetComponent<CircleColliderComponent>();
                mBarrados.push_back({colisor ? colisor->GetCenter() : p->GetPosition(), 0.0f});
                p->Kill();
            }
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
            // A placa embaixo do professor enquanto vale.
            const bool agindo = kRitmo.Agindo(Agora());
            const Boss* professor = agindo ? campo.ProfessorMaisPerto(campo.Centro()) : nullptr;
            mPlaca->SetIsVisible(professor != nullptr);
            if (!professor) return;
            const auto* colisor = professor->GetComponent<CircleColliderComponent>();
            const Vector2 centro = colisor ? colisor->GetCenter() : professor->GetPosition();
            const float raio = colisor ? colisor->GetRadius() : 40.0f;
            mPlaca->GetOwner()->SetPosition(centro + Vector2(0.0f, raio + 18.0f));
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return kRitmo.EmT(Agora());
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &kRitmo; }

    private:
        Carimbo mCarimbo;
        DrawTextComponent* mPlaca = nullptr;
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

    std::unique_ptr<Poder> CriarLimit(Campo& campo) { return std::make_unique<Limit>(campo); }
}
