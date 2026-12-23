//
// O overflow (o combo de Ponto Extra, S12) valendo na luta: o professor solta o triplo de estrelas - cada
// acerto conta por tres -, e a que nao cabe no bolso transborda numa onda curta.
//

#include "Campo.h"

#include <algorithm>

#include "../Battle.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/CombosEmCampo.h"

namespace PoderesDoAluno {
namespace {

    namespace O = Aprendizados::Overflow;

    /// O registrador embaixo do professor: quantos bits, o lado de cada um, o vao entre eles e quanto ficam do
    /// centro dele (px). Conta ate estourar: cheio de uns, mais um acerto da zero - e cai a estrela.
    constexpr int kBits = 8;
    constexpr float kLado = 9.0f;
    constexpr float kVao = 3.0f;
    constexpr float kAbaixo = 66.0f;
    /// O clarao de quando estoura (s).
    constexpr float kEstouro = 0.5f;

    class Overflow final : public Poder {
    public:
        explicit Overflow(Campo& campo) : mCarimbo(campo) {}

        [[nodiscard]] float AMaisPorAcerto(const Campo& /*campo*/) const override { return O::kVezes - 1.0f; }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            mClarao = std::max(0.0f, mClarao - deltaTime);
            const float agora = campo.DaProximaEstrela();
            // A conta voltou ao comeco: fechou uma estrela.
            if (agora < mAntes) mClarao = kEstouro;
            mAntes = agora;
        }

        void AoGastarPontoExtra(Campo& campo) override {
            // A limpeza da tela toda e o que a classe completa conquista.
            campo.LimparATela();
            mClarao = kEstouro;
            Agiu();
        }

        void AoPegarPontoExtra(Campo& campo, const bool coube) override {
            if (coube) return;
            campo.batalha.SoltarOnda(campo.Centro(), O::kAlcance);
            mCarimbo.Bater("overflow!", campo.LugarDoCarimbo(), kBranco);
            Agiu();
        }

        void Desenhar(Campo& campo) override {
            const Boss* professor = campo.ProfessorMaisPerto(campo.Centro());
            if (!professor) return;
            DrawLinhasComponent& l = campo.Linhas();
            const int valor = std::clamp(static_cast<int>(mAntes * 256.0f), 0, 255);
            const float inteiro = static_cast<float>(kBits) * kLado + static_cast<float>(kBits - 1) * kVao;
            const Vector2 canto = professor->GetPosition() + Vector2(-0.5f * inteiro, kAbaixo);
            const float estouro = mClarao / kEstouro;
            for (int k = 0; k < kBits; ++k) {
                const bool um = (valor >> (kBits - 1 - k)) & 1;
                const Vector2 de = canto + Vector2(static_cast<float>(k) * (kLado + kVao), 0.0f);
                const Vector2 ate = de + Vector2(kLado, kLado);
                if (um) l.Preencher(de, ate, campo.Cor(170));
                Retangulo(l, de, ate, campo.Cor(um ? 230 : 110));
                if (estouro > 0.0f) l.Preencher(de, ate, ComAlfa(kAmareloDaEstrela, estouro));
            }
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& campo) const override {
            return {mClarao > 0.0f, mClarao > 0.0f ? 1.0f : campo.DaProximaEstrela()};
        }

    private:
        Carimbo mCarimbo;
        float mAntes = 0.0f;
        float mClarao = 0.0f;
    };
}

    std::unique_ptr<Poder> CriarOverflow(Campo& campo) { return std::make_unique<Overflow>(campo); }
}
