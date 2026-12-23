//
// A PCA (INF 425, o Daniel) valendo na luta: os passos do aluno sao os dados. Andando um tempo quase so num
// eixo, ele e achado (a componente principal), e nele o aluno anda 1,6 vez mais rapido; parar ou mudar de
// eixo o perde. O ganho e somado ao passo que o aluno deu no quadro, so na parte dele no eixo. Com outro
// impulso valendo, o ganho espera; o salto (o snapshot, o cache...) nao conta como passo.
//

#include "Campo.h"

#include <algorithm>
#include <optional>

#include "../Battle.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF425.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Pca;

    /// O ganho nao leva o centro do aluno a menos de tanto (px) da borda do campo.
    constexpr float kDaBorda = 16.0f;
    /// As setas: a meia largura da PC1 e da PC2 (px), que sao tambem os eixos da elipse dos passos.
    constexpr float kPc1 = 58.0f;
    constexpr float kPc2 = 22.0f;
    /// O desenho acende e apaga em tanto (s): o eixo que vai e vem nao pisca.
    constexpr float kAcende = 0.15f;

    class Pca final : public Poder {
    public:
        explicit Pca(Campo& campo) : mPc1(campo.Texto(15, 40)), mPc2(campo.Texto(12, 34)) {
            mPc1->SetText("PC1");
            mPc1->SetColor(ParaVector3(campo.Cor()));
            mPc2->SetText("PC2");
            mPc2->SetColor(ParaVector3(campo.Cor(110)));
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            const Vector2 onde = campo.Centro();
            std::optional<Vector2> passo;
            if (mUltimo && !campo.restaurando) {
                const Vector2 p = onde - *mUltimo;
                if (p.LengthSq() <= kSalto * kSalto) passo = p;
            }
            mUltimo = onde;
            // O cache (S12) acha o eixo antes; achado, o tempo e o da luta.
            const float dt = mNuvem.Eixo() ? deltaTime : deltaTime * Relogio().naEspera;
            if (!passo) {
                mNuvem.Esquecer();
            } else if (mNuvem.Andar(*passo, dt)) {
                Agiu();
                campo.Tocar("toque.wav", 20);
            }
            const float acende = deltaTime / kAcende;
            mAceso = mNuvem.Eixo() ? std::min(1.0f, mAceso + acende) : std::max(0.0f, mAceso - acende);
            if (!mNuvem.Eixo()) return;
            mEixo = *mNuvem.Eixo();
            if (campo.aluno.Impulsionado()) return;
            const Vector2 ganho = Ganho(*passo, mEixo);
            if (ganho.LengthSq() <= 0.0f) return;
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const Vector2 novo = onde + ganho;
            if (novo.x < f.x + kDaBorda || novo.x > f.x + f.w - kDaBorda || novo.y < f.y + kDaBorda ||
                novo.y > f.y + f.h - kDaBorda) {
                return;
            }
            campo.aluno.SetPosition(campo.aluno.GetPosition() + ganho);
            mUltimo = novo;
        }

        void Desenhar(Campo& campo) override {
            const bool aceso = mAceso >= 1.0f;
            mPc1->SetIsVisible(aceso);
            mPc2->SetIsVisible(aceso);
            if (mAceso <= 0.0f) return;
            const auto cor = [&](const int alfa) { return campo.Cor(static_cast<Uint8>(static_cast<float>(alfa) * mAceso)); };
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 c = campo.Centro();
            const Vector2 outro(-mEixo.y, mEixo.x);
            // A nuvem dos passos: a elipse esticada no eixo que mais varia.
            constexpr int kLados = 28;
            Vector2 antes = c + mEixo * kPc1;
            for (int k = 1; k <= kLados; ++k) {
                const float ang = Math::TwoPi * static_cast<float>(k) / static_cast<float>(kLados);
                const Vector2 agora = c + mEixo * (kPc1 * Math::Cos(ang)) + outro * (kPc2 * Math::Sin(ang));
                l.Triangulo(c, antes, agora, cor(20));
                l.Acrescentar(antes, agora, cor(110));
                antes = agora;
            }
            // A PC1 atravessa o aluno, com ponta nos dois lados; a PC2, curta e apagada.
            constexpr float kPonta = 12.0f;
            const Vector2 a = c - mEixo * (kPc1 + kPonta);
            const Vector2 b = c + mEixo * (kPc1 + kPonta);
            Grossa(l, a + mEixo * kPonta, b - mEixo * kPonta, 3.0f, cor(200));
            PontaDeSeta(l, b, mEixo, kPonta, cor(200));
            PontaDeSeta(l, a, mEixo * -1.0f, kPonta, cor(200));
            l.Acrescentar(c - outro * kPc2, c + outro * kPc2, cor(110));
            // O rotulo, na ponta de cima: a de baixo passa da moldura.
            mPc1->GetOwner()->SetPosition(b.y <= a.y ? b + mEixo * 20.0f : a - mEixo * 20.0f);
            mPc2->GetOwner()->SetPosition(c + outro * (kPc2 + 14.0f));
        }

        /// Acesa e cheia com o eixo achado; sem ele, enche com os passos.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            const bool achado = mNuvem.Eixo().has_value();
            return {achado, achado ? 1.0f : mNuvem.Cheia()};
        }

    private:
        DrawTextComponent* mPc1 = nullptr;
        DrawTextComponent* mPc2 = nullptr;
        Nuvem mNuvem;
        std::optional<Vector2> mUltimo;
        /// O ultimo eixo achado, e quanto do desenho dele esta aceso (0 a 1).
        Vector2 mEixo{1.0f, 0.0f};
        float mAceso = 0.0f;
    };
}

    std::unique_ptr<Poder> CriarPca(Campo& campo) { return std::make_unique<Pca>(campo); }
}
