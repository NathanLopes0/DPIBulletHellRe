//
// O swap (INF 451, o Goulart) valendo na luta: o tiro do professor que raspa o aluno (Raspao.h) e sai da
// faixa sem acertar vai para o swap - some, e 2 s depois volta do disco, no pe do campo, como Duvida, direto no professor. Cabem oito.
//

#include "Campo.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Actor.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CentroDe.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF451.h"
#include "../../../Regras/Acerto.h"
#include "../../../Regras/Raspao.h"

namespace PoderesDoAluno {
namespace {

    namespace S = Aprendizados::Swap;

    /// O disco no pe do campo: a meia largura e a meia altura (px), quanto acima da borda de baixo - em cima do
    /// trilho da moldura, que o taparia -, e quanto ao lado do aluno.
    constexpr float kDiscoX = 21.0f;
    constexpr float kDiscoY = 14.0f;
    constexpr float kDoPe = 46.0f;
    constexpr float kAoLado = 42.0f;
    /// O meio do disco nunca fica a menos disto (px) da borda esquerda do campo.
    constexpr float kDaBorda = 40.0f;
    /// O risco do tiro encolhendo ate o disco leva tanto (s).
    constexpr float kRisco = 0.35f;
    constexpr float kGrossura = 3.0f;
    /// O leque da conexao: o angulo entre as Duvidas (rad) e quanto a frente do aluno elas saem (px).
    constexpr float kDoLeque = 0.3f;
    constexpr float kAoLeque = 40.0f;

    class Swap final : public Poder {
    public:
        explicit Swap(Campo& campo)
            : mContador(campo.Texto(17, 30)),
              mLugar(campo.Reservar(Campo::Lado::AEsquerda, 2.0f * kDiscoX + 5.0f, 2.0f * kDiscoY, Campo::Vez::Colado)),
              mVistos(Raspao::kMemoria) {
            // O disco mora no pe do campo: com o aluno la em cima, ele fica, e so anda para os lados com ele.
            campo.DesenhaLonge();
            mContador->SetColor(ParaVector3(campo.Cor()));
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mVistos.Avancar(deltaTime);
            for (Risco& r : mRiscos) r.idade += deltaTime;
            mRiscos.erase(std::remove_if(mRiscos.begin(), mRiscos.end(), [](const Risco& r) { return r.idade > kRisco; }),
                          mRiscos.end());
            if (mAcende > 0.0f) mAcende -= deltaTime;
            const float t = Agora();
            // Os que rasparam o aluno e ja sairam da faixa vao para o swap, se cabem; os que nao cabem ficam
            // no campo e nao voltam a ser vistos.
            for (BossProjectile* p : campo.TirosSoltos()) {
                const float idade = p->TempoDeVida();
                if (!campo.aluno.JaRaspou(p, idade) || mVistos.Lembra(p, idade)) continue;
                const auto* colisor = p->GetComponent<CircleColliderComponent>();
                if (!S::Saiu((CentroDe(*p) - campo.Centro()).Length(), colisor ? colisor->GetRadius() : 0.0f,
                             campo.aluno.AlcanceDoRaspao())) continue;
                mVistos.Lembrar(p, idade);
                if (!mDisco.Guardar(t)) continue;
                mRiscos.push_back({CentroDe(*p), 0.0f});
                p->Kill();
            }
            Devolver(campo, mDisco.Voltam(t));
            if (campo.Atender(Campo::Pedido::Descarregar) > 0) Descarregar(campo);
        }

