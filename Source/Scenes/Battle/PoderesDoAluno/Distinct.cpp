//
// O DISTINCT (INF 220, o Thiago) valendo na luta: de cada grupo de tiros colados do professor, fica um.
//

#include "Campo.h"

#include <algorithm>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF220.h"
#include "../../../Interface/Hud.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Distinct;

    /// O X de quem saiu, o anel de quem ficou e o clarao de cada um que some (px).
    constexpr float kXis = 9.0f;
    constexpr float kAnel = 15.0f;
    constexpr float kClarao = 26.0f;

    class Distinct final : public Poder {
    public:
        explicit Distinct(Campo& campo) : mCarimbo(campo) {}

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            for (Desfeito& d : mDesfeitos) d.idade += deltaTime;
            mDesfeitos.erase(std::remove_if(mDesfeitos.begin(), mDesfeitos.end(),
                                            [](const Desfeito& d) { return d.idade > kRitmo.duracao; }),
                             mDesfeitos.end());
            const int vezes = kRitmo.Vezes(Agora());
            if (vezes <= mVezes) return;
            mVezes = vezes;
            // SELECT DISTINCT: os repetidos - a menos de kPerto de um que fica - somem.
            const std::vector<BossProjectile*> soltos = campo.TirosSoltos();
            std::vector<Vector2> onde;
            onde.reserve(soltos.size());
            for (const BossProjectile* p : soltos) {
                const auto* colisor = p->GetComponent<CircleColliderComponent>();
                onde.push_back(colisor ? colisor->GetCenter() : p->GetPosition());
            }
            for (const Par& par : Repetidos(onde)) {
                soltos[par.sai]->Kill();
                campo.batalha.Faiscar(onde[par.sai], Hud::Faisca::Dissolvido);
                mDesfeitos.push_back({onde[par.fica], onde[par.sai], 0.0f});
            }
            mCarimbo.Bater("DISTINCT", campo.Centro() + Vector2(0.0f, -50.0f), Campo::Cor());
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            // O par desfeito: a linha do que fica, no anel, ao que saiu, no X.
            for (const Desfeito& d : mDesfeitos) {
                const float u = d.idade / kRitmo.duracao;
                const SDL_Color cor = ComAlfa(Campo::Cor(), 1.0f - u * u);
                Grossa(l, d.fica, d.sai, 2.5f, cor);
                Circulo(l, d.fica, kAnel, cor, 14);
                Clarao(l, d.sai, kClarao, u, cor);
                Xis(l, d.sai, kXis, ComAlfa(kBranco, 1.0f - u * u));
            }
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return kRitmo.EmT(Agora());
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &kRitmo; }

    private:
        Carimbo mCarimbo;
        int mVezes = 0;
        struct Desfeito {
            Vector2 fica;
            Vector2 sai;
            float idade = 0.0f;
        };
        std::vector<Desfeito> mDesfeitos;
    };
}

    std::unique_ptr<Poder> CriarDistinct(Campo& campo) { return std::make_unique<Distinct>(campo); }
}
