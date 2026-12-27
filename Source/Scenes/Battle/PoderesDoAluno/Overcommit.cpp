//
// O overcommit (INF 451, o Goulart) valendo na luta: com o bolso vazio, o aluno ainda gasta um Ponto Extra,
// fiado - o sistema promete a memoria que nao tem -, e a proxima estrela paga a divida. Quem deixa o bolso
// descer abaixo de zero e o caderno (Aprendizados::Estrelas::BolsoDe): aqui, a divida que se ve, e o OOM killer, que a cada gasto
// mata os tiros mais perto do aluno.
//

#include "Campo.h"

#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF332.h"
#include "../../../Curso/Aprendizados/Poderes/INF451.h"
#include "../../../Interface/EstrelasDoBolso.h"

namespace PoderesDoAluno {
namespace {

    /// Onde fica a divida: no lugar da primeira estrela do bolso, a direita do aluno (px), e quanto ela pisca
    /// por segundo.
    constexpr float kAoLado = 45.0f;
    constexpr float kPisca = 1.5f;
    constexpr SDL_Color kVermelho{230, 90, 90, 255};

    class Overcommit final : public Poder {
    public:
        explicit Overcommit(Campo& campo) : mCarimbo(campo), mDivida(campo.Texto(16, 40)) {
            // A estrela que se deve fica no lugar da primeira do bolso.
            campo.Livrar(Campo::Lado::ADireita, EstrelasDoBolso::kAte);
            mDivida->SetColor(ParaVector3(kVermelho));
        }

        void Atualizar(Campo& /*campo*/, const float deltaTime) override { mCarimbo.Andar(deltaTime); }

        void AoGastarPontoExtra(Campo& campo) override {
            // O OOM killer: os tiros mais perto morrem.
            const std::vector<BossProjectile*> tiros = campo.TirosSoltos();
            std::vector<Vector2> onde;
            onde.reserve(tiros.size());
            for (const BossProjectile* p : tiros) onde.push_back(p->GetPosition());
            const std::vector<std::size_t> mortos = Aprendizados::Mochila::Encher(campo.Centro(), onde, Aprendizados::Overcommit::kMata);
            for (const std::size_t i : mortos) {
                tiros[i]->Kill();
                campo.batalha.Faiscar(onde[i], Hud::Faisca::Dissolvido);
            }
            if (campo.aluno.PontosExtras() >= 0) {
                mCarimbo.Bater("oom-killer: " + std::to_string(mortos.size()), campo.LugarDoCarimbo(), campo.Cor());
                if (!mortos.empty()) Agiu();
                return;
            }
            mCarimbo.Bater("overcommit", campo.LugarDoCarimbo(), kVermelho);
            mDivida->SetText(std::to_string(campo.aluno.PontosExtras()));
            Agiu();
        }

        void AoPegarPontoExtra(Campo& campo, const bool coube) override {
            // A que acabou de entrar pagou: o bolso voltou a zero.
            if (coube && campo.aluno.PontosExtras() == 0) {
                mCarimbo.Bater("pago", campo.LugarDoCarimbo(), kVerde);
            }
        }

        void Desenhar(Campo& campo) override {
            const bool deve = campo.aluno.PontosExtras() < 0;
            mDivida->SetIsVisible(deve);
            if (!deve) return;
            const Vector2 onde = campo.Centro() + Vector2(kAoLado, 0.0f);
            const float osc = 0.5f + 0.5f * Math::Sin(Math::TwoPi * kPisca * campo.Relogio());
            Estrela(campo.Linhas(), onde, 12.0f, ComAlfa(kVermelho, 0.45f + 0.45f * osc), false);
            mDivida->GetOwner()->SetPosition(onde + Vector2(0.0f, 20.0f));
        }

        /// Acesa devendo, com o que falta para pagar; senao, cheia quando ha o que gastar.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& campo) const override {
            if (campo.aluno.PontosExtras() < 0) return {true, 1.0f - campo.DaProximaEstrela()};
            return campo.AteGastar();
        }

    private:
        Carimbo mCarimbo;
        DrawTextComponent* mDivida = nullptr;
    };
}

    std::unique_ptr<Poder> CriarOvercommit(Campo& campo) { return std::make_unique<Overcommit>(campo); }
}
