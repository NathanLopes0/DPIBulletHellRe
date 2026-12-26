//
// O vazamento de memoria (INF 340, o Luizinho) como agravante: parte dos tiros do chefe que saem do campo
// nao e liberada - volta para dentro da borda e fica boiando devagar para o meio, ate ser derrubada pelo
// aluno ou recolhida depois de um tempo. Se ninguem os desfizer, a tela vai enchendo.
// E a zona (Vazamento::Coleta) e o coletor de lixo: libera os blocos do campo com mais vazados, e leva os que
// estao la. Quem derruba o lixo em volta de si nao vira alvo da coleta.
//

#include "AgravanteEmCampo.h"

#include <algorithm>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "../Battle.h"
#include "../PoderesDoAluno/Campo.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"

namespace Agravantes {
namespace {

    namespace L = LacoInfinito;
    namespace V = Vazamento;

    constexpr SDL_Color kVazado{190, 130, 240, 255};
    constexpr float kRaio = 12.0f;
    /// O vazado que o coletor levou deixa um anel que abre por tanto (s).
    constexpr float kLevou = 0.45f;
    /// A idade do tiro (TempoDeVida) e o relogio do campo andam juntos; esta folga (s) separa o vazado
    /// de um tiro novo que o pool pos no mesmo endereco.
    constexpr float kFolga = 0.25f;

    class VazamentoEmCampo final : public Agravante {
    public:
        explicit VazamentoEmCampo(const int nivel) : mNivel(Nivel(nivel)) {}

        void Atualizar(PoderesDoAluno::Campo& campo, const float /*deltaTime*/) override {
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const float agora = campo.Relogio();
            const std::vector<BossProjectile*> soltos = campo.TirosSoltos();
            const std::unordered_set<const BossProjectile*> vivos(soltos.begin(), soltos.end());

            // Os vazados que sumiram (derrubados, ou o endereco reusado) saem da conta; os velhos, recolhidos.
            const auto acabou = [&](const Vazado& v) {
                if (vivos.count(v.tiro) == 0 || v.tiro->TempoDeVida() + kFolga < agora - v.quando) return true;
                if (agora - v.quando < V::kVida) return false;
                v.tiro->Kill();
                return true;
            };
            mVazados.erase(std::remove_if(mVazados.begin(), mVazados.end(), acabou), mVazados.end());

            std::unordered_map<const BossProjectile*, float> vistos;
            for (BossProjectile* tiro : soltos) {
                const auto antes = mVistos.find(tiro);
                if (antes != mVistos.end() && tiro->TempoDeVida() >= antes->second) {
                    vistos.emplace(tiro, antes->second);
                    continue;
                }
                auto* corpo = tiro->GetComponent<RigidBodyComponent>();
                if (!corpo) continue;
                if (!L::Dobrar(tiro->GetPosition(), corpo->GetVelocity(), f.x, f.y, f.w, f.h)) continue;
                vistos.emplace(tiro, tiro->TempoDeVida());
                if (!V::Vaza(mNivel, mSairam++)) continue;
                if (static_cast<int>(mVazados.size()) >= V::Maximo(mNivel)) continue;
                tiro->SetPosition(V::Dentro(tiro->GetPosition(), f.x, f.y, f.w, f.h));
                corpo->SetVelocity(V::Boiar(corpo->GetVelocity(), V::Rapidez(mNivel)));
                tiro->DefinirDerrubavel(true);
                tiro->RenovarTempoDeVida();
                // Ja entrou: daqui em diante, visto com a idade nova.
                vistos[tiro] = 0.0f;
                mVazados.push_back({tiro, agora});
            }
            mVistos = std::move(vistos);
        }

        void Desenhar(PoderesDoAluno::Campo& campo) override {
            // O vazado: um anel que apaga conforme se aproxima de ser recolhido.
            const float agora = campo.Relogio();
            for (const Vazado& v : mVazados) {
                const float alfa = 0.3f + 0.5f * (1.0f - (agora - v.quando) / V::kVida);
                PoderesDoAluno::Circulo(campo.Linhas(), v.tiro->GetPosition(), kRaio,
                                        PoderesDoAluno::ComAlfa(kVazado, alfa), 10);
            }
            while (!mLevados.empty() && agora - mLevados.front().second > kLevou) mLevados.erase(mLevados.begin());
            for (const auto& [onde, quando] : mLevados) {
                const float u = (agora - quando) / kLevou;
                PoderesDoAluno::Circulo(campo.Linhas(), onde, kRaio * (1.0f + 1.5f * u),
                                        PoderesDoAluno::ComAlfa(kVazado, 0.9f * (1.0f - u)), 12);
            }
        }

        std::vector<Zona> ZonasDaVez(PoderesDoAluno::Campo& campo, const int vez, std::vector<Zona> /*padrao*/) override {
            std::vector<Vector2> onde;
            for (const Vazado& v : mVazados) onde.push_back(EmFracao(campo, v.tiro->GetPosition()));
            return V::Coleta(mNivel, V::MaisLixo(mNivel, onde, vez));
        }

        void AoValer(PoderesDoAluno::Campo& campo, const Zona& z) override {
            const auto levado = [&](const Vazado& v) {
                const Vector2 onde = v.tiro->GetPosition();
                if (!z.Contem(EmFracao(campo, onde))) return false;
                v.tiro->Kill();
                mLevados.emplace_back(onde, campo.Relogio());
                return true;
            };
            mVazados.erase(std::remove_if(mVazados.begin(), mVazados.end(), levado), mVazados.end());
        }

    private:
        static Vector2 EmFracao(PoderesDoAluno::Campo& campo, const Vector2 onde) {
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            return Vector2((onde.x - f.x) / f.w, (onde.y - f.y) / f.h);
        }

        struct Vazado {
            BossProjectile* tiro;
            float quando;
        };

        int mNivel;
        int mSairam = 0;
        std::unordered_map<const BossProjectile*, float> mVistos;
        std::vector<Vazado> mVazados;
        /// Onde e quando o coletor levou cada um.
        std::vector<std::pair<Vector2, float>> mLevados;
    };
}

    std::unique_ptr<Agravante> CriarVazamento(const int nivel) { return std::make_unique<VazamentoEmCampo>(nivel); }
}
