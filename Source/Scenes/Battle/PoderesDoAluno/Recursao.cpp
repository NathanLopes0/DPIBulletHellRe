//
// A recursao (INF 213, o Salles) valendo na luta: com o foco segurado, a funcao chama ela mesma, e cada chamada
// espera dentro da outra. Ao soltar, chega o caso base, e elas retornam: uma onda por chamada, cada uma maior.
//

#include "FocoEmCampo.h"

#include <algorithm>
#include <string>

#include "../Battle.h"
#include "../../../Actors/Actor.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF213.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Recursao;

    /// As chamadas em volta do aluno, uma moldura dentro da outra: a meia largura da primeira, e quanto cada uma
    /// e maior que a de dentro (px).
    constexpr float kPrimeira = 38.0f;
    constexpr float kPorChamada = 4.0f;
    /// A que acabou de entrar acende por tanto (s).
    constexpr float kAcesa = 0.25f;

    class Recursao final : public PoderDoFoco {
    public:
        explicit Recursao(Campo& campo) : PoderDoFoco(campo), mTexto(campo.Texto(16, 60)) {
            campo.EmVolta(kPrimeira + kPorChamada * static_cast<float>(kMaximo - 1));
            mTexto->SetColor(ParaVector3(campo.Cor()));
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 c = campo.Centro();
            for (int k = 0; k < mPilha; ++k) {
                const float meia = kPrimeira + kPorChamada * static_cast<float>(k);
                const bool nova = k + 1 == mPilha && mIdade < kAcesa;
                Retangulo(l, c - Vector2(meia, meia), c + Vector2(meia, meia),
                          nova ? kBranco : campo.Cor(static_cast<Uint8>(90 + 25 * k)));
            }
            // f(4), f(3)... ate f(0), o caso base.
            mTexto->SetIsVisible(mPilha > 0);
            if (mPilha <= 0) return;
            const std::string chamada = "f(" + std::to_string(kMaximo - mPilha) + ")";
            if (chamada != mEscrito) mTexto->SetText(mEscrito = chamada);
            mTexto->GetOwner()->SetPosition(c + Vector2(0.55f * kPrimeira, -0.75f * kPrimeira));
        }

        /// As chamadas que esperam; retornando, acesa.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            if (mFaltam > 0) return {true, static_cast<float>(mFaltam) / static_cast<float>(kMaximo)};
            const float chamando = mPilha < kMaximo ? mConta.Fracao() : 0.0f;
            return {false, std::min(1.0f, (static_cast<float>(mPilha) + chamando) / static_cast<float>(kMaximo))};
        }

        /// Encher (as conexoes): mais uma chamada na pilha, que espera ate a proxima vez que o aluno soltar o foco.
        void Encher(Campo& /*campo*/, const float /*fracao*/) override { Chamar(); }

    private:
        void NoFoco(Campo& /*campo*/, const float segundos) override {
            if (mPilha >= kMaximo) return;
            mConta.Andar(segundos);
            if (!mConta.Cheia()) return;
            mConta.Esvaziar();
            Chamar();
        }

        void AoSoltar(Campo& campo) override {
            mConta.Esvaziar();
            if (mPilha <= 0) return;
            mFaltam = mPilha;
            mRetorno = 0;
            mProxima = 0.0f;
            mPilha = 0;
            Carimbar(campo, "return");
            campo.Tocar("toque.wav", 50);
            Agiu();
        }

        void Andar(Campo& campo, const float deltaTime) override {
            mIdade += deltaTime;
            if (mFaltam <= 0) return;
            mProxima -= deltaTime;
            while (mFaltam > 0 && mProxima <= 0.0f) {
                mProxima += kRetorno;
                --mFaltam;
                campo.batalha.SoltarOnda(campo.Centro(), Onda(mRetorno++), campo.Cor());
            }
        }

        void Chamar() {
            if (mPilha >= kMaximo) return;
            ++mPilha;
            mIdade = 0.0f;
        }

        DrawTextComponent* mTexto = nullptr;
        std::string mEscrito;
        Aprendizados::Foco::Conta mConta{kChamada};
        int mPilha = 0;
        /// Ha quanto tempo a ultima chamada entrou (s).
        float mIdade = kAcesa;
        /// Os retornos que ainda faltam, o numero do proximo e quando ele sai (s).
        int mFaltam = 0;
        int mRetorno = 0;
        float mProxima = 0.0f;
    };
}

    std::unique_ptr<Poder> CriarRecursao(Campo& campo) { return std::make_unique<Recursao>(campo); }
}
