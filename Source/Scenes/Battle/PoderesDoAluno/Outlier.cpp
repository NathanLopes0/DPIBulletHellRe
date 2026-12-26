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
#include "../../../Components/ColliderComponents/CentroDe.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF425.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Outlier;

    /// O sino da gaussiana em cima do aluno: a meia largura, a altura e a grossura (px), o lugar do 3 sigma ao lado
    /// dele, e de quantos sigmas em diante e cauda - la esta o aluno.
    constexpr float kMeiaLargura = 40.0f;
    constexpr float kAltura = 24.0f;
    constexpr float kGrossura = 2.5f;
    constexpr float kRotulo = 28.0f;
    constexpr float kCauda = 1.8f;
    /// O traco curvo de quem desviou fica tanto (s), em pontos deste raio (px).
    constexpr float kVidaDoTraco = 0.4f;
    constexpr float kPonto = 3.5f;

    class Outlier final : public Poder {
    public:
        explicit Outlier(Campo& campo)
            : mSigma(campo.Texto(18, 40)),
              mLugar(campo.Reservar(Campo::Lado::EmCima, 2.0f * kMeiaLargura + kRotulo, kAltura + 6.0f, Campo::Vez::SoAoAgir)) {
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
            if (!kRitmo.Agindo(t)) {
                if (mDesviando) campo.Avisar(Campo::Feito::DesviosAcabaram, campo.Centro());
                mDesviando = false;
                return;
            }
            mDesviando = true;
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
                if ((depois - antes).LengthSq() <= 1.0f) continue;
                mTracos.push_back({onde, 0.0f});
                campo.Avisar(Campo::Feito::Desviou, onde, p);
                // Util uma vez por vez, e nao por tiro.
                if (mUtilNaVez != mVezes) Agiu();
                mUtilNaVez = mVezes;
            }
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            for (const Marca& m : mTracos) {
                Disco(l, m.onde, kPonto, ComAlfa(campo.Cor(), 0.8f * (1.0f - m.idade / kVidaDoTraco)));
            }
            const std::optional<Vector2> lugar = campo.Onde(mLugar);
            const bool agindo = kRitmo.Agindo(Agora()) && lugar;
            mSigma->SetIsVisible(agindo);
            if (!agindo) return;
            // O sino da gaussiana, com a cauda acesa: o 3 sigma.
            const Vector2 base = *lugar + Vector2(-0.5f * kRotulo, -3.0f);
            Vector2 anterior;
            constexpr int kPedacos = 20;
            for (int k = 0; k <= kPedacos; ++k) {
                const float u = -3.0f + 6.0f * static_cast<float>(k) / static_cast<float>(kPedacos);
                const Vector2 p = base + Vector2(u / 3.0f * kMeiaLargura, -kAltura * std::exp(-0.5f * u * u));
                if (k > 0) {
                    const SDL_Color dentro = campo.Cor(u > kCauda ? 170 : 50);
                    l.Triangulo(anterior, p, Vector2(p.x, base.y), dentro);
                    l.Triangulo(anterior, Vector2(p.x, base.y), Vector2(anterior.x, base.y), dentro);
                    Grossa(l, anterior, p, kGrossura, campo.Cor(220));
                }
                anterior = p;
            }
            l.Acrescentar(base + Vector2(-kMeiaLargura, 0.0f), base + Vector2(kMeiaLargura, 0.0f), campo.Cor(150));
            mSigma->GetOwner()->SetPosition(base + Vector2(kMeiaLargura + 0.5f * kRotulo, -10.0f));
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
        Campo::Reserva mLugar;
        std::vector<Marca> mTracos;
        int mVezes = 0;
        int mUtilNaVez = 0;
        bool mDesviando = false;
    };
}

    std::unique_ptr<Poder> CriarOutlier(Campo& campo) { return std::make_unique<Outlier>(campo); }
}
