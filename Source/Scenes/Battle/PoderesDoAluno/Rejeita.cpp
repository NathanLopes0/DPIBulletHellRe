//
// O automato rejeita (INF 331, o Vladimir) valendo na luta: a cada 10 s, o automato le os tiros do
// professor perto do aluno, e cada um e rejeitado e volta como Duvida no professor.
//

#include "Campo.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Actor.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF331.h"
#include "../../../Interface/Hud.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Rejeita;

    /// O diagrama em volta do aluno: o raio de cada estado e o do anel onde ficam (px), e o tempo de
    /// abrir (s).
    constexpr float kEstado = 9.0f;
    constexpr float kAnel = 46.0f;
    constexpr float kAbrir = 0.15f;

    Vector2 CentroDe(const Actor& quem) {
        const auto* colisor = quem.GetComponent<CircleColliderComponent>();
        return colisor ? colisor->GetCenter() : quem.GetPosition();
    }

    /// A ponta de seta em 'ponta', vindo de 'rumo' (unitario).
    void Ponta(DrawLinhasComponent& l, const Vector2 ponta, const Vector2 rumo, const SDL_Color cor) {
        const Vector2 lado(-rumo.y, rumo.x);
        l.Acrescentar(ponta, ponta - rumo * 6.0f + lado * 3.5f, cor);
        l.Acrescentar(ponta, ponta - rumo * 6.0f - lado * 3.5f, cor);
    }

    class Rejeita final : public Poder {
    public:
        explicit Rejeita(Campo& campo) : mCarimbo(campo) {}

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            const int vezes = kRitmo.Vezes(Agora());
            if (vezes > mVezes) {
                mVezes = vezes;
                Ler(campo);
            }
        }

        void Desenhar(Campo& campo) override {
            const float t = Agora();
            if (!kRitmo.Agindo(t) || mVezes == 0) return;
            DrawLinhasComponent& l = campo.Linhas();
            const float idade = t - kRitmo.Comeco(mVezes - 1);
            const float alfa = std::clamp(1.0f - idade / kRitmo.duracao, 0.0f, 1.0f);
            const float abertura = std::min(1.0f, idade / kAbrir);
            const Vector2 c = campo.Centro();
            const SDL_Color cor = ComAlfa(Campo::Cor(), alfa);
            // Os tres estados na metade de cima do anel - o aluno vive no fundo do campo: q0 a esquerda,
            // q1 em cima e o de rejeicao, com o x, a direita -, e as transicoes de um ao outro.
            Vector2 estados[3];
            for (int k = 0; k < 3; ++k) {
                const float a = Math::Pi + Math::Pi * static_cast<float>(k) / 2.0f;
                estados[k] = c + Vector2(Math::Cos(a), Math::Sin(a)) * (kAnel * abertura);
                Circulo(l, estados[k], kEstado, cor, 12);
            }
            const Vector2 r = estados[2];
            l.Acrescentar(r + Vector2(-4.0f, -4.0f), r + Vector2(4.0f, 4.0f), cor);
            l.Acrescentar(r + Vector2(-4.0f, 4.0f), r + Vector2(4.0f, -4.0f), cor);
            if (abertura >= 1.0f) {
                for (int k = 0; k < 2; ++k) {
                    const Vector2 de = estados[k];
                    const Vector2 ate = estados[k + 1];
                    Vector2 rumo = ate - de;
                    rumo.Normalize();
                    l.Acrescentar(de + rumo * kEstado, ate - rumo * kEstado, cor);
                    Ponta(l, ate - rumo * kEstado, rumo, cor);
                }
            }
            // Um traco do aluno ate cada tiro lido, que vira x.
            const SDL_Color traco = ComAlfa(Campo::Cor(170), alfa);
            for (const Vector2& onde : mLidos) {
                l.Acrescentar(c, onde, traco);
                l.Acrescentar(onde + Vector2(-6.0f, -6.0f), onde + Vector2(6.0f, 6.0f), cor);
                l.Acrescentar(onde + Vector2(-6.0f, 6.0f), onde + Vector2(6.0f, -6.0f), cor);
            }
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return kRitmo.EmT(Agora());
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &kRitmo; }

    private:
        /// O automato le os tiros soltos perto do aluno: cada um some e sai como Duvida no professor
        /// mais perto dele.
        void Ler(Campo& campo) {
            const Vector2 c = campo.Centro();
            const std::vector<BossProjectile*> soltos = campo.TirosSoltos();
            std::vector<Vector2> onde;
            onde.reserve(soltos.size());
            for (const BossProjectile* p : soltos) onde.push_back(CentroDe(*p));
            mLidos.clear();
            for (const std::size_t k : Lidos(c, onde)) {
                soltos[k]->Kill();
                campo.batalha.Faiscar(onde[k], Hud::Faisca::Dissolvido);
                mLidos.push_back(onde[k]);
                campo.Avisar(Campo::Feito::Rejeitou, onde[k]);
                Vector2 rumo(0.0f, -1.0f);
                if (const Boss* professor = campo.ProfessorMaisPerto(onde[k])) {
                    const Vector2 ate = CentroDe(*professor) - onde[k];
                    if (ate.LengthSq() > 1.0f) {
                        rumo = ate;
                        rumo.Normalize();
                    }
                }
                campo.aluno.DispararExtra(onde[k], rumo);
            }
            mCarimbo.Bater("rejeita", c + Vector2(0.0f, -kAnel - 24.0f), Campo::Cor());
        }

        Carimbo mCarimbo;
        int mVezes = 0;
        /// Onde estavam os tiros lidos na vez.
        std::vector<Vector2> mLidos;
    };
}

    std::unique_ptr<Poder> CriarRejeita(Campo& campo) { return std::make_unique<Rejeita>(campo); }
}
