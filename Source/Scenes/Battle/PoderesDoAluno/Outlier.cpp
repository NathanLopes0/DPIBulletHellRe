//
// O outlier (INF 425, o Daniel) valendo na luta: a cada 15 s, por 2,5 s, o aluno fica fora da curva - o
// tiro do professor que chega a 90 px dele desvia, virando para longe, sem perder a rapidez.
//

#include "Campo.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF425.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Outlier;

    /// O sino da gaussiana embaixo do aluno: a meia largura e a altura (px), e quanto abaixo do centro.
    constexpr float kMeiaLargura = 46.0f;
    constexpr float kAltura = 22.0f;
    constexpr float kAbaixo = 40.0f;
    /// O traco curvo de quem desviou fica tanto (s).
    constexpr float kVidaDoTraco = 0.4f;

    Vector2 CentroDe(const BossProjectile& p) {
        const auto* colisor = p.GetComponent<CircleColliderComponent>();
        return colisor ? colisor->GetCenter() : p.GetPosition();
    }

    class Outlier final : public Poder {
    public:
        explicit Outlier(Campo& campo) : mSigma(campo.Texto(13, 30)) {
            mSigma->SetText("3σ");
            mSigma->SetColor(ParaVector3(kBranco));
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            for (Marca& m : mTracos) m.idade += deltaTime;
            mTracos.erase(std::remove_if(mTracos.begin(), mTracos.end(),
                                         [](const Marca& m) { return m.idade > kVidaDoTraco; }),
                          mTracos.end());
            const float t = Agora();
            if (kRitmo.Vezes(t) > mVezes) {
                mVezes = kRitmo.Vezes(t);
                campo.Tocar("toque.wav", 30);
            }
            if (!kRitmo.Agindo(t)) return;
            const Vector2 aluno = campo.Centro();
            for (BossProjectile* p : campo.TirosSoltos()) {
                // Os da classe do aluno ja passam por ele.
                if (p->Classe() >= 0 && p->Classe() == campo.aluno.Classe()) continue;
                const Vector2 onde = CentroDe(*p);
                if ((onde - aluno).LengthSq() > kAlcance * kAlcance) continue;
                auto* corpo = p->GetComponent<RigidBodyComponent>();
                if (!corpo) continue;
                const Vector2 antes = corpo->GetVelocity();
                const Vector2 depois = Desviar(onde, antes, aluno, deltaTime);
                corpo->SetVelocity(depois);
                if ((depois - antes).LengthSq() > 1.0f) mTracos.push_back({onde, 0.0f});
            }
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            for (const Marca& m : mTracos) {
                Circulo(l, m.onde, 2.0f, ComAlfa(Campo::Cor(), 1.0f - m.idade / kVidaDoTraco), 5);
            }
            const bool agindo = kRitmo.Agindo(Agora());
            mSigma->SetIsVisible(agindo);
            if (!agindo) return;
            // O sino da gaussiana embaixo do aluno, e ele na cauda: o 3 sigma.
            const Vector2 c = campo.Centro();
            const Vector2 base = c + Vector2(-kMeiaLargura * 0.75f, kAbaixo);
            Vector2 anterior;
            constexpr int kPedacos = 20;
            for (int k = 0; k <= kPedacos; ++k) {
                const float u = -3.0f + 6.0f * static_cast<float>(k) / static_cast<float>(kPedacos);
                const Vector2 p = base + Vector2(u / 3.0f * kMeiaLargura, -kAltura * std::exp(-0.5f * u * u));
                if (k > 0) l.Acrescentar(anterior, p, Campo::Cor(200));
                anterior = p;
            }
            l.Acrescentar(base + Vector2(-kMeiaLargura, 0.0f), base + Vector2(kMeiaLargura, 0.0f), Campo::Cor(120));
            mSigma->GetOwner()->SetPosition(base + Vector2(kMeiaLargura + 12.0f, -8.0f));
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return kRitmo.EmT(Agora());
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &kRitmo; }

    private:
        struct Marca {
            Vector2 onde;
            float idade = 0.0f;
        };

        DrawTextComponent* mSigma = nullptr;
        std::vector<Marca> mTracos;
        int mVezes = 0;
    };
}

    std::unique_ptr<Poder> CriarOutlier(Campo& campo) { return std::make_unique<Outlier>(campo); }
}
