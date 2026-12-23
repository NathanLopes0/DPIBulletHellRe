//
// Os agentes (INF 420, o Julio) valendo na luta: dois agentes voam com o aluno e atiram sozinhos, cada um
// com o seu objetivo - um ataca o professor, e o outro defende o aluno do que da para derrubar.
//

#include "Campo.h"

#include <algorithm>
#include <array>
#include <memory>
#include <optional>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Actor.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Player/PlayerProjectile.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Alvos.h"
#include "../../../Curso/Aprendizados/Poderes/INF250.h"
#include "../../../Curso/Aprendizados/Poderes/INF420.h"
#include "../../../Motor/CaminhosArquivo.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Agentes;

    /// Os agentes da fase do Julio: a folha dos tokens, a mesma do poder dele de orientador
    /// (PoderEmCampo, Agentes).
    constexpr const char* kFolha = "Teachers/Projectiles/DPIBHJulioToken";
    constexpr float kEscala = 1.3f;
    /// Entre os dois, o segundo pensa um pouco depois do primeiro: os tiros nao saem juntos (s).
    constexpr float kDefasagem = kEntreTiros / 2.0f;
    /// A mira do defensor em volta do alvo dele, e o escudo em volta dele (px).
    constexpr float kMira = 16.0f;
    constexpr float kEscudo = 27.0f;

    class Agentes final : public Poder {
    public:
        explicit Agentes(Campo& campo) : mCarimbo(campo) {
            for (Actor*& figura : mFiguras) {
                auto agente = std::make_unique<Actor>(&campo.batalha);
                agente->SetScale(0.0f);
                auto* anim = agente->AddComponent<DrawAnimatedComponent>(Caminhos::Asset(std::string(kFolha) + ".png"),
                                                                         Caminhos::Asset(std::string(kFolha) + ".json"),
                                                                         campo.Ordem() + 5);
                anim->AddAnimation("Anda", {8, 9, 10, 11});
                anim->SetAnimation("Anda");
                anim->SetIsVisible(false);
                figura = campo.batalha.AddActor(std::move(agente));
            }
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            const float t = Agora();
            const int vezes = kRitmo.Vezes(t);
            if (vezes > mVezes) {
                mVezes = vezes;
                for (size_t k = 0; k < mDesde.size(); ++k) mDesde[k] = kDefasagem * static_cast<float>(k);
                mCarimbo.Bater("agentes", campo.Centro() + Vector2(0.0f, -54.0f), campo.Cor());
            }
            const bool agindo = kRitmo.Agindo(t);
            const float vida = agindo ? t - kRitmo.Comeco(vezes - 1) : 0.0f;
            mAmeaca = agindo ? Ameaca(campo) : std::nullopt;
            for (size_t k = 0; k < mFiguras.size(); ++k) {
                Actor* figura = mFiguras[k];
                auto* anim = figura ? figura->GetComponent<DrawAnimatedComponent>() : nullptr;
                if (!anim) continue;
                anim->SetIsVisible(agindo);
                if (!agindo) continue;
                const Vector2 onde = campo.Centro() + Lugar(static_cast<int>(k), vida);
                figura->SetPosition(onde);
                figura->SetScale(kEscala * Tamanho(vida, kRitmo.duracao));
                // Cada um decide sozinho: pensa (o '…') e lanca uma Duvida no alvo dele.
                mDesde[k] += deltaTime;
                if (mDesde[k] < kEntreTiros || Tamanho(vida, kRitmo.duracao) < 1.0f) continue;
                mDesde[k] -= kEntreTiros;
                // O que cai anda: a mira do defensor e onde ele vai estar.
                const std::optional<Vector2> alvo =
                    Defende(k) ? std::optional(Aprendizados::Predicao::Encontro(onde, mAmeaca->onde, mAmeaca->velocidade,
                                                                                PlayerProjectile::kVelocidade))
                               : AlvoDe(campo, k, onde);
                Vector2 rumo = alvo ? *alvo - onde : Vector2(0.0f, -1.0f);
                if (rumo.LengthSq() < 1.0f) rumo = Vector2(0.0f, -1.0f);
                rumo.Normalize();
                campo.aluno.DispararExtra(onde, rumo);
            }
        }

        void Desenhar(Campo& campo) override {
            const float t = Agora();
            if (!kRitmo.Agindo(t)) return;
            DrawLinhasComponent& l = campo.Linhas();
            const float vida = t - kRitmo.Comeco(kRitmo.Vezes(t) - 1);
            const float tamanho = Tamanho(vida, kRitmo.duracao);
            for (size_t k = 0; k < mFiguras.size(); ++k) {
                if (!mFiguras[k]) continue;
                const Vector2 onde = mFiguras[k]->GetPosition();
                // Nascendo, o anel abre em volta dele.
                if (vida < kNascer * 2.0f) Circulo(l, onde, 26.0f * std::min(1.0f, vida / (kNascer * 2.0f)), campo.Cor(160), 12);
                if (tamanho < 1.0f) continue;
                // O fio fino ate o alvo dele.
                if (const std::optional<Vector2> alvo = AlvoDe(campo, k, onde)) {
                    Tracejado(l, onde, *alvo, 9.0f, 50.0f * t, 1.5f, campo.Cor(Defende(k) ? 150 : 75));
                    if (Defende(k)) Circulo(l, *alvo, kMira, campo.Cor(200), 12);
                }
                l.Clarear(onde, 30.0f, campo.Cor(90));
                // O defensor leva o escudo: um hexagono em volta dele.
                if (static_cast<int>(k) == kDefensor) Circulo(l, onde, kEscudo, campo.Cor(170), 6);
                // O '…' de quem esta pensando: um ponto a mais a cada quarto do tempo entre dois tiros.
                const int pontos = Pensando(mDesde[k]);
                for (int p = 0; p < pontos; ++p) {
                    const Vector2 c = onde + Vector2(-10.0f + 10.0f * static_cast<float>(p), -25.0f);
                    Disco(l, c, 3.0f, ComAlfa(kBranco, 0.9f));
                }
            }
        }

        /// Esperando, enche ate a proxima vez; com os agentes no ar, acesa, esvaziando.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return kRitmo.EmT(Agora());
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &kRitmo; }

    private:
        /// O derrubavel mais perto do aluno: onde esta e para onde vai.
        struct Tiro {
            Vector2 onde;
            Vector2 velocidade;
        };

        static std::optional<Tiro> Ameaca(const Campo& campo) {
            std::vector<Vector2> onde;
            std::vector<Vector2> velocidades;
            for (const BossProjectile* p : campo.TirosSoltos()) {
                if (!p->Derrubavel() || p->Blindado()) continue;
                const auto* colisor = p->GetComponent<CircleColliderComponent>();
                const auto* corpo = p->GetComponent<RigidBodyComponent>();
                onde.push_back(colisor ? colisor->GetCenter() : p->GetPosition());
                velocidades.push_back(corpo ? corpo->GetVelocity() : Vector2::Zero);
            }
            const int k = Aprendizados::Alvos::MaisPerto(campo.Centro(), onde, kVigia);
            if (k < 0) return std::nullopt;
            return Tiro{onde[static_cast<size_t>(k)], velocidades[static_cast<size_t>(k)]};
        }

        /// Se o agente 'k' esta defendendo: e o defensor, e ha o que derrubar.
        [[nodiscard]] bool Defende(const size_t k) const { return static_cast<int>(k) == kDefensor && mAmeaca.has_value(); }

        /// O alvo do agente 'k', que esta em 'onde': o derrubavel, ou o professor mais perto.
        [[nodiscard]] std::optional<Vector2> AlvoDe(const Campo& campo, const size_t k, const Vector2 onde) const {
            if (Defende(k)) return mAmeaca->onde;
            const Boss* professor = campo.ProfessorMaisPerto(onde);
            return professor ? std::optional(professor->GetPosition()) : std::nullopt;
        }

        Carimbo mCarimbo;
        std::optional<Tiro> mAmeaca;
        std::array<Actor*, kQuantos> mFiguras{};
        /// O tempo de cada um desde o ultimo tiro (s).
        std::array<float, kQuantos> mDesde{};
        int mVezes = 0;
    };
}

    std::unique_ptr<Poder> CriarAgentes(Campo& campo) { return std::make_unique<Agentes>(campo); }
}
