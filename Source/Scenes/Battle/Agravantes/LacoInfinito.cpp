//
// O laco infinito (INF 110, o Andre) como agravante: parte dos tiros do chefe que saem do campo da a volta
// e reaparece pela borda oposta, como num laco sem condicao de parada. Cada tiro volta uma vez so, e o que
// voltou fica marcado por um instante.
//

#include "AgravanteEmCampo.h"

#include <unordered_map>
#include <vector>

#include "../Battle.h"
#include "../PoderesDoAluno/Campo.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"

namespace Agravantes {
namespace {

    namespace L = LacoInfinito;

    constexpr SDL_Color kVolta{250, 200, 90, 255};
    /// O tiro que voltou fica marcado por tanto (s), num anel deste raio (px).
    constexpr float kMarca = 0.6f;
    constexpr float kRaio = 14.0f;

    class LacoInfinitoEmCampo final : public Agravante {
    public:
        explicit LacoInfinitoEmCampo(const int nivel) : mNivel(Nivel(nivel)) {}

        void Atualizar(PoderesDoAluno::Campo& campo, const float /*deltaTime*/) override {
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const float agora = campo.Relogio();
            // So guarda os tiros ainda soltos. A idade no momento da saida separa o tiro de um que o pool
            // reusou no mesmo endereco: o reusado e mais novo.
            std::unordered_map<const BossProjectile*, float> vistos;
            for (BossProjectile* tiro : campo.TirosSoltos()) {
                const auto antes = mVistos.find(tiro);
                if (antes != mVistos.end() && tiro->TempoDeVida() >= antes->second) {
                    vistos.emplace(tiro, antes->second);
                    continue;
                }
                const auto* corpo = tiro->GetComponent<RigidBodyComponent>();
                if (!corpo) continue;
                const auto volta = L::Dobrar(tiro->GetPosition(), corpo->GetVelocity(), f.x, f.y, f.w, f.h);
                if (!volta) continue;
                // Saiu agora: conta, e o que nao volta tambem fica visto, para nao contar de novo.
                vistos.emplace(tiro, tiro->TempoDeVida());
                if (!L::Volta(mNivel, mSairam++)) continue;
                tiro->SetPosition(*volta);
                mMarcas.push_back({tiro, *volta, agora});
            }
            mVistos = std::move(vistos);
            while (!mMarcas.empty() && agora - mMarcas.front().quando > kMarca) mMarcas.erase(mMarcas.begin());
        }

        void Desenhar(PoderesDoAluno::Campo& campo) override {
            const float agora = campo.Relogio();
            for (const Marca& m : mMarcas) {
                const float alfa = 1.0f - (agora - m.quando) / kMarca;
                // O anel segue o tiro enquanto ele estiver solto; se ja sumiu, fica onde ele entrou.
                const bool solto = mVistos.count(m.tiro) > 0;
                const Vector2 onde = solto ? m.tiro->GetPosition() : m.entrou;
                PoderesDoAluno::Circulo(campo.Linhas(), onde, kRaio, PoderesDoAluno::ComAlfa(kVolta, alfa));
            }
        }

    private:
        struct Marca {
            const BossProjectile* tiro;
            Vector2 entrou;
            float quando;
        };

        int mNivel;
        int mSairam = 0;
        std::unordered_map<const BossProjectile*, float> mVistos;
        std::vector<Marca> mMarcas;
    };
}

    std::unique_ptr<Agravante> CriarLacoInfinito(const int nivel) { return std::make_unique<LacoInfinitoEmCampo>(nivel); }
}
