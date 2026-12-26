//
// O aprendizado por reforco (INF 420, o Julio) valendo na luta: gastar o Ponto Extra e a acao, e os tiros em
// campo naquela hora sao a recompensa - cada dois contam como um acerto na conta da proxima estrela.
//

#include "Campo.h"

#include <algorithm>
#include <string>

#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF420.h"

namespace PoderesDoAluno {
namespace {

    namespace R = Aprendizados::Reforco;

    /// O medidor da recompensa, a direita do aluno: a meia largura e a altura dele cheio (px).
    constexpr float kMeiaLargura = 5.0f;
    constexpr float kAltura = 48.0f;
    /// O laco em volta do aluno (px).
    constexpr float kLaco = 32.0f;

    class Reforco final : public Poder {
    public:
        explicit Reforco(Campo& campo)
            : mCarimbo(campo),
              mLugar(campo.Reservar(Campo::Lado::ADireita, 2.0f * kMeiaLargura + 5.0f, kAltura, Campo::Vez::SoAoAgir)) {
            campo.EmVolta(kLaco + 6.0f);
        }

        void Atualizar(Campo& /*campo*/, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            if (mIdade >= 0.0f && (mIdade += deltaTime) >= R::kMostra) mIdade = -1.0f;
        }

        void AoGastarPontoExtra(Campo& campo) override {
            // O campo ainda esta cheio: a onda sai depois de todos os poderes (Campo::AlargarAOnda).
            mRecompensa = R::Recompensa(static_cast<int>(campo.TirosSoltos().size()));
            campo.ContarAcertos(static_cast<float>(mRecompensa));
            campo.AlargarAOnda(Aprendizados::Reforco::Onda(mRecompensa));
            mIdade = 0.0f;
            mCarimbo.Bater("r = +" + std::to_string(mRecompensa), campo.LugarDoCarimbo(),
                           mRecompensa >= R::kTeto ? kBranco : campo.Cor());
            Agiu();
        }

        void Desenhar(Campo& campo) override {
            if (mIdade < 0.0f) return;
            DrawLinhasComponent& l = campo.Linhas();
            const float u = mIdade / R::kMostra;
            const float alfa = u < 0.7f ? 1.0f : (1.0f - u) / 0.3f;
            const std::optional<Vector2> lugar = campo.Onde(mLugar);
            const float cheio = static_cast<float>(mRecompensa) / static_cast<float>(R::kTeto) * std::min(1.0f, u / 0.3f);
            if (lugar) {
                const Vector2 pe = *lugar + Vector2(kMeiaLargura, 0.5f * kAltura);
                Retangulo(l, pe + Vector2(-kMeiaLargura, -kAltura), pe + Vector2(kMeiaLargura, 0.0f), ComAlfa(campo.Cor(180), alfa));
                l.Preencher(pe + Vector2(-kMeiaLargura, -kAltura * cheio), pe + Vector2(kMeiaLargura, 0.0f),
                            ComAlfa(kAmareloDaEstrela, 0.8f * alfa));
            }
            // O laco: a acao do aluno volta como recompensa.
            const float volta = Math::TwoPi * std::min(1.0f, u / 0.6f);
            Vector2 antes = campo.Centro() + Vector2(0.0f, -kLaco);
            for (int k = 1; k <= 24; ++k) {
                const float a = volta * static_cast<float>(k) / 24.0f;
                const Vector2 agora = campo.Centro() + Vector2(Math::Sin(a), -Math::Cos(a)) * kLaco;
                l.Acrescentar(antes, agora, ComAlfa(campo.Cor(210), alfa));
                if (k == 24) {
                    PontaDeSeta(l, agora + Vector2(Math::Cos(a), Math::Sin(a)) * 5.0f, Vector2(Math::Cos(a), Math::Sin(a)), 9.0f,
                                ComAlfa(campo.Cor(230), alfa));
                }
                antes = agora;
            }
        }

        /// Acesa recebendo; senao, cheia quando ha o que gastar.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& campo) const override {
            if (mIdade >= 0.0f) return {true, 1.0f - mIdade / R::kMostra};
            return campo.AteGastar();
        }

    private:
        Carimbo mCarimbo;
        Campo::Reserva mLugar;
        int mRecompensa = 0;
        float mIdade = -1.0f;
    };
}

    std::unique_ptr<Poder> CriarReforco(Campo& campo) { return std::make_unique<Reforco>(campo); }
}
