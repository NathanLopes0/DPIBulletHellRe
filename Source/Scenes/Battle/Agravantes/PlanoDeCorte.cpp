//
// O plano de corte (INF 281, o Mauro) como agravante: de tempos em tempos uma restricao a mais, uma reta
// inclinada de ladrilhos com um vao, desce de um canto do alto do campo.
//

#include "AgravanteEmCampo.h"

#include <vector>

#include "../Battle.h"
#include "../PoderesDoAluno/Campo.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"

namespace Agravantes {
namespace {

    namespace P = PlanoDeCorte;

    /// O vermelho das restricoes dele.
    constexpr SDL_Color kCorte{255, 128, 118, 255};
    /// Os ladrilhos nascem tanto (px) abaixo do alto.
    constexpr float kDoAlto = 16.0f;
    constexpr float kReta = 0.35f;

    class PlanoDeCorteEmCampo final : public Agravante {
    public:
        explicit PlanoDeCorteEmCampo(const int nivel) : mNivel(Nivel(nivel)) {}

        void Atualizar(PoderesDoAluno::Campo& campo, const float /*deltaTime*/) override {
            mSeguidos.Conferir(campo.TirosSoltos());
            const float agora = campo.Relogio();
            if (mCasa >= P::Casas(mNivel) && agora >= P::Periodo(mNivel) * static_cast<float>(mVez + 2)) {
                ++mVez;
                mCasa = 0;
                mReta.clear();
            }
            const float comeco = P::Periodo(mNivel) * static_cast<float>(mVez + 1);
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            while (mCasa < P::Casas(mNivel) && agora >= comeco + P::kDegrau * static_cast<float>(mCasa)) {
                const int casa = mCasa++;
                if (!P::Tem(mNivel, mVez, casa)) continue;
                const Vector2 onde(P::X(mVez, casa, f.x, f.x + f.w), f.y + kDoAlto);
                BossProjectile* tiro = Lancar(campo.batalha, onde, Vector2(0.0f, P::Rapidez(mNivel)), mContagem,
                                              Id::PlanoDeCorte);
                if (!tiro) continue;
                if (auto* anim = tiro->GetComponent<DrawAnimatedComponent>()) {
                    anim->SetAnimation(mVez % 2 == 0 ? "Menor" : "Maior");
                }
                mSeguidos.Seguir(tiro);
                mReta.push_back({tiro, casa});
            }
        }

        void Desenhar(PoderesDoAluno::Campo& campo) override {
            // A reta do corte, de vizinho em vizinho: o vao fica aberto.
            const SDL_Color cor = PoderesDoAluno::ComAlfa(kCorte, kReta);
            for (std::size_t k = 1; k < mReta.size(); ++k) {
                const Ladrilho& a = mReta[k - 1];
                const Ladrilho& b = mReta[k];
                if (b.casa != a.casa + 1 || !mSeguidos.Vivo(a.tiro) || !mSeguidos.Vivo(b.tiro)) continue;
                campo.Linhas().Acrescentar(a.tiro->GetPosition(), b.tiro->GetPosition(), cor);
            }
        }

    private:
        struct Ladrilho {
            BossProjectile* tiro;
            int casa;
        };

        int mNivel;
        int mVez = 0;
        int mCasa = 0;
        int mContagem = 0;
        Seguidos mSeguidos;
        std::vector<Ladrilho> mReta;
    };
}

    std::unique_ptr<Agravante> CriarPlanoDeCorte(const int nivel) { return std::make_unique<PlanoDeCorteEmCampo>(nivel); }
}
