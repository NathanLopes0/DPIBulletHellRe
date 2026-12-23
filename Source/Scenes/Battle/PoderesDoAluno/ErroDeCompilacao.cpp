//
// O erro de compilacao (INF 110, o Andre) valendo na luta: cada projetil derrubado e um erro do professor,
// e cada quinze acertos nele, outro. Com tres, o compilador desiste e ele trava por 1,5 s - nao anda nem
// atira (Boss::Congelar, como no HLT). Os tiros que ja sairam seguem.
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
    /// A mensagem fica tanto acima do centro do professor, e o '^' tanto abaixo (px). Com ele no alto do campo,
    /// a mensagem vai para o lugar do '^'.
    constexpr float kAcima = 74.0f;
    constexpr float kAbaixo = 76.0f;
    /// A meia altura da mensagem (px).
    constexpr float kDoTexto = 10.0f;
    /// O sublinhado ondulado: a meia largura, o passo e a altura (px).
    constexpr float kMeiaLargura = 80.0f;
    constexpr float kOnda = 6.0f;
    constexpr float kAltura = 3.0f;
    /// Os erros que ele ja tem: um X para cada, lado a lado, no lugar da mensagem (px).
    constexpr float kXis = 5.0f;
    constexpr float kEntreXis = 18.0f;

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

        void Atualizar(Campo& campo, const float deltaTime) override {
            mTravado = std::max(0.0f, mTravado - deltaTime);
            if (mCompilador.Andar(deltaTime)) Travar(campo);
        }

        void AoAcertarOProfessor(Campo& /*campo*/) override { mCompilador.Acertou(); }
        void AoDerrubar(Campo& /*campo*/, Vector2 /*onde*/) override { mCompilador.Derrubou(); }

        /// Agir agora (a interrupcao, S12): ele trava ja, e os erros ficam como estavam.
        void AgirAgora(Campo& campo) override { Travar(campo); }

        void Desenhar(Campo& campo) override {
            const Boss* professor = campo.ProfessorMaisPerto(campo.Centro());
            const bool travado = professor && mTravado > 0.0f;
            mMensagem->SetIsVisible(travado);
            mSeta->SetIsVisible(travado);
            if (!professor) return;
            const Vector2 c = CentroDe(*professor);
            const bool cabe = c.y - kAcima - kDoTexto >= campo.DentroDaMoldura().topo;
            const float altura = cabe ? c.y - kAcima : c.y + kAbaixo;
            DrawLinhasComponent& l = campo.Linhas();
            if (!travado) {
                for (int k = 0; k < mCompilador.Erros(); ++k) {
                    const float x = (static_cast<float>(k) - static_cast<float>(kErros - 1) / 2.0f) * kEntreXis;
                    Xis(l, Vector2(c.x + x, altura), kXis, kVermelho);
                }
                return;
            }
            mMensagem->GetOwner()->SetPosition(Vector2(c.x, altura));
            mSeta->SetIsVisible(cabe);
            mSeta->GetOwner()->SetPosition(c + Vector2(0.0f, kAbaixo));
            // O sublinhado ondulado do editor, embaixo da mensagem.
            const float y = altura + 11.0f;
            bool alto = false;
            for (float x = c.x - kMeiaLargura; x < c.x + kMeiaLargura; x += kOnda) {
                l.Acrescentar(Vector2(x, y + (alto ? -kAltura : kAltura)), Vector2(x + kOnda, y + (alto ? kAltura : -kAltura)),
                              kVermelho);
                alto = !alto;
            }
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            if (mTravado > 0.0f) return {true, mTravado / mTrava};
            return {false, mCompilador.Fracao()};
        }

    private:
        /// O professor trava, em segundos de luta: por mais tempo com a interrupcao (S12).
        void Travar(Campo& campo) {
            mTravado = mTrava = kTrava * Relogio().naVez;
            for (Boss* corpo : campo.batalha.Corpos()) {
                if (corpo && corpo->GetState() == ActorState::Active) corpo->Congelar(mTrava);
            }
            Agiu();
            campo.Tocar("toque.wav", 45);
        }

        DrawTextComponent* mMensagem = nullptr;
        DrawTextComponent* mSeta = nullptr;
        Compilador mCompilador;
        /// Quanto falta da trava, e quanto ela dura (s).
        float mTravado = 0.0f;
        float mTrava = kTrava;
    };
}

    std::unique_ptr<Poder> CriarErroDeCompilacao(Campo& campo) { return std::make_unique<ErroDeCompilacao>(campo); }
}
