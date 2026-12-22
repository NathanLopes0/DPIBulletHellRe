//
// O deadlock (INF 310, o Vitor) como agravante: de tempos em tempos, duas cortinas de tiros lentos saem das
// paredes e fecham para o meio, cada uma com os seus corredores; os corredores das duas nao batem, e quem
// passa por um tem de achar o da outra.
//

#include "AgravanteEmCampo.h"

#include <vector>

#include "../Battle.h"
#include "../PoderesDoAluno/Campo.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"

namespace Agravantes {
namespace {

    namespace D = Deadlock;

    constexpr SDL_Color kCorDoAviso{235, 110, 80, 255};
    /// A cortina vai de ponta a ponta do campo, com os corredores, e nasce tanto (px) dentro da parede.
    constexpr float kDaParede = 12.0f;
    /// O aviso (as duas faixas nas paredes) aparece tanto (s) antes de cada vez.
    constexpr float kAviso = 0.8f;

    class DeadlockEmCampo final : public Agravante {
    public:
        explicit DeadlockEmCampo(const int nivel) : mNivel(Nivel(nivel)) {}

        void Atualizar(PoderesDoAluno::Campo& campo, const float /*deltaTime*/) override {
            const float t = campo.Relogio();
            mFalta = D::Periodo(mNivel) * static_cast<float>(mVez + 1) - t;
            if (mFalta > 0.0f) return;
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const float altura = f.h / static_cast<float>(D::kVagas);
            for (const int parede : {-1, 1}) {
                const float x = parede < 0 ? f.x + kDaParede : f.x + f.w - kDaParede;
                const Vector2 velocidade(static_cast<float>(-parede) * D::Rapidez(mNivel), 0.0f);
                for (const int v : D::Vagas(mNivel, parede, mVez)) {
                    const float y = f.y + altura * (static_cast<float>(v) + 0.5f);
                    Lancar(campo.batalha, Vector2(x, y), velocidade, mContagem, Id::Deadlock);
                }
            }
            ++mVez;
        }

        void Desenhar(PoderesDoAluno::Campo& campo) override {
            if (mFalta > kAviso || mFalta < 0.0f) return;
            // O aviso: as duas paredes acendem antes das cortinas.
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const SDL_Color cor = PoderesDoAluno::ComAlfa(kCorDoAviso, 1.0f - mFalta / kAviso);
            campo.Linhas().Acrescentar(Vector2(f.x + 3.0f, f.y), Vector2(f.x + 3.0f, f.y + f.h), cor);
            campo.Linhas().Acrescentar(Vector2(f.x + f.w - 3.0f, f.y), Vector2(f.x + f.w - 3.0f, f.y + f.h), cor);
        }

    private:
        int mNivel;
        int mVez = 0;
        int mContagem = 0;
        float mFalta = 1e9f;
    };
}

    std::unique_ptr<Agravante> CriarDeadlock(const int nivel) { return std::make_unique<DeadlockEmCampo>(nivel); }
}
