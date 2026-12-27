//
// O trigger (INF 220, o Thiago) valendo na luta: AFTER INSERT OR DELETE ON bolso - cada estrela que entra no
// bolso, e cada uma gasta, dispara uma onda em volta do aluno, que apaga os tiros. Quanto mais estrelas no bolso,
// mais longe ela vai.
//

#include "Campo.h"

#include <algorithm>

#include "../Battle.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF220.h"
#include "../../../Interface/EstrelasDoBolso.h"

namespace PoderesDoAluno {
namespace {

    /// A linha que o INSERT poe na tabela, em cima do aluno: quanto ela fica (s), quantas casas tem no
    /// minimo (uma por estrela no bolso), o tamanho de cada uma e de onde ela vem, pela direita (px).
    constexpr float kLinha = 0.8f;
    constexpr int kCasas = 3;
    constexpr float kLargura = 24.0f;
    constexpr float kAltura = 14.0f;
    constexpr float kVemDe = 46.0f;

    class Trigger final : public Poder {
    public:
        explicit Trigger(Campo& campo)
            : mCarimbo(campo),
              mLugar(campo.Reservar(Campo::Lado::EmCima, kLargura * static_cast<float>(EstrelasDoBolso::kMaximo), kAltura + 6.0f,
                                    Campo::Vez::SoAoAgir)) {}

        void Atualizar(Campo& /*campo*/, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            if (mIdade >= 0.0f && (mIdade += deltaTime) >= kLinha) mIdade = -1.0f;
        }

        void AoPegarPontoExtra(Campo& campo, const bool coube) override {
            // A que nao coube nao foi inserida.
            if (!coube) return;
            mIdade = 0.0f;
            mEstrelas = campo.aluno.PontosExtras();
            campo.batalha.SoltarOnda(campo.Centro(), Aprendizados::Trigger::Onda(mEstrelas));
            mCarimbo.Bater("AFTER INSERT", campo.LugarDoCarimbo(), campo.Cor());
            Agiu();
        }

        void AoGastarPontoExtra(Campo& campo) override {
            // O bolso ja tem uma a menos: a que sai tambem conta.
            campo.AlargarAOnda(Aprendizados::Trigger::Onda(campo.aluno.PontosExtras() + 1));
            mCarimbo.Bater("AFTER DELETE", campo.LugarDoCarimbo(), campo.Cor());
            Agiu();
        }

        void Desenhar(Campo& campo) override {
            const std::optional<Vector2> lugar = campo.Onde(mLugar);
            if (mIdade < 0.0f || !lugar) return;
            DrawLinhasComponent& l = campo.Linhas();
            // A linha entra pela direita e assenta; cada estrela do bolso ocupa uma casa.
            const float u = mIdade / kLinha;
            const float falta = u < 0.35f ? 1.0f - u / 0.35f : 0.0f;
            const float alfa = u < 0.7f ? 1.0f : (1.0f - u) / 0.3f;
            const int casas = std::max(kCasas, mEstrelas);
            const Vector2 canto = *lugar + Vector2(-0.5f * kLargura * static_cast<float>(casas) + kVemDe * falta * falta, -kAltura);
            for (int k = 0; k < casas; ++k) {
                const Vector2 de = canto + Vector2(kLargura * static_cast<float>(k), 0.0f);
                l.Preencher(de, de + Vector2(kLargura, kAltura), ComAlfa(campo.Cor(70), alfa));
                Retangulo(l, de, de + Vector2(kLargura, kAltura), ComAlfa(campo.Cor(220), alfa));
                if (k < mEstrelas) Estrela(l, de + Vector2(0.5f * kLargura, 0.5f * kAltura), 6.0f, ComAlfa(kAmareloDaEstrela, alfa));
            }
        }

        /// Acesa disparando; senao, quanto falta da proxima estrela.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& campo) const override {
            if (mIdade >= 0.0f) return {true, 1.0f - mIdade / kLinha};
            return {false, campo.DaProximaEstrela()};
        }

    private:
        Carimbo mCarimbo;
        Campo::Reserva mLugar;
        float mIdade = -1.0f;
        /// Quantas havia no bolso quando a ultima entrou.
        int mEstrelas = 0;
    };
}

    std::unique_ptr<Poder> CriarTrigger(Campo& campo) { return std::make_unique<Trigger>(campo); }
}
