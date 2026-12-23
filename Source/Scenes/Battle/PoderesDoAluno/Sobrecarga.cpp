//
// A sobrecarga de operador (INF 340, o Luizinho) valendo na luta: gasto um Ponto Extra, a sobrecarga nao
// trava o tiro - ele ganha outro significado, e por 1,5 s cada Duvida do gatilho sai em leque de tres.
//

#include "Campo.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <unordered_set>
#include <vector>

#include "../Battle.h"
#include "../ProjectileManager.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Player/PlayerProjectile.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF340.h"

namespace PoderesDoAluno {
namespace {

    namespace S = Aprendizados::Sobrecarga;

    /// O operador << em pe, em cima do aluno: a meia largura e a altura de cada ponta e o espaco entre elas (px).
    constexpr float kMeia = 15.0f;
    constexpr float kPonta = 10.0f;
    constexpr float kEntre = 11.0f;

    class Sobrecarga final : public Poder {
    public:
        explicit Sobrecarga(Campo& campo)
            : mCarimbo(campo), mAndar(campo.andares.Reservar(kPonta + kEntre + 5.0f, false)) {
            campo.aluno.AtirarNaSobrecarga(true);
        }

        void AoGastarPontoExtra(Campo& campo) override {
            mResta = S::kDuracao;
            if (campo.estrelas) campo.estrelas->Gastou(S::kDuracao);
            mCarimbo.Bater("operator<<", campo.LugarDoCarimbo(), campo.Cor());
            Agiu();
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            mResta = std::max(0.0f, mResta - deltaTime);
            Abrir(campo);
        }

        void Desenhar(Campo& campo) override {
            if (mResta <= 0.0f) return;
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 c = campo.Centro();
            const float alfa = std::min(1.0f, 4.0f * mResta / S::kDuracao);
            for (int k = 0; k < 2; ++k) {
                const Vector2 ponta = c - Vector2(0.0f, campo.andares.Pe(mAndar) + kPonta + kEntre * static_cast<float>(k));
                Grossa(l, ponta + Vector2(-kMeia, kPonta), ponta, 3.0f, ComAlfa(campo.Cor(230), alfa));
                Grossa(l, ponta, ponta + Vector2(kMeia, kPonta), 3.0f, ComAlfa(campo.Cor(230), alfa));
            }
            l.Clarear(c, 40.0f, ComAlfa(kAmareloDaEstrela, 0.45f * alfa));
        }

        /// Acesa no leque; senao, cheia quando ha o que gastar.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& campo) const override {
            if (mResta > 0.0f) return {true, mResta / S::kDuracao};
            return campo.AteGastar();
        }

    private:
        /// No leque, cada Duvida nova do gatilho ganha uma de cada lado.
        void Abrir(Campo& campo) {
            ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
            if (!gerente) return;
            std::unordered_set<std::uint64_t> vivas;
            std::vector<PlayerProjectile*> novas;
            for (const auto& tiro : gerente->GetPlayerProjectiles()) {
                if (!tiro || tiro->GetState() != ActorState::Active || tiro->Dono() != &campo.aluno) continue;
                vivas.insert(tiro->Id());
                if (!mVistas.insert(tiro->Id()).second || tiro->Extra() || tiro->Murchando()) continue;
                novas.push_back(tiro.get());
            }
            for (auto it = mVistas.begin(); it != mVistas.end();) {
                it = vivas.count(*it) ? std::next(it) : mVistas.erase(it);
            }
            if (mResta <= 0.0f) return;
            for (const PlayerProjectile* tiro : novas) {
                const auto* corpo = tiro->GetComponent<RigidBodyComponent>();
                Vector2 rumo = corpo ? corpo->GetVelocity() : Vector2(0.0f, -1.0f);
                if (rumo.LengthSq() < 1.0f) rumo = Vector2(0.0f, -1.0f);
                rumo.Normalize();
                const Vector2 onde = tiro->GetPosition();
                for (const Vector2& lado : S::Leque(rumo)) {
                    if (const PlayerProjectile* outra = campo.aluno.DispararExtra(onde, lado)) mVistas.insert(outra->Id());
                }
            }
        }

        Carimbo mCarimbo;
        int mAndar = 0;
        float mResta = 0.0f;
        std::unordered_set<std::uint64_t> mVistas;
    };
}

    std::unique_ptr<Poder> CriarSobrecarga(Campo& campo) { return std::make_unique<Sobrecarga>(campo); }
}
