//
// O embalo e a carga do raspao dos poderes de movimento (EmbaloEmCampo.h).
//

#include "EmbaloEmCampo.h"

#include <algorithm>
#include <iterator>
#include <string>

#include "../Battle.h"
#include "../ProjectileManager.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Player/PlayerProjectile.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF331.h"

namespace PoderesDoAluno {
namespace {

    namespace I = Aprendizados::Impulso;

    /// Os riscos da carga: o raio do arco (px), o comprimento de cada um e o angulo entre dois (graus).
    constexpr float kRaioDaCarga = 40.0f;
    constexpr float kRisco = 8.0f;
    constexpr float kEntreRiscos = 11.0f;
    /// O clarao do raspao que carregou: quanto dura (s) e ate onde abre (px).
    constexpr float kVidaDoClarao = 0.25f;
    constexpr float kRaioDoClarao = 46.0f;
    /// O anel da Duvida carregada (px).
    constexpr float kAnel = 19.0f;
}

    void EmbaloEmCampo::Atualizar(Campo& campo, const float deltaTime) {
        const auto* corpo = campo.aluno.GetComponent<RigidBodyComponent>();
        mEmbalo.Andar(deltaTime, corpo ? Aprendizados::Kleene::Direcao(corpo->GetVelocity()) : 0);
        campo.aluno.DefinirEmbalo(mEmbalo.Tem());
        campo.PassarOImpeto(deltaTime);
        mCarimbo.Andar(deltaTime);
        mClarao = std::max(0.0f, mClarao - deltaTime);
        Carregar(campo);
    }

    void EmbaloEmCampo::Raspou(const Campo& campo) {
        if (!campo.NoImpeto()) return;
        const bool vazia = mCarga.duvidas == 0;
        if (!mCarga.Raspou()) return;
        mClarao = kVidaDoClarao;
        if (vazia) mCarimbo.Bater("+" + std::to_string(I::kPorRaspao) + " Dúvidas", campo.Centro() + Vector2(0.0f, 66.0f), kBranco);
    }

    void EmbaloEmCampo::Carregar(const Campo& campo) {
        ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
        if (!gerente) return;
        std::unordered_set<std::uint64_t> vivas;
        for (const auto& tiro : gerente->GetPlayerProjectiles()) {
            if (!tiro || tiro->GetState() != ActorState::Active || tiro->Dono() != &campo.aluno) continue;
            vivas.insert(tiro->Id());
            // A que um poder soltou nao gasta a carga: ela e de quem atira.
            if (!mVistas.insert(tiro->Id()).second || tiro->Extra() || tiro->Murchando()) continue;
            if (mCarga.Gastar()) tiro->Carregar(I::kPeso);
        }
        for (auto it = mVistas.begin(); it != mVistas.end();) it = vivas.count(*it) ? std::next(it) : mVistas.erase(it);
    }

    void EmbaloEmCampo::Desenhar(const Campo& campo) const {
        DrawLinhasComponent& l = campo.Linhas();
        const Vector2 centro = campo.Centro();
        for (int k = 0; k < mCarga.duvidas; ++k) {
            const float graus = 90.0f + kEntreRiscos * (static_cast<float>(k) - static_cast<float>(mCarga.duvidas - 1) / 2.0f);
            const Vector2 d(Math::Cos(Math::ToRadians(graus)), Math::Sin(Math::ToRadians(graus)));
            Grossa(l, centro + d * kRaioDaCarga, centro + d * (kRaioDaCarga + kRisco), 4.0f, campo.Cor(230));
        }
        if (mClarao > 0.0f) Clarao(l, centro, kRaioDoClarao, 1.0f - mClarao / kVidaDoClarao, kBranco);
        ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
        if (!gerente) return;
        for (const auto& tiro : gerente->GetPlayerProjectiles()) {
            if (!tiro || tiro->GetState() != ActorState::Active || tiro->Murchando()) continue;
            if (tiro->Dono() != &campo.aluno || tiro->Peso() <= 1.0f) continue;
            Circulo(l, tiro->GetPosition(), kAnel, kBranco, 12);
        }
    }
}
