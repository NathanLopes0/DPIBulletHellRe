//
// O LIMIT (INF 220, o Thiago) valendo na luta: por um tempo, o professor nao passa de 16 tiros andando no
// campo. O que nasceria a mais e da proxima pagina: espera parado onde nasceu e sai quando abre vaga; no
// fim da vez, a fila que sobrou sai aos poucos.
//

#include "Campo.h"

#include <algorithm>
#include <cmath>
#include <deque>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF220.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Limit;

    /// O tiro guardado so e o mesmo se a idade bate (o pool recicla). A folga do semaforo.
    constexpr float kFolgaDaIdade = 0.15f;
    /// O anel de quem espera (px), e quantos do comeco da fila acendem: os que vao sair.
    constexpr float kAnel = 12.0f;
    constexpr std::size_t kProximos = 3;
    /// A meia largura e a meia altura da placa (px).
    const Vector2 kPlaca(52.0f, 15.0f);

    class Limit final : public Poder {
    public:
        explicit Limit(Campo& campo) : mCarimbo(campo), mPlaca(campo.Texto(20, 130)) {
            mPlaca->SetText("LIMIT " + std::to_string(kLimite));
            mPlaca->SetColor(ParaVector3(campo.Cor()));
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            mPasso = deltaTime;
            const float t = Agora();
            const int vezes = kRitmo.Vezes(t);
            if (vezes > mVezes) {
                mVezes = vezes;
                mComecando = true;
                mCarimbo.Bater("LIMIT " + std::to_string(kLimite), campo.Centro() + Vector2(0.0f, -50.0f), campo.Cor());
            }
            if (!kRitmo.Agindo(t)) mIdades.clear();
        }

        /// Depois de tudo andar no quadro, antes das colisoes: quem nasce entra na fila; quem cabe segue de
        /// onde esta, e os outros voltam para onde esperam.
        void AntesDasColisoes(Campo& campo) override {
            const bool agindo = kRitmo.Agindo(Agora());
            if (!agindo && mFila.empty()) return;
            const std::vector<BossProjectile*> soltos = campo.TirosSoltos();
            const float agora = campo.Relogio();
            const std::unordered_set<const BossProjectile*> vivos(soltos.begin(), soltos.end());
            mFila.erase(std::remove_if(mFila.begin(), mFila.end(),
                                       [&](const Espera& e) {
                                           return vivos.count(e.tiro) == 0 ||
                                                  std::fabs(e.tiro->TempoDeVida() - (e.idade + agora - e.desde)) > kFolgaDaIdade;
                                       }),
                        mFila.end());
            if (agindo) {
                std::unordered_set<const BossProjectile*> esperando;
                for (const Espera& e : mFila) esperando.insert(e.tiro);
                mAndando = 0;
                for (BossProjectile* p : soltos) {
                    if (esperando.count(p) > 0) continue;
                    // Novo: nao estava no quadro passado, ou o pool o reciclou (a idade voltou). No primeiro
                    // quadro da vez, os que ja estao no campo nao nascem.
                    const auto antes = mIdades.find(p);
                    const bool novo = !mComecando && (antes == mIdades.end() || p->TempoDeVida() < antes->second);
                    if (novo) mFila.push_back({p, p->GetPosition(), p->TempoDeVida(), agora});
                    else ++mAndando;
                }
                mComecando = false;
            } else if (mAgia) {
                mVazao.Comecar(static_cast<int>(mFila.size()));
            }
            mAgia = agindo;
            int saem = agindo ? Passam(mAndando, static_cast<int>(mFila.size())) : mVazao.Andar(mPasso);
            for (; saem > 0 && !mFila.empty(); --saem) {
                mFila.pop_front();
                ++mAndando;
            }
            for (const Espera& e : mFila) e.tiro->SetPosition(e.onde);
            mIdades.clear();
            if (!agindo) return;
            for (BossProjectile* p : soltos) mIdades[p] = p->TempoDeVida();
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            // Quem espera, num anel; os proximos da fila, acesos.
            for (std::size_t k = 0; k < mFila.size(); ++k) {
                Circulo(l, mFila[k].onde, kAnel, campo.Cor(k < kProximos ? 230 : 90), 10);
            }
            // A placa embaixo do professor enquanto vale.
            const bool agindo = kRitmo.Agindo(Agora());
            const Boss* professor = agindo ? campo.ProfessorMaisPerto(campo.Centro()) : nullptr;
            mPlaca->SetIsVisible(professor != nullptr);
            if (!professor) return;
            const auto* colisor = professor->GetComponent<CircleColliderComponent>();
            const Vector2 centro = colisor ? colisor->GetCenter() : professor->GetPosition();
            const float raio = colisor ? colisor->GetRadius() : 40.0f;
            const Vector2 placa = centro + Vector2(0.0f, raio + 24.0f);
            mPlaca->GetOwner()->SetPosition(placa + Vector2(0.0f, 3.0f));
            l.Preencher(placa - kPlaca, placa + kPlaca, campo.Cor(45));
            Retangulo(l, placa - kPlaca, placa + kPlaca, campo.Cor());
            // Os que cabem: uma casa para cada um, cheia ate onde o campo esta.
            const int cheias = std::min(kLimite, mAndando);
            const float casa = 2.0f * kPlaca.x / static_cast<float>(kLimite);
            const Vector2 fila = placa + Vector2(-kPlaca.x, kPlaca.y + 3.0f);
            for (int k = 0; k < kLimite; ++k) {
                const Vector2 de = fila + Vector2(casa * static_cast<float>(k), 0.0f);
                l.Preencher(de, de + Vector2(casa - 1.5f, 5.0f), campo.Cor(k < cheias ? 230 : 60));
            }
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return kRitmo.EmT(Agora());
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &kRitmo; }

    private:
        struct Espera {
            BossProjectile* tiro = nullptr;   ///< so vale entre os vivos do quadro, com a idade que bate
            Vector2 onde;
            float idade = 0.0f;   ///< a idade dele quando entrou na fila
            float desde = 0.0f;   ///< o relogio da luta quando entrou
        };

        Carimbo mCarimbo;
        DrawTextComponent* mPlaca = nullptr;
        int mVezes = 0;
        bool mComecando = false;
        bool mAgia = false;
        float mPasso = 0.0f;
        /// Quem espera, por ordem de chegada; e quantos andam no campo.
        std::deque<Espera> mFila;
        int mAndando = 0;
        Vazao mVazao;
        /// A idade de cada tiro no quadro passado.
        std::unordered_map<const BossProjectile*, float> mIdades;
    };
}

    std::unique_ptr<Poder> CriarLimit(Campo& campo) { return std::make_unique<Limit>(campo); }
}
