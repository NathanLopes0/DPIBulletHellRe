//
// A divisao e conquista (INF 332, o Arroyo) valendo na luta: uma Duvida do gatilho em cada quatro se
// divide no voo - vira duas, que viram quatro. E a Duvida do gatilho que derruba um tiro tambem se
// divide, ali, em duas que nao se dividem mais.
//

#include "Campo.h"

#include <algorithm>
#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "../Battle.h"
#include "../ProjectileManager.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Player/PlayerProjectile.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF332.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Divisao;

    /// O galho da recursao - da divisao ate a filha - e o sinal de dividir ficam na tela este tempo (s).
    constexpr float kVidaDoGalho = 0.3f;

    /// O rumo e a rapidez de um tiro (para cima, com a rapidez da Duvida, se ele esta parado).
    void RumoDe(const PlayerProjectile& tiro, Vector2& rumo, float& rapidez) {
        rumo = Vector2(0.0f, -1.0f);
        rapidez = PlayerProjectile::kVelocidade;
        if (const auto* corpo = tiro.GetComponent<RigidBodyComponent>();
            corpo && corpo->GetVelocity().LengthSq() > 1.0f) {
            rapidez = corpo->GetVelocity().Length();
            rumo = corpo->GetVelocity() * (1.0f / rapidez);
        }
    }

    /// O sinal de dividir, em traco: a barra e os dois pontos.
    void Dividir(DrawLinhasComponent& l, const Vector2 onde, const SDL_Color cor) {
        l.Acrescentar(onde + Vector2(-5.0f, 0.0f), onde + Vector2(5.0f, 0.0f), cor);
        Circulo(l, onde + Vector2(0.0f, -4.5f), 1.2f, cor, 6);
        Circulo(l, onde + Vector2(0.0f, 4.5f), 1.2f, cor, 6);
    }

    class Divisao final : public Poder {
    public:
        explicit Divisao(Campo& /*campo*/) {}

        void Atualizar(Campo& campo, const float deltaTime) override {
            for (Galho& g : mGalhos) g.idade += deltaTime;
            mGalhos.erase(std::remove_if(mGalhos.begin(), mGalhos.end(),
                                         [](const Galho& g) { return g.idade > kVidaDoGalho; }),
                          mGalhos.end());
            ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
            if (!gerente) return;
            // As vivas: pelo Id, e na ordem do gerente (a da contagem).
            std::unordered_map<std::uint64_t, PlayerProjectile*> vivas;
            std::vector<PlayerProjectile*> emOrdem;
            for (const auto& tiro : gerente->GetPlayerProjectiles()) {
                if (!tiro || tiro->GetState() != ActorState::Active || tiro->Dono() != &campo.aluno) continue;
                if (tiro->Murchando()) continue;
                vivas.emplace(tiro->Id(), tiro.get());
                emOrdem.push_back(tiro.get());
            }
            Derrubadas(campo, vivas);
            // As Duvidas novas do gatilho: a quarta de cada quatro se divide. As extras - as filhas, e as
            // dos outros poderes - nao contam: um poder nao multiplica o que o outro soltou.
            const float t = Agora();
            for (const PlayerProjectile* tiro : emOrdem) {
                if (tiro->Extra() || !mVistas.insert(tiro->Id()).second) continue;
                if (SeDivide(mDuvidas++)) mDividindo.push_back({tiro->Id(), 0, t});
            }
            for (auto it = mVistas.begin(); it != mVistas.end();) {
                it = vivas.count(*it) ? std::next(it) : mVistas.erase(it);
            }
            // Cada uma, depois de kVoo do relogio do poder, vira duas. A que outro poder segura
            // (Campo::Prender) espera: o voo dela conta de novo quando for solta.
            std::vector<Dividindo> proximas;
            for (const Dividindo& d : mDividindo) {
                const auto it = vivas.find(d.id);
                if (it == vivas.end()) continue;
                if (campo.Presa(d.id)) {
                    proximas.push_back({d.id, d.nivel, t});
                    continue;
                }
                if (t - d.desde < kVoo) {
                    proximas.push_back(d);
                    continue;
                }
                PlayerProjectile* filha = Partir(campo, *it->second);
                if (d.nivel + 1 >= kNiveis) continue;
                proximas.push_back({d.id, d.nivel + 1, t});
                if (filha) proximas.push_back({filha->Id(), d.nivel + 1, t});
            }
            mDividindo = std::move(proximas);
        }

        /// Antes das colisoes: as Duvidas do gatilho que vao passar perto de um derrubavel. Se as duas
        /// somem juntas, ela o derrubou.
        void AntesDasColisoes(Campo& campo) override {
            mPerto.clear();
            ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
            if (!gerente) return;
            std::vector<const BossProjectile*> derrubaveis;
            for (const BossProjectile* p : campo.TirosSoltos()) {
                if (p->Derrubavel() && !p->Blindado()) derrubaveis.push_back(p);
            }
            if (derrubaveis.empty()) return;
            for (const auto& tiro : gerente->GetPlayerProjectiles()) {
                if (!tiro || tiro->GetState() != ActorState::Active || tiro->Dono() != &campo.aluno) continue;
                if (tiro->Murchando() || tiro->Extra()) continue;
                for (const BossProjectile* p : derrubaveis) {
                    const auto* colisor = p->GetComponent<CircleColliderComponent>();
                    const Vector2 centro = colisor ? colisor->GetCenter() : p->GetPosition();
                    if (!tiro->AlcancaCirculo(centro, kDerrubou)) continue;
                    Vector2 rumo;
                    float rapidez = 0.0f;
                    RumoDe(*tiro, rumo, rapidez);
                    mPerto.push_back({tiro->Id(), p, centro, rumo, rapidez});
                    break;
                }
            }
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
            for (const Galho& g : mGalhos) {
                const float alfa = 1.0f - g.idade / kVidaDoGalho;
                if (g.sinal) Dividir(l, g.de + Vector2(0.0f, -12.0f), ComAlfa(kBranco, alfa));
                if (!gerente) continue;
                // O galho vai de onde ela se dividiu ate onde a filha esta.
                for (const auto& tiro : gerente->GetPlayerProjectiles()) {
                    if (!tiro || tiro->Id() != g.filha || tiro->GetState() != ActorState::Active) continue;
                    l.Acrescentar(g.de, tiro->GetPosition(), ComAlfa(Campo::Cor(), alfa));
                    break;
                }
            }
        }

        /// Enchendo a cada Duvida do gatilho ate a quarta; acesa enquanto ha galho na tela.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            if (!mGalhos.empty()) return {true, 1.0f};
            return {false, static_cast<float>(mDuvidas % kCadaQuantas) / static_cast<float>(kCadaQuantas - 1)};
        }

        /// Agir agora (a compilacao, S12): a proxima Duvida do gatilho ja se divide.
        void AgirAgora(Campo& /*campo*/) override {
            while (!SeDivide(mDuvidas)) ++mDuvidas;
        }

    private:
        /// 'tiro' se divide: ele segue no rumo de uma filha, e a outra sai dele. Devolve a outra.
        PlayerProjectile* Partir(Campo& campo, PlayerProjectile& tiro) {
            Vector2 rumo;
            float rapidez = 0.0f;
            RumoDe(tiro, rumo, rapidez);
            const auto [uma, outra] = Filhas(rumo);
            const Vector2 onde = tiro.GetPosition();
            if (auto* corpo = tiro.GetComponent<RigidBodyComponent>()) corpo->SetVelocity(uma * rapidez);
            PlayerProjectile* filha = campo.aluno.DispararExtra(onde, outra);
            if (filha) {
                if (auto* corpo = filha->GetComponent<RigidBodyComponent>()) corpo->SetVelocity(outra * rapidez);
                mGalhos.push_back({onde, filha->Id(), 0.0f, false});
            }
            mGalhos.push_back({onde, tiro.Id(), 0.0f, true});
            Agiu();
            return filha;
        }

        /// As Duvidas que iam passar perto de um derrubavel e sumiram com ele: ali saem duas, que nao se
        /// dividem mais.
        void Derrubadas(Campo& campo, const std::unordered_map<std::uint64_t, PlayerProjectile*>& vivas) {
            if (mPerto.empty()) return;
            const std::vector<BossProjectile*> soltos = campo.TirosSoltos();
            const std::unordered_set<const BossProjectile*> ainda(soltos.begin(), soltos.end());
            for (const Perto& p : mPerto) {
                if (vivas.count(p.id) || ainda.count(p.derrubavel)) continue;
                const auto [uma, outra] = Filhas(p.rumo);
                bool sinal = true;
                for (const Vector2 rumo : {uma, outra}) {
                    PlayerProjectile* filha = campo.aluno.DispararExtra(p.onde, rumo);
                    if (!filha) continue;
                    if (auto* corpo = filha->GetComponent<RigidBodyComponent>()) corpo->SetVelocity(rumo * p.rapidez);
                    mGalhos.push_back({p.onde, filha->Id(), 0.0f, sinal});
                    sinal = false;
                }
                Agiu();
            }
            mPerto.clear();
        }

        std::unordered_set<std::uint64_t> mVistas;
        int mDuvidas = 0;
        /// As que ainda vao se dividir: o nivel e desde quando (relogio do poder) voam nele.
        struct Dividindo {
            std::uint64_t id = 0;
            int nivel = 0;
            float desde = 0.0f;
        };
        std::vector<Dividindo> mDividindo;
        /// As Duvidas do gatilho que iam passar perto de um derrubavel neste quadro.
        struct Perto {
            std::uint64_t id = 0;
            const BossProjectile* derrubavel = nullptr;
            Vector2 onde;
            Vector2 rumo;
            float rapidez = 0.0f;
        };
        std::vector<Perto> mPerto;
        /// Os galhos da recursao na tela: de onde a Duvida se dividiu, qual filha, ha quanto tempo (s) e
        /// se leva o sinal de dividir (um por divisao).
        struct Galho {
            Vector2 de;
            std::uint64_t filha = 0;
            float idade = 0.0f;
            bool sinal = false;
        };
        std::vector<Galho> mGalhos;
    };
}

    std::unique_ptr<Poder> CriarDivisao(Campo& campo) { return std::make_unique<Divisao>(campo); }
}
