//
// O ponteiro (INF 110, o Andre) valendo na luta: uma Duvida do gatilho em cada cinco sabe onde esta o
// ultimo alvo que o aluno acertou. Se foi o professor (&prof), voa atras dele, virando ate 240 graus por
// segundo sem perder a rapidez. Se foi um derrubavel, vai no seguinte: p++.
//

#include "Campo.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <iterator>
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
#include "../../../Curso/Aprendizados/Alvos.h"
#include "../../../Curso/Aprendizados/Poderes/INF110.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Ponteiro;

    /// O "*p" aparece em ate tantos ponteiros de uma vez.
    constexpr int kRotulos = 3;
    /// A seta tracejada ate o professor: o traco, a grossura, quanto anda (px, px/s) e a ponta, e onde ela
    /// para antes dele.
    constexpr float kTraco = 7.0f;
    constexpr float kGrossura = 2.5f;
    constexpr float kAnda = 70.0f;
    constexpr float kPonta = 13.0f;
    constexpr float kAntesDoProfessor = 30.0f;
    /// A celula da memoria em volta da Duvida: a meia largura (px).
    constexpr float kCelula = 15.0f;
    /// O que vai escrito nele: o professor, ou o derrubavel seguinte.
    constexpr const char* kNoProfessor = "*p";
    constexpr const char* kNoSeguinte = "*p++";

    Vector2 CentroDe(const Actor& quem) {
        const auto* colisor = quem.GetComponent<CircleColliderComponent>();
        return colisor ? colisor->GetCenter() : quem.GetPosition();
    }

    class Ponteiro final : public Poder {
    public:
        explicit Ponteiro(Campo& campo) {
            for (DrawTextComponent*& r : mRotulos) {
                r = campo.Texto(17, 60);
                r->SetText(kNoProfessor);
                r->SetColor(ParaVector3(campo.Cor()));
            }
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
            if (!gerente) return;
            std::vector<Vector2> derrubaveis;
            for (const BossProjectile* p : campo.TirosSoltos()) {
                if (p->Derrubavel() && !p->Blindado()) derrubaveis.push_back(CentroDe(*p));
            }
            std::unordered_set<std::uint64_t> vivas;
            for (const auto& tiro : gerente->GetPlayerProjectiles()) {
                if (!tiro || tiro->GetState() != ActorState::Active || tiro->Dono() != &campo.aluno) continue;
                if (tiro->Murchando()) continue;
                vivas.insert(tiro->Id());
                // As do gatilho contam: a quinta de cada cinco e um ponteiro (ou a proxima, com a
                // compilacao). A que outro poder ja segura conta, mas fica com ele.
                if (mVistas.insert(tiro->Id()).second && !tiro->Extra()) {
                    const bool aponta = mProxima || Aponta(mDuvidas++);
                    if (aponta && campo.Prender(tiro->Id())) {
                        mPonteiros[tiro->Id()] = mUltimo;
                        // O que caiu ja nao esta la: ele comeca pelo vizinho.
                        if (mUltimo.derrubavel) Seguinte(mPonteiros[tiro->Id()], derrubaveis);
                        mProxima = false;
                        Agiu();
                    }
                }
                const auto dele = mPonteiros.find(tiro->Id());
                if (dele == mPonteiros.end()) continue;
                Seguir(campo, *tiro, dele->second, derrubaveis, deltaTime);
            }
            for (auto it = mVistas.begin(); it != mVistas.end();) {
                it = vivas.count(*it) ? std::next(it) : mVistas.erase(it);
            }
            for (auto it = mPonteiros.begin(); it != mPonteiros.end();) {
                if (vivas.count(it->first)) {
                    ++it;
                    continue;
                }
                campo.Soltar(it->first);
                it = mPonteiros.erase(it);
            }
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            int usados = 0;
            if (ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis(); gerente && !mPonteiros.empty()) {
                for (const auto& tiro : gerente->GetPlayerProjectiles()) {
                    if (!tiro || tiro->GetState() != ActorState::Active) continue;
                    const auto dele = mPonteiros.find(tiro->Id());
                    if (dele == mPonteiros.end()) continue;
                    const Alvo& alvo = dele->second;
                    const Vector2 de = tiro->GetPosition();
                    if (usados < kRotulos) {
                        const auto k = static_cast<size_t>(usados);
                        const char* texto = alvo.derrubavel ? kNoSeguinte : kNoProfessor;
                        if (mEscritos[k] != texto) {
                            mEscritos[k] = texto;
                            mRotulos[k]->SetText(texto);
                        }
                        mRotulos[k]->GetOwner()->SetPosition(de + Vector2(0.0f, -kCelula - 11.0f));
                        mRotulos[k]->SetIsVisible(true);
                        ++usados;
                    }
                    Retangulo(l, de - Vector2(kCelula, kCelula), de + Vector2(kCelula, kCelula), campo.Cor(200));
                    // A seta tracejada ate o alvo: ela sabe onde ele esta.
                    const Boss* professor = campo.ProfessorMaisPerto(de);
                    if (!alvo.derrubavel && !professor) continue;
                    Vector2 rumo = (alvo.derrubavel ? alvo.onde : CentroDe(*professor)) - de;
                    const float comprimento = rumo.Length() - (alvo.derrubavel ? 0.0f : kAntesDoProfessor);
                    if (comprimento < kCelula + 2.0f * kPonta) continue;
                    rumo.Normalize();
                    const Vector2 ponta = de + rumo * comprimento;
                    Tracejado(l, de + rumo * (kCelula + 6.0f), ponta - rumo * kPonta, kTraco, campo.Relogio() * kAnda,
                              kGrossura, campo.Cor(170));
                    PontaDeSeta(l, ponta, rumo, kPonta, campo.Cor(220));
                }
            }
            for (int k = usados; k < kRotulos; ++k) mRotulos[static_cast<size_t>(k)]->SetIsVisible(false);
        }

        /// Acesa com ponteiro no ar; sem nenhum, enchendo a cada Duvida ate a quinta.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            if (!mPonteiros.empty()) return {true, 1.0f};
            return {false, static_cast<float>(mDuvidas % kCadaQuantas) / static_cast<float>(kCadaQuantas - 1)};
        }

        /// Agir agora (a compilacao, S12): a proxima ja e um ponteiro.
        void AgirAgora(Campo& /*campo*/) override { mProxima = true; }

        void AoAcertarOProfessor(Campo& /*campo*/) override { mUltimo = {}; }
        void AoDerrubar(Campo& /*campo*/, const Vector2 onde) override { mUltimo = {true, onde}; }

    private:
        /// Para onde um ponteiro aponta: o professor, ou um derrubavel e onde ele esta.
        struct Alvo {
            bool derrubavel = false;
            Vector2 onde;
        };

        /// p++: o derrubavel mais perto de onde estava o alvo. Sem vizinho, o professor.
        static void Seguinte(Alvo& alvo, const std::vector<Vector2>& derrubaveis) {
            const int k = Aprendizados::Alvos::MaisPerto(alvo.onde, derrubaveis, kVizinho);
            alvo = k < 0 ? Alvo{} : Alvo{true, derrubaveis[static_cast<size_t>(k)]};
        }

        static void Seguir(Campo& campo, PlayerProjectile& tiro, Alvo& alvo, const std::vector<Vector2>& derrubaveis,
                           const float deltaTime) {
            auto* corpo = tiro.GetComponent<RigidBodyComponent>();
            if (!corpo) return;
            if (alvo.derrubavel) {
                // O alvo andou um pouco; se sumiu, o seguinte.
                const int k = Aprendizados::Alvos::MaisPerto(alvo.onde, derrubaveis, kMesmo);
                if (k >= 0) alvo.onde = derrubaveis[static_cast<size_t>(k)];
                else Seguinte(alvo, derrubaveis);
            }
            if (alvo.derrubavel) {
                // Pequeno e perto: a mira e na hora, sem a curva.
                Vector2 rumo = alvo.onde - tiro.GetPosition();
                if (rumo.LengthSq() < 1.0f) return;
                rumo.Normalize();
                corpo->SetVelocity(rumo * corpo->GetVelocity().Length());
                return;
            }
            const Boss* professor = campo.ProfessorMaisPerto(tiro.GetPosition());
            if (!professor) return;
            corpo->SetVelocity(Virar(corpo->GetVelocity(), CentroDe(*professor) - tiro.GetPosition(), deltaTime));
        }

        std::array<DrawTextComponent*, kRotulos> mRotulos{};
        std::array<const char*, kRotulos> mEscritos{};
        std::unordered_set<std::uint64_t> mVistas;
        std::unordered_map<std::uint64_t, Alvo> mPonteiros;
        /// O ultimo alvo que o aluno acertou.
        Alvo mUltimo;
        int mDuvidas = 0;
        bool mProxima = false;
    };
}

    std::unique_ptr<Poder> CriarPonteiro(Campo& campo) { return std::make_unique<Ponteiro>(campo); }
}
