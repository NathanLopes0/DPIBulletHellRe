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

    /// O X de quem foi barrado e o clarao dele; a meia largura e a meia altura da placa (px).
    constexpr float kXis = 10.0f;
    constexpr float kClarao = 26.0f;
    const Vector2 kPlaca(52.0f, 15.0f);

    class Limit final : public Poder {
    public:
        explicit Limit(Campo& campo) : mCarimbo(campo), mPlaca(campo.Texto(20, 130)) {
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
                const float u = b.idade / kVidaDoX;
                Clarao(l, b.onde, kClarao, u, Campo::Cor());
                Xis(l, b.onde, kXis, ComAlfa(kBranco, 1.0f - u * u));
            }
            // A placa embaixo do professor enquanto vale.
            const bool agindo = kRitmo.Agindo(Agora());
            const Boss* professor = agindo ? campo.ProfessorMaisPerto(campo.Centro()) : nullptr;
            mPlaca->SetIsVisible(professor != nullptr);
            if (!professor) return;
            const auto* colisor = professor->GetComponent<CircleColliderComponent>();
            const Vector2 centro = colisor ? colisor->GetCenter() : professor->GetPosition();
            const float raio = colisor ? colisor->GetRadius() : 40.0f;
            const Vector2 placa = centro + Vector2(0.0f, raio + 24.0f);
            mPlaca->GetOwner()->SetPosition(placa + Vector2(0.0f, 3.0f));
            l.Preencher(placa - kPlaca, placa + kPlaca, Campo::Cor(45));
            Retangulo(l, placa - kPlaca, placa + kPlaca, Campo::Cor());
            // Os que cabem: uma casa para cada um, cheia ate onde o campo esta.
            const int cheias = std::min(kLimite, static_cast<int>(mIdades.size()));
            const float casa = 2.0f * kPlaca.x / static_cast<float>(kLimite);
            const Vector2 fila = placa + Vector2(-kPlaca.x, kPlaca.y + 3.0f);
            for (int k = 0; k < kLimite; ++k) {
                const Vector2 de = fila + Vector2(casa * static_cast<float>(k), 0.0f);
                l.Preencher(de, de + Vector2(casa - 1.5f, 5.0f), Campo::Cor(k < cheias ? 230 : 60));
            }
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
