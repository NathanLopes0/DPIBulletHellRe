//
// O erro de compilacao (INF 110, o Andre) valendo na luta: a cada 14 s o professor esquece um ponto e
// virgula e trava por 1,5 s - nao anda nem atira (Boss::Congelar, como no HLT). Os tiros que ja sairam
// seguem.
//

#include "Campo.h"

#include <algorithm>
#include <cmath>

#include "../Battle.h"
#include "../../../Actors/Actor.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF110.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::ErroDeCompilacao;

    /// O vermelho do sublinhado do editor.
    constexpr SDL_Color kVermelho{240, 90, 90, 255};
    /// A mensagem fica tanto acima do centro do professor, e o '^' tanto abaixo (px).
    constexpr float kAcima = 74.0f;
    constexpr float kAbaixo = 76.0f;
    /// O sublinhado ondulado: a meia largura, o passo e a altura (px).
    constexpr float kMeiaLargura = 80.0f;
    constexpr float kOnda = 6.0f;
    constexpr float kAltura = 3.0f;

    Vector2 CentroDe(const Actor& quem) {
        const auto* colisor = quem.GetComponent<CircleColliderComponent>();
        return colisor ? colisor->GetCenter() : quem.GetPosition();
    }

    class ErroDeCompilacao final : public Poder {
    public:
        explicit ErroDeCompilacao(Campo& campo) : mMensagem(campo.Texto(14, 220)), mSeta(campo.Texto(18, 20)) {
            mMensagem->SetText("error: expected ';'");
            mMensagem->SetColor(ParaVector3(kVermelho));
            mSeta->SetText("^");
            mSeta->SetColor(ParaVector3(kVermelho));
        }

        void Atualizar(Campo& campo, const float /*deltaTime*/) override {
            const int vezes = kRitmo.Vezes(Agora());
            if (vezes <= mVezes) return;
            // O professor trava a vez inteira, em segundos de luta: mais longa com a interrupcao (S12).
            mVezes = vezes;
            const float segundos = kRitmo.duracao * Relogio().naVez;
            for (Boss* corpo : campo.batalha.Corpos()) {
                if (corpo && corpo->GetState() == ActorState::Active) corpo->Congelar(segundos);
            }
            campo.Tocar("toque.wav", 45);
        }

        void Desenhar(Campo& campo) override {
            const bool agindo = kRitmo.Agindo(Agora());
            const Boss* professor = agindo ? campo.ProfessorMaisPerto(campo.Centro()) : nullptr;
            mMensagem->SetIsVisible(professor != nullptr);
            mSeta->SetIsVisible(professor != nullptr);
            if (!professor) return;
            const Vector2 c = CentroDe(*professor);
            mMensagem->GetOwner()->SetPosition(c + Vector2(0.0f, -kAcima));
            mSeta->GetOwner()->SetPosition(c + Vector2(0.0f, kAbaixo));
            // O sublinhado ondulado do editor, embaixo da mensagem.
            DrawLinhasComponent& l = campo.Linhas();
            const float y = c.y - kAcima + 11.0f;
            bool alto = false;
            for (float x = c.x - kMeiaLargura; x < c.x + kMeiaLargura; x += kOnda) {
                l.Acrescentar(Vector2(x, y + (alto ? -kAltura : kAltura)), Vector2(x + kOnda, y + (alto ? kAltura : -kAltura)),
                              kVermelho);
                alto = !alto;
            }
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return kRitmo.EmT(Agora());
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &kRitmo; }

    private:
        DrawTextComponent* mMensagem = nullptr;
        DrawTextComponent* mSeta = nullptr;
        int mVezes = 0;
    };
}

    std::unique_ptr<Poder> CriarErroDeCompilacao(Campo& campo) { return std::make_unique<ErroDeCompilacao>(campo); }
}
