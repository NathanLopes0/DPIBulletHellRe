//
// A sprint (INF 221, a Maria Lucia) valendo na luta: os acertos no professor enchem o backlog; cheio, por
// 4 s, o aluno anda 1,3 vez mais rapido e cada Duvida do gatilho sai com outra ao lado. Os acertos dela
// queimam o burndown, e quem o zera no prazo enche o proximo backlog com a metade. O impulso nao soma com
// outro: com um valendo, a sprint espera.
//

#include "Campo.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <unordered_set>
#include <vector>

#include "../Battle.h"
#include "../ProjectileManager.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Player/PlayerProjectile.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF221.h"

namespace PoderesDoAluno {
namespace {

    namespace S = Aprendizados::Sprint;

    /// O quadro da sprint em cima do aluno: a largura (px), a meia altura da barra do prazo, a altura dos
    /// pontos do burndown e onde ele fica.
    constexpr float kBarra = 72.0f;
    constexpr float kMeiaBarra = 3.0f;
    constexpr float kPonto = 6.0f;
    constexpr float kAcima = 48.0f;

    class Sprint final : public Poder {
    public:
        explicit Sprint(Campo& campo) : mCarimbo(campo), mRotulo(campo.Texto(16, 80)) {
            mRotulo->SetText("sprint");
            mRotulo->SetColor(ParaVector3(campo.Cor()));
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            using Fato = S::Time::Fato;
            const Vector2 onde = campo.Centro() + Vector2(0.0f, -kAcima - 18.0f);
            switch (mTime.Andar(deltaTime, !campo.aluno.Impulsionado())) {
                case Fato::Comecou:
                    campo.aluno.Impulsionar(S::kPrazo, S::kFator);
                    campo.Tocar("toque.wav", 30);
                    Agiu();
                    break;
                case Fato::Entregou:
                    mCarimbo.Bater("entregue!", onde, kBranco);
                    campo.Tocar("powerup.wav", 30);
                    break;
                case Fato::Atrasou:
                    mCarimbo.Bater("fim do prazo", onde, campo.Cor());
                    break;
                case Fato::Nada:
                    break;
            }
            Dobrar(campo);
        }

        void AoAcertarOProfessor(Campo& /*campo*/) override { mTime.Acertou(Relogio().naEspera); }
        void AoSerAcertado(Campo& /*campo*/) override { mTime.Apanhou(); }

        void Desenhar(Campo& campo) override {
            const bool correndo = mTime.Correndo();
            mRotulo->SetIsVisible(correndo);
            if (!correndo) return;
            const Vector2 c = campo.Centro() + Vector2(0.0f, -kAcima);
            mRotulo->GetOwner()->SetPosition(c + Vector2(0.0f, -kMeiaBarra - kPonto - 15.0f));
            DrawLinhasComponent& l = campo.Linhas();
            // O burndown: um quadrinho por ponto que falta entregar. Embaixo, o prazo descendo.
            const float casa = kBarra / S::kPontos;
            for (float k = 0.0f; k < S::kPontos; k += 1.0f) {
                const Vector2 de = c + Vector2(-kBarra / 2.0f + casa * k, -kMeiaBarra - 3.0f - kPonto);
                l.Preencher(de, de + Vector2(casa - 1.5f, kPonto), campo.Cor(k < mTime.pontos ? 230 : 50));
            }
            const Vector2 canto = c + Vector2(-kBarra / 2.0f, -kMeiaBarra);
            Retangulo(l, canto, c + Vector2(kBarra / 2.0f, kMeiaBarra), campo.Cor(150));
            l.Preencher(canto, canto + Vector2(kBarra * mTime.resta / S::kPrazo, 2.0f * kMeiaBarra), campo.Cor(210));
            // Quem corre brilha.
            l.Clarear(campo.Centro(), 44.0f, campo.Cor(110));
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override { return mTime.NaGrade(); }

    private:
        /// Correndo, cada Duvida nova do gatilho ganha outra ao lado, no mesmo rumo.
        void Dobrar(Campo& campo) {
            ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
            if (!gerente) return;
            std::unordered_set<std::uint64_t> vivas;
            std::vector<PlayerProjectile*> novas;
            for (const auto& tiro : gerente->GetPlayerProjectiles()) {
                if (!tiro || tiro->GetState() != ActorState::Active || tiro->Dono() != &campo.aluno) continue;
                vivas.insert(tiro->Id());
                if (!mVistas.insert(tiro->Id()).second || tiro->Extra() || tiro->Murchando()) continue;
                novas.push_back(tiro.get());
            }
            for (auto it = mVistas.begin(); it != mVistas.end();) {
                it = vivas.count(*it) ? std::next(it) : mVistas.erase(it);
            }
            if (!mTime.Correndo()) return;
            for (PlayerProjectile* tiro : novas) {
                const auto* corpo = tiro->GetComponent<RigidBodyComponent>();
                Vector2 rumo = corpo ? corpo->GetVelocity() : Vector2(0.0f, -1.0f);
                if (rumo.LengthSq() < 1.0f) rumo = Vector2(0.0f, -1.0f);
                rumo.Normalize();
                const Vector2 lado(-rumo.y, rumo.x);
                if (PlayerProjectile* outra = campo.aluno.DispararExtra(tiro->GetPosition() + lado * S::kAoLado, rumo)) {
                    mVistas.insert(outra->Id());
                }
            }
        }

        Carimbo mCarimbo;
        DrawTextComponent* mRotulo = nullptr;
        S::Time mTime;
        std::unordered_set<std::uint64_t> mVistas;
    };
}

    std::unique_ptr<Poder> CriarSprint(Campo& campo) { return std::make_unique<Sprint>(campo); }
}
