//
// O algoritmo guloso (INF 332, o Arroyo) valendo na luta: uma Duvida em cada tres e gulosa - a cada
// instante ela vira para o derrubavel mais perto dela, ate 260 px; sem nenhum a vista, vai no professor.
//

#include "Campo.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "../Battle.h"
#include "../ProjectileManager.h"
#include "../../../Actors/Actor.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Player/PlayerProjectile.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF332.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Guloso;

    /// O caminho ate o alvo: o traco, a grossura e quanto anda (px, px/s).
    constexpr float kTraco = 6.0f;
    constexpr float kGrossura = 2.5f;
    constexpr float kAnda = 90.0f;
    /// A mira no derrubavel: quatro cantos a isto do centro, cada um com este braco (px), pulsando.
    constexpr float kMira = 17.0f;
    constexpr float kBraco = 8.0f;
    constexpr float kPulso = 10.0f;

    Vector2 CentroDe(const Actor& quem) {
        const auto* colisor = quem.GetComponent<CircleColliderComponent>();
        return colisor ? colisor->GetCenter() : quem.GetPosition();
    }

    class Guloso final : public Poder {
    public:
        explicit Guloso(Campo& campo) : mMin(campo.Texto(16, 40)) {
            mMin->SetText("min");
            mMin->SetColor(ParaVector3(kBranco));
        }

        void Atualizar(Campo& campo, float /*deltaTime*/) override {
            ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
            if (!gerente) return;
            // Os derrubaveis a vista: os soltos que uma Duvida derruba.
            std::vector<Vector2> derrubaveis;
            for (const BossProjectile* p : campo.TirosSoltos()) {
                if (p->Derrubavel() && !p->Blindado()) derrubaveis.push_back(CentroDe(*p));
            }
            // As Duvidas novas do aluno (as dele e as dos outros poderes): a terceira de cada tres e gulosa.
            std::unordered_set<std::uint64_t> vivas;
            for (const auto& tiro : gerente->GetPlayerProjectiles()) {
                if (!tiro || tiro->GetState() != ActorState::Active || tiro->Dono() != &campo.aluno) continue;
                if (tiro->Murchando()) continue;
                vivas.insert(tiro->Id());
                if (mVistas.insert(tiro->Id()).second && Gulosa(mDuvidas++)) {
                    mGulosas[tiro->Id()] = Escolha{};
                    mUltima = tiro->Id();
                    Agiu();
                }
                const auto it = mGulosas.find(tiro->Id());
                if (it == mGulosas.end()) continue;
                // A que outro poder segura (Campo::Prender: a promessa no ar, a que gira no CSS) nao vira.
                if (campo.Presa(tiro->Id())) {
                    it->second = Escolha{tiro->GetPosition(), tiro->GetPosition(), false};
                    continue;
                }
                Seguir(campo, *tiro, derrubaveis, it->second);
            }
            for (auto it = mVistas.begin(); it != mVistas.end();) {
                it = vivas.count(*it) ? std::next(it) : mVistas.erase(it);
            }
            for (auto it = mGulosas.begin(); it != mGulosas.end();) {
                it = vivas.count(it->first) ? std::next(it) : mGulosas.erase(it);
            }
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            bool rotulo = false;
            for (const auto& [id, e] : mGulosas) {
                // A escolha da vez: o tracejado ate o alvo, mais forte no derrubavel.
                Vector2 rumo = e.ate - e.de;
                const float distancia = rumo.Length();
                if (distancia < 1.0f) continue;
                rumo = rumo * (1.0f / distancia);
                const SDL_Color cor = e.derrubavel ? Campo::Cor(220) : Campo::Cor(130);
                Tracejado(l, e.de, e.ate, kTraco, campo.Relogio() * kAnda, kGrossura, cor);
                if (!e.derrubavel) continue;
                l.Clarear(e.ate, 2.0f * kMira, Campo::Cor(110));
                const float r = kMira + 2.5f * std::sin(campo.Relogio() * kPulso);
                for (const float x : {-1.0f, 1.0f}) {
                    for (const float y : {-1.0f, 1.0f}) {
                        const Vector2 canto = e.ate + Vector2(x * r, y * r);
                        Grossa(l, canto, canto - Vector2(x * kBraco, 0.0f), kGrossura, Campo::Cor());
                        Grossa(l, canto, canto - Vector2(0.0f, y * kBraco), kGrossura, Campo::Cor());
                    }
                }
                if (id == mUltima) {
                    mMin->GetOwner()->SetPosition(e.ate + Vector2(0.0f, -32.0f));
                    rotulo = true;
                }
            }
            mMin->SetIsVisible(rotulo);
        }

        /// Enchendo a cada Duvida ate a terceira; acesa enquanto ha gulosa no ar.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            if (!mGulosas.empty()) return {true, 1.0f};
            return {false, static_cast<float>(mDuvidas % kCadaQuantas) / static_cast<float>(kCadaQuantas - 1)};
        }

        /// Agir agora (a compilacao, S12): a proxima Duvida ja e gulosa.
        void AgirAgora(Campo& /*campo*/) override {
            while (!Gulosa(mDuvidas)) ++mDuvidas;
        }

    private:
        /// O que a gulosa escolheu no quadro: de onde, para onde, e se e um derrubavel.
        struct Escolha {
            Vector2 de;
            Vector2 ate;
            bool derrubavel = false;
        };

        /// A gulosa vira, na mesma rapidez, para o melhor de agora.
        static void Seguir(const Campo& campo, PlayerProjectile& tiro, const std::vector<Vector2>& derrubaveis,
                           Escolha& e) {
            auto* corpo = tiro.GetComponent<RigidBodyComponent>();
            if (!corpo) return;
            e.de = tiro.GetPosition();
            const int alvo = Alvo(e.de, derrubaveis);
            e.derrubavel = alvo >= 0;
            if (e.derrubavel) {
                e.ate = derrubaveis[static_cast<std::size_t>(alvo)];
            } else if (const Boss* professor = campo.ProfessorMaisPerto(e.de)) {
                e.ate = CentroDe(*professor);
            } else {
                e.ate = e.de;
                return;
            }
            Vector2 rumo = e.ate - e.de;
            if (rumo.LengthSq() < 1.0f) return;
            rumo.Normalize();
            const float rapidez = corpo->GetVelocity().Length();
            corpo->SetVelocity(rumo * (rapidez > 1.0f ? rapidez : PlayerProjectile::kVelocidade));
        }

        DrawTextComponent* mMin = nullptr;
        std::unordered_set<std::uint64_t> mVistas;
        int mDuvidas = 0;
        std::unordered_map<std::uint64_t, Escolha> mGulosas;
        /// A gulosa mais nova: o "min" vai no alvo dela.
        std::uint64_t mUltima = 0;
    };
}

    std::unique_ptr<Poder> CriarGuloso(Campo& campo) { return std::make_unique<Guloso>(campo); }
}
