//
// A analise amortizada (INF 332, o Arroyo) valendo na luta: parado, o aluno junta credito - uma moeda a
// cada 0,5 s, ate quatro -; andando, gasta: cada moeda paga 0,5 s de corrida 1,5 vez mais rapida.
//

#include "Campo.h"

#include <algorithm>
#include <string>
#include <vector>

#include "../../../Actors/Player/Player.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Impulso.h"
#include "../../../Curso/Aprendizados/Poderes/INF331.h"
#include "../../../Curso/Aprendizados/Poderes/INF332.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Amortizada;

    /// A corrida e renovada a cada quadro por este tempo (s): parar a acaba logo.
    constexpr float kRenovar = 0.05f;
    /// Parado so conta depois deste tempo sem andar (s): o mesmo do fecho de Kleene, para um passo
    /// curto - o do piloto da simulacao vai e para a cada quadro - nao virar credito.
    constexpr float kParadoDeVerdade = Aprendizados::Kleene::kTolerancia;
    /// A moeda gasta sobe e some neste tempo (s), e sobe tanto (px).
    constexpr float kVidaDaGasta = 0.5f;
    constexpr float kSobe = 34.0f;
    /// A pilha de moedas a esquerda do aluno (a direita fica a estrela dele): onde fica, a meia largura e
    /// a meia altura de cada uma e o passo entre elas (px).
    const Vector2 kPilha(-36.0f, 16.0f);
    constexpr float kMoedaX = 11.0f;
    constexpr float kMoedaY = 4.0f;
    constexpr float kPassoDaPilha = 7.0f;

    /// Uma moeda vista de lado: a elipse, cheia de leve.
    void Moeda(DrawLinhasComponent& l, const Vector2 c, const SDL_Color cor) {
        constexpr int kLados = 12;
        const SDL_Color dentro = ComAlfa(cor, 0.45f);
        Vector2 antes = c + Vector2(kMoedaX, 0.0f);
        for (int k = 1; k <= kLados; ++k) {
            const float a = Math::TwoPi * static_cast<float>(k) / static_cast<float>(kLados);
            const Vector2 agora = c + Vector2(Math::Cos(a) * kMoedaX, Math::Sin(a) * kMoedaY);
            l.Triangulo(c, antes, agora, dentro);
            l.Acrescentar(antes, agora, cor);
            antes = agora;
        }
    }

    class Amortizada final : public Poder {
    public:
        explicit Amortizada(Campo& campo) : mPotencial(campo.Texto(15, 60)) {
            mPotencial->SetColor(ParaVector3(campo.Cor()));
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            for (float& g : mGastas) g += deltaTime;
            mGastas.erase(std::remove_if(mGastas.begin(), mGastas.end(), [](const float g) { return g > kVidaDaGasta; }),
                          mGastas.end());
            // A conta anda no relogio do poder: com o cache (S12), junta e gasta mais depressa.
            const float t = Agora();
            const float dt = std::max(0.0f, t - mAntes);
            mAntes = t;
            const auto* corpo = campo.aluno.GetComponent<RigidBodyComponent>();
            const bool mexendo = corpo && Aprendizados::Kleene::Direcao(corpo->GetVelocity()) != 0;
            mParado = mexendo ? 0.0f : mParado + dt;
            mAndando = mParado < kParadoDeVerdade;
            const int antes = mConta.moedas;
            mConta = Passar(mConta, mAndando, dt);
            if (mConta.moedas < antes) {
                mGastas.push_back(0.0f);
                Agiu();
                campo.Avisar(Campo::Feito::PagouMoeda, campo.Centro());
            }
            // A corrida nao soma com outro impulso (Player::Impulsionar): com o de outro valendo - o do
            // indice tem o mesmo fator, por isso o dono -, a moeda se gasta sem correr.
            Player& aluno = campo.aluno;
            const bool corre = mAndando && Corre(mConta);
            const bool podia = Aprendizados::Impulso::PodeRenovar(aluno.Impulsionado(), aluno.FatorDoImpulso(), kFator, mDono);
            mDono = corre && podia;
            if (mDono) campo.Impulsionar(kRenovar, kFator);
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 base = campo.Centro() + kPilha;
            for (int k = 0; k < mConta.moedas; ++k) {
                Moeda(l, base + Vector2(0.0f, -kPassoDaPilha * static_cast<float>(k)), campo.Cor(230));
            }
            // A proxima, juntando, aparece aos poucos.
            if (mConta.moedas < kMoedas && !mAndando && mConta.juntando > 0.0f) {
                const float alfa = std::min(1.0f, mConta.juntando / kJuntar);
                Moeda(l, base + Vector2(0.0f, -kPassoDaPilha * static_cast<float>(mConta.moedas)),
                      campo.Cor(static_cast<Uint8>(120.0f * alfa)));
            }
            // A gasta sobe do topo da pilha e some.
            const Vector2 topo = base + Vector2(0.0f, -kPassoDaPilha * static_cast<float>(mConta.moedas));
            for (const float g : mGastas) {
                const float u = g / kVidaDaGasta;
                const Vector2 onde = topo + Vector2(0.0f, -kSobe * u);
                l.Clarear(onde, 2.2f * kMoedaX, ComAlfa(campo.Cor(), 0.6f * (1.0f - u)));
                Moeda(l, onde, ComAlfa(kBranco, 1.0f - u));
            }
            const bool mostra = mConta.moedas > 0 || !mGastas.empty();
            mPotencial->SetIsVisible(mostra);
            if (!mostra) return;
            const std::string texto = "Φ = " + std::to_string(mConta.moedas);
            if (texto != mTexto) {
                mTexto = texto;
                mPotencial->SetText(texto);
            }
            mPotencial->SetColor(ParaVector3(mDono ? kBranco : campo.Cor()));
            mPotencial->GetOwner()->SetPosition(base + Vector2(-44.0f, -10.0f));
        }

        /// As moedas juntas; acesa enquanto corre.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return {mDono, static_cast<float>(mConta.moedas) / static_cast<float>(kMoedas)};
        }

    private:
        DrawTextComponent* mPotencial = nullptr;
        std::string mTexto;
        Conta mConta;
        float mAntes = 0.0f;
        /// Ha quanto tempo (s) o aluno nao anda, e se conta como andando.
        float mParado = 0.0f;
        bool mAndando = false;
        /// A corrida valendo e a desta conta.
        bool mDono = false;
        /// A idade (s) de cada moeda gasta, subindo.
        std::vector<float> mGastas;
    };
}

    std::unique_ptr<Poder> CriarAmortizada(Campo& campo) { return std::make_unique<Amortizada>(campo); }
}
