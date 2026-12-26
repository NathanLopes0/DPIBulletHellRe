//
// A palavra vazia (INF 331, o Vladimir) valendo na luta: com o foco segurado, a hitbox do aluno encolhe ate
// quase nada, e o tiro que o acertaria passa.
//

#include "FocoEmCampo.h"

#include <algorithm>
#include <vector>

#include "TirosDoProfessor.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF331.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::PalavraVazia;

    /// As aspas da palavra, uma de cada lado do aluno, sem nada entre elas: de quao longe elas vem e onde param,
    /// quao acima do centro ficam, e o tamanho (px).
    constexpr float kDeLonge = 34.0f;
    constexpr float kDePerto = 20.0f;
    constexpr float kAcima = 16.0f;
    constexpr float kAspa = 8.0f;
    /// O clarao de quem passou (s, px).
    constexpr float kVidaDoClarao = 0.35f;
    constexpr float kClarao = 30.0f;

    class PalavraVazia final : public PoderDoFoco {
    public:
        explicit PalavraVazia(Campo& campo)
            : PoderDoFoco(campo), mColisor(campo.aluno.GetComponent<CircleColliderComponent>()),
              mInteiro(mColisor ? mColisor->GetRadius() : 0.0f) { campo.EmVolta(kDeLonge + 4.0f); }

        /// Os tiros que estao por cima de onde a hitbox estaria: os que vao passar.
        void AntesDasColisoes(Campo& campo) override {
            if (!mColisor || (mAbertura.Quanto() <= 0.0f && mPassando.empty())) return;
            const Vector2 c = campo.Centro();
            const float t = campo.Relogio();
            std::vector<Lembrado> ainda;
            for (const BossProjectile* p : campo.TirosSoltos()) {
                if (p->Classe() >= 0 && p->Classe() == campo.aluno.Classe()) continue;
                const float distancia = (CentroDoTiro(*p) - c).Length();
                const bool passava = std::any_of(mPassando.begin(), mPassando.end(), [&](const Lembrado& q) { return q.E(*p, t); });
                if (Salvou(distancia, RaioDoTiro(*p), mInteiro, mColisor->GetRadius())) {
                    if (passava || !campo.aluno.EstaInvencivel()) ainda.emplace_back(*p, t);
                } else if (passava && distancia > mInteiro + RaioDoTiro(*p)) {
                    // Saiu do outro lado, sem acertar.
                    mClarao = 0.0f;
                    Carimbar(campo, "\"\"");
                    Agiu();
                }
            }
            mPassando.swap(ainda);
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 c = campo.Centro();
            const float u = mAbertura.Quanto();
            if (u > 0.0f) {
                const float x = kDeLonge + (kDePerto - kDeLonge) * u;
                const SDL_Color cor = ComAlfa(kBranco, u);
                for (const float lado : {-1.0f, 1.0f}) {
                    for (const float dx : {0.0f, 4.0f}) {
                        const Vector2 alto = c + Vector2(lado * (x + dx), -kAcima);
                        Grossa(l, alto, alto + Vector2(0.0f, kAspa), 2.0f, cor);
                    }
                }
            }
            if (mClarao < kVidaDoClarao) Clarao(l, c, kClarao, mClarao / kVidaDoClarao, campo.Cor());
        }

        /// Sempre pronta; no foco, acesa.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override { return {Segurando(), 1.0f}; }

    private:
        void Andar(Campo& /*campo*/, const float deltaTime) override {
            mClarao += deltaTime;
            mAbertura.Andar(Segurando(), deltaTime);
            if (mColisor) mColisor->DefinirRaio(Raio(mInteiro, mAbertura.Quanto()));
        }

        CircleColliderComponent* mColisor = nullptr;
        float mInteiro = 0.0f;
        Aprendizados::Foco::Abertura mAbertura{kAbre};
        std::vector<Lembrado> mPassando;
        float mClarao = kVidaDoClarao;
    };
}

    std::unique_ptr<Poder> CriarPalavraVazia(Campo& campo) { return std::make_unique<PalavraVazia>(campo); }
}
