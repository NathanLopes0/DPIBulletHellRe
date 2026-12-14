//
// A PCA (INF 425, o Daniel) valendo na luta: a cada 10 s, por 3 s, o eixo em que o aluno mais andou no
// ultimo segundo (a componente principal dos passos dele) fica 1,6 vez mais rapido; no outro, como sempre.
// O ganho e somado ao passo que o aluno deu no quadro, so na parte dele no eixo. Com outro impulso valendo,
// o ganho espera; o salto (o snapshot, o cache...) nao conta como passo.
//

#include "Campo.h"

#include <deque>
#include <optional>
#include <utility>
#include <vector>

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
    /// As setas: a meia largura da PC1 e da PC2 (px).
    constexpr float kPc1 = 40.0f;
    constexpr float kPc2 = 16.0f;

    class Pca final : public Poder {
    public:
        explicit Pca(Campo& campo) : mPc1(campo.Texto(12, 34)), mPc2(campo.Texto(12, 34)) {
            mPc1->SetText("PC1");
            mPc1->SetColor(ParaVector3(Campo::Cor()));
            mPc2->SetText("PC2");
            mPc2->SetColor(ParaVector3(Campo::Cor(110)));
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            const float agora = campo.Relogio();
            const Vector2 onde = campo.Centro();
            std::optional<Vector2> passo;
            if (mUltimo && !campo.restaurando) {
                const Vector2 p = onde - *mUltimo;
                if (p.LengthSq() <= kSalto * kSalto) passo = p;
            }
            if (passo && passo->LengthSq() > 0.0f) mPassos.emplace_back(agora, *passo);
            while (!mPassos.empty() && mPassos.front().first < agora - kJanela) mPassos.pop_front();
            mUltimo = onde;
            (void)deltaTime;

            const float t = Agora();
            const int vezes = kRitmo.Vezes(t);
            if (vezes > mVezes) {
                mVezes = vezes;
                std::vector<Vector2> passos;
                for (const auto& [quando, p] : mPassos) passos.push_back(p);
                // Parado no ultimo segundo, o eixo e o de lado: o que mais se usa debaixo do professor.
                mEixo = Componente(passos).value_or(Vector2(1.0f, 0.0f));
                campo.Tocar("toque.wav", 30);
            }
            if (!kRitmo.Agindo(t) || !passo || campo.aluno.Impulsionado()) return;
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
            const bool agindo = kRitmo.Agindo(Agora());
            mPc1->SetIsVisible(agindo);
            mPc2->SetIsVisible(agindo);
            if (!agindo) return;
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 c = campo.Centro();
            const Vector2 outro(-mEixo.y, mEixo.x);
            // A PC1 atravessa o aluno, com ponta nos dois lados; a PC2, curta e apagada.
            const Vector2 a = c - mEixo * kPc1;
            const Vector2 b = c + mEixo * kPc1;
            l.Acrescentar(a, b, Campo::Cor(220));
            l.Acrescentar(b, b - mEixo * 7.0f + outro * 4.0f, Campo::Cor(220));
            l.Acrescentar(b, b - mEixo * 7.0f - outro * 4.0f, Campo::Cor(220));
            l.Acrescentar(c - outro * kPc2, c + outro * kPc2, Campo::Cor(90));
            mPc1->GetOwner()->SetPosition(b + mEixo * 16.0f);
            mPc2->GetOwner()->SetPosition(c + outro * (kPc2 + 14.0f));
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return kRitmo.EmT(Agora());
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &kRitmo; }

    private:
        DrawTextComponent* mPc1 = nullptr;
        DrawTextComponent* mPc2 = nullptr;
        std::deque<std::pair<float, Vector2>> mPassos;
        std::optional<Vector2> mUltimo;
        Vector2 mEixo{1.0f, 0.0f};
        int mVezes = 0;
    };
}

    std::unique_ptr<Poder> CriarPca(Campo& campo) { return std::make_unique<Pca>(campo); }
}
