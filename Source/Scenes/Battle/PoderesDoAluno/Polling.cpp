//
// O polling (INF 321) valendo na luta: com o foco segurado, o aluno pergunta ao servidor de dois em dois
// segundos, e cada resposta e uma onda que apaga os tiros em volta dele.
//

#include "FocoEmCampo.h"

#include <vector>

#include "../Battle.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF321.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Polling;

    /// As reticencias da espera, no andar dele em cima do aluno: quantas, a distancia de uma a outra, e o raio
    /// (px).
    constexpr int kPontos = 3;
    constexpr float kEntrePontos = 13.0f;
    constexpr float kPonto = 3.5f;

    class Polling final : public PoderDoFoco {
    public:
        explicit Polling(Campo& campo)
            : PoderDoFoco(campo),
              mLugar(campo.Reservar(Campo::Lado::EmCima, kEntrePontos * static_cast<float>(kPontos), 2.0f * kPonto + 5.0f, Campo::Vez::Sempre)) {}

        void Desenhar(Campo& campo) override {
            const std::optional<Vector2> lugar = campo.Onde(mLugar);
            if (!Segurando() || !lugar) return;
            // Quantas ja acenderam: o tempo que passou desde a ultima pergunta.
            const float acesas = mConta.Fracao() * static_cast<float>(kPontos + 1);
            const Vector2 c = *lugar - Vector2(0.0f, kPonto);
            for (int k = 0; k < kPontos; ++k) {
                const bool acesa = acesas >= static_cast<float>(k + 1);
                Disco(campo.Linhas(), c + Vector2(kEntrePontos * static_cast<float>(k - 1), 0.0f), kPonto, campo.Cor(acesa ? 230 : 70));
            }
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override { return {false, mConta.Fracao()}; }

    private:
        void NoFoco(Campo& campo, const float segundos) override {
            mConta.Andar(segundos);
            if (!mConta.Cheia()) return;
            mConta.Esvaziar();
            const int perto = static_cast<int>(campo.TirosEmVolta(kAlcance).size());
            campo.batalha.SoltarOnda(campo.Centro(), kAlcance, campo.Cor());
            Carimbar(campo, Resposta(perto));
            campo.Tocar("toque.wav", 40);
            perto > 0 ? Agiu() : AgiuEmVao();
        }

        Campo::Reserva mLugar;
        Aprendizados::Foco::Conta mConta{kEntre};
    };
}

    std::unique_ptr<Poder> CriarPolling(Campo& campo) { return std::make_unique<Polling>(campo); }
}
