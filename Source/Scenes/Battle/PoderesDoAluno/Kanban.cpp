//
// O Kanban (INF 221, a Maria Lucia) valendo na luta: o professor tem limite de trabalho em andamento - com
// mais de 40 tiros dele em campo, os mais velhos sao cancelados ate sobrar 40. Na interrupcao, o IRQ
// baixa o limite para 30 naquele instante.
//

#include "Campo.h"

#include <algorithm>
#include <string>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF221.h"

namespace PoderesDoAluno {
namespace {

    namespace K = Aprendizados::Kanban;

    /// O risco de cada cancelado fica tanto (s); o cartao, ao lado do professor (px).
    constexpr float kRisco = 0.35f;
    constexpr float kAoLado = 90.0f;

    Vector2 CentroDe(const Actor& quem) {
        const auto* colisor = quem.GetComponent<CircleColliderComponent>();
        return colisor ? colisor->GetCenter() : quem.GetPosition();
    }

    class Kanban final : public Poder {
    public:
        explicit Kanban(Campo& campo) : mCartao(campo.Texto(12, 90)) {
            mCartao->SetColor(ParaVector3(Campo::Cor()));
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            for (Risco& r : mRiscos) r.idade += deltaTime;
            mRiscos.erase(std::remove_if(mRiscos.begin(), mRiscos.end(), [](const Risco& r) { return r.idade > kRisco; }),
                          mRiscos.end());
            Limitar(campo, K::kLimite);
        }

        /// Agir agora (a interrupcao, S12): o limite cai para 30, naquele instante.
        void AgirAgora(Campo& campo) override { Limitar(campo, K::kLimiteNoIrq); }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            for (const Risco& r : mRiscos) {
                const SDL_Color cor = ComAlfa(kBranco, 1.0f - r.idade / kRisco);
                l.Acrescentar(r.onde + Vector2(-9.0f, 6.0f), r.onde + Vector2(9.0f, -6.0f), cor);
            }
            const Boss* professor = campo.ProfessorMaisPerto(campo.Centro());
            mCartao->SetIsVisible(professor != nullptr);
            if (!professor) return;
            const int wip = std::min(mEmAndamento, K::kLimite);
            if (wip != mEscrito) {
                mEscrito = wip;
                mCartao->SetText("WIP " + std::to_string(wip) + "/" + std::to_string(K::kLimite));
            }
            const Vector2 onde = CentroDe(*professor) + Vector2(kAoLado, 0.0f);
            mCartao->GetOwner()->SetPosition(onde);
            Retangulo(l, onde + Vector2(-40.0f, -11.0f), onde + Vector2(40.0f, 11.0f), Campo::Cor(mRiscos.empty() ? 110 : 230));
        }

        /// Acesa cancelando; sem cancelar, o quanto do limite esta cheio.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            if (!mRiscos.empty()) return {true, 1.0f};
            return {false, std::min(1.0f, static_cast<float>(mEmAndamento) / static_cast<float>(K::kLimite))};
        }

    private:
        struct Risco {
            Vector2 onde;
            float idade = 0.0f;
        };

        void Limitar(Campo& campo, const int limite) {
            const std::vector<BossProjectile*> tiros = campo.TirosSoltos();
            std::vector<float> idades;
            idades.reserve(tiros.size());
            for (const BossProjectile* p : tiros) idades.push_back(p->TempoDeVida());
            const std::vector<std::size_t> cancelados = K::Cancelados(idades, limite);
            mEmAndamento = static_cast<int>(tiros.size() - cancelados.size());
            if (cancelados.empty()) return;
            for (const std::size_t i : cancelados) {
                const auto* colisor = tiros[i]->GetComponent<CircleColliderComponent>();
                mRiscos.push_back({colisor ? colisor->GetCenter() : tiros[i]->GetPosition(), 0.0f});
                tiros[i]->Kill();
            }
            Agiu();
        }

        DrawTextComponent* mCartao = nullptr;
        std::vector<Risco> mRiscos;
        int mEmAndamento = 0;
        int mEscrito = -1;
    };
}

    std::unique_ptr<Poder> CriarKanban(Campo& campo) { return std::make_unique<Kanban>(campo); }
}
