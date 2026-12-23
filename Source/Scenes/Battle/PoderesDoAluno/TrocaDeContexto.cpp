//
// A troca de contexto (INF 451, o Goulart) valendo na luta: armada a cada 9 s, quando um tiro do professor
// chega a 50 px do aluno, o escalonador troca de contexto - o aluno sai da CPU por 0,3 s, sem levar tiro, e
// volta 90 px para o lado com menos tiros, se la estiver livre (Balanceamento::Livre); sem lado livre,
// espera. A espera corre no relogio do poder (o cache, S12, a encurta).
//

#include "Campo.h"

#include <algorithm>
#include <optional>
#include <vector>

#include "../Battle.h"
#include "../ProjectileManager.h"
#include "../../../Actors/Actor.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF310.h"
#include "../../../Curso/Aprendizados/Poderes/INF451.h"

namespace PoderesDoAluno {
namespace {

    namespace C = Aprendizados::TrocaDeContexto;
    using Aprendizados::Balanceamento::Perigo;

    /// O contorno que fica e o traco ate o lugar novo duram tanto (s).
    constexpr float kVidaDoDesenho = 0.7f;
    /// O traco ate o lugar novo, a ponta dele e os claroes da saida e da chegada (px).
    constexpr float kTraco = 10.0f;
    constexpr float kGrossura = 3.0f;
    constexpr float kPonta = 14.0f;
    constexpr float kSaida = 40.0f;
    constexpr float kChegada = 58.0f;
    /// O lugar novo nao fica a menos de tanto (px) da borda do campo.
    constexpr float kDaBorda = 20.0f;

    class TrocaDeContexto final : public Poder {
    public:
        explicit TrocaDeContexto(Campo& campo) : mSave(campo), mRestore(campo) {}

        void Atualizar(Campo& campo, const float deltaTime) override {
            mSave.Andar(deltaTime);
            mRestore.Andar(deltaTime);
            if (mTroca) {
                mTroca->idade += deltaTime;
                if (mTroca->idade > kVidaDoDesenho) mTroca.reset();
            }
            const float t = Agora();
            if (!C::Armado(t, mUltima) || campo.restaurando) return;
            const Vector2 c = campo.Centro();
            std::vector<Vector2> tiros;
            bool perto = false;
            for (const BossProjectile* p : campo.Perigos()) {
                if (p->Classe() >= 0 && p->Classe() == campo.aluno.Classe()) continue;
                const auto* colisor = p->GetComponent<CircleColliderComponent>();
                const Vector2 onde = colisor ? colisor->GetCenter() : p->GetPosition();
                tiros.push_back(onde);
                if ((onde - c).LengthSq() <= C::kGatilho * C::kGatilho) perto = true;
            }
            if (!perto) return;
            const int lado = C::Lado(c, tiros);
            const std::vector<Perigo> perigos = Perigos(campo);
            for (const int l : {lado, -lado}) {
                const std::optional<Vector2> para = Destino(campo, c, l);
                if (!para || !Aprendizados::Balanceamento::Livre(*para, perigos) || campo.EmZona(*para)) continue;
                campo.aluno.SetPosition(campo.aluno.GetPosition() + (*para - c));
                campo.aluno.Proteger(C::kFora);
                mTroca = Troca{c, *para, 0.0f};
                mUltima = t;
                Agiu();
                mSave.Bater("ctx save", c + Vector2(0.0f, -40.0f), campo.Cor(160));
                mRestore.Bater("ctx restore", *para + Vector2(0.0f, -40.0f), campo.Cor());
                campo.Tocar("toque.wav", 35);
                return;
            }
        }

        void Desenhar(Campo& campo) override {
            if (!mTroca) return;
            DrawLinhasComponent& l = campo.Linhas();
            const float u = mTroca->idade / kVidaDoDesenho;
            const float alfa = 1.0f - u * u;
            // O contorno do aluno onde ele estava (o contexto salvo), e o traco ate o lugar novo.
            Contorno(l, mTroca->de, ComAlfa(campo.Cor(), alfa));
            Vector2 rumo = mTroca->para - mTroca->de;
            if (rumo.LengthSq() >= 1.0f) {
                rumo.Normalize();
                const SDL_Color cor = ComAlfa(campo.Cor(), 0.8f * alfa);
                Tracejado(l, mTroca->de, mTroca->para - rumo * kPonta, kTraco, 120.0f * mTroca->idade, kGrossura, cor);
                PontaDeSeta(l, mTroca->para, rumo, kPonta, cor);
            }
            Clarao(l, mTroca->de, kSaida, 1.5f * u, campo.Cor());
            Clarao(l, mTroca->para, kChegada, 1.5f * u, kBranco);
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return C::EmT(Agora(), mUltima);
        }

    private:
        struct Troca {
            Vector2 de;
            Vector2 para;
            float idade = 0.0f;
        };

        /// O lugar kSalto ao 'lado' de 'c', dentro do campo; fora dele, nada.
        static std::optional<Vector2> Destino(const Campo& campo, const Vector2 c, const int lado) {
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const Vector2 para = c + Vector2(C::kSalto * static_cast<float>(lado), 0.0f);
            if (para.x < f.x + kDaBorda || para.x > f.x + f.w - kDaBorda) return std::nullopt;
            return para;
        }

        static std::vector<Perigo> Perigos(const Campo& campo) {
            std::vector<Perigo> perigos;
            const auto perigo = [](const Actor& quem) {
                const auto* colisor = quem.GetComponent<CircleColliderComponent>();
                return colisor ? Perigo{colisor->GetCenter(), colisor->GetRadius()} : Perigo{quem.GetPosition(), 0.0f};
            };
            for (const BossProjectile* p : campo.Perigos()) {
                if (p->Classe() >= 0 && p->Classe() == campo.aluno.Classe()) continue;
                perigos.push_back(perigo(*p));
            }
            for (const Boss* corpo : campo.batalha.Corpos()) {
                if (corpo && corpo->GetState() == ActorState::Active) perigos.push_back(perigo(*corpo));
            }
            return perigos;
        }

        Carimbo mSave;
        Carimbo mRestore;
        std::optional<Troca> mTroca;
        /// A ultima troca (relogio do poder); negativo, nenhuma.
        float mUltima = -1.0f;
    };
}

    std::unique_ptr<Poder> CriarTrocaDeContexto(Campo& campo) { return std::make_unique<TrocaDeContexto>(campo); }
}
