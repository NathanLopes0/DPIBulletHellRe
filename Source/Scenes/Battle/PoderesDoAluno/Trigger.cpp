//
// O trigger (INF 220, o Thiago) valendo na luta: AFTER INSERT OR DELETE ON bolso - cada estrela que entra no
// bolso, e cada uma gasta, dispara uma onda curta em volta do aluno, que apaga os tiros.
//

#include "Campo.h"

#include "../Battle.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF220.h"

namespace PoderesDoAluno {
namespace {

    /// A linha que o INSERT poe na tabela, em cima do aluno: quanto ela fica (s), quantas casas tem, o tamanho
    /// de cada uma e de onde ela vem, pela direita (px).
    constexpr float kLinha = 0.8f;
    constexpr int kCasas = 3;
    constexpr float kLargura = 24.0f;
    constexpr float kAltura = 14.0f;
    constexpr float kVemDe = 46.0f;

    class Trigger final : public Poder {
    public:
        explicit Trigger(Campo& campo) : mCarimbo(campo), mAndar(campo.andares.Reservar(kAltura + 6.0f, false)) {}

        void Atualizar(Campo& /*campo*/, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            if (mIdade >= 0.0f && (mIdade += deltaTime) >= kLinha) mIdade = -1.0f;
        }

        void AoPegarPontoExtra(Campo& campo, const bool coube) override {
            // A que nao coube nao foi inserida.
            if (!coube) return;
            mIdade = 0.0f;
            campo.batalha.SoltarOnda(campo.Centro(), Aprendizados::Trigger::kAlcance);
            mCarimbo.Bater("AFTER INSERT", campo.LugarDoCarimbo(), campo.Cor());
            Agiu();
        }

        void AoGastarPontoExtra(Campo& campo) override {
            campo.AlargarAOnda(Aprendizados::Trigger::kAlcance);
            mCarimbo.Bater("AFTER DELETE", campo.LugarDoCarimbo(), campo.Cor());
            Agiu();
        }

        void Desenhar(Campo& campo) override {
            if (mIdade < 0.0f) return;
            DrawLinhasComponent& l = campo.Linhas();
            // A linha entra pela direita e assenta; a primeira casa e a estrela.
            const float u = mIdade / kLinha;
            const float falta = u < 0.35f ? 1.0f - u / 0.35f : 0.0f;
            const float alfa = u < 0.7f ? 1.0f : (1.0f - u) / 0.3f;
            const Vector2 canto = campo.Centro() + Vector2(-0.5f * kLargura * kCasas + kVemDe * falta * falta,
                                                           -campo.andares.Pe(mAndar) - kAltura);
            for (int k = 0; k < kCasas; ++k) {
                const Vector2 de = canto + Vector2(kLargura * static_cast<float>(k), 0.0f);
                l.Preencher(de, de + Vector2(kLargura, kAltura), ComAlfa(campo.Cor(70), alfa));
                Retangulo(l, de, de + Vector2(kLargura, kAltura), ComAlfa(campo.Cor(220), alfa));
            }
            Estrela(l, canto + Vector2(0.5f * kLargura, 0.5f * kAltura), 6.0f, ComAlfa(kAmareloDaEstrela, alfa));
        }

        /// Acesa disparando; senao, quanto falta da proxima estrela.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& campo) const override {
            if (mIdade >= 0.0f) return {true, 1.0f - mIdade / kLinha};
            return {false, campo.DaProximaEstrela()};
        }

    private:
        Carimbo mCarimbo;
        int mAndar = 0;
        float mIdade = -1.0f;
    };
}

    std::unique_ptr<Poder> CriarTrigger(Campo& campo) { return std::make_unique<Trigger>(campo); }
}
