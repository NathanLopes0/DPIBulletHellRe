//
// A arvore de busca (INF 213, o Salles) valendo na luta: a Duvida desce ate o professor comparando.
//

#include "Campo.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <unordered_set>

#include "../Battle.h"
#include "../ProjectileManager.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Player/PlayerProjectile.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF213.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::ArvoreDeBusca;

    class ArvoreDeBusca final : public Poder {
    public:
        void Atualizar(Campo& campo, const float deltaTime) override {
            for (Galho& g : mGalhos) g.idade += deltaTime;
            mGalhos.erase(std::remove_if(mGalhos.begin(), mGalhos.end(),
                                         [](const Galho& g) { return g.idade > kVidaDoGalho; }),
                          mGalhos.end());

            ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
            if (!gerente) return;
            std::unordered_set<std::uint64_t> vivas;
            for (const auto& tiro : gerente->GetPlayerProjectiles()) {
                if (!tiro || tiro->GetState() != ActorState::Active || tiro->Murchando() || tiro->Dono() != &campo.aluno) {
                    continue;
                }
                vivas.insert(tiro->Id());
                auto [it, nova] = mBuscas.try_emplace(tiro->Id());
                Busca& b = it->second;
                if (nova) {
                    // Uma em cada duas busca; a primeira comparacao e onde ela nasce: a raiz da
                    // arvore e o aluno.
                    b.busca = Aprendizados::ArvoreDeBusca::Busca(mDuvidasVistas++);
                    if (!b.busca) continue;
                    b.ultimoNo = tiro->GetPosition();
                } else {
                    if (!b.busca || b.passo >= kPassos) continue;
                    const auto* corpo = tiro->GetComponent<RigidBodyComponent>();
                    b.subida -= std::fabs(corpo ? corpo->GetVelocity().y : 0.0f) * deltaTime;
                    if (b.subida > 0.0f) continue;
                }
                CompararEVirar(campo, *tiro, b);
                ++b.passo;
                b.subida += kAlturaDoPasso;
            }
            // As que sumiram saem da conta.
            for (auto it = mBuscas.begin(); it != mBuscas.end();) {
                it = vivas.count(it->first) ? std::next(it) : mBuscas.erase(it);
            }
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            for (const Galho& g : mGalhos) {
                const float vida = 1.0f - g.idade / kVidaDoGalho;
                const SDL_Color linha = Campo::Cor(static_cast<Uint8>(200.0f * vida));
                const SDL_Color miolo = ComAlfa(kBranco, 0.9f * vida);
                if ((g.ate - g.de).LengthSq() > 1.0f) l.Acrescentar(g.de, g.ate, linha);
                // O no: um circulo pequeno com o '<' ou o '>' da comparacao (e o '=' de quem achou).
                Circulo(l, g.ate, 6.0f, linha, 10);
                const Vector2 c = g.ate;
                if (g.sinal == 0) {
                    l.Acrescentar(c + Vector2(-3.0f, -1.5f), c + Vector2(3.0f, -1.5f), miolo);
                    l.Acrescentar(c + Vector2(-3.0f, 1.5f), c + Vector2(3.0f, 1.5f), miolo);
                } else {
                    const float s = static_cast<float>(g.sinal);
                    l.Acrescentar(c + Vector2(-2.5f * s, -3.0f), c + Vector2(2.5f * s, 0.0f), miolo);
                    l.Acrescentar(c + Vector2(2.5f * s, 0.0f), c + Vector2(-2.5f * s, 3.0f), miolo);
                }
            }
            // O galho que ainda cresce: do ultimo no ate a Duvida, so enquanto ela busca. Na folha a
            // busca acabou, e a Duvida segue sem galho.
            ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
            if (!gerente) return;
            for (const auto& tiro : gerente->GetPlayerProjectiles()) {
                if (!tiro || tiro->GetState() != ActorState::Active) continue;
                const auto it = mBuscas.find(tiro->Id());
                if (it == mBuscas.end() || !it->second.busca || it->second.passo >= kPassos) continue;
                l.Acrescentar(it->second.ultimoNo, tiro->GetPosition(), Campo::Cor(200));
            }
        }

        /// Sempre agindo: uma Duvida em cada duas busca, a luta inteira.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override { return {true, 1.0f}; }

        /// Agir agora (a compilacao, S12): a proxima Duvida ja busca.
        void AgirAgora(Campo& /*campo*/) override {
            while (!Aprendizados::ArvoreDeBusca::Busca(mDuvidasVistas)) ++mDuvidasVistas;
        }

    private:
        struct Busca {
            bool busca = false;
            int passo = 0;
            /// Quanto a Duvida ainda sobe ate a proxima comparacao (px).
            float subida = 0.0f;
            Vector2 ultimoNo;
        };
        std::unordered_map<std::uint64_t, Busca> mBuscas;
        struct Galho {
            Vector2 de;
            Vector2 ate;
            int sinal = 0;
            float idade = 0.0f;
        };
        std::vector<Galho> mGalhos;
        int mDuvidasVistas = 0;

        void CompararEVirar(Campo& campo, PlayerProjectile& duvida, Busca& b) {
            const Vector2 onde = duvida.GetPosition();
            const Boss* professor = campo.ProfessorMaisPerto(onde);
            const int sinal = Comparar(onde.x, professor ? professor->GetPosition().x : onde.x);
            mGalhos.push_back({b.ultimoNo, onde, sinal, 0.0f});
            b.ultimoNo = onde;
            if (auto* corpo = duvida.GetComponent<RigidBodyComponent>()) corpo->SetVelocity(Rumo(b.passo, sinal) * kRapidez);
        }
    };
}

    std::unique_ptr<Poder> CriarArvoreDeBusca(Campo& /*campo*/) { return std::make_unique<ArvoreDeBusca>(); }
}
