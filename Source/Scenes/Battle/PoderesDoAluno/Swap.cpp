//
// O swap (INF 451, o Goulart) valendo na luta: o tiro do professor que raspa o aluno (Raspao.h) vai para o
// swap - some, e 2 s depois volta do disco, no pe do campo, como Duvida, direto no professor. Cabem oito.
//

#include "Campo.h"

#include <algorithm>
#include <string>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Actor.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF451.h"
#include "../../../Regras/Acerto.h"
#include "../../../Regras/Raspao.h"

namespace PoderesDoAluno {
namespace {

    namespace S = Aprendizados::Swap;

    /// O disco no pe do campo: a meia largura e a altura (px), quanto acima da borda de baixo - em cima do
    /// trilho da moldura, que o taparia -, e quanto ao lado do aluno.
    constexpr float kDiscoX = 16.0f;
    constexpr float kDiscoY = 10.0f;
    constexpr float kDoPe = 46.0f;
    constexpr float kAoLado = 42.0f;
    /// O numero de quantos ha nele, tanto (px) a esquerda do meio do disco.
    constexpr float kNumero = kDiscoX + 12.0f;
    /// O risco do tiro encolhendo ate o disco leva tanto (s).
    constexpr float kRisco = 0.35f;

    Vector2 CentroDe(const Actor& quem) {
        const auto* colisor = quem.GetComponent<CircleColliderComponent>();
        return colisor ? colisor->GetCenter() : quem.GetPosition();
    }

    class Swap final : public Poder {
    public:
        explicit Swap(Campo& campo) : mContador(campo.Texto(12, 24)), mVistos(Raspao::kMemoria) {
            mContador->SetColor(ParaVector3(Campo::Cor()));
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mVistos.Avancar(deltaTime);
            for (Risco& r : mRiscos) r.idade += deltaTime;
            mRiscos.erase(std::remove_if(mRiscos.begin(), mRiscos.end(), [](const Risco& r) { return r.idade > kRisco; }),
                          mRiscos.end());
            if (mAcende > 0.0f) mAcende -= deltaTime;
            const float t = Agora();
            // Os que rasparam o aluno (no quadro de antes) vao para o swap, se cabem; os que nao cabem
            // ficam no campo e nao voltam a ser vistos.
            for (BossProjectile* p : campo.TirosSoltos()) {
                const float idade = p->TempoDeVida();
                if (!campo.aluno.JaRaspou(p, idade) || mVistos.Lembra(p, idade)) continue;
                mVistos.Lembrar(p, idade);
                if (!mDisco.Guardar(t)) continue;
                mRiscos.push_back({CentroDe(*p), 0.0f});
                p->Kill();
            }
            Devolver(campo, mDisco.Voltam(t));
        }

        void Desenhar(Campo& campo) override {
            const Vector2 disco = Disco(campo);
            DrawLinhasComponent& l = campo.Linhas();
            // O risco de cada um encolhendo ate o disco.
            for (const Risco& r : mRiscos) {
                const float u = r.idade / kRisco;
                const Vector2 ponta = r.de + (disco - r.de) * u;
                l.Acrescentar(ponta, ponta + (disco - ponta) * 0.2f, ComAlfa(Campo::Cor(), 1.0f - u));
            }
            const bool visivel = mDisco.Quantos() > 0 || mAcende > 0.0f || !mRiscos.empty();
            mContador->SetIsVisible(visivel);
            if (!visivel) return;
            // O disco: o cilindro de lado, aceso com gente dentro.
            const SDL_Color cor = Campo::Cor(mDisco.Quantos() > 0 || mAcende > 0.0f ? 230 : 110);
            Retangulo(l, disco - Vector2(kDiscoX, kDiscoY), disco + Vector2(kDiscoX, kDiscoY), cor);
            l.Acrescentar(disco + Vector2(-kDiscoX, -kDiscoY * 0.3f), disco + Vector2(kDiscoX, -kDiscoY * 0.3f), cor);
            if (mDisco.Quantos() != mEscrito) {
                mEscrito = mDisco.Quantos();
                mContador->SetText(std::to_string(mEscrito));
            }
            mContador->GetOwner()->SetPosition(disco + Vector2(-kNumero, 0.0f));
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

        /// O disco fica no pe do campo, a esquerda do aluno, com o numero ainda dentro do campo.
        static Vector2 Disco(const Campo& campo) {
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            return Vector2(std::max(campo.Centro().x - kAoLado, f.x + kNumero + 12.0f), f.y + f.h - kDoPe);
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

        DrawTextComponent* mContador = nullptr;
        S::Disco mDisco;
        Acerto::Memoria mVistos;
        std::vector<Risco> mRiscos;
        float mAcende = 0.0f;
        int mEscrito = -1;
    };
}

    std::unique_ptr<Poder> CriarSwap(Campo& campo) { return std::make_unique<Swap>(campo); }
}
