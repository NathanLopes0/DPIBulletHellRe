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
    /// A copia do realloc(): quanto leva (s), e de quanto acima vem o vetor velho (px).
    constexpr float kCopia = 0.7f;
    constexpr float kSobe = 20.0f;
    /// Ate onde vai a estrela do bolso que fica em cima do aluno (px do centro dele).
    constexpr float kEstrelaEmCima = 62.0f;

    class VetorDinamico final : public Poder {
    public:
        explicit VetorDinamico(Campo& campo) : mCarimbo(campo), mAndar(campo.andares.Reservar(kCasa + 6.0f, true)) {
            // A sexta estrela do bolso gira em cima do aluno (BattleHUD).
            campo.andares.Livrar(kEstrelaEmCima);
        }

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
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 c = campo.Centro();
            const float y = c.y - campo.andares.Pe(mAndar) - kCasa;
            const int estrelas = std::max(0, campo.aluno.PontosExtras());
            const float u = mCopiando < 0.0f ? 1.0f : mCopiando / kCopia;
            Vetor(campo, Vector2(c.x, y), mCasas, estrelas, 1.0f, u < 1.0f ? mAntes : mCasas);
            // O velho, em cima do novo, sumindo depois da copia.
            if (u < 1.0f) Vetor(campo, Vector2(c.x, y - kSobe), mAntes, 0, 1.0f - u, mAntes);
            if (u < 1.0f) l.Clarear(Vector2(c.x, y + 0.5f * kCasa), 50.0f, ComAlfa(campo.Cor(120), 1.0f - u));
        }

        /// O bolso: quantas das casas possiveis estao cheias.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& campo) const override {
            const float cheio = static_cast<float>(std::max(0, campo.aluno.PontosExtras())) / static_cast<float>(V::kMaximo);
            return {mCopiando >= 0.0f, std::min(1.0f, cheio)};
        }

    private:
        /// 'casas' em fila, centradas em 'meio.x', com 'estrelas' nas primeiras; as de 'novas' em diante, em branco.
        static void Vetor(Campo& campo, const Vector2 meio, const int casas, const int estrelas, const float alfa,
                          const int novas) {
            DrawLinhasComponent& l = campo.Linhas();
            const float x0 = meio.x - 0.5f * kCasa * static_cast<float>(casas);
            for (int k = 0; k < casas; ++k) {
                const Vector2 de(x0 + kCasa * static_cast<float>(k), meio.y);
                const Vector2 ate = de + Vector2(kCasa, kCasa);
                Retangulo(l, de, ate, ComAlfa(k >= novas ? kBranco : campo.Cor(170), alfa));
                if (k < estrelas) Estrela(l, (de + ate) * 0.5f, 5.5f, ComAlfa(kAmareloDaEstrela, alfa));
            }
        }

        Carimbo mCarimbo;
        int mAndar = 0;
        int mCasas = V::kCapacidade;
        int mAntes = V::kCapacidade;
        float mCopiando = -1.0f;
    };
}

    std::unique_ptr<Poder> CriarVetorDinamico(Campo& campo) { return std::make_unique<VetorDinamico>(campo); }
}
