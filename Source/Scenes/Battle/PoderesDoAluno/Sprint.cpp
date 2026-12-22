//
// A sprint (INF 221, a Maria Lucia) valendo na luta: a cada 12 s, por 3 s, o aluno anda 1,3 vez mais
// rapido, e cada Duvida do gatilho sai com outra ao lado. O impulso nao soma com outro: com um valendo,
// a sprint espera, dentro da vez.
//

#include "Campo.h"

#include <algorithm>
#include <cstdint>
#include <vector>
#include <unordered_set>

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

    /// O quadro da sprint em cima do aluno: a largura e a meia altura da barra do burndown (px) e onde ela
    /// fica.
    constexpr float kBarra = 68.0f;
    constexpr float kMeiaBarra = 5.0f;
    constexpr float kAcima = 48.0f;

    class Sprint final : public Poder {
    public:
        explicit Sprint(Campo& campo) : mCarimbo(campo), mRotulo(campo.Texto(16, 80)) {
            mRotulo->SetText("sprint");
            mRotulo->SetColor(ParaVector3(Campo::Cor()));
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            const float t = Agora();
            const int vezes = S::kRitmo.Vezes(t);
            if (vezes > mVezes) {
                mVezes = vezes;
                mCorrendo = false;
            }
            const bool naVez = S::kRitmo.Agindo(t);
            if (mCorrendo && !naVez) {
                mCorrendo = false;
                mCarimbo.Bater("entregue", campo.Centro() + Vector2(0.0f, -kAcima - 18.0f), Campo::Cor());
            }
            // Na vez, a sprint comeca quando nenhum outro impulso vale.
            if (naVez && !mCorrendo && !mComecou && !campo.aluno.Impulsionado()) {
                const float falta = S::kRitmo.Comeco(mVezes - 1) + S::kRitmo.duracao - t;
                if (falta > 0.05f) {
                    campo.aluno.Impulsionar(falta, S::kFator);
                    mCorrendo = true;
                    mComecou = true;
                    campo.Tocar("toque.wav", 30);
                }
            }
            if (!naVez) mComecou = false;
            // Outro poder trocou o impulso: a sprint acabou.
            if (mCorrendo && campo.aluno.FatorDoImpulso() != S::kFator) mCorrendo = false;
            Dobrar(campo);
        }

        void Desenhar(Campo& campo) override {
            mRotulo->SetIsVisible(mCorrendo);
            if (!mCorrendo) return;
            const float t = Agora();
            const float desde = t - S::kRitmo.Comeco(mVezes - 1);
            const float resta = std::max(0.0f, 1.0f - desde / S::kRitmo.duracao);
            const Vector2 c = campo.Centro() + Vector2(0.0f, -kAcima);
            mRotulo->GetOwner()->SetPosition(c + Vector2(0.0f, -kMeiaBarra - 12.0f));
            // O burndown: a barra descendo ate o fim da sprint.
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 canto = c + Vector2(-kBarra / 2.0f, -kMeiaBarra);
            Retangulo(l, canto, c + Vector2(kBarra / 2.0f, kMeiaBarra), Campo::Cor(150));
            l.Preencher(canto, canto + Vector2(kBarra * resta, 2.0f * kMeiaBarra), Campo::Cor(210));
            // Quem corre brilha.
            l.Clarear(campo.Centro(), 44.0f, Campo::Cor(110));
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return S::kRitmo.EmT(Agora());
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &S::kRitmo; }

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
            if (!mCorrendo) return;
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
        std::unordered_set<std::uint64_t> mVistas;
        int mVezes = 0;
        bool mCorrendo = false;
        bool mComecou = false;
    };
}

    std::unique_ptr<Poder> CriarSprint(Campo& campo) { return std::make_unique<Sprint>(campo); }
}
