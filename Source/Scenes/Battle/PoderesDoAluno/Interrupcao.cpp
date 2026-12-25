//
// A interrupcao (o combo de campo, S12) valendo na luta: a cada 10 s chega um IRQ - o professor para
// por 1,5 s (Boss::Congelar), e os poderes de campo agem juntos (Poder::AgirAgora). A vez de cada um
// deles fica 50% mais longa (Aprendizados::RelogioDoPoder::naVez).
//

#include "Campo.h"

#include <vector>

#include "../Battle.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/CombosEmCampo.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Interrupcao;

    /// Os colchetes em volta do professor parado: a folga e a aba (px).
    constexpr float kFolga = 12.0f;
    constexpr float kAba = 10.0f;

    class Interrupcao final : public Poder {
    public:
        explicit Interrupcao(Campo& campo) : mCarimbo(campo) {}

        void Reger(Campo& /*campo*/, const std::vector<Poder*>& classe) override {
            mClasse = classe;
            for (Poder* p : mClasse) p->Relogio().naVez = kNaVez;
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            const int vezes = kRitmo.Vezes(Agora());
            if (vezes <= mVezes) return;
            mVezes = vezes;
            // O IRQ: o professor para, e a rotina de cada poder de campo roda junto.
            for (Boss* corpo : campo.batalha.Corpos()) {
                if (corpo && corpo->GetState() == ActorState::Active) corpo->Congelar(kRitmo.duracao);
            }
            for (Poder* p : mClasse) p->AgirAgora(campo);
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            mCarimbo.Bater("IRQ", Vector2(f.x + f.w / 2.0f, f.y + 64.0f), kBranco);
            campo.Tocar("toque.wav", 60);
        }

        void Desenhar(Campo& campo) override {
            if (!kRitmo.Agindo(Agora())) return;
            // Cada corpo do professor parado entre colchetes: a rotina de interrupcao rodando.
            DrawLinhasComponent& l = campo.Linhas();
            const SDL_Color cor = ComAlfa(kBranco, 0.85f);
            for (Boss* corpo : campo.batalha.Corpos()) {
                if (!corpo || corpo->GetState() != ActorState::Active) continue;
                const auto* colisor = corpo->GetComponent<CircleColliderComponent>();
                const Vector2 c = colisor ? colisor->GetCenter() : corpo->GetPosition();
                const float r = (colisor ? colisor->GetRadius() : 40.0f) + kFolga;
                for (const float lado : {-1.0f, 1.0f}) {
                    const float x = c.x + lado * r;
                    l.Acrescentar(Vector2(x, c.y - r), Vector2(x, c.y + r), cor);
                    l.Acrescentar(Vector2(x, c.y - r), Vector2(x - lado * kAba, c.y - r), cor);
                    l.Acrescentar(Vector2(x, c.y + r), Vector2(x - lado * kAba, c.y + r), cor);
                }
            }
        }

        /// Enchendo ate o proximo IRQ; aceso enquanto o professor esta parado.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return kRitmo.EmT(Agora());
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &kRitmo; }

    private:
        Carimbo mCarimbo;
        std::vector<Poder*> mClasse;
        int mVezes = 0;
    };
}

    std::unique_ptr<Poder> CriarInterrupcao(Campo& campo) { return std::make_unique<Interrupcao>(campo); }
}
