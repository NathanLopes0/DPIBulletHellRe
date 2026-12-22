//
// A regressao (INF 425, o Daniel) valendo na luta: uma Duvida do gatilho em cada tres mira onde o
// professor vai estar - a reta dos lugares dele no ultimo segundo diz para onde ele vai, e ela vai la. A
// mira e uma so, quando ela sai; depois, segue reta.
//

#include "Campo.h"

#include <algorithm>
#include <cstdint>
#include <deque>
#include <optional>
#include <unordered_set>
#include <utility>
#include <vector>

#include "../Battle.h"
#include "../ProjectileManager.h"
#include "../../../Actors/Actor.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Player/PlayerProjectile.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF250.h"
#include "../../../Curso/Aprendizados/Poderes/INF425.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Regressao;

    /// O tracejado da reta: o traco, a grossura e quanto anda (px, px/s), e quanto ela segue alem do previsto.
    constexpr float kTraco = 8.0f;
    constexpr float kGrossura = 2.5f;
    constexpr float kAnda = 90.0f;
    constexpr float kAlem = 30.0f;
    /// O ponto de cada lugar do professor, e o x do previsto com a luz dele (px).
    constexpr float kPonto = 4.0f;
    constexpr float kXis = 9.0f;
    constexpr float kLuz = 30.0f;

    Vector2 CentroDe(const Actor& quem) {
        const auto* colisor = quem.GetComponent<CircleColliderComponent>();
        return colisor ? colisor->GetCenter() : quem.GetPosition();
    }

    class Regressao final : public Poder {
    public:
        explicit Regressao(Campo& /*campo*/) {}

        void Atualizar(Campo& campo, const float deltaTime) override {
            if (mMostra > 0.0f) mMostra -= deltaTime;
            Guardar(campo);
            ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
            if (!gerente) return;
            std::unordered_set<std::uint64_t> vivas;
            for (const auto& tiro : gerente->GetPlayerProjectiles()) {
                if (!tiro || tiro->GetState() != ActorState::Active || tiro->Dono() != &campo.aluno) continue;
                if (tiro->Murchando()) continue;
                vivas.insert(tiro->Id());
                // As do gatilho contam: a terceira de cada tres mira pela reta (ou a proxima, com a
                // compilacao). A que outro poder ja segura conta, mas fica com ele.
                if (!mVistas.insert(tiro->Id()).second || tiro->Extra()) continue;
                const bool mira = mProxima || Aprendizados::Regressao::Mira(mDuvidas++);
                if (mira && Mirar(campo, *tiro)) mProxima = false;
            }
            for (auto it = mVistas.begin(); it != mVistas.end();) {
                it = vivas.count(*it) ? std::next(it) : mVistas.erase(it);
            }
        }

        void Desenhar(Campo& campo) override {
            if (mMostra <= 0.0f || !mReta) return;
            DrawLinhasComponent& l = campo.Linhas();
            const float u = 1.0f - std::min(1.0f, mMostra / kVidaDaReta);
            const float alfa = 1.0f - u * u;
            // Os pontos dos ultimos lugares do professor.
            for (const auto& [t, p] : mDesenhados) Disco(l, p, kPonto, ComAlfa(Campo::Cor(), 0.7f * alfa));
            // A reta tracejada, do primeiro ponto ate alem do previsto.
            if (!mDesenhados.empty()) {
                const Vector2 de = mDesenhados.front().second;
                Vector2 rumo = mPrevisto - de;
                const float comprimento = rumo.Length();
                if (comprimento > 1.0f) {
                    rumo.Normalize();
                    Tracejado(l, de, mPrevisto + rumo * kAlem, kTraco, u * kVidaDaReta * kAnda, kGrossura,
                              ComAlfa(Campo::Cor(), 0.75f * alfa));
                }
            }
            // O x do previsto, onde a Duvida mira.
            l.Clarear(mPrevisto, kLuz, ComAlfa(Campo::Cor(), 0.6f * alfa));
            Xis(l, mPrevisto, kXis, ComAlfa(kBranco, alfa));
        }

        /// Acesa com a reta a vista; sem ela, enchendo a cada Duvida ate a terceira.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            if (mMostra > 0.0f) return {true, mMostra / kVidaDaReta};
            return {false, static_cast<float>(mDuvidas % kCadaQuantas) / static_cast<float>(kCadaQuantas - 1)};
        }

        /// Agir agora (a compilacao, S12): a proxima ja mira pela reta.
        void AgirAgora(Campo& /*campo*/) override { mProxima = true; }

    private:
        /// Um lugar do professor mais perto a cada kPasso s, os do ultimo kJanela s. Outro professor, ou
        /// ele sumindo e aparecendo, recomeca.
        void Guardar(Campo& campo) {
            const Boss* professor = campo.ProfessorMaisPerto(campo.Centro());
            const float agora = campo.Relogio();
            if (!professor) {
                mPontos.clear();
                return;
            }
            const Vector2 onde = CentroDe(*professor);
            if (professor != mProfessor ||
                (!mPontos.empty() && (onde - mPontos.back().second).Length() > Aprendizados::Predicao::kSalto * 3.0f)) {
                mProfessor = professor;
                mPontos.clear();
            }
            if (mPontos.empty() || agora - mPontos.back().first >= kPasso) mPontos.emplace_back(agora, onde);
            while (!mPontos.empty() && mPontos.front().first < agora - kJanela) mPontos.pop_front();
        }

        /// A mira: a Duvida vira para o encontro com o professor andando pela reta. Sem reta (ele parado
        /// ha pouco, ou sem professor), ou com a Duvida nas maos de outro poder, ela segue como esta.
        bool Mirar(Campo& campo, PlayerProjectile& tiro) {
            const std::vector<std::pair<float, Vector2>> pontos(mPontos.begin(), mPontos.end());
            const std::optional<Reta> reta = Ajustar(pontos, campo.Relogio());
            auto* corpo = tiro.GetComponent<RigidBodyComponent>();
            if (!reta || !corpo || campo.Presa(tiro.Id())) return false;
            const float atual = corpo->GetVelocity().Length();
            const float rapidez = atual > 1.0f ? atual : PlayerProjectile::kVelocidade;
            const Vector2 de = tiro.GetPosition();
            const Vector2 alvo = Aprendizados::Predicao::Encontro(de, reta->em, reta->velocidade, rapidez);
            Vector2 rumo = alvo - de;
            if (rumo.LengthSq() < 1.0f) return false;
            rumo.Normalize();
            corpo->SetVelocity(rumo * rapidez);
            mReta = reta;
            mPrevisto = alvo;
            mDesenhados = pontos;
            mMostra = kVidaDaReta;
            Agiu();
            return true;
        }

        std::deque<std::pair<float, Vector2>> mPontos;
        const Boss* mProfessor = nullptr;
        std::unordered_set<std::uint64_t> mVistas;
        int mDuvidas = 0;
        bool mProxima = false;
        // O que a ultima mira mostra.
        std::optional<Reta> mReta;
        Vector2 mPrevisto;
        std::vector<std::pair<float, Vector2>> mDesenhados;
        float mMostra = 0.0f;
    };
}

    std::unique_ptr<Poder> CriarRegressao(Campo& campo) { return std::make_unique<Regressao>(campo); }
}
