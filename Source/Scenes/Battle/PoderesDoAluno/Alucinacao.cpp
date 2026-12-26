//
// A alucinacao (INF 420, o Julio) valendo na luta: o professor alucina, e um em cada cinco tiros e falso.
// O falso desbota e leva um contorno roxo fino, que pulsa: nada mais em volta, para o campo continuar limpo.
//

#include "Campo.h"

#include <algorithm>
#include <unordered_map>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF420.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Alucinacao;

    /// O lilas do que nao existe: o das cartas de campo.
    constexpr SDL_Color kLilas{200, 160, 255, 255};
    /// O roxo do contorno do tiro falso.
    constexpr SDL_Color kRoxo{170, 90, 255, 255};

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
            for (const Falso& f : mFalsos) {
                if (auto* desenho = f.tiro->GetComponent<DrawAnimatedComponent>()) {
                    desenho->DefinirFantasma(Opacidade(t - f.desde), ComAlfa(kRoxo, LuzDoContorno(t - f.desde)));
                }
            }
        }

        void AntesDasColisoes(Campo& campo) override {
            // Enquanto ele alucina, cada tiro que aparece conta - os que ja estavam e os que nascem -,
            // e um em cada kUmEmCada vira falso antes de chegar no aluno.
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

        /// Nada em volta do falso: quem o mostra e o proprio desenho dele (Atualizar).
        void Desenhar(Campo& /*campo*/) override {}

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
