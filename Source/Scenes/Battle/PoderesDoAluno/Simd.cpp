//
// O SIMD (INF 250, o Ricardo) valendo na luta: com o foco segurado, uma instrucao vale para dois dados, e cada
// Duvida do botao sai em duas, lado a lado.
//

#include "FocoEmCampo.h"

#include <algorithm>
#include <vector>

#include "../../../Actors/Player/PlayerProjectile.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF250.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Simd;

    /// O traco que liga as pistas sobe com elas por tanto (s).
    constexpr float kVidaDoTraco = 0.12f;
    /// A instrucao so aparece de novo depois deste tempo (s).
    constexpr float kEntreCarimbos = 4.0f;

    class Simd final : public PoderDoFoco {
    public:
        explicit Simd(Campo& campo) : PoderDoFoco(campo) { campo.pistas = kPistas; }

        void Desenhar(Campo& campo) override {
            const float meia = 0.5f * kEntrePistas * static_cast<float>(kPistas - 1);
            for (const Traco& t : mTracos) {
                const Vector2 c = t.onde - Vector2(0.0f, PlayerProjectile::kVelocidade * t.idade);
                Grossa(campo.Linhas(), c - Vector2(meia, 0.0f), c + Vector2(meia, 0.0f), 3.0f,
                       ComAlfa(campo.Cor(220), 1.0f - t.idade / kVidaDoTraco));
            }
        }

        /// Sempre pronto; no foco, aceso.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override { return {Segurando(), 1.0f}; }

    private:
        void Andar(Campo& campo, const float deltaTime) override {
            mDesdeOCarimbo += deltaTime;
            for (Traco& t : mTracos) t.idade += deltaTime;
            mTracos.erase(std::remove_if(mTracos.begin(), mTracos.end(), [](const Traco& t) { return t.idade >= kVidaDoTraco; }),
                          mTracos.end());
            const std::vector<PlayerProjectile*> novas = mDuvidas.Novas(campo);
            if (!Segurando()) return;
            for (PlayerProjectile* duvida : novas) {
                const Vector2 onde = duvida->GetPosition();
                duvida->SetPosition(onde - Vector2(0.5f * kEntrePistas * static_cast<float>(kPistas - 1), 0.0f));
                for (int k = 1; k < kPistas; ++k) Repetir(campo, *duvida, Vector2(kEntrePistas * static_cast<float>(k), 0.0f));
                mTracos.push_back({onde, 0.0f});
                Agiu();
                if (mDesdeOCarimbo < kEntreCarimbos) continue;
                mDesdeOCarimbo = 0.0f;
                Carimbar(campo, "ADDPS");
            }
        }

        DuvidasDoBotao mDuvidas;
        struct Traco {
            Vector2 onde;
            float idade = 0.0f;
        };
        std::vector<Traco> mTracos;
        float mDesdeOCarimbo = kEntreCarimbos;
    };
}

    std::unique_ptr<Poder> CriarSimd(Campo& campo) { return std::make_unique<Simd>(campo); }
}
