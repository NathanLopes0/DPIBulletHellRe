//
// O scope creep (INF 221, a Maria Lucia) como agravante: o escopo so cresce. O agravante guarda as rajadas
// que o chefe soltou em cada fase e, nas fases seguintes, as repete de onde ele estiver, mais devagar: cada
// fase traz junto os ataques das anteriores.
//

#include "AgravanteEmCampo.h"

#include <algorithm>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "../Battle.h"
#include "../PoderesDoAluno/Campo.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"

namespace Agravantes {
namespace {

    namespace S = ScopeCreep;

    constexpr SDL_Color kEscopo{240, 170, 200, 255};
    /// Um tiro desta idade (s), ou mais novo, acabou de nascer: entra na rajada do quadro.
    constexpr float kNovo = 0.1f;
    /// Abaixo desta rapidez (px/s), o tiro conta como parado.
    constexpr float kAndando = 20.0f;
    /// A repeticao fica marcada em volta do chefe por tanto (s), num anel deste raio (px).
    constexpr float kMarca = 0.6f;
    constexpr float kRaio = 40.0f;

    class ScopeCreepEmCampo final : public Agravante {
    public:
        explicit ScopeCreepEmCampo(const int nivel) : mNivel(Nivel(nivel)) {}

        void Atualizar(PoderesDoAluno::Campo& campo, const float /*deltaTime*/) override {
            Boss* chefe = campo.batalha.Chefe();
            if (!chefe || chefe->FaseAtual().empty()) return;
            const int fase = Indice(chefe->FaseAtual());
            const Vector2 deOnde = chefe->GetPosition();
            const float agora = campo.Relogio();

            if (fase != mFaseDaVez) {
                // A fase nova comeca a contar do zero; a rajada aberta fica com a fase anterior.
                Fechar();
                mFaseDaVez = fase;
                mDesde = agora;
                mVezNaFase = 0;
            }

            // Os tiros que acabaram de nascer, menos os repetidos por aqui, vao para a rajada aberta. Ela
            // fecha no primeiro quadro sem tiro novo, ou cheia: um leque sai num quadro, uma espiral em varios.
            bool nasceu = false;
            std::unordered_map<const BossProjectile*, float> vistos;
            for (BossProjectile* tiro : campo.TirosSoltos()) {
                const auto antes = mVistos.find(tiro);
                const bool visto = antes != mVistos.end() && tiro->TempoDeVida() >= antes->second;
                vistos.emplace(tiro, visto ? antes->second : tiro->TempoDeVida());
                if (visto || tiro->TempoDeVida() > kNovo || mRepetidos.count(tiro) > 0) continue;
                // O que nasce parado (a velocidade vem depois, de um movimento) nao entra: repetido, ficaria parado.
                const auto* corpo = tiro->GetComponent<RigidBodyComponent>();
                if (corpo && corpo->GetVelocity().Length() >= kAndando) {
                    mAberta.push_back({tiro->GetPosition() - deOnde, corpo->GetVelocity()});
                    nasceu = true;
                }
            }
            mVistos = std::move(vistos);
            mRepetidos.clear();
            if (!nasceu || static_cast<int>(mAberta.size()) >= S::kTiros) Fechar();

            if (fase == 0 || agora - mDesde < S::Periodo(mNivel) * static_cast<float>(mVezNaFase + 1)) return;
            ++mVezNaFase;
            const S::Rajada* repetir = mMemoria.DaVez(fase, mVez++);
            if (!repetir) return;
            for (const S::Tiro& t : *repetir) {
                if (BossProjectile* novo = Lancar(campo.batalha, deOnde + t.deOnde, t.velocidade * S::kLento, mContagem,
                                                  Id::ScopeCreep)) {
                    mRepetidos.insert(novo);
                }
            }
            mMarcada = agora;
        }

        void Desenhar(PoderesDoAluno::Campo& campo) override {
            Boss* chefe = campo.batalha.Chefe();
            const float t = campo.Relogio() - mMarcada;
            if (!chefe || mMarcada < 0.0f || t > kMarca) return;
            PoderesDoAluno::Circulo(campo.Linhas(), chefe->GetPosition(), kRaio * (1.0f + 0.5f * t / kMarca),
                                    PoderesDoAluno::ComAlfa(kEscopo, 1.0f - t / kMarca), 24);
        }

    private:
        void Fechar() {
            mMemoria.Guardar(mFaseDaVez, std::move(mAberta));
            mAberta.clear();
        }

        /// A ordem da fase: 0 para a primeira que apareceu, 1 para a segunda...
        int Indice(const std::string& nome) {
            const auto it = std::find(mFases.begin(), mFases.end(), nome);
            if (it != mFases.end()) return static_cast<int>(it - mFases.begin());
            mFases.push_back(nome);
            return static_cast<int>(mFases.size()) - 1;
        }

        int mNivel;
        int mVez = 0;
        int mVezNaFase = 0;
        int mFaseDaVez = -1;
        int mContagem = 0;
        float mDesde = 0.0f;
        float mMarcada = -1.0f;
        std::vector<std::string> mFases;
        S::Memoria mMemoria;
        S::Rajada mAberta;
        std::unordered_map<const BossProjectile*, float> mVistos;
        std::unordered_set<const BossProjectile*> mRepetidos;
    };
}

    std::unique_ptr<Agravante> CriarScopeCreep(const int nivel) { return std::make_unique<ScopeCreepEmCampo>(nivel); }
}
