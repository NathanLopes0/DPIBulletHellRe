//
// A paginacao (INF 451, o Goulart) como agravante: o campo vira quatro paginas (colunas), e a que sai da
// memoria nao pode ser acessada - e uma zona (Paginacao::PaginasFora). Ela volta do disco devagar: a coluna
// reabre com tiros lentos caindo do alto dela.
//

#include "AgravanteEmCampo.h"

#include <string>

#include "../Battle.h"
#include "../PoderesDoAluno/Campo.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/DrawComponents/DrawAnimatedComponent.h"

namespace Agravantes {
namespace {

    namespace P = Paginacao;

    /// Os tiros nascem tanto (px) abaixo do alto.
    constexpr float kDoAlto = 12.0f;

    class PaginacaoEmCampo final : public Agravante {
    public:
        explicit PaginacaoEmCampo(const int nivel) : mNivel(Nivel(nivel)) {}

        void Atualizar(PoderesDoAluno::Campo& /*campo*/, const float /*deltaTime*/) override {}
        void Desenhar(PoderesDoAluno::Campo& /*campo*/) override {}

        void AoValer(PoderesDoAluno::Campo& campo, const Zona& z) override {
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const Caixa& pagina = z.caixas.front();
            const float largura = (pagina.x1 - pagina.x0) * f.w;
            const int numero = static_cast<int>(pagina.x0 * static_cast<float>(P::kPaginas) + 0.5f);
            const int n = P::Tiros(mNivel);
            for (int k = 0; k < n; ++k) {
                const float x = f.x + pagina.x0 * f.w + largura * (static_cast<float>(k) + 0.5f) / static_cast<float>(n);
                // Um pouco desencontrados na altura, para nao virem como uma parede.
                const float y = f.y + kDoAlto - 10.0f * static_cast<float>(k % 2);
                BossProjectile* tiro = Lancar(campo.batalha, Vector2(x, y), Vector2(0.0f, P::Rapidez(mNivel)),
                                              mContagem, Id::Paginacao);
                auto* anim = tiro ? tiro->GetComponent<DrawAnimatedComponent>() : nullptr;
                if (anim) anim->SetAnimation("Pg" + std::to_string(numero));
            }
        }

    private:
        int mNivel;
        int mContagem = 0;
    };
}

    std::unique_ptr<Agravante> CriarPaginacao(const int nivel) { return std::make_unique<PaginacaoEmCampo>(nivel); }
}
