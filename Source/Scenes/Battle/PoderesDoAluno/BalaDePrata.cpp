//
// A bala de prata (INF 221, a Maria Lucia) valendo na luta: dezesseis acertos no professor a carregam, e
// ela sai do aluno, mirada nele - cinco Duvidas juntas, uma em cima da outra, que voam como uma so e
// acertam como cinco. Levar um tiro tira metade da carga.
//

#include "Campo.h"

#include <algorithm>
#include <cstdint>
#include <vector>

#include "../Battle.h"
#include "../ProjectileManager.h"
#include "../../../Actors/Actor.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Player/PlayerProjectile.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF221.h"

namespace PoderesDoAluno {
namespace {

    namespace B = Aprendizados::BalaDePrata;

    /// O anel prateado em volta dela (px).
    constexpr float kAnel = PlayerProjectile::kRaioDoTiro * B::kEscala + 5.0f;
    constexpr SDL_Color kPrata{205, 210, 220, 255};

    Vector2 CentroDe(const Actor& quem) {
        const auto* colisor = quem.GetComponent<CircleColliderComponent>();
        return colisor ? colisor->GetCenter() : quem.GetPosition();
    }

    class BalaDePrata final : public Poder {
    public:
        explicit BalaDePrata(Campo& campo) : mCarimbo(campo) {}

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            if (mCarga.Sair()) Atirar(campo);
        }

        void AoAcertarOProfessor(Campo& /*campo*/) override { mCarga.Acertou(); }
        void AoSerAcertado(Campo& /*campo*/) override { mCarga.Apanhou(); }

        /// Agir agora (a compilacao, S12): ela sai ja, e a carga fica como estava.
        void AgirAgora(Campo& campo) override { Atirar(campo); }

        void Desenhar(Campo& campo) override {
            if (mDuvidas.empty()) return;
            ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
            if (!gerente) return;
            std::vector<std::uint64_t> vivas;
            const PlayerProjectile* frente = nullptr;
            for (const auto& tiro : gerente->GetPlayerProjectiles()) {
                if (!tiro || tiro->GetState() != ActorState::Active || tiro->Murchando()) continue;
                if (std::find(mDuvidas.begin(), mDuvidas.end(), tiro->Id()) == mDuvidas.end()) continue;
                vivas.push_back(tiro->Id());
                if (!frente) frente = tiro.get();
            }
            mDuvidas = vivas;
            if (!frente) return;
            // O anel prateado, e o brilho: dois riscos cruzados.
            const Vector2 c = frente->GetPosition();
            Circulo(campo.Linhas(), c, kAnel, kPrata, 16);
            campo.Linhas().Acrescentar(c + Vector2(-kAnel - 4.0f, 0.0f), c + Vector2(-kAnel + 3.0f, 0.0f), kBranco);
            campo.Linhas().Acrescentar(c + Vector2(0.0f, -kAnel - 4.0f), c + Vector2(0.0f, -kAnel + 3.0f), kBranco);
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return {!mDuvidas.empty(), mDuvidas.empty() ? mCarga.Fracao() : 1.0f};
        }

    private:
        void Atirar(Campo& campo) {
            const Vector2 de = campo.Centro();
            const Boss* professor = campo.ProfessorMaisPerto(de);
            Vector2 rumo = professor ? CentroDe(*professor) - de : Vector2(0.0f, -1.0f);
            if (rumo.LengthSq() < 1.0f) rumo = Vector2(0.0f, -1.0f);
            rumo.Normalize();
            mDuvidas.clear();
            for (int k = 0; k < B::kVale; ++k) {
                PlayerProjectile* duvida = campo.aluno.DispararExtra(de, rumo);
                if (!duvida) break;
                duvida->SetScale(duvida->GetScale() * B::kEscala);
                mDuvidas.push_back(duvida->Id());
            }
            Agiu();
            mCarimbo.Bater("no silver bullet?", de + Vector2(0.0f, -56.0f), kPrata);
            campo.Tocar("toque.wav", 50);
        }

        Carimbo mCarimbo;
        std::vector<std::uint64_t> mDuvidas;
        B::Carga mCarga;
    };
}

    std::unique_ptr<Poder> CriarBalaDePrata(Campo& campo) { return std::make_unique<BalaDePrata>(campo); }
}
