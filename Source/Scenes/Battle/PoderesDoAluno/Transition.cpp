//
// A transition (INF 321, o Lucas) valendo na luta: virar nao freia - cada meia-volta (135 graus ou mais)
// vira um impulso de 0,3 s, 1,6 vez mais rapido; no maximo um a cada 1 s.
//

#include "Campo.h"

#include <algorithm>

#include "../../../Actors/Player/Player.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF321.h"
#include "../../../Curso/Aprendizados/Poderes/INF331.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Transition;

    /// Parado mais que isto (s), a direcao de antes se esquece: comecar a andar nao e virar.
    constexpr float kEsquece = Aprendizados::Kleene::kTolerancia;
    /// A curva do ease-out ao lado do aluno: o canto de baixo a esquerda e o tamanho (px).
    const Vector2 kCurva(-84.0f, 14.0f);
    constexpr float kCurvaLargura = 48.0f;
    constexpr float kCurvaAltura = 36.0f;
    /// Depois do impulso, a curva inteira fica mais este tempo (s), apagando.
    constexpr float kFica = 0.35f;

    class Transition final : public Poder {
    public:
        explicit Transition(Campo& campo) : mCarimbo(campo) {}

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            const float t = Agora();
            const auto* corpo = campo.aluno.GetComponent<RigidBodyComponent>();
            const int direcao = corpo ? Aprendizados::Kleene::Direcao(corpo->GetVelocity()) : 0;
            if (direcao == 0) {
                mParado += deltaTime;
                if (mParado > kEsquece) mAntes = 0;
                return;
            }
            mParado = 0.0f;
            // O impulso nao soma com outro (Player::Impulsionar): com outro valendo, a meia-volta passa.
            Player& aluno = campo.aluno;
            if (MeiaVolta(mAntes, direcao) && t - mDesde >= kEntre && !aluno.Impulsionado()) {
                aluno.Impulsionar(kImpulso, kFator);
                mDesde = t;
                mCarimbo.Bater("transition", campo.Centro() + Vector2(0.0f, -56.0f), campo.Cor());
                Agiu();
                campo.Avisar(Campo::Feito::Virou, campo.Centro());
            }
            mAntes = direcao;
        }

        void Desenhar(Campo& campo) override {
            const float idade = Agora() - mDesde;
            if (Vezes() == 0 || idade > kImpulso + kFica) return;
            // A curva do ease-out - cubic-bezier(0, 0, 0.58, 1) -, desenhada ate onde o impulso esta.
            DrawLinhasComponent& l = campo.Linhas();
            const float alfa = std::min(1.0f, (kImpulso + kFica - idade) / kFica);
            const SDL_Color cor = ComAlfa(campo.Cor(), alfa);
            const Vector2 base = campo.Centro() + kCurva;
            l.Acrescentar(base, base + Vector2(kCurvaLargura, 0.0f), ComAlfa(campo.Cor(130), alfa));
            l.Acrescentar(base, base + Vector2(0.0f, -kCurvaAltura), ComAlfa(campo.Cor(130), alfa));
            constexpr int kPassos = 12;
            Vector2 antes = base;
            for (int k = 1; k <= kPassos; ++k) {
                const float x = static_cast<float>(k) / kPassos;
                const float y = 1.0f - (1.0f - x) * (1.0f - x) * (1.0f - x);
                const Vector2 agora = base + Vector2(x * kCurvaLargura, -y * kCurvaAltura);
                Grossa(l, antes, agora, 3.0f, cor);
                antes = agora;
            }
            const float u = std::min(1.0f, idade / kImpulso);
            const float y = 1.0f - (1.0f - u) * (1.0f - u) * (1.0f - u);
            const Vector2 bola = base + Vector2(u * kCurvaLargura, -y * kCurvaAltura);
            l.Clarear(bola, 18.0f, ComAlfa(kBranco, 0.6f * alfa));
            Disco(l, bola, 4.5f, ComAlfa(kBranco, alfa));
        }

        /// A espera entre uma e outra enchendo; acesa no impulso.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            const float idade = Agora() - mDesde;
            if (Vezes() > 0 && idade <= kImpulso) return {true, 1.0f};
            return {false, Vezes() == 0 ? 1.0f : std::clamp(idade / kEntre, 0.0f, 1.0f)};
        }

    private:
        Carimbo mCarimbo;
        /// A ultima direcao andando (Kleene::Direcao), ha quanto tempo (s) parado e quando foi o
        /// ultimo impulso (relogio do poder).
        int mAntes = 0;
        float mParado = 0.0f;
        float mDesde = -kEntre;
    };
}

    std::unique_ptr<Poder> CriarTransition(Campo& campo) { return std::make_unique<Transition>(campo); }
}
