//
// A pilha (INF 213, o Salles) valendo na luta: a capivara anda embaixo do aluno e empilha os tiros que
// encostam nela - push(), ate oito. Cheia, ou 10 s depois do primeiro, pop(): ela devolve todos no
// professor, o ultimo primeiro.
//

#include "Campo.h"

#include <algorithm>
#include <memory>
#include <string>

#include "../Battle.h"
#include "../../../Actors/Actor.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Player/PlayerProjectile.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF213.h"
#include "../../../Interface/Hud.h"
#include "../../../Motor/CaminhosArquivo.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Pilha;

    /// A capivara do Salles, a mesma do poder dele de orientador (PoderEmCampo, Pilha), menor.
    constexpr const char* kFolha = "Teachers/Projectiles/DPIBHSallesCapivarona";
    constexpr float kEscala = 0.6f;
    /// A capivara nao desce alem disto acima do fundo do campo (px).
    constexpr float kAcimaDoFundo = 14.0f;
    /// Os blocos da pilha, ao lado dela: o tamanho de cada um e quanto ficam do centro dela (px).
    constexpr float kLarguraDoBloco = 24.0f;
    constexpr float kAlturaDoBloco = 6.0f;
    constexpr float kAoLado = 38.0f;

    /// O centro do professor: o do colisor.
    Vector2 CentroDe(const Actor& quem) {
        const auto* colisor = quem.GetComponent<CircleColliderComponent>();
        return colisor ? colisor->GetCenter() : quem.GetPosition();
    }

    class Pilha final : public Poder {
    public:
        explicit Pilha(Campo& campo) : mCarimbo(campo) {
            auto capivara = std::make_unique<Actor>(&campo.batalha);
            capivara->SetScale(kEscala);
            auto* anim = capivara->AddComponent<DrawAnimatedComponent>(Caminhos::Asset(std::string(kFolha) + ".png"),
                                                                       Caminhos::Asset(std::string(kFolha) + ".json"),
                                                                       campo.Ordem() + 1);
            anim->AddAnimation("Anda", {0, 1, 2, 3});
            anim->AddAnimation("Volta", {4, 5, 6, 7});
            anim->SetAnimation("Anda");
            const Vector2 c = campo.Centro();
            capivara->SetPosition(Vector2(c.x, c.y + kAbaixo));
            mCapivara = campo.batalha.AddActor(std::move(capivara));
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            if (!mCapivara) return;
            // A capivara anda embaixo do aluno, no passo dela.
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const Vector2 c = campo.Centro();
            const Vector2 agora = mCapivara->GetPosition();
            const float dx = c.x - agora.x;
            const float passo = std::clamp(dx, -kRapidez * deltaTime, kRapidez * deltaTime);
            mCapivara->SetPosition(Vector2(agora.x + passo, std::min(c.y + kAbaixo, f.y + f.h - kAcimaDoFundo)));
            if (auto* anim = mCapivara->GetComponent<DrawAnimatedComponent>()) {
                const char* rumo = dx < -2.0f ? "Volta" : "Anda";
                if (anim->GetAnimation() != rumo) anim->SetAnimation(rumo);
            }

            // pop(): cheia, ou kPop s depois do primeiro push - o ultimo que entrou sai primeiro.
            const float t = Agora();
            if (!mDevolvendo && Devolve(mPilha, t - mDesde)) {
                mDevolvendo = true;
                mProximo = t;
                mCarimbo.Bater("pop()", Topo(mPilha - 1) + Vector2(0.0f, -14.0f), kBranco);
            }
            if (!mDevolvendo) return;
            const Boss* professor = campo.ProfessorMaisPerto(mCapivara->GetPosition());
            if (professor && mPilha > 0 && t >= mProximo) {
                const Vector2 topo = Topo(mPilha - 1);
                --mPilha;
                mProximo = t + kEntrePops;
                Vector2 rumo = CentroDe(*professor) - topo;
                if (rumo.LengthSq() < 1.0f) rumo = Vector2(0.0f, -1.0f);
                rumo.Normalize();
                if (const PlayerProjectile* devolvida = campo.aluno.DispararExtra(topo, rumo)) {
                    campo.Avisar(Campo::Feito::Devolveu, topo, nullptr, devolvida->Id());
                }
            }
            if (mPilha == 0) mDevolvendo = false;
        }

        /// push(): o tiro que encosta na capivara entra na pilha antes de acertar alguem. Devolvendo,
        /// ela nao empilha.
        void AntesDasColisoes(Campo& campo) override {
            if (!mCapivara || mDevolvendo) return;
            const Vector2 boca = mCapivara->GetPosition();
            for (BossProjectile* p : campo.TirosSoltos()) {
                if (mPilha >= kMaior) return;
                const auto* colisor = p->GetComponent<CircleColliderComponent>();
                const Vector2 onde = colisor ? colisor->GetCenter() : p->GetPosition();
                const float alcance = kBoca + (colisor ? colisor->GetRadius() : 0.0f);
                if ((onde - boca).LengthSq() > alcance * alcance) continue;
                p->Kill();
                campo.batalha.Faiscar(onde, Hud::Faisca::Dissolvido);
                // O relogio do pop() conta do primeiro que entra na pilha vazia.
                if (mPilha == 0) mDesde = Agora();
                ++mPilha;
                mCarimbo.Bater("push()", Topo(mPilha - 1) + Vector2(0.0f, -14.0f), campo.Cor());
            }
        }

        void Desenhar(Campo& campo) override {
            if (!mCapivara) return;
            DrawLinhasComponent& l = campo.Linhas();
            // A pilha ao lado dela: um bloco por tiro, o de cima - o proximo a sair - aceso.
            for (int b = 0; b < mPilha; ++b) {
                const Vector2 m = Topo(b);
                const Vector2 a(m.x - kLarguraDoBloco / 2.0f, m.y - kAlturaDoBloco / 2.0f);
                const Vector2 z(m.x + kLarguraDoBloco / 2.0f, m.y + kAlturaDoBloco / 2.0f);
                const SDL_Color cor = b + 1 == mPilha ? kBranco : campo.Cor(220);
                l.Preencher(a, z, ComAlfa(cor, 0.6f));
                Retangulo(l, a, z, cor);
                if (b + 1 == mPilha) l.Clarear(m, kLarguraDoBloco, campo.Cor(130));
            }
        }

        /// Enchendo com a pilha - ou com o relogio do pop(), o que estiver mais perto -; devolvendo,
        /// esvaziando.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            const float cheia = static_cast<float>(mPilha) / static_cast<float>(kMaior);
            if (mDevolvendo) return {true, cheia};
            const float relogio = mPilha > 0 ? std::clamp((Agora() - mDesde) / kPop, 0.0f, 1.0f) : 0.0f;
            return {false, std::max(cheia, relogio)};
        }

        /// Agir agora (a interrupcao, S12): pop() ja, se ha o que devolver.
        void AgirAgora(Campo& /*campo*/) override {
            if (mDevolvendo || mPilha == 0) return;
            mDevolvendo = true;
            mProximo = Agora();
            mCarimbo.Bater("pop()", Topo(mPilha - 1) + Vector2(0.0f, -14.0f), kBranco);
        }

    private:
        Carimbo mCarimbo;
        Actor* mCapivara = nullptr;
        int mPilha = 0;
        /// Quando o primeiro entrou na pilha vazia (s de luta).
        float mDesde = 0.0f;
        bool mDevolvendo = false;
        float mProximo = 0.0f;

        /// O meio do bloco 'b' da pilha (0 e o de baixo), ao lado da capivara.
        [[nodiscard]] Vector2 Topo(const int b) const {
            const Vector2 c = mCapivara ? mCapivara->GetPosition() : Vector2::Zero;
            return Vector2(c.x + kAoLado, c.y + 8.0f - static_cast<float>(b) * (kAlturaDoBloco + 2.0f));
        }
    };
}

    std::unique_ptr<Poder> CriarPilha(Campo& campo) { return std::make_unique<Pilha>(campo); }
}
