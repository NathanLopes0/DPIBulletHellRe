//
// O 301 (INF 321, o Lucas) valendo na luta: a cada 10 s, os tiros do professor a menos de 180 px do
// aluno recebem um 301 Moved Permanently - dao meia-volta e sobem, e seguem reto por la.
//

#include "Campo.h"

#include <algorithm>
#include <vector>

#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF321.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Redirecionado;

    /// O tamanho da seta curva de cada tiro redirecionado, a grossura e a ponta (px).
    constexpr float kSeta = 24.0f;
    constexpr float kGrossura = 3.0f;
    constexpr float kPonta = 12.0f;

    class Redirecionado final : public Poder {
    public:
        explicit Redirecionado(Campo& campo) : mCarimbo(campo) {}

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            const int vezes = kRitmo.Vezes(Agora());
            if (vezes <= mVezes) return;
            mVezes = vezes;
            Redirecionar(campo);
        }

        void Desenhar(Campo& campo) override {
            const float t = Agora();
            if (!kRitmo.Agindo(t) || mVezes == 0) return;
            DrawLinhasComponent& l = campo.Linhas();
            const float u = std::clamp((t - kRitmo.Comeco(mVezes - 1)) / kRitmo.duracao, 0.0f, 1.0f);
            const float alfa = 1.0f - u * u;
            const SDL_Color cor = ComAlfa(Campo::Cor(), alfa);
            // O alcance, e em cada tiro a seta curva: de onde ia para onde vai.
            const Vector2 c = campo.Centro();
            Clarao(l, c, kAlcance, u, Campo::Cor(150));
            constexpr int kLados = 32;
            for (int k = 0; k < kLados; k += 2) {
                const float a0 = Math::TwoPi * static_cast<float>(k) / kLados;
                const float a1 = Math::TwoPi * static_cast<float>(k + 1) / kLados;
                l.Acrescentar(c + Vector2(Math::Cos(a0), Math::Sin(a0)) * kAlcance,
                              c + Vector2(Math::Cos(a1), Math::Sin(a1)) * kAlcance, ComAlfa(Campo::Cor(90), alfa));
            }
            for (const Desvio& d : mDesvios) {
                // A curva: um quarto de volta do rumo antigo ao novo, e a ponta no novo.
                const Vector2 meio = d.onde + (d.antes + d.depois) * (0.5f * kSeta);
                Grossa(l, d.onde + d.antes * kSeta, meio, kGrossura, cor);
                Grossa(l, meio, d.onde + d.depois * kSeta, kGrossura, cor);
                PontaDeSeta(l, d.onde + d.depois * (kSeta + kPonta), d.depois, kPonta, cor);
            }
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return kRitmo.EmT(Agora());
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &kRitmo; }

    private:
        /// Os tiros soltos no alcance: sem a Motion (o 301 e permanente, eles seguem reto) e na volta.
        void Redirecionar(Campo& campo) {
            const Vector2 c = campo.Centro();
            mDesvios.clear();
            for (BossProjectile* p : campo.TirosSoltos()) {
                const auto* colisor = p->GetComponent<CircleColliderComponent>();
                const Vector2 onde = colisor ? colisor->GetCenter() : p->GetPosition();
                if ((onde - c).LengthSq() > kAlcance * kAlcance) continue;
                auto* corpo = p->GetComponent<RigidBodyComponent>();
                if (!corpo) continue;
                const Vector2 antes = corpo->GetVelocity();
                const Vector2 depois = Volta(antes);
                p->DescartarMotion();
                corpo->SetVelocity(depois);
                Desvio d{onde, Vector2(0.0f, 1.0f), depois};
                if (antes.LengthSq() > 1.0f) d.antes = antes * (1.0f / antes.Length());
                d.depois = d.depois * (1.0f / d.depois.Length());
                mDesvios.push_back(d);
            }
            mCarimbo.Bater("301", c + Vector2(0.0f, -60.0f), Campo::Cor());
        }

        Carimbo mCarimbo;
        int mVezes = 0;
        /// Os tiros redirecionados na vez: onde estavam, o rumo de antes e o de depois.
        struct Desvio {
            Vector2 onde;
            Vector2 antes;
            Vector2 depois;
        };
        std::vector<Desvio> mDesvios;
    };
}

    std::unique_ptr<Poder> CriarRedirecionado(Campo& campo) { return std::make_unique<Redirecionado>(campo); }
}