        void Desenhar(Campo& campo) override {
            // Desenhado por fora das estrelas do bolso, na coluna dele; as Duvidas saem de onde sempre sairam
            // (Disco).
            const std::optional<Vector2> lugar = campo.Onde(mLugar);
            const Vector2 disco = Disco(campo, lugar ? campo.Centro().x - lugar->x + kDiscoX : kAoLado);
            DrawLinhasComponent& l = campo.Linhas();
            // O risco de cada um encolhendo ate o disco.
            for (const Risco& r : mRiscos) {
                const float u = r.idade / kRisco;
                const Vector2 ponta = r.de + (disco - r.de) * u;
                Grossa(l, ponta, ponta + (disco - ponta) * 0.35f, kGrossura, ComAlfa(campo.Cor(), 1.0f - u * u));
            }
            const bool visivel = mDisco.Quantos() > 0 || mAcende > 0.0f || !mRiscos.empty();
            mContador->SetIsVisible(visivel);
            if (!visivel) return;
            // O disco: o cilindro de lado, aceso com gente dentro.
            const SDL_Color cor = campo.Cor(mDisco.Quantos() > 0 || mAcende > 0.0f ? 230 : 110);
            const Vector2 meio(kDiscoX, kDiscoY);
            if (!mRiscos.empty() || mAcende > 0.0f) l.Clarear(disco, 2.2f * kDiscoX, campo.Cor(150));
            l.Preencher(disco - meio, disco + meio, ComAlfa(cor, 0.2f));
            Retangulo(l, disco - meio, disco + meio, cor);
            // A tampa.
            l.Preencher(disco - meio, disco + Vector2(kDiscoX, -kDiscoY * 0.6f), ComAlfa(cor, 0.6f));
            if (mDisco.Quantos() != mEscrito) {
                mEscrito = mDisco.Quantos();
                mContador->SetText(std::to_string(mEscrito));
            }
            mContador->GetOwner()->SetPosition(disco + Vector2(0.0f, 4.0f));
        }

        /// Acesa com algo no swap; vazio, apagada.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            if (mDisco.Quantos() > 0) return {true, static_cast<float>(mDisco.Quantos()) / static_cast<float>(S::kCabem)};
            return {false, 0.0f};
        }

        /// Agir agora (a compilacao, S12): os que estao no swap voltam na hora.
        void AgirAgora(Campo& campo) override { Devolver(campo, mDisco.Esvaziar()); }

    private:
        struct Risco {
            Vector2 de;
            float idade = 0.0f;
        };

        /// O disco fica no pe do campo, a esquerda do aluno.
        static Vector2 Disco(const Campo& campo, const float aoLado = kAoLado) {
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            return Vector2(std::max(campo.Centro().x - aoLado, f.x + kDaBorda), f.y + f.h - kDoPe);
        }

        /// 'quantos' voltam do disco como Duvidas, direto no professor.
        void Devolver(Campo& campo, const int quantos) {
            if (quantos <= 0) return;
            const Vector2 de = Disco(campo);
            const Boss* professor = campo.ProfessorMaisPerto(de);
            for (int k = 0; k < quantos; ++k) {
                Vector2 rumo = professor ? CentroDe(*professor) - de : Vector2(0.0f, -1.0f);
                if (rumo.LengthSq() < 1.0f) rumo = Vector2(0.0f, -1.0f);
                rumo.Normalize();
                campo.aluno.DispararExtra(de + Vector2(6.0f * static_cast<float>(k % 3 - 1), 0.0f), rumo);
            }
            mAcende = 0.3f;
            Agiu();
        }

        /// A conexao pede: tudo o que esta no disco sai ja, de um leque aberto na frente do aluno, e fecha
        /// no professor. O pedido adianta a volta, e nao pode errar o que ela acertaria.
        void Descarregar(Campo& campo) {
            const int quantos = mDisco.Esvaziar();
            const Vector2 aluno = campo.Centro();
            const Boss* professor = campo.ProfessorMaisPerto(aluno);
            const Vector2 alvo = professor ? CentroDe(*professor) : aluno + Vector2(0.0f, -kAoLeque * 10.0f);
            for (int k = 0; k < quantos; ++k) {
                const float angulo = kDoLeque * (static_cast<float>(k) - static_cast<float>(quantos - 1) / 2.0f);
                const Vector2 de = aluno + Vector2(std::sin(angulo), -std::cos(angulo)) * kAoLeque;
                Vector2 rumo = alvo - de;
                if (rumo.LengthSq() < 1.0f) rumo = Vector2(0.0f, -1.0f);
                rumo.Normalize();
                campo.aluno.DispararExtra(de, rumo);
            }
            if (quantos > 0) mAcende = 0.3f;
        }

        DrawTextComponent* mContador = nullptr;
        Campo::Reserva mLugar;
        S::Disco mDisco;
        Acerto::Memoria mVistos;
        std::vector<Risco> mRiscos;
        float mAcende = 0.0f;
        int mEscrito = -1;
    };
}

    std::unique_ptr<Poder> CriarSwap(Campo& campo) { return std::make_unique<Swap>(campo); }
}
