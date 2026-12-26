//
// O modo kernel (o combo de Foco, S12) valendo na luta: o foco quase nao pesa no passo do aluno, e o que os
// poderes da classe contam com ele segurado anda mais depressa.
//

#include "Campo.h"

#include <algorithm>
#include <vector>

#include "../../../Actors/Player/Player.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Foco.h"
#include "../../../Curso/Aprendizados/Poderes/CombosEmCampo.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::ModoKernel;

    /// O carimbo so aparece de novo depois deste tempo (s).
    constexpr float kEntreCarimbos = 3.0f;
    /// Os aneis de protecao, do 3 (o usuario) ao 0 (o kernel): o raio do 0, e o vao entre eles (px).
    constexpr int kAneis = 4;
    constexpr float kDoZero = 22.0f;
    constexpr float kEntreAneis = 7.0f;

    class ModoKernel final : public Poder {
    public:
        explicit ModoKernel(const Campo& campo) : mCarimbo(campo) {}

        void Reger(Campo& campo, const std::vector<Poder*>& classe) override {
            for (Poder* p : classe) p->AcelerarNoFoco(kRapidez);
            campo.aluno.DefinirFatorDoFoco(kAnda);
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            mDesdeOCarimbo += deltaTime;
            const bool segura = campo.aluno.Focado();
            if (segura && !mSegurava && mDesdeOCarimbo >= kEntreCarimbos) {
                mDesdeOCarimbo = 0.0f;
                mCarimbo.Bater("ring 0", campo.LugarDoCarimbo(), campo.Cor());
                Agiu();
            }
            mSegurava = segura;
            mDentro.Andar(segura, deltaTime);
        }

        /// Os aneis acendem de fora para dentro, ate o 0.
        void Desenhar(Campo& campo) override {
            const float u = mDentro.Quanto();
            if (u <= 0.0f) return;
            for (int k = 0; k < kAneis; ++k) {
                const float acende = u * static_cast<float>(kAneis) - static_cast<float>(kAneis - 1 - k);
                if (acende <= 0.0f) continue;
                const SDL_Color cor = k == 0 ? ComAlfa(kBranco, 0.75f) : campo.Cor(static_cast<Uint8>(110 - 22 * k));
                Circulo(campo.Linhas(), campo.Centro(), kDoZero + kEntreAneis * static_cast<float>(k), ComAlfa(cor, std::min(1.0f, acende)), 24);
            }
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& campo) const override { return {campo.aluno.Focado(), 1.0f}; }

    private:
        Carimbo mCarimbo;
        Aprendizados::Foco::Abertura mDentro{0.25f};
        bool mSegurava = false;
        float mDesdeOCarimbo = kEntreCarimbos;
    };
}

    std::unique_ptr<Poder> CriarModoKernel(Campo& campo) { return std::make_unique<ModoKernel>(campo); }
}
