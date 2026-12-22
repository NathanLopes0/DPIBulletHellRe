//
// Os testes (INF 221, a Maria Lucia) valendo na luta: a cada 8 s sem levar tiro, um teste passa, ate tres.
// O acerto que viria quebra um teste em vez de tirar nota.
//

#include "Campo.h"

#include <algorithm>

#include "../Battle.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF221.h"

namespace PoderesDoAluno {
namespace {

    namespace T = Aprendizados::Testes;

    /// Os testes em cima do aluno: a altura e o espaco entre eles (px).
    constexpr float kAcima = 44.0f;
    constexpr float kEntre = 16.0f;
    /// O que quebrou fica com o x por tanto (s).
    constexpr float kQuebrado = 0.8f;
    constexpr SDL_Color kVermelho{230, 90, 90, 255};

    /// A marca de um teste em 'c': o visto de quem passa, ou o x de quem quebrou. Em tracos (dois, um embaixo
    /// do outro, para nao sair fina): a fonte do placar nao tem os dois sinais.
    void Marcar(DrawLinhasComponent& l, const Vector2 c, const bool quebrou, const SDL_Color cor) {
        for (const float embaixo : {0.0f, 1.0f}) {
            const Vector2 m = c + Vector2(0.0f, embaixo);
            if (quebrou) {
                l.Acrescentar(m + Vector2(-4.0f, -4.0f), m + Vector2(4.0f, 4.0f), cor);
                l.Acrescentar(m + Vector2(-4.0f, 4.0f), m + Vector2(4.0f, -4.0f), cor);
            } else {
                l.Acrescentar(m + Vector2(-5.0f, 0.0f), m + Vector2(-1.5f, 3.5f), cor);
                l.Acrescentar(m + Vector2(-1.5f, 3.5f), m + Vector2(5.0f, -4.5f), cor);
            }
        }
    }

    class Testes final : public Poder {
    public:
        explicit Testes(Campo& campo) : mCarimbo(campo) {}

        void Atualizar(Campo& /*campo*/, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            if (mQuebrou >= 0.0f) mQuebrou += deltaTime;
            if (mQuebrou > kQuebrado) mQuebrou = -1.0f;
            // A espera anda no relogio do poder.
            const float t = Agora();
            mSuite.Andar(std::max(0.0f, t - mUltimo));
            mUltimo = t;
        }

        bool DesfazerOAcerto(Campo& campo) override {
            if (!mSuite.Quebrar()) return false;
            Agiu();
            mQuebrou = 0.0f;
            // O acerto nao houve: sem o pisca, so uma protecao curta, como o ECC.
            campo.aluno.DefinirInvencivel(false);
            campo.aluno.Proteger(T::kProtecao);
            mCarimbo.Bater("teste quebrou", campo.Centro() + Vector2(0.0f, -kAcima - 22.0f), kVermelho);
            campo.Tocar("toque.wav", 40);
            return true;
        }

        void AoSerAcertado(Campo& /*campo*/) override { mSuite.Apanhou(); }

        /// Encher (a redundancia, S12): a espera do proximo anda a fracao dela.
        void Encher(Campo& /*campo*/, const float fracao) override { mSuite.Andar(fracao * T::kEspera); }

        void Desenhar(Campo& campo) override {
            const int quebrado = mQuebrou >= 0.0f ? 1 : 0;
            const int mostra = std::min(T::kMaximo, mSuite.passando + quebrado);
            const Vector2 c = campo.Centro() + Vector2(0.0f, -kAcima);
            for (int k = 0; k < mostra; ++k) {
                const bool x = quebrado && k == mostra - 1;
                const float dx = kEntre * (static_cast<float>(k) - static_cast<float>(mostra - 1) / 2.0f);
                Marcar(campo.Linhas(), c + Vector2(dx, 0.0f), x, x ? kVermelho : Campo::Cor());
            }
        }

        /// Cheia com os tres; esperando, quanto do proximo ja passou. Acesa com um quebrando.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            if (mQuebrou >= 0.0f) return {true, 1.0f - mQuebrou / kQuebrado};
            return {false, mSuite.Fracao()};
        }

    private:
        Carimbo mCarimbo;
        T::Suite mSuite;
        float mUltimo = 0.0f;
        float mQuebrou = -1.0f;
    };
}

    std::unique_ptr<Poder> CriarTestes(Campo& campo) { return std::make_unique<Testes>(campo); }
}
