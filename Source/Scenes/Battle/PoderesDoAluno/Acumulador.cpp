//
// O acumulador (INF 110, o Andre) valendo na luta: cada Ponto Extra gasto na prova vale mais nota que o
// anterior - soma = soma + 2 -, ate o dobro.
//

#include "Campo.h"

#include <algorithm>
#include <string>
#include <vector>

#include "../Battle.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF110.h"
#include "../../../Regras/PontoExtra.h"

namespace PoderesDoAluno {
namespace {

    namespace A = Aprendizados::Acumulador;

    /// As parcelas, em cima do aluno: quanto ficam depois de cada gasto (s), quantas se veem, a largura de
    /// cada barra, o vao, os px por acerto que ela pagou e a altura do andar delas.
    constexpr float kMostra = 1.4f;
    constexpr std::size_t kParcelas = 7;
    constexpr float kLargura = 7.0f;
    constexpr float kVao = 3.0f;
    constexpr float kPorAcerto = 1.2f;
    constexpr float kAltura = 36.0f;
    constexpr float kFolga = 4.0f;
    constexpr float kLarguraDoLugar = static_cast<float>(kParcelas) * (kLargura + kVao) - kVao + 2.0f * kFolga;

    class Acumulador final : public Poder {
    public:
        explicit Acumulador(Campo& campo)
            : mCarimbo(campo), mLugar(campo.Reservar(Campo::Lado::EmCima, kLarguraDoLugar, kAltura, Campo::Vez::SoAoAgir)) {}

        void Atualizar(Campo& /*campo*/, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            if (mIdade >= 0.0f && (mIdade += deltaTime) >= kMostra) mIdade = -1.0f;
        }

        void AoGastarPontoExtra(Campo& campo) override {
            // Os da sobrecarga a batalha ja paga (Nota::Conta::GastarPontoExtra); aqui, os a mais.
            campo.AlargarAOnda(A::Onda(mGastos));
            const int aMais = A::AMais(mGastos++);
            campo.batalha.PagarAcertos(aMais);
            mParcelas.push_back(PontoExtra::TirosNaSobrecarga() + aMais);
            if (mParcelas.size() > kParcelas) mParcelas.erase(mParcelas.begin());
            mIdade = 0.0f;
            mCarimbo.Bater("soma += " + std::to_string(mParcelas.back()), campo.LugarDoCarimbo(),
                           aMais > 0 ? kBranco : campo.Cor());
            Agiu();
        }

        void Desenhar(Campo& campo) override {
            const std::optional<Vector2> lugar = campo.Onde(mLugar);
            if (mIdade < 0.0f || !lugar) return;
            DrawLinhasComponent& l = campo.Linhas();
            const float alfa = std::min(1.0f, 3.0f * (1.0f - mIdade / kMostra));
            const float cresce = std::min(1.0f, mIdade / 0.2f);
            // Uma barra por gasto, a de agora crescendo: cada uma mais alta que a de antes.
            const auto n = static_cast<float>(mParcelas.size());
            const Vector2 pe = *lugar + Vector2(-0.5f * (n * kLargura + (n - 1.0f) * kVao), -kFolga);
            for (std::size_t k = 0; k < mParcelas.size(); ++k) {
                const bool deAgora = k + 1 == mParcelas.size();
                const float alto = kPorAcerto * static_cast<float>(mParcelas[k]) * (deAgora ? cresce : 1.0f);
                const float x = pe.x + static_cast<float>(k) * (kLargura + kVao);
                l.Preencher(Vector2(x, pe.y - alto), Vector2(x + kLargura, pe.y),
                            ComAlfa(deAgora ? kAmareloDaEstrela : campo.Cor(170), alfa));
            }
            l.Acrescentar(pe + Vector2(-kFolga, 2.0f), pe + Vector2(n * kLargura + (n - 1.0f) * kVao + kFolga, 2.0f),
                          ComAlfa(campo.Cor(220), alfa));
        }

        /// Acesa somando; senao, cheia quando ha o que gastar.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& campo) const override {
            if (mIdade >= 0.0f) return {true, 1.0f - mIdade / kMostra};
            return campo.AteGastar();
        }

    private:
        Carimbo mCarimbo;
        Campo::Reserva mLugar;
        int mGastos = 0;
        /// Quantos acertos cada gasto pagou, os ultimos kParcelas.
        std::vector<int> mParcelas;
        float mIdade = -1.0f;
    };
}

    std::unique_ptr<Poder> CriarAcumulador(Campo& campo) { return std::make_unique<Acumulador>(campo); }
}
