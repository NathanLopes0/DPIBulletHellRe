//
// O Kanban (INF 221, a Maria Lucia) valendo na luta: o professor tem limite de trabalho em andamento - cada
// dez acertos nele, ou um projetil derrubado, concluem um cartao, e o cartao cancela ate seis dos tiros mais
// velhos acima de 40. Na interrupcao, o IRQ puxa um cartao a mais, com o limite em 30.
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
    /// O cartao: a meia largura e a meia altura (px), e a faixa do cartao que esta sendo feito e o lado
    /// de cada cartao pronto.
    const Vector2 kCartao(48.0f, 13.0f);
    constexpr float kFaixa = 5.0f;
    constexpr float kPronto = 9.0f;
    constexpr float kClarao = 24.0f;

    Vector2 CentroDe(const Actor& quem) {
        const auto* colisor = quem.GetComponent<CircleColliderComponent>();
        return colisor ? colisor->GetCenter() : quem.GetPosition();
    }

    class Kanban final : public Poder {
    public:
        explicit Kanban(Campo& campo) : mCartao(campo.Texto(16, 100)) {
            mCartao->SetColor(ParaVector3(campo.Cor()));
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            for (Risco& r : mRiscos) r.idade += deltaTime;
            mRiscos.erase(std::remove_if(mRiscos.begin(), mRiscos.end(), [](const Risco& r) { return r.idade > kRisco; }),
                          mRiscos.end());
            const int emCampo = static_cast<int>(campo.TirosSoltos().size());
            mEmAndamento = emCampo;
            if (emCampo > K::kLimite && mQuadro.Puxar()) Cancelar(campo, K::kLimite);
        }

        void AoAcertarOProfessor(Campo& /*campo*/) override { mQuadro.Acertou(); }
        void AoDerrubar(Campo& /*campo*/, Vector2 /*onde*/) override { mQuadro.Derrubou(); }

        /// Agir agora (a interrupcao, S12): um cartao a mais, com o limite em 30.
        void AgirAgora(Campo& campo) override { Cancelar(campo, K::kLimiteNoIrq); }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            for (const Risco& r : mRiscos) {
                const float u = r.idade / kRisco;
                Clarao(l, r.onde, kClarao, u, campo.Cor());
                Grossa(l, r.onde + Vector2(-13.0f, 8.0f), r.onde + Vector2(13.0f, -8.0f), 3.0f, ComAlfa(kBranco, 1.0f - u * u));
            }
            const Boss* professor = campo.ProfessorMaisPerto(campo.Centro());
            mCartao->SetIsVisible(professor != nullptr);
            if (!professor) return;
            const int wip = mEmAndamento;
            if (wip != mEscrito) {
                mEscrito = wip;
                mCartao->SetText("WIP " + std::to_string(wip) + "/" + std::to_string(K::kLimite));
            }
            const Vector2 centro = CentroDe(*professor);
            const bool cabe = centro.x + kADireita + kCartao.x <= campo.DentroDaMoldura().direita;
            const Vector2 onde = centro + Vector2(cabe ? kADireita : -kAEsquerda, 0.0f);
            mCartao->GetOwner()->SetPosition(onde);
            const bool cancelando = !mRiscos.empty();
            l.Preencher(onde - kCartao, onde + kCartao, campo.Cor(cancelando ? 70 : 30));
            Retangulo(l, onde - kCartao, onde + kCartao, campo.Cor(cancelando ? 255 : 130));
            // Embaixo, o cartao que esta sendo feito; depois dele, um quadrado por cartao pronto.
            const float cheio = static_cast<float>(mQuadro.acertos) / static_cast<float>(K::kAcertos);
            const Vector2 pe = onde + Vector2(-kCartao.x, kCartao.y + 2.0f);
            for (int k = 0; k < mQuadro.cartoes; ++k) {
                const Vector2 canto = pe + Vector2(static_cast<float>(k) * (kPronto + 4.0f), kFaixa + 4.0f);
                l.Preencher(canto, canto + Vector2(kPronto, kPronto), campo.Cor(230));
            }
            l.Preencher(pe, pe + Vector2(2.0f * kCartao.x, kFaixa), campo.Cor(50));
            l.Preencher(pe, pe + Vector2(2.0f * kCartao.x * cheio, kFaixa), campo.Cor(cancelando ? 255 : 180));
        }

        /// Acesa cancelando; sem cancelar, o quanto falta do proximo cartao - cheia com algum pronto.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            if (!mRiscos.empty()) return {true, 1.0f};
            if (mQuadro.cartoes > 0) return {false, 1.0f};
            return {false, static_cast<float>(mQuadro.acertos) / static_cast<float>(K::kAcertos)};
        }

    private:
        struct Risco {
            Vector2 onde;
            float idade = 0.0f;
        };

        /// Um cartao: ate kPorCartao dos mais velhos acima de 'limite'.
        void Cancelar(Campo& campo, const int limite) {
            const std::vector<BossProjectile*> tiros = campo.TirosSoltos();
            std::vector<float> idades;
            idades.reserve(tiros.size());
            for (const BossProjectile* p : tiros) idades.push_back(p->TempoDeVida());
            const std::vector<std::size_t> cancelados = K::Cancelados(idades, limite, K::kPorCartao);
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
        K::Quadro mQuadro;
        int mEmAndamento = 0;
        int mEscrito = -1;
    };
}

    std::unique_ptr<Poder> CriarKanban(Campo& campo) { return std::make_unique<Kanban>(campo); }
}
