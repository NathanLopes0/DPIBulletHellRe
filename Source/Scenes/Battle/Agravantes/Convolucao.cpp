//
// A convolucao (INF 429, o Michel) como agravante: um kernel de 3 x 3 tiros lentos, com um ou dois furos,
// varre o campo de lado a lado, uma faixa por vez, de cima para baixo (o "stride"), alternando o lado.
//

#include "AgravanteEmCampo.h"

#include <algorithm>
#include <vector>

#include "../Battle.h"
#include "../PoderesDoAluno/Campo.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"

namespace Agravantes {
namespace {

    namespace C = Convolucao;

    constexpr SDL_Color kKernel{120, 190, 255, 255};
    /// Os tiros nascem tanto (px) para dentro da borda; o contorno do kernel acompanha a varredura com
    /// esta opacidade.
    constexpr float kDaBorda = 8.0f;
    constexpr float kOpacidade = 0.35f;

    class ConvolucaoEmCampo final : public Agravante {
    public:
        explicit ConvolucaoEmCampo(const int nivel) : mNivel(Nivel(nivel)) {}

        void Atualizar(PoderesDoAluno::Campo& campo, const float deltaTime) override {
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            for (Varredura& v : mVarreduras) v.centro.x += v.velocidade * deltaTime;
            const auto saiu = [&f](const Varredura& v) {
                return v.centro.x < f.x - C::kEspaco * 2.0f || v.centro.x > f.x + f.w + C::kEspaco * 2.0f;
            };
            mVarreduras.erase(std::remove_if(mVarreduras.begin(), mVarreduras.end(), saiu), mVarreduras.end());

            if (campo.Relogio() < C::Periodo(mNivel) * static_cast<float>(mVez + 1)) return;
            const int vez = mVez++;
            const float altura = f.h / static_cast<float>(C::kFaixas);
            const bool daEsquerda = C::DaEsquerda(vez);
            const float meio = C::kEspaco * static_cast<float>(C::kLado - 1) / 2.0f;
            Varredura v;
            v.centro.x = daEsquerda ? f.x + kDaBorda + meio : f.x + f.w - kDaBorda - meio;
            v.centro.y = f.y + altura * (static_cast<float>(C::Faixa(vez)) + 0.5f);
            v.velocidade = daEsquerda ? C::Rapidez(mNivel) : -C::Rapidez(mNivel);
            for (const int celula : C::Celulas(mNivel, vez)) {
                const float dx = C::kEspaco * static_cast<float>(celula % C::kLado) - meio;
                const float dy = C::kEspaco * static_cast<float>(celula / C::kLado) - meio;
                Lancar(campo.batalha, v.centro + Vector2(dx, dy), Vector2(v.velocidade, 0.0f), mContagem,
                       Id::Convolucao);
            }
            mVarreduras.push_back(v);
        }

        void Desenhar(PoderesDoAluno::Campo& campo) override {
            // O kernel: a grade em volta dos tiros, andando com eles.
            const float meio = C::kEspaco * static_cast<float>(C::kLado) / 2.0f;
            const SDL_Color cor = PoderesDoAluno::ComAlfa(kKernel, kOpacidade);
            for (const Varredura& v : mVarreduras) {
                const Vector2 de = v.centro - Vector2(meio, meio);
                for (int k = 0; k <= C::kLado; ++k) {
                    const float d = C::kEspaco * static_cast<float>(k);
                    campo.Linhas().Acrescentar(de + Vector2(d, 0.0f), de + Vector2(d, 2.0f * meio), cor);
                    campo.Linhas().Acrescentar(de + Vector2(0.0f, d), de + Vector2(2.0f * meio, d), cor);
                }
            }
        }

    private:
        struct Varredura {
            Vector2 centro;
            float velocidade = 0.0f;
        };

        int mNivel;
        int mVez = 0;
        int mContagem = 0;
        std::vector<Varredura> mVarreduras;
    };
}

    std::unique_ptr<Agravante> CriarConvolucao(const int nivel) { return std::make_unique<ConvolucaoEmCampo>(nivel); }
}
