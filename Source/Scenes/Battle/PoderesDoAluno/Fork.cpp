//
// O fork() (INF 310, o Vitor) valendo na luta: a cada 10 s, por 6 s, um processo filho repete o caminho
// do aluno com meio segundo de atraso, atirando junto. Ele nao leva tiro: e so processo.
//

#include "Campo.h"

#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

#include "../Battle.h"
#include "../ProjectileManager.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Player/PlayerProjectile.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF310.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Fork;

    /// O pid fica tanto (px) acima do centro do filho.
    constexpr float kPidAcima = 36.0f;

    class Fork final : public Poder {
    public:
        explicit Fork(Campo& campo) : mCarimbo(campo), mPid(campo.Texto(13, 60)) {
            mPid->SetColor(ParaVector3(Campo::Cor()));
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            // O caminho do aluno, no relogio da luta: o atraso e o do mundo.
            mRastro.Guardar(campo.Relogio(), campo.Centro());
            const float t = Agora();
            const int vezes = kRitmo.Vezes(t);
            if (vezes > mVezes) {
                mVezes = vezes;
                mFilho = true;
                const std::string pid = "pid " + std::to_string(Pid(vezes));
                mPid->SetText(pid);
                mCarimbo.Bater("fork()", campo.Centro() + Vector2(0.0f, -66.0f), Campo::Cor());
                campo.Tocar("toque.wav", 40);
            }
            if (mFilho && !kRitmo.Agindo(t)) {
                mFilho = false;
                if (const auto filho = Filho(campo)) {
                    mCarimbo.Bater("exit(0)", *filho + Vector2(0.0f, -kPidAcima), Campo::Cor());
                }
            }
            Acompanhar(campo);
        }

        void Desenhar(Campo& campo) override {
            const std::optional<Vector2> filho = mFilho ? Filho(campo) : std::nullopt;
            mPid->SetIsVisible(filho.has_value());
            if (!filho) return;
            DrawLinhasComponent& l = campo.Linhas();
            // O filho e o aluno em contorno, ligado ao pai por um traco fino que pulsa.
            Contorno(l, *filho, Campo::Cor(230));
            const float pulso = 0.45f + 0.35f * std::sin(campo.Relogio() * 9.0f);
            l.Acrescentar(campo.Centro(), *filho, ComAlfa(Campo::Cor(), pulso));
            mPid->GetOwner()->SetPosition(*filho + Vector2(0.0f, -kPidAcima));
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return kRitmo.EmT(Agora());
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &kRitmo; }

    private:
        /// Onde o filho esta: onde o aluno estava kAtraso s atras.
        [[nodiscard]] std::optional<Vector2> Filho(const Campo& campo) const {
            return mRastro.Em(campo.Relogio() - kAtraso);
        }

        /// As Duvidas novas do gatilho do aluno: com o filho no campo, cada uma sai tambem dele, no mesmo
        /// rumo. As dos outros poderes (as extras) nao se repetem - nem as do filho.
        void Acompanhar(Campo& campo) {
            ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
            if (!gerente) return;
            const std::optional<Vector2> filho = mFilho ? Filho(campo) : std::nullopt;
            std::vector<std::pair<Vector2, Vector2>> repetidas;
            std::unordered_set<std::uint64_t> vivas;
            const Vector2 c = campo.Centro();
            for (const auto& tiro : gerente->GetPlayerProjectiles()) {
                if (!tiro || tiro->GetState() != ActorState::Active || tiro->Dono() != &campo.aluno) continue;
                vivas.insert(tiro->Id());
                if (!mVistas.insert(tiro->Id()).second || tiro->Extra() || tiro->Murchando() || !filho) continue;
                Vector2 rumo(0.0f, -1.0f);
                if (const auto* corpo = tiro->GetComponent<RigidBodyComponent>();
                    corpo && corpo->GetVelocity().LengthSq() > 1.0f) {
                    rumo = corpo->GetVelocity();
                    rumo.Normalize();
                }
                repetidas.emplace_back(*filho + (tiro->GetPosition() - c), rumo);
            }
            for (auto it = mVistas.begin(); it != mVistas.end();) {
                it = vivas.count(*it) ? std::next(it) : mVistas.erase(it);
            }
            for (const auto& [onde, rumo] : repetidas) campo.aluno.DispararExtra(onde, rumo);
        }

        Carimbo mCarimbo;
        DrawTextComponent* mPid = nullptr;
        Rastro mRastro;
        int mVezes = 0;
        /// O filho esta no campo (a vez do ritmo).
        bool mFilho = false;
        /// As Duvidas do aluno ja vistas.
        std::unordered_set<std::uint64_t> mVistas;
    };
}

    std::unique_ptr<Poder> CriarFork(Campo& campo) { return std::make_unique<Fork>(campo); }
}
