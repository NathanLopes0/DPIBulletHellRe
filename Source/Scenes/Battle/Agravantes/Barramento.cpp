//
// O barramento (INF 250, o Ricardo) como agravante: de tempos em tempos um byte entra pelo alto, um tiro em
// cada linha que esta em 1, e os bits descem aos passos, na subida do clock.
//

#include "AgravanteEmCampo.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "../Battle.h"
#include "../PoderesDoAluno/Campo.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/RigidBodyComponent.h"

namespace Agravantes {
namespace {

    namespace B = Barramento;

    /// O verde dos bits dele.
    constexpr SDL_Color kDados{110, 230, 140, 255};
    /// Os bits nascem tanto (px) abaixo do alto, deste tamanho (o dele e 2,2).
    constexpr float kDoAlto = 16.0f;
    constexpr float kTamanho = 1.5f;
    constexpr const char* kAnimacaoDoUm = "Um";
    /// A linha com bit fica acesa: na subida, e na espera.
    constexpr float kNaSubida = 0.4f;
    constexpr float kNaEspera = 0.14f;
    /// Quanto (px/s) a velocidade de um bit pode fugir da do clock antes de ele sair do barramento.
    constexpr float kFolga = 5.0f;

    class BarramentoEmCampo final : public Agravante {
    public:
        explicit BarramentoEmCampo(const int nivel) : mNivel(Nivel(nivel)) {}

        void Atualizar(PoderesDoAluno::Campo& campo, const float /*deltaTime*/) override {
            const float agora = campo.Relogio();
            mSubindo = B::Subindo(mNivel, agora);
            const Vector2 passo(0.0f, B::kPasso / B::kSubida);

            mSeguidos.Conferir(campo.TirosSoltos());
            const auto largou = [&](const Bit& b) {
                if (!mSeguidos.Vivo(b.tiro)) return true;
                auto* corpo = b.tiro->GetComponent<RigidBodyComponent>();
                if (!corpo) return true;
                // O que um poder desviou (o 301, a particao) saiu do barramento: segue como o poder o deixou.
                const Vector2 v = corpo->GetVelocity();
                if (std::fabs(v.x) > kFolga || v.y < -kFolga || v.y > passo.y + kFolga) return true;
                corpo->SetVelocity(mSubindo ? passo : Vector2::Zero);
                return false;
            };
            mBits.erase(std::remove_if(mBits.begin(), mBits.end(), largou), mBits.end());

            if (agora < B::Periodo(mNivel) * static_cast<float>(mVez + 1)) return;
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            for (const int linha : B::Byte(mNivel, mVez++)) {
                BossProjectile* tiro = Lancar(campo.batalha, Vector2(X(f, linha), f.y + kDoAlto),
                                              mSubindo ? passo : Vector2::Zero, mContagem, Id::Barramento);
                if (!tiro) continue;
                tiro->SetScale(kTamanho);
                if (auto* anim = tiro->GetComponent<DrawAnimatedComponent>()) anim->SetAnimation(kAnimacaoDoUm);
                mSeguidos.Seguir(tiro);
                mBits.push_back({tiro, linha});
            }
        }

        void Desenhar(PoderesDoAluno::Campo& campo) override {
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const SDL_Color cor = PoderesDoAluno::ComAlfa(kDados, mSubindo ? kNaSubida : kNaEspera);
            for (int linha = 0; linha < B::kLinhas; ++linha) {
                const auto nela = [linha](const Bit& b) { return b.linha == linha; };
                if (std::none_of(mBits.begin(), mBits.end(), nela)) continue;
                campo.Linhas().Acrescentar(Vector2(X(f, linha), f.y), Vector2(X(f, linha), f.y + f.h), cor);
            }
        }

    private:
        struct Bit {
            BossProjectile* tiro;
            int linha;
        };

        /// O x da linha 'linha' no campo.
        static float X(const SDL_FRect& f, const int linha) {
            return f.x + f.w * (static_cast<float>(linha) + 0.5f) / static_cast<float>(B::kLinhas);
        }

        int mNivel;
        int mVez = 0;
        int mContagem = 0;
        bool mSubindo = false;
        Seguidos mSeguidos;
        std::vector<Bit> mBits;
    };
}

    std::unique_ptr<Agravante> CriarBarramento(const int nivel) { return std::make_unique<BarramentoEmCampo>(nivel); }
}
