//
// O RPC (INF 310, o Vitor) valendo na luta: uma Duvida do gatilho em cada seis e uma chamada remota -
// some do aluno e aparece a 120 px do professor, entre ele e o aluno, ja voando para ele.
//

#include "Campo.h"

#include <algorithm>
#include <cstdint>
#include <optional>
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
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF310.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Rpc;

    /// O tracejado da rede: o traco e o passo (px).
    constexpr float kTraco = 6.0f;
    constexpr float kPasso = 13.0f;

    Vector2 CentroDe(const Actor& quem) {
        const auto* colisor = quem.GetComponent<CircleColliderComponent>();
        return colisor ? colisor->GetCenter() : quem.GetPosition();
    }

    class Rpc final : public Poder {
    public:
        explicit Rpc(Campo& campo) : mSai(campo), mChega(campo) {}

        void Atualizar(Campo& /*campo*/, const float deltaTime) override {
            mSai.Andar(deltaTime);
            mChega.Andar(deltaTime);
            for (Rede& r : mRedes) r.idade += deltaTime;
            mRedes.erase(std::remove_if(mRedes.begin(), mRedes.end(), [](const Rede& r) { return r.idade > kRede; }),
                         mRedes.end());
        }

        /// Logo antes das colisoes, depois de todos os poderes andarem: a Duvida que outro ja pegou neste
        /// quadro (o ponteiro, o return, a preguicosa...) fica com ele, seja qual for a ordem do caderno.
        void AntesDasColisoes(Campo& campo) override {
            ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
            if (!gerente) return;
            std::unordered_set<std::uint64_t> vivas;
            for (const auto& tiro : gerente->GetPlayerProjectiles()) {
                if (!tiro || tiro->GetState() != ActorState::Active || tiro->Dono() != &campo.aluno) continue;
                if (tiro->Murchando()) continue;
                vivas.insert(tiro->Id());
                // As do gatilho contam: a sexta de cada seis e remota (ou a proxima, com a compilacao).
                if (!mVistas.insert(tiro->Id()).second || tiro->Extra()) continue;
                const bool remota = mProxima || Remota(mDuvidas++);
                if (remota && Chamar(campo, *tiro)) mProxima = false;
            }
            for (auto it = mVistas.begin(); it != mVistas.end();) {
                it = vivas.count(*it) ? std::next(it) : mVistas.erase(it);
            }
        }

        void Desenhar(Campo& campo) override {
            // A rede: o tracejado de onde ela sumiu ate onde apareceu, sumindo.
            DrawLinhasComponent& l = campo.Linhas();
            for (const Rede& r : mRedes) {
                Vector2 rumo = r.ate - r.de;
                const float comprimento = rumo.Length();
                if (comprimento < 1.0f) continue;
                rumo.Normalize();
                const SDL_Color cor = ComAlfa(Campo::Cor(), 1.0f - r.idade / kRede);
                for (float s = 0.0f; s + kTraco < comprimento; s += kPasso) {
                    l.Acrescentar(r.de + rumo * s, r.de + rumo * (s + kTraco), cor);
                }
            }
        }

        /// Acesa com a rede no ar; sem ela, enchendo a cada Duvida ate a sexta.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            if (!mRedes.empty()) return {true, 1.0f - mRedes.back().idade / kRede};
            return {false, static_cast<float>(mDuvidas % kCadaQuantas) / static_cast<float>(kCadaQuantas - 1)};
        }

        /// Agir agora (a compilacao, S12): a proxima ja e remota.
        void AgirAgora(Campo& /*campo*/) override { mProxima = true; }

    private:
        struct Rede {
            Vector2 de;
            Vector2 ate;
            float idade = 0.0f;
        };

        /// A chamada remota: a Duvida some e aparece perto do professor, voando para ele. Sem professor,
        /// com o aluno ja perto dele, ou com a Duvida nas maos de outro poder, ela segue como esta.
        bool Chamar(Campo& campo, PlayerProjectile& tiro) {
            const Boss* professor = campo.ProfessorMaisPerto(tiro.GetPosition());
            if (!professor) return false;
            const Vector2 alvo = CentroDe(*professor);
            const Vector2 de = tiro.GetPosition();
            const std::optional<Vector2> onde = Onde(de, alvo);
            if (!onde || !campo.Prender(tiro.Id())) return false;
            // O salto nao varre o caminho: ela nao acerta o que ficou entre o aluno e o professor.
            tiro.Saltar(*onde);
            if (auto* corpo = tiro.GetComponent<RigidBodyComponent>()) {
                const float atual = corpo->GetVelocity().Length();
                const float rapidez = atual > 1.0f ? atual : PlayerProjectile::kVelocidade;
                Vector2 rumo = alvo - *onde;
                rumo.Normalize();
                corpo->SetVelocity(rumo * rapidez);
            }
            campo.Soltar(tiro.Id());
            mRedes.push_back({de, *onde, 0.0f});
            mSai.Bater("rpc()", de + Vector2(0.0f, -22.0f), Campo::Cor());
            mChega.Bater("200 OK", *onde + Vector2(0.0f, 24.0f), Campo::Cor());
            campo.Tocar("toque.wav", 30);
            return true;
        }

        Carimbo mSai;
        Carimbo mChega;
        std::vector<Rede> mRedes;
        std::unordered_set<std::uint64_t> mVistas;
        int mDuvidas = 0;
        bool mProxima = false;
    };
}

    std::unique_ptr<Poder> CriarRpc(Campo& campo) { return std::make_unique<Rpc>(campo); }
}
