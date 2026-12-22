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

    /// O risco de cada cancelado fica tanto (s).
    constexpr float kRisco = 0.4f;
    /// O cartao fica ao lado do professor (px): a direita, depois da ampulheta; a esquerda, se ali nao cabe.
    constexpr float kADireita = 136.0f;
    constexpr float kAEsquerda = 108.0f;
    /// O cartao: a meia largura e a meia altura (px), e a faixa de quanto do limite esta cheio.
    const Vector2 kCartao(48.0f, 13.0f);
    constexpr float kFaixa = 5.0f;
    constexpr float kClarao = 24.0f;

    Vector2 CentroDe(const Actor& quem) {
        const auto* colisor = quem.GetComponent<CircleColliderComponent>();
        return colisor ? colisor->GetCenter() : quem.GetPosition();
    }

    class Kanban final : public Poder {
    public:
        explicit Kanban(Campo& campo) : mCartao(campo.Texto(16, 100)) {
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
                const float u = r.idade / kRisco;
                Clarao(l, r.onde, kClarao, u, Campo::Cor());
                Grossa(l, r.onde + Vector2(-13.0f, 8.0f), r.onde + Vector2(13.0f, -8.0f), 3.0f, ComAlfa(kBranco, 1.0f - u * u));
            }
            const Boss* professor = campo.ProfessorMaisPerto(campo.Centro());
            mCartao->SetIsVisible(professor != nullptr);
            if (!professor) return;
            const int wip = std::min(mEmAndamento, K::kLimite);
            if (wip != mEscrito) {
                mEscrito = wip;
                mCartao->SetText("WIP " + std::to_string(wip) + "/" + std::to_string(K::kLimite));
            }
            const Vector2 centro = CentroDe(*professor);
            const bool cabe = centro.x + kADireita + kCartao.x <= campo.DentroDaMoldura().direita;
            const Vector2 onde = centro + Vector2(cabe ? kADireita : -kAEsquerda, 0.0f);
            mCartao->GetOwner()->SetPosition(onde);
            const bool cancelando = !mRiscos.empty();
            l.Preencher(onde - kCartao, onde + kCartao, Campo::Cor(cancelando ? 70 : 30));
            Retangulo(l, onde - kCartao, onde + kCartao, Campo::Cor(cancelando ? 255 : 130));
            const float cheio = static_cast<float>(wip) / static_cast<float>(K::kLimite);
            const Vector2 pe = onde + Vector2(-kCartao.x, kCartao.y + 2.0f);
            l.Preencher(pe, pe + Vector2(2.0f * kCartao.x, kFaixa), Campo::Cor(50));
            l.Preencher(pe, pe + Vector2(2.0f * kCartao.x * cheio, kFaixa), Campo::Cor(cancelando ? 255 : 180));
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
