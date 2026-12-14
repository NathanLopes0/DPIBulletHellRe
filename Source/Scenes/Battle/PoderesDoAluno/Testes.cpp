//
// Os testes (INF 221, a Maria Lucia) valendo na luta: a cada 8 s sem levar tiro, um teste passa, ate tres.
// O acerto que viria quebra um teste em vez de tirar nota.
//

#include "Campo.h"

#include <algorithm>
#include <array>

#include "../Battle.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF221.h"

namespace PoderesDoAluno {
namespace {

    namespace T = Aprendizados::Testes;

    /// Os testes em cima do aluno: a altura e o espaco entre eles (px).
    constexpr float kAcima = 34.0f;
    constexpr float kEntre = 16.0f;
    /// O que quebrou fica com o x por tanto (s).
    constexpr float kQuebrado = 0.8f;
    constexpr SDL_Color kVermelho{230, 90, 90, 255};

    class Testes final : public Poder {
    public:
        explicit Testes(Campo& campo) : mCarimbo(campo) {
            for (DrawTextComponent*& m : mMarcas) m = campo.Texto(13, 16);
        }

        void Atualizar(Campo& /*campo*/, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            if (mQuebrou >= 0.0f) mQuebrou += deltaTime;
            if (mQuebrou > kQuebrado) mQuebrou = -1.0f;
            // A espera anda no relogio do poder.
            const float t = Agora();
            const int antes = mSuite.passando;
            mSuite.Andar(std::max(0.0f, t - mUltimo));
            mUltimo = t;
            if (mSuite.passando > antes) mMudou = true;
        }

        bool DesfazerOAcerto(Campo& campo) override {
            if (!mSuite.Quebrar()) return false;
            Agiu();
            mQuebrou = 0.0f;
            mMudou = true;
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
            for (int k = 0; k < T::kMaximo; ++k) {
                DrawTextComponent* m = mMarcas[static_cast<std::size_t>(k)];
                const bool visivel = k < mostra;
                m->SetIsVisible(visivel);
                if (!visivel) continue;
                const bool x = quebrado && k == mostra - 1;
                if (mMudou || x != mEraX[static_cast<std::size_t>(k)]) {
                    m->SetText(x ? "✗" : "✓");
                    m->SetColor(ParaVector3(x ? kVermelho : Campo::Cor()));
                    mEraX[static_cast<std::size_t>(k)] = x;
                }
                m->GetOwner()->SetPosition(c + Vector2(kEntre * (static_cast<float>(k) - (mostra - 1) / 2.0f), 0.0f));
            }
            mMudou = false;
        }

        /// Cheia com os tres; esperando, quanto do proximo ja passou. Acesa com um quebrando.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            if (mQuebrou >= 0.0f) return {true, 1.0f - mQuebrou / kQuebrado};
            return {false, mSuite.Fracao()};
        }

    private:
        Carimbo mCarimbo;
        std::array<DrawTextComponent*, T::kMaximo> mMarcas{};
        std::array<bool, T::kMaximo> mEraX{};
        T::Suite mSuite;
        float mUltimo = 0.0f;
        float mQuebrou = -1.0f;
        bool mMudou = true;
    };
}

    std::unique_ptr<Poder> CriarTestes(Campo& campo) { return std::make_unique<Testes>(campo); }
}
