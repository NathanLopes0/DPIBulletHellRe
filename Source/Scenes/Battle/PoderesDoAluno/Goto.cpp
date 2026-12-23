//
// O goto (INF 110, o Andre) valendo na luta: a cada 8 s ele fica armado, e o aluno no embalo salta para o
// rotulo a frente - ate 110 px no rumo em que anda, para o lugar mais longe sem tiro nem professor
// perto. Parado, ou sem lugar, espera armado. No modo de plataforma e na camera do Lucas Ferreira nao ha
// salto.
//

#include "Campo.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <vector>

#include "../Battle.h"
#include "../ProjectileManager.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Impulso.h"
#include "../../../Curso/Aprendizados/Poderes/INF110.h"
#include "../../../Curso/Aprendizados/Poderes/INF331.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Goto;

    /// Os rotulos L1:, L2: e a seta ficam no campo por tanto (s) depois do salto.
    constexpr float kVidaDoSalto = 0.9f;
    /// A seta tracejada: o traco, a grossura, quanto anda (px, px/s) e a ponta.
    constexpr float kTraco = 9.0f;
    constexpr float kGrossura = 3.0f;
    constexpr float kAnda = 120.0f;
    constexpr float kPonta = 14.0f;
    /// O clarao da saida e o da chegada (px), na primeira metade do desenho.
    constexpr float kSaida = 40.0f;
    constexpr float kChegada = 58.0f;

    class Goto final : public Poder {
    public:
        explicit Goto(Campo& campo)
            : mCarimbo(campo), mL1(campo.Texto(20, 50)), mL2(campo.Texto(20, 50)), mArmado(campo.Texto(24, 24)) {
            mL1->SetText("L1:");
            mL2->SetText("L2:");
            mArmado->SetText(":");
            for (DrawTextComponent* t : {mL1, mL2, mArmado}) t->SetColor(ParaVector3(campo.Cor()));
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            if (mSalto) {
                mSalto->idade += deltaTime;
                if (mSalto->idade > kVidaDoSalto) mSalto.reset();
            }
            const float t = Agora();
            // No modo de plataforma, ou preso na camera do Lucas Ferreira, nao ha para onde saltar; e o
            // snapshot voltando (que corre depois) desfaria o salto.
            if (!Armado(t, mUltimo) || campo.aluno.Chao() || campo.aluno.NaCamera() || campo.restaurando) return;
            const auto* corpo = campo.aluno.GetComponent<RigidBodyComponent>();
            const int direcao = corpo && campo.aluno.Embalado() ? Aprendizados::Kleene::Direcao(corpo->GetVelocity()) : 0;
            if (direcao == 0) return;
            // Os limites do aluno (Player::PrenderNoCampo), para o centro do colisor.
            const Vector2 c = campo.Centro();
            const Vector2 deslocado = c - campo.aluno.GetPosition();
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const auto* desenho = campo.aluno.GetComponent<DrawAnimatedComponent>();
            const float largura = desenho ? static_cast<float>(desenho->GetSpriteWidth()) : 0.0f;
            const float altura = desenho ? static_cast<float>(desenho->GetSpriteHeight()) : 0.0f;
            const Vector2 minimo = Vector2(f.x + largura, f.y + altura) + deslocado;
            const Vector2 maximo = Vector2(f.x + f.w - largura, f.y + f.h - altura) + deslocado;
            const std::optional<Vector2> destino = Destino(c, Rumo(direcao), Perigos(campo), minimo, maximo);
            if (!destino || campo.EmZona(*destino)) return;
            // goto L2;
            campo.aluno.SetPosition(*destino - deslocado);
            mSalto = Salto{c, *destino, 0.0f};
            campo.DarImpeto(Aprendizados::Impulso::kDepoisDoSalto);
            mUltimo = t;
            Agiu();
            mCarimbo.Bater("goto L2;", *destino + Vector2(0.0f, -56.0f), campo.Cor());
            campo.Tocar("toque.wav", 35);
        }

        void Desenhar(Campo& campo) override {
            // Armado: o ':' do rotulo pisca ao lado do aluno.
            const bool armado = Armado(Agora(), mUltimo) && !campo.aluno.Chao() && !campo.aluno.NaCamera();
            mArmado->SetIsVisible(armado && std::fmod(Agora(), 0.5f) < 0.3f);
            if (armado) mArmado->GetOwner()->SetPosition(campo.Centro() + Vector2(26.0f, -18.0f));
            const bool salto = mSalto.has_value();
            mL1->SetIsVisible(salto);
            mL2->SetIsVisible(salto);
            if (!salto) return;
            const float alfa = 1.0f - mSalto->idade / kVidaDoSalto;
            mL1->GetOwner()->SetPosition(mSalto->de + Vector2(0.0f, -34.0f));
            mL2->GetOwner()->SetPosition(mSalto->ate + Vector2(0.0f, -34.0f));
            // A seta tracejada de L1 a L2.
            DrawLinhasComponent& l = campo.Linhas();
            Vector2 rumo = mSalto->ate - mSalto->de;
            const float comprimento = rumo.Length();
            if (comprimento < 1.0f) return;
            rumo.Normalize();
            const SDL_Color cor = ComAlfa(campo.Cor(), alfa);
            Tracejado(l, mSalto->de, mSalto->ate - rumo * kPonta, kTraco, mSalto->idade * kAnda, kGrossura, cor);
            PontaDeSeta(l, mSalto->ate, rumo, kPonta, cor);
            const float u = 2.0f * mSalto->idade / kVidaDoSalto;
            Clarao(l, mSalto->de, kSaida, u, campo.Cor());
            Clarao(l, mSalto->ate, kChegada, u, kBranco);
            // O contorno de onde estava.
            Contorno(l, mSalto->de, ComAlfa(campo.Cor(), 0.5f * alfa));
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return EmT(Agora(), mUltimo);
        }

    private:
        /// O que machuca o aluno onde ele chegar: os tiros do professor que o acertariam (os postos
        /// tambem; Colisoes::TiroDoChefeNoAluno) e os corpos do professor (o esbarrao).
        static std::vector<Perigo> Perigos(const Campo& campo) {
            std::vector<Perigo> perigos;
            if (ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis()) {
                for (const auto& p : gerente->GetBossProjectiles()) {
                    if (!p || p->GetState() != ActorState::Active) continue;
                    if (p->Enfeite() || p->Abrigo() || p->Falso()) continue;
                    if (p->Classe() >= 0 && p->Classe() == campo.aluno.Classe()) continue;
                    const auto* colisor = p->GetComponent<CircleColliderComponent>();
                    if (colisor) perigos.push_back(Perigo{colisor->GetCenter(), colisor->GetRadius()});
                }
            }
            for (const Boss* corpo : campo.batalha.Corpos()) {
                if (!corpo || corpo->GetState() != ActorState::Active) continue;
                const auto* colisor = corpo->GetComponent<CircleColliderComponent>();
                if (colisor) perigos.push_back(Perigo{colisor->GetCenter(), colisor->GetRadius()});
            }
            return perigos;
        }

        struct Salto {
            Vector2 de;
            Vector2 ate;
            float idade = 0.0f;
        };

        Carimbo mCarimbo;
        DrawTextComponent* mL1 = nullptr;
        DrawTextComponent* mL2 = nullptr;
        DrawTextComponent* mArmado = nullptr;
        std::optional<Salto> mSalto;
        /// Quando saltou pela ultima vez (relogio do poder); negativo nunca.
        float mUltimo = -1.0f;
    };
}

    std::unique_ptr<Poder> CriarGoto(Campo& campo) { return std::make_unique<Goto>(campo); }
}
