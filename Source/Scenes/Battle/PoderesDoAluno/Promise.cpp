//
// A Promise (INF 321, o Lucas) valendo na luta: uma Duvida em cada quatro e uma promessa - voa um pouco
// e para no ar, pendente, por 0,6 s (e ja derruba o que encostar); resolvida, sai duas vezes mais
// rapida, no professor.
//

#include "Campo.h"

#include <algorithm>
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
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF321.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Promise;

    /// A fase da promessa (ha outro Fase no jogo, o das fases do professor).
    using Momento = Aprendizados::Promise::Fase;

    /// O raio do anel de espera em volta da pendente (px).
    constexpr float kAnel = 19.0f;
    constexpr float kGrossura = 3.0f;
    /// Resolvida, um clarao de onde ela sai: quanto dura (s) e ate onde abre (px).
    constexpr float kVidaDoClarao = 0.35f;
    constexpr float kClarao = 40.0f;
    /// O ".then()" aparece no maximo uma vez a cada tanto (s): com muitas promessas, nao fica na tela.
    constexpr float kEntreCarimbos = 2.0f;

    Vector2 CentroDe(const Actor& quem) {
        const auto* colisor = quem.GetComponent<CircleColliderComponent>();
        return colisor ? colisor->GetCenter() : quem.GetPosition();
    }

    class Promise final : public Poder {
    public:
        explicit Promise(Campo& campo) : mCarimbo(campo), mPendente(campo.Texto(15, 80)) {
            mPendente->SetText("pending");
            mPendente->SetColor(ParaVector3(Campo::Cor()));
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            for (Resolvida& r : mResolvidas) r.idade += deltaTime;
            mResolvidas.erase(std::remove_if(mResolvidas.begin(), mResolvidas.end(),
                                             [](const Resolvida& r) { return r.idade > kVidaDoClarao; }),
                              mResolvidas.end());
            ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
            if (!gerente) return;
            const float t = Agora();
            // As Duvidas novas do aluno (as dele e as dos outros poderes): a quarta de cada quatro promete.
            std::unordered_set<std::uint64_t> vivas;
            for (const auto& tiro : gerente->GetPlayerProjectiles()) {
                if (!tiro || tiro->GetState() != ActorState::Active || tiro->Dono() != &campo.aluno) continue;
                if (tiro->Murchando()) continue;
                vivas.insert(tiro->Id());
                // A que outro poder ja segura (Campo::Prender) conta, mas fica com ele.
                if (mVistas.insert(tiro->Id()).second && Promete(mDuvidas++) && campo.Prender(tiro->Id())) {
                    mPendentes[tiro->Id()] = t;
                    mUltima = tiro->Id();
                }
                const auto it = mPendentes.find(tiro->Id());
                if (it == mPendentes.end()) continue;
                auto* corpo = tiro->GetComponent<RigidBodyComponent>();
                if (!corpo) continue;
                const Momento fase = EmQue(t - it->second);
                if (fase == Momento::Voando) continue;
                if (fase == Momento::Pendente) {
                    // Pendente: parada no ar.
                    corpo->SetVelocity(Vector2::Zero);
                    continue;
                }
                Resolver(campo, *tiro, *corpo);
                campo.Soltar(it->first);
                mPendentes.erase(it);
            }
            for (auto it = mVistas.begin(); it != mVistas.end();) {
                it = vivas.count(*it) ? std::next(it) : mVistas.erase(it);
            }
            for (auto it = mPendentes.begin(); it != mPendentes.end();) {
                if (vivas.count(it->first)) {
                    ++it;
                    continue;
                }
                campo.Soltar(it->first);
                it = mPendentes.erase(it);
            }
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
            bool rotulo = false;
            const float t = Agora();
            if (gerente && !mPendentes.empty()) {
                for (const auto& tiro : gerente->GetPlayerProjectiles()) {
                    if (!tiro) continue;
                    const auto it = mPendentes.find(tiro->Id());
                    if (it == mPendentes.end() || EmQue(t - it->second) == Momento::Voando) continue;
                    // O anel de espera: um arco que gira e fecha ate resolver.
                    const Vector2 c = tiro->GetPosition();
                    const float u = std::min(1.0f, (t - it->second - kVoo) / kPendente);
                    const float giro = t * 9.0f;
                    constexpr int kPassos = 14;
                    for (int k = 0; k < kPassos; ++k) {
                        const float a0 = giro + Math::TwoPi * u * static_cast<float>(k) / kPassos;
                        const float a1 = giro + Math::TwoPi * u * static_cast<float>(k + 1) / kPassos;
                        Grossa(l, c + Vector2(Math::Cos(a0), Math::Sin(a0)) * kAnel,
                               c + Vector2(Math::Cos(a1), Math::Sin(a1)) * kAnel, kGrossura, Campo::Cor(230));
                    }
                    l.Clarear(c, 1.6f * kAnel, Campo::Cor(static_cast<Uint8>(40.0f + 110.0f * u)));
                    if (tiro->Id() == mUltima) {
                        mPendente->GetOwner()->SetPosition(c + Vector2(0.0f, -kAnel - 12.0f));
                        rotulo = true;
                    }
                }
            }
            for (const Resolvida& r : mResolvidas) Clarao(l, r.onde, kClarao, r.idade / kVidaDoClarao, kBranco);
            mPendente->SetIsVisible(rotulo);
        }

        /// Enchendo a cada Duvida ate a quarta; acesa enquanto ha promessa no ar.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            if (!mPendentes.empty()) return {true, 1.0f};
            return {false, static_cast<float>(mDuvidas % kCadaQuantas) / static_cast<float>(kCadaQuantas - 1)};
        }

        /// Agir agora (a compilacao, S12): a proxima Duvida ja promete.
        void AgirAgora(Campo& /*campo*/) override {
            while (!Promete(mDuvidas)) ++mDuvidas;
        }

    private:
        /// Resolvida: no professor mais perto, kFator vezes mais rapida (o teto do corpo sobe junto).
        void Resolver(Campo& campo, PlayerProjectile& tiro, RigidBodyComponent& corpo) {
            const Vector2 de = tiro.GetPosition();
            Vector2 rumo(0.0f, -1.0f);
            if (const Boss* professor = campo.ProfessorMaisPerto(de)) {
                const Vector2 ate = CentroDe(*professor) - de;
                if (ate.LengthSq() > 1.0f) {
                    rumo = ate;
                    rumo.Normalize();
                }
            }
            const float rapidez = kFator * PlayerProjectile::kVelocidade;
            corpo.DefinirVelocidadeMaxima(rapidez);
            corpo.SetVelocity(rumo * rapidez);
            if (Agora() - mCarimbado >= kEntreCarimbos) {
                mCarimbo.Bater(".then()", de + Vector2(0.0f, -kAnel - 12.0f), kBranco);
                mCarimbado = Agora();
            }
            mResolvidas.push_back({de, 0.0f});
            Agiu();
        }

        struct Resolvida {
            Vector2 onde;
            float idade = 0.0f;
        };

        Carimbo mCarimbo;
        std::vector<Resolvida> mResolvidas;
        DrawTextComponent* mPendente = nullptr;
        std::unordered_set<std::uint64_t> mVistas;
        int mDuvidas = 0;
        /// As promessas no ar, e desde quando (relogio do poder): voando, e depois pendentes.
        std::unordered_map<std::uint64_t, float> mPendentes;
        /// Quando foi o ultimo ".then()" (relogio do poder).
        float mCarimbado = -kEntreCarimbos;
        /// A pendente mais nova: o "pending" vai nela.
        std::uint64_t mUltima = 0;
    };
}

    std::unique_ptr<Poder> CriarPromise(Campo& campo) { return std::make_unique<Promise>(campo); }
}
