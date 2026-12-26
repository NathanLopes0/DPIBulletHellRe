//
// A alucinacao (INF 420, o Julio) valendo na luta: o professor alucina, e um em cada tres tiros e falso.
//

#include "Campo.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <unordered_map>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF420.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Alucinacao;

    /// O lilas do que nao existe: o das cartas de campo.
    constexpr SDL_Color kLilas{200, 160, 255, 255};

    class Alucinacao final : public Poder {
    public:
        explicit Alucinacao(Campo& campo) : mCarimbo(campo) {}

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            const float t = Agora();
            const int vezes = kRitmo.Vezes(t);
            if (vezes > mVezes) {
                // O professor comeca a alucinar: o carimbo sai em cima dele.
                mVezes = vezes;
                mVistos.clear();
                mContados = 0;
                const Boss* professor = campo.ProfessorMaisPerto(campo.Centro());
                const Vector2 onde = professor ? professor->GetPosition() + Vector2(0.0f, -70.0f) : campo.Centro() + Vector2(0.0f, -60.0f);
                mCarimbo.Bater("alucinação", onde, kLilas);
            }
            // Os falsos que sumiram (ou que voltaram do pool como outro tiro) saem da conta.
            mFalsos.erase(std::remove_if(mFalsos.begin(), mFalsos.end(),
                                         [](const Falso& f) {
                                             return f.tiro->GetState() != ActorState::Active || !f.tiro->Falso() ||
                                                    f.tiro->TempoDeVida() < f.idade;
                                         }),
                          mFalsos.end());
        }

        void AntesDasColisoes(Campo& campo) override {
            // Enquanto ele alucina, cada tiro que aparece conta - os que ja estavam e os que nascem -,
            // e um em cada tres vira falso antes de chegar no aluno.
            const float t = Agora();
            if (!kRitmo.Agindo(t)) return;
            for (BossProjectile* p : campo.TirosSoltos()) {
                const auto visto = mVistos.find(p);
                // O mesmo ponteiro com menos idade e outro tiro: o pool o reaproveitou.
                if (visto != mVistos.end() && p->TempoDeVida() >= visto->second) continue;
                mVistos[p] = p->TempoDeVida();
                if (!Aprendizados::Alucinacao::Falso(mContados++)) continue;
                p->DefinirFalso(true);
                mFalsos.push_back({p, p->TempoDeVida(), t});
            }
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            const float t = Agora();
            for (size_t i = 0; i < mFalsos.size(); ++i) {
                const Falso& f = mFalsos[i];
                const auto* colisor = f.tiro->GetComponent<CircleColliderComponent>();
                const Vector2 c = colisor ? colisor->GetCenter() : f.tiro->GetPosition();
                const float r = colisor ? std::max(4.0f, colisor->GetRadius()) : 8.0f;
                // Treme e se desdobra em duas copias fantasmas.
                const float treme = 1.5f * Math::Sin(t * 55.0f + static_cast<float>(i) * 1.7f);
                const float d = kDesdobra * Desdobrado(t - f.desde) + treme;
                const SDL_Color fantasma = ComAlfa(kLilas, 0.55f);
                Circulo(l, c + Vector2(-d, -2.0f), r, fantasma, 10);
                Circulo(l, c + Vector2(d, -2.0f), r, fantasma, 10);
                // O '?' pequeno, em traco, em cima a direita.
                const Vector2 q = c + Vector2(r + 5.0f, -r - 7.0f);
                const Vector2 pontos[] = {Vector2(-2.5f, -3.0f), Vector2(-1.5f, -4.5f), Vector2(0.5f, -5.0f),
                                          Vector2(2.5f, -4.0f), Vector2(2.5f, -2.5f), Vector2(0.0f, -1.0f),
                                          Vector2(0.0f, 1.0f)};
                for (size_t k = 1; k < std::size(pontos); ++k) l.Acrescentar(q + pontos[k - 1], q + pontos[k], kLilas);
                l.Preencher(q + Vector2(-1.0f, 2.5f), q + Vector2(1.0f, 4.5f), kLilas);
            }
        }

        /// Esperando, enche ate a proxima vez; alucinando, acesa, esvaziando.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return kRitmo.EmT(Agora());
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &kRitmo; }

    private:
        Carimbo mCarimbo;
        int mVezes = 0;
        /// Os tiros que esta vez ja viu, com a idade que tinham: um tiro conta uma vez so.
        std::unordered_map<const BossProjectile*, float> mVistos;
        int mContados = 0;
        struct Falso {
            BossProjectile* tiro = nullptr;
            /// A idade do tiro quando virou falso: com menos, o pool ja o fez outro.
            float idade = 0.0f;
            /// Quando virou falso (s de luta).
            float desde = 0.0f;
        };
        std::vector<Falso> mFalsos;
    };
}

    std::unique_ptr<Poder> CriarAlucinacao(Campo& campo) { return std::make_unique<Alucinacao>(campo); }
}
