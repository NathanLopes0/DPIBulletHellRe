//
// O kill -9 (INF 451, o Goulart) valendo na luta: armado, o tiro do professor que vai acertar o aluno
// primeiro, se ele seguir como vai, recebe SIGKILL e some. Sem nenhum vindo, ele espera armado.
//

#include "Campo.h"

#include <algorithm>
#include <optional>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF451.h"
#include "../../../Interface/Hud.h"

namespace PoderesDoAluno {
namespace {

    namespace K = Aprendizados::Kill9;

    /// A mira e o X ficam tanto (s).
    constexpr float kVidaDoX = 0.6f;
    constexpr float kMira = 20.0f;
    constexpr float kXis = 9.0f;
    constexpr float kClarao = 44.0f;
    /// O sinal que vai do aluno ao tiro: quanto dura (s) e a grossura (px).
    constexpr float kVidaDoSinal = 0.22f;
    constexpr float kGrossura = 3.0f;

    Vector2 Velocidade(const Actor& quem) {
        const auto* corpo = quem.GetComponent<RigidBodyComponent>();
        return corpo ? corpo->GetVelocity() : Vector2::Zero;
    }

    class Kill9 final : public Poder {
    public:
        explicit Kill9(Campo& campo) : mCarimbo(campo) {}

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            if (mX) {
                mX->idade += deltaTime;
                if (mX->idade > kVidaDoX) mX.reset();
            }
            const float t = Agora();
            if (!Armado(t)) return;
            std::vector<BossProjectile*> tiros;
            std::vector<K::Tiro> vindo;
            for (BossProjectile* p : campo.TirosSoltos()) {
                if (p->Classe() >= 0 && p->Classe() == campo.aluno.Classe()) continue;
                const auto* colisor = p->GetComponent<CircleColliderComponent>();
                tiros.push_back(p);
                vindo.push_back({colisor ? colisor->GetCenter() : p->GetPosition(), Velocidade(*p),
                                 colisor ? colisor->GetRadius() : 0.0f});
            }
            const auto* dele = campo.aluno.GetComponent<CircleColliderComponent>();
            const std::optional<std::size_t> alvo =
                K::Alvo(campo.Centro(), Velocidade(campo.aluno), dele ? dele->GetRadius() : 0.0f, vindo);
            if (!alvo) return;
            const Vector2 onde = vindo[*alvo].onde;
            tiros[*alvo]->Kill();
            campo.batalha.Faiscar(onde, Hud::Faisca::Derrubada);
            mX = X{onde, campo.Centro(), 0.0f};
            mUltima = t;
            Agiu();
            mCarimbo.Bater("kill -9", onde + Vector2(0.0f, -26.0f), campo.Cor());
            campo.Tocar("toque.wav", 40);
        }

        void Desenhar(Campo& campo) override {
            if (!mX) return;
            DrawLinhasComponent& l = campo.Linhas();
            const float u = mX->idade / kVidaDoX;
            const Vector2 c = mX->onde;
            // O sinal: o traco sai do aluno e chega ao tiro.
            if (mX->idade < kVidaDoSinal) {
                const float v = mX->idade / kVidaDoSinal;
                const Vector2 ao = c - mX->de;
                Grossa(l, mX->de + ao * (v * v), c, kGrossura, ComAlfa(campo.Cor(), 1.0f - 0.5f * v));
            }
            Clarao(l, c, kClarao, u, campo.Cor());
            // A mira fecha no tiro, e o X fica onde ele sumiu.
            const float r = kMira * (1.6f - 0.6f * std::min(1.0f, u * 3.0f));
            const SDL_Color cor = ComAlfa(campo.Cor(), 1.0f - u * u);
            Circulo(l, c, r, cor, 18);
            for (const Vector2& d : {Vector2(1.0f, 0.0f), Vector2(-1.0f, 0.0f), Vector2(0.0f, 1.0f), Vector2(0.0f, -1.0f)}) {
                Grossa(l, c + d * (r - 5.0f), c + d * (r + 6.0f), kGrossura, cor);
            }
            Xis(l, c, kXis, ComAlfa(kBranco, 1.0f - u * u));
        }

        /// Cheia e acesa armado; depois do kill, enchendo ate armar de novo.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            const float t = Agora();
            if (Armado(t)) return {true, 1.0f};
            const float de = mUltima < 0.0f ? 0.0f : mUltima;
            return Aprendizados::Enchendo(de, de + K::kEspera, t);
        }

        /// Encher (a redundancia, S12): o relogio dele anda a fracao da espera inteira, sem passar de
        /// armado.
        void Encher(Campo& /*campo*/, const float fracao) override {
            const float t = Agora();
            if (Armado(t)) return;
            const float pronto = (mUltima < 0.0f ? 0.0f : mUltima) + K::kEspera;
            Relogio().t = std::min(pronto, t + fracao * K::kEspera);
        }

    private:
        struct X {
            Vector2 onde;
            Vector2 de;   ///< o aluno, quando mandou o sinal
            float idade = 0.0f;
        };

        [[nodiscard]] bool Armado(const float t) const {
            return mUltima < 0.0f ? t >= K::kEspera : t - mUltima >= K::kEspera;
        }

        Carimbo mCarimbo;
        std::optional<X> mX;
        float mUltima = -1.0f;
    };
}

    std::unique_ptr<Poder> CriarKill9(Campo& campo) { return std::make_unique<Kill9>(campo); }
}
