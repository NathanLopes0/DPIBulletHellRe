//
// O semaforo (INF 310, o Vitor) valendo na luta: a cada 15 s, P(s) - uma porta fecha acima do aluno, de
// parede a parede, por 4 s. O tiro do professor que chega nela, descendo, para e espera; passa um de cada
// vez, o primeiro que chegou. No V(s), quem ainda esperava morre de inanicao.
//

#include "Campo.h"

#include <algorithm>
#include <cmath>
#include <deque>
#include <optional>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF310.h"
#include "../../../Interface/Hud.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Semaforo;

    /// O tiro na fila: o ponteiro guardado so e o mesmo tiro se a idade bate - o pool o recicla. A mesma
    /// folga do HLT.
    constexpr float kFolgaDaIdade = 0.15f;
    /// A porta nunca fica mais perto que isto (px) do topo do campo.
    constexpr float kDoTopo = 40.0f;
    /// A meia altura da faixa da secao critica (px).
    constexpr float kMeiaFaixa = 4.0f;
    /// O que passa pisca por tanto (s).
    constexpr float kPisca = 0.45f;

    Vector2 CentroDe(const BossProjectile& p) {
        const auto* colisor = p.GetComponent<CircleColliderComponent>();
        return colisor ? colisor->GetCenter() : p.GetPosition();
    }

    class Semaforo final : public Poder {
    public:
        explicit Semaforo(Campo& campo) : mCarimbo(campo), mRotulo(campo.Texto(13, 40)) {
            mRotulo->SetText("P(s)");
            mRotulo->SetColor(ParaVector3(Campo::Cor()));
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            mPasso = deltaTime;
            for (Chave& c : mPassando) c.pisca += deltaTime;
            mPassando.erase(std::remove_if(mPassando.begin(), mPassando.end(),
                                           [](const Chave& c) { return c.pisca > kPisca; }),
                            mPassando.end());
            const float t = Agora();
            const int vezes = kRitmo.Vezes(t);
            if (vezes > mVezes) {
                // P(s): a porta fecha acima do aluno, de quando ela fecha.
                mVezes = vezes;
                const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
                mPorta = std::max(f.y + kDoTopo, campo.Centro().y - kAcima);
                mDesde = campo.Relogio();
                mFila.clear();
                mPassaram = 0;
                mCarimbo.Bater("P(s)", Vector2(campo.Centro().x, *mPorta - 24.0f), Campo::Cor());
                campo.Tocar("toque.wav", 40);
            }
            if (mPorta && !kRitmo.Agindo(t)) Abrir(campo);
        }

        /// Antes das colisoes: passa o da vez, segura a fila na porta e poe nela quem chegou. Os ponteiros
        /// guardados so servem de chave: so os tiros vivos deste quadro (Campo::TirosSoltos) sao tocados.
        void AntesDasColisoes(Campo& campo) override {
            if (!mPorta) return;
            const std::vector<BossProjectile*> soltos = campo.TirosSoltos();
            const float agora = campo.Relogio();
            // Os que morreram (ou o pool reciclou) saem da fila.
            mFila.erase(std::remove_if(mFila.begin(), mFila.end(),
                                       [&](const Chave& c) { return !Achar(c, soltos, agora); }),
                        mFila.end());
            // Passa um a cada kVez, no relogio da luta (a interrupcao alonga a porta, e nao a fila); sem
            // ninguem na fila, a vez se perde.
            const int podem = Passaram(agora - mDesde);
            if (mFila.empty()) mPassaram = podem;
            while (mPassaram < podem && !mFila.empty()) {
                Chave c = mFila.front();
                mFila.pop_front();
                c.pisca = 0.0f;
                mPassando.push_back(c);
                ++mPassaram;
            }
            // A fila fica na porta: so a posicao e tocada, e cada um segue com a velocidade dele quando passa.
            for (const Chave& c : mFila) {
                if (BossProjectile* p = Achar(c, soltos, agora)) p->SetPosition(c.posicao);
            }
            // Chega quem desceu e cruzou a porta neste quadro.
            for (BossProjectile* p : soltos) {
                if (Na(mFila, p) || Passando(p, soltos, agora)) continue;
                const auto* corpo = p->GetComponent<RigidBodyComponent>();
                if (!corpo) continue;
                const float y = CentroDe(*p).y;
                const float antes = y - corpo->GetVelocity().y * mPasso;
                if (!Chegou(antes, y, *mPorta)) continue;
                const Vector2 posicao = p->GetPosition() + Vector2(0.0f, *mPorta - y);
                p->SetPosition(posicao);
                mFila.push_back({p, p->TempoDeVida(), agora, posicao, 0.0f});
            }
        }

        void Desenhar(Campo& campo) override {
            mRotulo->SetIsVisible(mPorta.has_value());
            if (!mPorta) return;
            DrawLinhasComponent& l = campo.Linhas();
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const std::vector<BossProjectile*> soltos = campo.TirosSoltos();
            const float agora = campo.Relogio();
            // A faixa da secao critica, de parede a parede.
            const float y = *mPorta;
            l.Preencher(Vector2(f.x, y - kMeiaFaixa), Vector2(f.x + f.w, y + kMeiaFaixa), Campo::Cor(60));
            l.Acrescentar(Vector2(f.x, y - kMeiaFaixa), Vector2(f.x + f.w, y - kMeiaFaixa), Campo::Cor(200));
            l.Acrescentar(Vector2(f.x, y + kMeiaFaixa), Vector2(f.x + f.w, y + kMeiaFaixa), Campo::Cor(200));
            mRotulo->GetOwner()->SetPosition(Vector2(f.x + 80.0f, y - 16.0f));
            // A fila: um tique em cada parado; o que passa pisca.
            for (const Chave& c : mFila) {
                if (const BossProjectile* p = Achar(c, soltos, agora)) Circulo(l, CentroDe(*p), 12.0f, Campo::Cor(150), 12);
            }
            for (const Chave& c : mPassando) {
                if (std::fmod(c.pisca, 0.15f) >= 0.08f) continue;
                if (const BossProjectile* p = Achar(c, soltos, agora)) Circulo(l, CentroDe(*p), 14.0f, kBranco, 12);
            }
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return kRitmo.EmT(Agora());
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &kRitmo; }

    private:
        struct Chave {
            const BossProjectile* tiro = nullptr;   ///< so a chave: nunca seguido
            float idade = 0.0f;
            float desde = 0.0f;   ///< relogio da luta
            Vector2 posicao;      ///< onde ele espera, na porta
            float pisca = 0.0f;   ///< ha quanto passou (s)
        };

        /// V(s): a porta abre, e quem ainda esperava morre de inanicao.
        void Abrir(Campo& campo) {
            const std::vector<BossProjectile*> soltos = campo.TirosSoltos();
            const float agora = campo.Relogio();
            for (const Chave& c : mFila) {
                if (BossProjectile* p = Achar(c, soltos, agora)) {
                    campo.batalha.Faiscar(CentroDe(*p), Hud::Faisca::Dissolvido);
                    p->Kill();
                }
            }
            if (!mFila.empty()) Agiu();
            mCarimbo.Bater("V(s)", Vector2(campo.Centro().x, *mPorta - 24.0f), Campo::Cor());
            mFila.clear();
            mPorta.reset();
        }

        /// Na fila (que ja foi limpa dos mortos neste quadro).
        static bool Na(const std::deque<Chave>& fila, const BossProjectile* p) {
            return std::any_of(fila.begin(), fila.end(), [&](const Chave& c) { return c.tiro == p; });
        }

        /// Acabou de passar - e e o mesmo tiro, e nao um novo no mesmo endereco: sai da porta e nao volta
        /// para a fila.
        [[nodiscard]] bool Passando(const BossProjectile* p, const std::vector<BossProjectile*>& soltos,
                                    const float agora) const {
            return std::any_of(mPassando.begin(), mPassando.end(),
                               [&](const Chave& c) { return c.tiro == p && Achar(c, soltos, agora) == p; });
        }

        /// O tiro guardado entre os vivos deste quadro, se ainda e o mesmo (a idade bate).
        static BossProjectile* Achar(const Chave& c, const std::vector<BossProjectile*>& soltos, const float agora) {
            for (BossProjectile* p : soltos) {
                if (p != c.tiro) continue;
                const float esperada = c.idade + (agora - c.desde);
                return std::fabs(p->TempoDeVida() - esperada) <= kFolgaDaIdade ? p : nullptr;
            }
            return nullptr;
        }

        Carimbo mCarimbo;
        DrawTextComponent* mRotulo = nullptr;
        /// A altura da porta, fechada; sem ela, aberta.
        std::optional<float> mPorta;
        /// Quando ela fechou (relogio da luta).
        float mDesde = 0.0f;
        int mVezes = 0;
        int mPassaram = 0;
        float mPasso = 0.0f;
        std::deque<Chave> mFila;
        std::vector<Chave> mPassando;
    };
}

    std::unique_ptr<Poder> CriarSemaforo(Campo& campo) { return std::make_unique<Semaforo>(campo); }
}
