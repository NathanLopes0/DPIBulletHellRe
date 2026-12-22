//
// A paginacao (INF 451, o Goulart) como agravante: o campo vira quatro paginas (colunas), e de tempos em
// tempos uma sai da memoria, em rodizio - a coluna dela apaga e se enche de tiros lentos que caem do alto.
//

#include "AgravanteEmCampo.h"

#include <string>

#include "../Battle.h"
#include "../PoderesDoAluno/Campo.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"

namespace Agravantes {
namespace {

    namespace P = Paginacao;

    constexpr SDL_Color kFora{235, 110, 80, 255};
    /// Os tiros nascem tanto (px) abaixo do alto; a pagina que saiu fica marcada por tanto (s).
    constexpr float kDoAlto = 12.0f;
    constexpr float kMarca = 1.5f;

    class PaginacaoEmCampo final : public Agravante {
    public:
        explicit PaginacaoEmCampo(const int nivel) : mNivel(Nivel(nivel)) {}

        void Atualizar(PoderesDoAluno::Campo& campo, const float deltaTime) override {
            if (mMarcada >= 0.0f) mMarcada += deltaTime;
            const float t = campo.Relogio();
            if (t < P::Periodo(mNivel) * static_cast<float>(mVez + 1)) return;
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            mPagina = P::Fora(mVez++);
            mMarcada = 0.0f;
            const float largura = f.w / static_cast<float>(P::kPaginas);
            const float x0 = f.x + largura * static_cast<float>(mPagina);
            const int n = P::Tiros(mNivel);
            for (int k = 0; k < n; ++k) {
                const float x = x0 + largura * (static_cast<float>(k) + 0.5f) / static_cast<float>(n);
                // Um pouco desencontrados na altura, para nao virem como uma parede.
                const float y = f.y + kDoAlto - 10.0f * static_cast<float>(k % 2);
                BossProjectile* tiro = Lancar(campo.batalha, Vector2(x, y), Vector2(0.0f, P::Rapidez(mNivel)),
                                              mContagem, Id::Paginacao);
                auto* anim = tiro ? tiro->GetComponent<DrawAnimatedComponent>() : nullptr;
                if (anim) anim->SetAnimation("Pg" + std::to_string(mPagina));
            }
        }

        void Desenhar(PoderesDoAluno::Campo& campo) override {
            if (mMarcada < 0.0f || mMarcada > kMarca) return;
            // A pagina que saiu da memoria: a coluna contornada, com o "page fault" das bordas sumindo.
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const float largura = f.w / static_cast<float>(P::kPaginas);
            const Vector2 de(f.x + largura * static_cast<float>(mPagina), f.y);
            const float alfa = 1.0f - mMarcada / kMarca;
            campo.Linhas().Preencher(de, de + Vector2(largura, f.h), PoderesDoAluno::ComAlfa(kFora, 0.12f * alfa));
            PoderesDoAluno::Retangulo(campo.Linhas(), de, de + Vector2(largura, f.h), PoderesDoAluno::ComAlfa(kFora, alfa));
        }

    private:
        int mNivel;
        int mVez = 0;
        int mPagina = 0;
        int mContagem = 0;
        float mMarcada = -1.0f;
    };
}

    std::unique_ptr<Agravante> CriarPaginacao(const int nivel) { return std::make_unique<PaginacaoEmCampo>(nivel); }
}
