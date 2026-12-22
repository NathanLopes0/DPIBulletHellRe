//
// A mutacao (INF 491, a Sabrina) como agravante: de tempos em tempos, alguns tiros do chefe ja no ar mudam
// de tipo - ficam maiores, mais rapidos, ou se dividem em dois -, como individuos de um algoritmo genetico.
// So mudam os que estao longe dos alunos, e cada tiro muda uma vez so.
//

#include "AgravanteEmCampo.h"

#include <algorithm>
#include <array>
#include <unordered_map>
#include <utility>
#include <vector>

#include "../Battle.h"
#include "../PoderesDoAluno/Campo.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"

namespace Agravantes {
namespace {

    namespace M = Mutacao;

    constexpr SDL_Color kMutou{120, 230, 140, 255};
    /// O lugar da mutacao fica marcado por tanto (s), num anel deste raio (px).
    constexpr float kMarca = 0.5f;
    constexpr float kRaio = 16.0f;
    /// A letra de cada filho, em rodizio.
    constexpr std::array<const char*, 4> kBases{"A", "C", "G", "T"};
    /// Abaixo desta rapidez (px/s), o tiro conta como parado.
    constexpr float kAndando = 20.0f;

    class MutacaoEmCampo final : public Agravante {
    public:
        MutacaoEmCampo(const int nivel, std::vector<Player*> alunos)
            : mNivel(Nivel(nivel)), mAlunos(std::move(alunos)) {}

        void Atualizar(PoderesDoAluno::Campo& campo, const float /*deltaTime*/) override {
            const float agora = campo.Relogio();
            while (!mMarcas.empty() && agora - mMarcas.front().quando > kMarca) mMarcas.erase(mMarcas.begin());

            // Os que ja mudaram, pela idade (o pool reusa o endereco com um tiro mais novo).
            const std::vector<BossProjectile*> soltos = campo.TirosSoltos();
            std::unordered_map<const BossProjectile*, float> mudaram;
            for (BossProjectile* tiro : soltos) {
                const auto antes = mMudaram.find(tiro);
                if (antes != mMudaram.end() && tiro->TempoDeVida() >= antes->second) mudaram.emplace(*antes);
            }
            mMudaram = std::move(mudaram);

            if (agora < M::Periodo(mNivel) * static_cast<float>(mVez + 1)) return;
            const int vez = mVez++;
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            std::vector<BossProjectile*> candidatos;
            for (BossProjectile* tiro : soltos) {
                const auto* corpo = tiro->GetComponent<RigidBodyComponent>();
                // O parado (um tiro em espera, por exemplo) nao muda: os filhos dele ficariam parados.
                if (mMudaram.count(tiro) > 0 || !corpo || corpo->GetVelocity().Length() < kAndando) continue;
                const Vector2 p = tiro->GetPosition();
                if (p.x < f.x || p.x > f.x + f.w || p.y < f.y || p.y > f.y + f.h) continue;
                // Longe dos alunos: ninguem leva um tiro que mudou em cima dele.
                const auto perto = [p](const Player* aluno) { return (p - aluno->GetPosition()).Length() < M::kLonge; };
                if (std::any_of(mAlunos.begin(), mAlunos.end(), perto)) continue;
                candidatos.push_back(tiro);
            }
            const std::vector<int> escolhidos = M::Escolher(static_cast<int>(candidatos.size()), M::Quantos(mNivel));
            for (int k = 0; k < static_cast<int>(escolhidos.size()); ++k) {
                BossProjectile* tiro = candidatos[static_cast<std::size_t>(escolhidos[static_cast<std::size_t>(k)])];
                Mudar(campo, *tiro, M::DaVez(vez, k));
                mMarcas.push_back({tiro->GetPosition(), agora});
            }
        }

        void Desenhar(PoderesDoAluno::Campo& campo) override {
            const float agora = campo.Relogio();
            for (const Marca& m : mMarcas) {
                const float t = (agora - m.quando) / kMarca;
                PoderesDoAluno::Circulo(campo.Linhas(), m.onde, kRaio * (1.0f + t),
                                        PoderesDoAluno::ComAlfa(kMutou, 1.0f - t));
            }
        }

    private:
        void Mudar(PoderesDoAluno::Campo& campo, BossProjectile& tiro, const M::Tipo tipo) {
            auto* corpo = tiro.GetComponent<RigidBodyComponent>();
            const Vector2 v = corpo->GetVelocity();
            switch (tipo) {
                case M::Tipo::Maior:
                    tiro.SetScale(tiro.GetScale() * M::kMaior);
                    break;
                case M::Tipo::MaisRapido:
                    corpo->SetVelocity(v * M::kMaisRapido);
                    break;
                case M::Tipo::Dividido:
                    // Os dois filhos nascem ja mudados: nao mudam de novo.
                    for (const float lado : {-1.0f, 1.0f}) {
                        const char* base = kBases[static_cast<std::size_t>(mContagem) % kBases.size()];
                        BossProjectile* filho = Lancar(campo.batalha, tiro.GetPosition(),
                                                       M::Girar(v, lado * M::kAngulo), mContagem, Id::Mutacao);
                        if (!filho) continue;
                        if (auto* anim = filho->GetComponent<DrawAnimatedComponent>()) anim->SetAnimation(base);
                        mMudaram[filho] = filho->TempoDeVida();
                    }
                    tiro.Kill();
                    return;
            }
            mMudaram[&tiro] = tiro.TempoDeVida();
        }

        struct Marca {
            Vector2 onde;
            float quando;
        };

        int mNivel;
        std::vector<Player*> mAlunos;
        int mVez = 0;
        int mContagem = 0;
        std::unordered_map<const BossProjectile*, float> mMudaram;
        std::vector<Marca> mMarcas;
    };
}

    std::unique_ptr<Agravante> CriarMutacao(const int nivel, std::vector<Player*> alunos) {
        return std::make_unique<MutacaoEmCampo>(nivel, std::move(alunos));
    }
}
