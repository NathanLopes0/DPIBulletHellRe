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

    /// Os testes em cima do aluno: a meia altura e o espaco entre eles (px).
    constexpr float kMeia = 9.0f;
    constexpr float kEntre = 24.0f;
    /// O que quebrou fica com o x por tanto (s).
    constexpr float kQuebrado = 0.8f;
    /// O clarao do teste que passou a valer: quanto dura (s) e ate onde abre (px); o de quem quebrou, em
    /// volta do aluno, abre mais.
    constexpr float kNovo = 0.45f;
    constexpr float kClarao = 24.0f;
    constexpr float kClaraoDoQuebrado = 64.0f;
    constexpr SDL_Color kVermelho{230, 90, 90, 255};

    /// A marca de um teste em 'c', na caixa dele: o visto de quem passa, ou o x de quem quebrou. Em tracos: a
    /// fonte do placar nao tem os dois sinais.
    void Marcar(DrawLinhasComponent& l, const Vector2 c, const bool quebrou, const SDL_Color cor) {
        const Vector2 meia(kMeia, kMeia);
        l.Preencher(c - meia, c + meia, ComAlfa(cor, 0.25f));
        if (quebrou) {
            Xis(l, c, 5.5f, cor);
            return;
        }
        Grossa(l, c + Vector2(-6.0f, 0.0f), c + Vector2(-1.5f, 5.0f), 3.0f, cor);
        Grossa(l, c + Vector2(-1.5f, 5.0f), c + Vector2(6.5f, -5.5f), 3.0f, cor);
    }

    class Testes final : public Poder {
    public:
        explicit Testes(Campo& campo)
            : mCarimbo(campo),
              mLugar(campo.Reservar(Campo::Lado::EmCima, kEntre * static_cast<float>(T::kMaximo), 2.0f * kMeia + 5.0f,
                                    Campo::Vez::Sempre)) {}

        void Atualizar(Campo& /*campo*/, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            if (mQuebrou >= 0.0f) mQuebrou += deltaTime;
            if (mQuebrou > kQuebrado) mQuebrou = -1.0f;
            // A espera anda no relogio do poder.
            const float t = Agora();
            const int antes = mSuite.passando;
            mSuite.Andar(std::max(0.0f, t - mUltimo));
            mUltimo = t;
            mNovo = mSuite.passando > antes ? 0.0f : mNovo + deltaTime;
        }

        bool DesfazerOAcerto(Campo& campo) override {
            if (!mSuite.Quebrar()) return false;
            Agiu();
            mQuebrou = 0.0f;
            // O acerto nao houve: sem o pisca, so uma protecao curta, como o ECC.
            campo.aluno.DefinirInvencivel(false);
            campo.aluno.Proteger(T::kProtecao);
            mCarimbo.Bater("teste quebrou", campo.LugarDoCarimbo(), kVermelho);
            campo.Tocar("toque.wav", 40);
            return true;
        }

        void AoSerAcertado(Campo& /*campo*/) override { mSuite.Apanhou(); }

        /// Encher (a redundancia, S12): a espera do proximo anda a fracao dela.
        void Encher(Campo& /*campo*/, const float fracao) override { mSuite.Andar(fracao * T::kEspera); }

        void Desenhar(Campo& campo) override {
            const int quebrado = mQuebrou >= 0.0f ? 1 : 0;
            const int mostra = std::min(T::kMaximo, mSuite.passando + quebrado);
            const std::optional<Vector2> lugar = campo.Onde(mLugar);
            const Vector2 c = lugar.value_or(campo.Centro()) - Vector2(0.0f, kMeia);
            for (int k = 0; lugar && k < mostra; ++k) {
                const bool x = quebrado && k == mostra - 1;
                const float dx = kEntre * (static_cast<float>(k) - static_cast<float>(mostra - 1) / 2.0f);
                Marcar(campo.Linhas(), c + Vector2(dx, 0.0f), x, x ? kVermelho : campo.Cor());
                if (!x && k == mostra - 1) Clarao(campo.Linhas(), c + Vector2(dx, 0.0f), kClarao, mNovo / kNovo, campo.Cor());
            }
            if (quebrado) Clarao(campo.Linhas(), campo.Centro(), kClaraoDoQuebrado, mQuebrou / kQuebrado, kVermelho);
        }

        /// Cheia com os tres; esperando, quanto do proximo ja passou. Acesa com um quebrando.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            if (mQuebrou >= 0.0f) return {true, 1.0f - mQuebrou / kQuebrado};
            return {false, mSuite.Fracao()};
        }

    private:
        Carimbo mCarimbo;
        Campo::Reserva mLugar;
        T::Suite mSuite;
        float mUltimo = 0.0f;
        float mQuebrou = -1.0f;
        /// Ha quanto tempo (s) o ultimo teste passou a valer.
        float mNovo = kNovo;
    };
}

    std::unique_ptr<Poder> CriarTestes(Campo& campo) { return std::make_unique<Testes>(campo); }
}
