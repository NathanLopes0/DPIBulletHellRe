//
// O bootstrap (INF 425, o Daniel) valendo na luta: a amostra e com reposicao - o primeiro Ponto Extra gasto
// na prova volta para o bolso, e depois um a cada quatro. E cada gasto sorteia metade dos tiros, que some.
//

#include "Campo.h"

#include <cstddef>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF425.h"

namespace PoderesDoAluno {
namespace {

    namespace B = Aprendizados::Bootstrap;

    /// A volta da estrela ao bolso: quanto leva (s), e o raio do arco (px).
    constexpr float kVolta = 0.7f;
    constexpr float kRaio = 52.0f;
    /// A urna, em cima do aluno: uma bolinha por gasto ate o proximo que volta, a altura do andar delas e o
    /// espaco entre uma e outra (px).
    constexpr float kAltura = 14.0f;
    constexpr float kEntre = 13.0f;

    class Bootstrap final : public Poder {
    public:
        explicit Bootstrap(Campo& campo)
            : mCarimbo(campo),
              mLugar(campo.Reservar(Campo::Lado::EmCima, kEntre * static_cast<float>(B::kACada), kAltura, Campo::Vez::Sempre)) {}

        void Atualizar(Campo& /*campo*/, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            if (mIdade >= 0.0f && (mIdade += deltaTime) >= kVolta) mIdade = -1.0f;
        }

        void AoGastarPontoExtra(Campo& campo) override {
            // A amostra some.
            const std::vector<BossProjectile*> tiros = campo.TirosSoltos();
            for (std::size_t i = 0; i < tiros.size(); ++i) {
                if (!B::NaAmostra(i)) continue;
                campo.batalha.Faiscar(tiros[i]->GetPosition(), Hud::Faisca::Dissolvido);
                tiros[i]->Kill();
            }
            if (!B::Volta(mGastos++) || !campo.aluno.GanharPontoExtra()) {
                mCarimbo.Bater("amostra", campo.LugarDoCarimbo(), campo.Cor());
                if (!tiros.empty()) Agiu();
                return;
            }
            mIdade = 0.0f;
            mCarimbo.Bater("com reposição", campo.LugarDoCarimbo(), kBranco);
            campo.Tocar("ponto_extra.wav", 60);
            Agiu();
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 c = campo.Centro();
            const std::optional<Vector2> lugar = campo.Onde(mLugar);
            // As bolinhas da urna: acesa, a que ja saiu; o proximo que volta tem a estrela.
            for (int k = 0; lugar && k < B::kACada; ++k) {
                const Vector2 onde = *lugar + Vector2(kEntre * (static_cast<float>(k) - 0.5f * static_cast<float>(B::kACada - 1)),
                                                      -0.5f * kAltura);
                const bool volta = B::Volta(mGastos - mGastos % B::kACada + k);
                const bool saiu = k < mGastos % B::kACada;
                if (volta && !saiu) Estrela(l, onde, 6.0f, campo.Cor(230));
                else Disco(l, onde, 3.0f, campo.Cor(saiu ? 70 : 170));
            }
            if (mIdade < 0.0f) return;
            // A estrela sai por cima e volta ao bolso, num arco.
            const float u = mIdade / kVolta;
            const float alfa = u < 0.8f ? 1.0f : (1.0f - u) / 0.2f;
            Vector2 antes = c + Vector2(0.0f, -kRaio);
            const float volta = 1.5f * Math::Pi * u;
            for (int k = 1; k <= 20; ++k) {
                const float a = volta * static_cast<float>(k) / 20.0f;
                const Vector2 agora = c + Vector2(Math::Sin(a), -Math::Cos(a)) * (kRaio * (1.0f - 0.5f * a / (1.5f * Math::Pi)));
                l.Acrescentar(antes, agora, ComAlfa(campo.Cor(160), alfa));
                antes = agora;
            }
            Estrela(l, antes, 9.0f, ComAlfa(kAmareloDaEstrela, alfa));
        }

        /// Cheia, o proximo gasto volta; senao, quantos ja foram desde o ultimo que voltou.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            if (mIdade >= 0.0f) return {true, 1.0f - mIdade / kVolta};
            if (B::Volta(mGastos)) return {false, 1.0f};
            return {false, static_cast<float>(mGastos % B::kACada) / static_cast<float>(B::kACada)};
        }

    private:
        Carimbo mCarimbo;
        Campo::Reserva mLugar;
        int mGastos = 0;
        float mIdade = -1.0f;
    };
}

    std::unique_ptr<Poder> CriarBootstrap(Campo& campo) { return std::make_unique<Bootstrap>(campo); }
}
