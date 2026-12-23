//
// O indice (INF 220, o Thiago) valendo na luta: a coluna do campo que o aluno deixa entra nele, e voltar
// a ela e rapido. As folhas da arvore ficam no chao do campo, uma por coluna: cheia, a entrada esta la.
//

#include "Campo.h"

#include <algorithm>

#include "../Battle.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Impulso.h"
#include "../../../Curso/Aprendizados/Poderes/INF220.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Indice;

    /// As folhas: a altura (px), a folga entre elas e quanto acima do fim do campo.
    constexpr float kAlturaDaFolha = 9.0f;
    constexpr float kFolga = 7.0f;
    constexpr float kDoFim = 5.0f;
    /// O rastro de quem corre: quantos riscos, e ate onde (px).
    constexpr int kRiscos = 4;
    constexpr float kRisco = 34.0f;

    class Indice final : public Poder {
    public:
        explicit Indice(Campo& campo) : mCarimbo(campo) {}

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            // A gravacao corre no relogio do poder: com o cache (S12), mais depressa.
            const float t = Agora();
            const float dt = std::max(0.0f, t - mAntes);
            mAntes = t;
            mCorre = std::max(0.0f, mCorre - deltaTime);
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const Vector2 c = campo.Centro();
            const int coluna = Coluna(c.x, f.x, f.x + f.w);
            const float dx = c.x - mOnde.x;
            mOnde = c;
            if (dx != 0.0f) mLado = dx > 0.0f ? 1.0f : -1.0f;
            const bool achou = mTabela.Andar(coluna, dt);
            // O impulso nao soma com o de outro poder: com ele valendo, a entrada se gasta a toa.
            const bool livre = Aprendizados::Impulso::PodeRenovar(campo.aluno.Impulsionado(), campo.aluno.FatorDoImpulso(),
                                                                  kFator, mCorre > 0.0f);
            if (!achou || !livre) return;
            campo.aluno.Impulsionar(kImpulso, kFator);
            if (mCorre <= 0.0f) mCarimbo.Bater("index seek", c + Vector2(0.0f, -50.0f), campo.Cor());
            mCorre = kImpulso;
            Agiu();
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const float largura = f.w / static_cast<float>(kColunas);
            const float pe = campo.DentroDaMoldura().baixo - kDoFim;
            for (int k = 0; k < kColunas; ++k) {
                const Vector2 de(f.x + largura * static_cast<float>(k) + kFolga, pe - kAlturaDaFolha);
                const Vector2 ate(f.x + largura * static_cast<float>(k + 1) - kFolga, pe);
                const float gravada = mTabela.Gravada(k);
                const bool pronta = gravada >= 1.0f;
                Retangulo(l, de, ate, campo.Cor(pronta ? 230 : 70));
                if (gravada > 0.0f) {
                    l.Preencher(de, Vector2(de.x + (ate.x - de.x) * gravada, ate.y), campo.Cor(pronta ? 170 : 60));
                }
                // O ponteiro de uma folha para a seguinte.
                if (k + 1 < kColunas) {
                    const float meio = pe - kAlturaDaFolha / 2.0f;
                    l.Acrescentar(Vector2(ate.x, meio), Vector2(ate.x + 2.0f * kFolga, meio), campo.Cor(110));
                }
            }
            if (mCorre <= 0.0f) return;
            // Correndo, os riscos ficam para tras dele.
            const float u = mCorre / kImpulso;
            for (int k = 0; k < kRiscos; ++k) {
                const float y = mOnde.y - 18.0f + 12.0f * static_cast<float>(k);
                const float x = mOnde.x - mLado * 24.0f;
                l.Acrescentar(Vector2(x, y), Vector2(x - mLado * kRisco * u, y), campo.Cor(200));
            }
            l.Clarear(mOnde, 40.0f, ComAlfa(campo.Cor(), 0.4f * u));
        }

        /// Correndo, esvazia; senao, quanto do campo ja esta no indice.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            if (mCorre > 0.0f) return {true, mCorre / kImpulso};
            return {false, std::min(1.0f, static_cast<float>(mTabela.Prontas()) / static_cast<float>(kColunas - 1))};
        }

    private:
        Carimbo mCarimbo;
        Tabela mTabela;
        float mAntes = 0.0f;
        /// Quanto falta (s) do impulso dele.
        float mCorre = 0.0f;
        Vector2 mOnde;
        float mLado = 1.0f;
    };
}

    std::unique_ptr<Poder> CriarIndice(Campo& campo) { return std::make_unique<Indice>(campo); }
}
