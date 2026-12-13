//
// O indice (INF 220, o Thiago) valendo na luta: CREATE INDEX, e o aluno anda bem mais rapido por um
// tempo, por cima das folhas da arvore B+.
//

#include "Campo.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "../Battle.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF220.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Indice;

    /// As folhas: a altura de cada uma e quanto ficam abaixo do centro do aluno (px).
    constexpr float kAlturaDaFolha = 12.0f;
    constexpr float kAbaixo = 24.0f;

    class Indice final : public Poder {
    public:
        explicit Indice(Campo& campo) : mCarimbo(campo) {}

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            const float t = Agora();
            const int vezes = kRitmo.Vezes(t);
            if (vezes > mVezes) {
                mVezes = vezes;
                mAgindo = true;
                mCarimbo.Bater("CREATE INDEX", campo.Centro() + Vector2(0.0f, -50.0f), Campo::Cor());
            }
            if (!mAgindo) return;
            const float fim = kRitmo.Comeco(mVezes - 1) + kRitmo.duracao;
            if (t >= fim) {
                mAgindo = false;
                mCarimbo.Bater("DROP INDEX", campo.Centro() + Vector2(0.0f, -50.0f), ComAlfa(kBranco, 0.85f));
                return;
            }
            // O impulso nao acumula (Player::Impulsionar): se outro passou na frente - o arranque do
            // overclock -, o indice espera ele acabar e volta pelo que falta.
            if (!campo.aluno.Impulsionado()) campo.aluno.Impulsionar(fim - t, kFator);
        }

        void Desenhar(Campo& campo) override {
            if (!mAgindo) return;
            DrawLinhasComponent& l = campo.Linhas();
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const Vector2 c = campo.Centro();
            // As folhas presas no chao do campo: ele corre por cima delas, e as do lado vem e vao.
            float y = c.y + kAbaixo;
            if (y + kAlturaDaFolha > f.y + f.h) y = c.y - kAbaixo - kAlturaDaFolha;
            const float meio = Folha(c.x);
            for (int k = -kFolhasDeCadaLado; k <= kFolhasDeCadaLado; ++k) {
                const float x = meio + kEntreFolhas * static_cast<float>(k);
                const float x0 = x + 3.0f;
                const float x1 = x + kEntreFolhas - 11.0f;
                if (x0 < f.x || x1 > f.x + f.w) continue;
                const float alfa = 1.0f - 0.22f * static_cast<float>(std::abs(k));
                const SDL_Color cor = ComAlfa(Campo::Cor(), alfa);
                // A folha com duas chaves, e o ponteiro para a proxima.
                Retangulo(l, Vector2(x0, y), Vector2(x1, y + kAlturaDaFolha), cor);
                l.Acrescentar(Vector2((x0 + x1) / 2.0f, y), Vector2((x0 + x1) / 2.0f, y + kAlturaDaFolha), cor);
                if (k == kFolhasDeCadaLado || x + kEntreFolhas + 3.0f > f.x + f.w) continue;
                const Vector2 ponta(x + kEntreFolhas + 3.0f, y + kAlturaDaFolha / 2.0f);
                l.Acrescentar(Vector2(x1, ponta.y), ponta, cor);
                l.Acrescentar(ponta, ponta + Vector2(-4.0f, -3.0f), cor);
                l.Acrescentar(ponta, ponta + Vector2(-4.0f, 3.0f), cor);
            }
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return kRitmo.EmT(Agora());
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &kRitmo; }

    private:
        Carimbo mCarimbo;
        int mVezes = 0;
        bool mAgindo = false;
    };
}

    std::unique_ptr<Poder> CriarIndice(Campo& campo) { return std::make_unique<Indice>(campo); }
}
