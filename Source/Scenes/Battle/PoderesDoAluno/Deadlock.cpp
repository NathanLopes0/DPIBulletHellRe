//
// O deadlock (INF 310, o Vitor) valendo na luta: cinco raspoes, e os tiros mais perto do aluno entram em
// espera circular - ninguem anda, porque cada um espera o seguinte -, e depois morrem juntos.
//

#include "RaspaoEmCampo.h"
#include "TirosDoProfessor.h"

#include <algorithm>
#include <cstddef>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF310.h"
#include "../../../Interface/Hud.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Deadlock;

    /// O colchete em volta de cada tiro travado, e o tracejado e a ponta das setas (px).
    constexpr float kColchete = 17.0f;
    constexpr float kTraco = 7.0f;
    constexpr float kPonta = 10.0f;

    class Deadlock final : public ACadaRaspoes {
    public:
        explicit Deadlock(const Campo& campo) : ACadaRaspoes(campo, kRaspoes) {}

        /// Antes das colisoes: cada um continua onde travou.
        void AntesDasColisoes(Campo& campo) override {
            if (mCiclo.empty()) return;
            for (BossProjectile* p : campo.TirosSoltos()) {
                const Travado* travado = Achar(*p, campo.Relogio());
                if (!travado) continue;
                p->SetPosition(p->GetPosition() + (travado->onde - CentroDoTiro(*p)));
                if (auto* corpo = p->GetComponent<RigidBodyComponent>()) corpo->SetVelocity(Vector2::Zero);
            }
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            const SDL_Color cor = campo.Cor(220);
            for (std::size_t k = 0; k < mCiclo.size(); ++k) {
                // Quem este espera: a seta vai ate o seguinte, e a do ultimo, ate o primeiro.
                const Vector2 de = mCiclo[k].onde;
                const Vector2 ate = mCiclo[(k + 1) % mCiclo.size()].onde;
                Retangulo(l, de - Vector2(kColchete, kColchete), de + Vector2(kColchete, kColchete), cor);
                Vector2 rumo = ate - de;
                if (rumo.LengthSq() < 4.0f * kColchete * kColchete) continue;
                rumo.Normalize();
                const Vector2 ponta = ate - rumo * (kColchete + 4.0f);
                Tracejado(l, de + rumo * kColchete, ponta, kTraco, 50.0f * mDesde, 3.0f, cor);
                PontaDeSeta(l, ponta, rumo, kPonta, cor);
            }
        }

    private:
        struct Travado {
            Lembrado quem;
            Vector2 onde;
        };

        [[nodiscard]] const Travado* Achar(const BossProjectile& p, const float agora) const {
            const auto t = std::find_if(mCiclo.begin(), mCiclo.end(), [&](const Travado& um) { return um.quem.E(p, agora); });
            return t != mCiclo.end() ? &*t : nullptr;
        }

        bool Agir(Campo& campo, const Aprendizados::Raspoes::TiroRente& /*rente*/) override {
            if (!mCiclo.empty()) return false;
            const std::vector<BossProjectile*> tiros = campo.TirosEmVolta(kAlcance, kNoCiclo);
            if (static_cast<int>(tiros.size()) < kMinimo) return false;
            std::vector<Vector2> onde;
            for (const BossProjectile* p : tiros) onde.push_back(CentroDoTiro(*p));
            for (const std::size_t k : Ciclo(onde)) mCiclo.push_back({Lembrado(*tiros[k], campo.Relogio()), onde[k]});
            mDesde = 0.0f;
            Carimbar(campo, "deadlock");
            campo.Tocar("toque.wav", 45);
            return true;
        }

        void Andar(Campo& campo, const float deltaTime) override {
            if (mCiclo.empty()) return;
            mDesde += deltaTime;
            if (mDesde < kTrava) return;
            for (BossProjectile* p : campo.TirosSoltos()) {
                if (!Achar(*p, campo.Relogio())) continue;
                campo.batalha.Faiscar(CentroDoTiro(*p), Hud::Faisca::Dissolvido);
                p->Kill();
            }
            mCiclo.clear();
        }

        /// Os travados, na ordem da espera, e ha quanto tempo (s).
        std::vector<Travado> mCiclo;
        float mDesde = 0.0f;
    };
}

    std::unique_ptr<Poder> CriarDeadlock(Campo& campo) { return std::make_unique<Deadlock>(campo); }
}
