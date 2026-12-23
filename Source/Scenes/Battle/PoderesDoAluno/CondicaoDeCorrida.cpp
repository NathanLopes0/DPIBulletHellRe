//
// A condicao de corrida (INF 310, o Vitor) valendo na luta: a cada 6 s, os quatro tiros do professor mais
// perto do aluno (a ate 120 px) correm, em pares, para o mesmo lugar, e se destroem.
//

#include "Campo.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF310.h"
#include "../../../Interface/Hud.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::CondicaoDeCorrida;

    /// O tiro que corre: o ponteiro guardado so e o mesmo tiro se a idade bate - o pool o recicla. A mesma
    /// folga do HLT.
    constexpr float kFolgaDaIdade = 0.15f;

    /// O caminho de quem corre passa a pelo menos tanto (px) do aluno, alem dos dois raios.
    constexpr float kFolgaDoAluno = 8.0f;

    /// O traco de quem corre e a ponta da seta (px), e quanto tempo (s) e ate onde (px) abre o choque.
    constexpr float kTraco = 3.0f;
    constexpr float kPonta = 12.0f;
    constexpr float kVidaDoChoque = 0.45f;
    constexpr float kChoque = 48.0f;

    Vector2 CentroDe(const BossProjectile& p) {
        const auto* colisor = p.GetComponent<CircleColliderComponent>();
        return colisor ? colisor->GetCenter() : p.GetPosition();
    }

    float Raio(const BossProjectile& p) {
        const auto* colisor = p.GetComponent<CircleColliderComponent>();
        return colisor ? colisor->GetRadius() : 0.0f;
    }

    class CondicaoDeCorrida final : public Poder {
    public:
        explicit CondicaoDeCorrida(Campo& campo) : mCarimbo(campo) {}

        void Atualizar(Campo& /*campo*/, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            mPasso = deltaTime;
            for (Choque& b : mChoques) b.idade += deltaTime;
            mChoques.erase(std::remove_if(mChoques.begin(), mChoques.end(),
                                          [](const Choque& b) { return b.idade > kVidaDoChoque; }),
                           mChoques.end());
        }

        /// Antes das colisoes: os que correm andam para o meio do par, e no meio os dois se destroem; na
        /// vez nova, os mais perto largam em pares. Os ponteiros guardados so servem de chave: so os tiros
        /// vivos deste quadro (Campo::TirosSoltos) sao tocados.
        void AntesDasColisoes(Campo& campo) override {
            const std::vector<BossProjectile*> soltos = campo.TirosSoltos();
            const float agora = campo.Relogio();
            for (Corrida& c : mCorridas) {
                BossProjectile* a = Achar(c.a, soltos, agora);
                BossProjectile* b = Achar(c.b, soltos, agora);
                // Sem o par, o que sobrou segue como estava.
                if (!a || !b) {
                    c.acabou = true;
                    continue;
                }
                c.a.onde = Correr(c.a.onde, c.meio, mPasso);
                c.b.onde = Correr(c.b.onde, c.meio, mPasso);
                if ((c.a.onde - c.meio).LengthSq() <= kEncontro * kEncontro &&
                    (c.b.onde - c.meio).LengthSq() <= kEncontro * kEncontro) {
                    a->Kill();
                    b->Kill();
                    Agiu();
                    campo.batalha.Faiscar(c.meio, Hud::Faisca::Derrubada);
                    mCarimbo.Bater("race", c.meio + Vector2(0.0f, -26.0f), campo.Cor());
                    mChoques.push_back({c.meio, 0.0f});
                    c.acabou = true;
                    continue;
                }
                // So a posicao e tocada, como no breakpoint: a velocidade fica a do tiro.
                a->SetPosition(a->GetPosition() + (c.a.onde - CentroDe(*a)));
                b->SetPosition(b->GetPosition() + (c.b.onde - CentroDe(*b)));
            }
            mCorridas.erase(std::remove_if(mCorridas.begin(), mCorridas.end(), [](const Corrida& c) { return c.acabou; }),
                            mCorridas.end());
            // Larga depois de limpar as corridas acabadas: um endereco que o pool reciclou nao fica preso
            // numa corrida velha.
            const int vezes = kRitmo.Vezes(Agora());
            if (vezes > mVezes) {
                mVezes = vezes;
                Largar(campo, soltos, agora);
            }
        }

        void Desenhar(Campo& campo) override {
            // De cada um do par sai uma seta para o meio: os dois querem o mesmo lugar, que acende.
            DrawLinhasComponent& l = campo.Linhas();
            const SDL_Color cor = campo.Cor(220);
            for (const Corrida& c : mCorridas) {
                for (const Vector2& onde : {c.a.onde, c.b.onde}) {
                    Vector2 rumo = c.meio - onde;
                    const float falta = rumo.Length();
                    if (falta < kPonta) continue;
                    rumo.Normalize();
                    const Vector2 ponta = c.meio - rumo * 6.0f;
                    Grossa(l, onde, ponta - rumo * kPonta, kTraco, cor);
                    PontaDeSeta(l, ponta, rumo, kPonta, cor);
                }
                l.Clarear(c.meio, 30.0f, campo.Cor(130));
                Circulo(l, c.meio, 6.0f, kBranco, 10);
            }
            for (const Choque& b : mChoques) Clarao(l, b.onde, kChoque, b.idade / kVidaDoChoque, campo.Cor());
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return kRitmo.EmT(Agora());
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &kRitmo; }

    private:
        struct Corredor {
            const BossProjectile* tiro = nullptr;   ///< so a chave: nunca seguido
            float idade = 0.0f;
            float desde = 0.0f;   ///< relogio da luta
            Vector2 onde;         ///< o centro, correndo
        };
        struct Corrida {
            Corredor a;
            Corredor b;
            Vector2 meio;
            bool acabou = false;
        };

        /// Os mais perto do aluno que o machucariam (os da classe dele passam por ele) largam, em pares,
        /// para o meio de cada par. O par que se encontraria em cima do aluno nao larga.
        void Largar(Campo& campo, const std::vector<BossProjectile*>& todos, const float agora) {
            std::vector<BossProjectile*> soltos;
            for (BossProjectile* p : todos) {
                if (p->Classe() < 0 || p->Classe() != campo.aluno.Classe()) soltos.push_back(p);
            }
            std::vector<Vector2> onde;
            onde.reserve(soltos.size());
            for (const BossProjectile* p : soltos) onde.push_back(CentroDe(*p));
            const Vector2 c = campo.Centro();
            const auto* colisor = campo.aluno.GetComponent<CircleColliderComponent>();
            const float raioDoAluno = colisor ? colisor->GetRadius() : 0.0f;
            const std::vector<std::size_t> correm = Correm(c, onde);
            std::vector<Vector2> deles;
            for (const std::size_t k : correm) deles.push_back(onde[k]);
            bool largou = false;
            for (const auto& [i, j] : Pares(deles)) {
                BossProjectile* a = soltos[correm[i]];
                BossProjectile* b = soltos[correm[j]];
                if (Correndo(a) || Correndo(b)) continue;
                const Vector2 meio = (deles[i] + deles[j]) * 0.5f;
                if (Cruza(deles[i], meio, c, raioDoAluno + Raio(*a) + kFolgaDoAluno) ||
                    Cruza(deles[j], meio, c, raioDoAluno + Raio(*b) + kFolgaDoAluno)) {
                    continue;
                }
                mCorridas.push_back({{a, a->TempoDeVida(), agora, deles[i]}, {b, b->TempoDeVida(), agora, deles[j]}, meio});
                largou = true;
            }
            if (largou) campo.Tocar("toque.wav", 35);
        }

        [[nodiscard]] bool Correndo(const BossProjectile* p) const {
            return std::any_of(mCorridas.begin(), mCorridas.end(),
                               [&](const Corrida& c) { return c.a.tiro == p || c.b.tiro == p; });
        }

        /// O tiro que corre entre os vivos deste quadro, se ainda e o mesmo (a idade bate).
        static BossProjectile* Achar(const Corredor& c, const std::vector<BossProjectile*>& soltos, const float agora) {
            for (BossProjectile* p : soltos) {
                if (p != c.tiro) continue;
                const float esperada = c.idade + (agora - c.desde);
                return std::fabs(p->TempoDeVida() - esperada) <= kFolgaDaIdade ? p : nullptr;
            }
            return nullptr;
        }

        struct Choque {
            Vector2 onde;
            float idade = 0.0f;
        };

        Carimbo mCarimbo;
        int mVezes = 0;
        float mPasso = 0.0f;
        std::vector<Corrida> mCorridas;
        std::vector<Choque> mChoques;
    };
}

    std::unique_ptr<Poder> CriarCondicaoDeCorrida(Campo& campo) { return std::make_unique<CondicaoDeCorrida>(campo); }
}
