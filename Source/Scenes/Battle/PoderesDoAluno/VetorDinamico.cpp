//
// O vetor dinamico (INF 213, o Salles) valendo na luta: o bolso de estrelas e um vetor que comeca com duas
// e tres casas; a quarta que chega faz o realloc(), e ele dobra. O tamanho do bolso ja vem do caderno
// (Aprendizados::Estrelas::BolsoDe): aqui, o que se ve.
//

#include "Campo.h"

#include <algorithm>

#include "../../../Actors/Player/Player.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF213.h"

namespace PoderesDoAluno {
namespace {

    namespace V = Aprendizados::VetorDinamico;

    /// As casas do vetor, em cima do aluno: o lado de cada uma (px).
    constexpr float kCasa = 14.0f;
    /// A copia do realloc(): por quanto tempo as casas novas ficam em branco (s).
    constexpr float kCopia = 0.7f;

    class VetorDinamico final : public Poder {
    public:
        explicit VetorDinamico(Campo& campo)
            : mCarimbo(campo),
              mLugar(campo.Reservar(Campo::Lado::EmCima, kCasa * static_cast<float>(V::kMaximo), kCasa + 6.0f, Campo::Vez::Sempre)) {}

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            if (mCopiando >= 0.0f && (mCopiando += deltaTime) >= kCopia) mCopiando = -1.0f;
            const int casas = V::Casas(mCasas, campo.aluno.PontosExtras());
            if (casas == mCasas) return;
            mAntes = mCasas;
            mCasas = casas;
            mCopiando = 0.0f;
            mCarimbo.Bater("realloc()", campo.LugarDoCarimbo(), campo.Cor());
            Agiu();
        }

        void AoGastarPontoExtra(Campo& campo) override {
            // Uma casa esvazia. O que o gasto limpa e dos outros poderes: o trigger conta as estrelas daqui.
            mCarimbo.Bater("pop_back()", campo.LugarDoCarimbo(), campo.Cor());
            Agiu();
        }

        void Desenhar(Campo& campo) override {
            const std::optional<Vector2> lugar = campo.Onde(mLugar);
            if (!lugar) return;
            const Vector2 alto = *lugar - Vector2(0.0f, kCasa);
            const int estrelas = std::max(0, campo.aluno.PontosExtras());
            const float u = mCopiando < 0.0f ? 1.0f : mCopiando / kCopia;
            Vetor(campo, alto, mCasas, estrelas, u < 1.0f ? mAntes : mCasas);
            if (u < 1.0f) campo.Linhas().Clarear(alto + Vector2(0.0f, 0.5f * kCasa), 50.0f, ComAlfa(campo.Cor(120), 1.0f - u));
        }

        /// O bolso: quantas das casas possiveis estao cheias.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& campo) const override {
            const float cheio = static_cast<float>(std::max(0, campo.aluno.PontosExtras())) / static_cast<float>(V::kMaximo);
            return {mCopiando >= 0.0f, std::min(1.0f, cheio)};
        }

    private:
        /// 'casas' em fila, centradas em 'meio.x', com 'estrelas' nas primeiras; as de 'novas' em diante, em branco.
        static void Vetor(Campo& campo, const Vector2 meio, const int casas, const int estrelas, const int novas) {
            DrawLinhasComponent& l = campo.Linhas();
            const float x0 = meio.x - 0.5f * kCasa * static_cast<float>(casas);
            for (int k = 0; k < casas; ++k) {
                const Vector2 de(x0 + kCasa * static_cast<float>(k), meio.y);
                const Vector2 ate = de + Vector2(kCasa, kCasa);
                Retangulo(l, de, ate, k >= novas ? kBranco : campo.Cor(170));
                if (k < estrelas) Estrela(l, (de + ate) * 0.5f, 5.5f, kAmareloDaEstrela);
            }
        }

        Carimbo mCarimbo;
        Campo::Reserva mLugar;
        int mCasas = V::kCapacidade;
        int mAntes = V::kCapacidade;
        float mCopiando = -1.0f;
    };
}

    std::unique_ptr<Poder> CriarVetorDinamico(Campo& campo) { return std::make_unique<VetorDinamico>(campo); }
}
