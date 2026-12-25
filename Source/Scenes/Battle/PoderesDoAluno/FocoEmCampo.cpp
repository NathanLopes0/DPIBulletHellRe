//
// O que os poderes da classe Foco dividem na luta (FocoEmCampo.h).
//

#include "FocoEmCampo.h"

#include "../Battle.h"
#include "../ProjectileManager.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Player/PlayerProjectile.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/RigidBodyComponent.h"

namespace PoderesDoAluno {

    namespace {
        /// O visor: de quao longe ele vem, onde para e o braco de cada canto (px).
        constexpr float kDeLonge = 48.0f;
        constexpr float kFechado = 31.0f;
        constexpr float kBraco = 10.0f;
        constexpr float kGrossura = 3.0f;
    }

    void VisorDoFoco::Atualizar(const Campo& campo, const float deltaTime) { mFechado.Andar(campo.aluno.Focado(), deltaTime); }

    void VisorDoFoco::Desenhar(const Campo& campo) const {
        const float u = mFechado.Quanto();
        if (u <= 0.0f) return;
        DrawLinhasComponent& l = campo.Linhas();
        const Vector2 c = campo.Centro();
        const float lado = kDeLonge + (kFechado - kDeLonge) * u;
        const SDL_Color cor = ComAlfa(campo.Cor(210), u);
        for (const float x : {-1.0f, 1.0f}) {
            for (const float y : {-1.0f, 1.0f}) {
                const Vector2 canto = c + Vector2(x * lado, y * lado);
                Grossa(l, canto, canto - Vector2(x * kBraco, 0.0f), kGrossura, cor);
                Grossa(l, canto, canto - Vector2(0.0f, y * kBraco), kGrossura, cor);
            }
        }
    }

    void PoderDoFoco::Atualizar(Campo& campo, const float deltaTime) {
        mCarimbo.Andar(deltaTime);
        const bool segura = campo.aluno.Focado();
        const bool soltou = mSegurando && !segura;
        mSegurando = segura;
        if (soltou) AoSoltar(campo);
        if (segura) NoFoco(campo, mRapidez * deltaTime);
        Andar(campo, deltaTime);
    }

    std::vector<PlayerProjectile*> DuvidasDoBotao::Novas(const Campo& campo) {
        std::vector<PlayerProjectile*> novas;
        const ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
        if (!gerente) return novas;
        std::unordered_set<std::uint64_t> vivas;
        for (const auto& tiro : gerente->GetPlayerProjectiles()) {
            if (!campo.MinhaNoAr(tiro.get()) || tiro->Murchando()) continue;
            vivas.insert(tiro->Id());
            if (mVistas.insert(tiro->Id()).second && !tiro->Extra()) novas.push_back(tiro.get());
        }
        SoAsVivas(mVistas, vivas);
        return novas;
    }

    void Repetir(const Campo& campo, const PlayerProjectile& duvida, const Vector2 desvio) {
        const auto* corpo = duvida.GetComponent<RigidBodyComponent>();
        const Vector2 velocidade = corpo ? corpo->GetVelocity() : Vector2(0.0f, -PlayerProjectile::kVelocidade);
        PlayerProjectile* copia = campo.aluno.DispararExtra(duvida.GetPosition() + desvio, Vector2(0.0f, -1.0f));
        if (!copia) return;
        if (auto* dela = copia->GetComponent<RigidBodyComponent>()) dela->SetVelocity(velocidade);
    }
}
