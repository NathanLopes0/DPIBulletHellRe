//
// O agravante da prova do semestre valendo na luta. Ver AgravanteEmCampo.h.
//

#include "AgravanteEmCampo.h"

#include <algorithm>
#include <string>
#include <vector>

#include "ZonasEmCampo.h"
#include "../Battle.h"
#include "../ProjectileManager.h"
#include "../PoderesDoAluno/Campo.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/ProjectileFactory.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/RigidBodyComponent.h"

namespace Agravantes {

    BossProjectile* Lancar(Battle& batalha, const Vector2 onde, const Vector2 velocidade, int& contagem,
                           const Id id) {
        Boss* chefe = batalha.Chefe();
        ProjectileManager* gerente = batalha.GerenteDeProjeteis();
        if (!chefe || !gerente) return nullptr;
        std::vector<std::string> nomes = chefe->GetProjectileFactoryNames();
        if (nomes.empty()) return nullptr;
        // Se o chefe nao tem o tipo, o primeiro pelo nome: o mapa das fabricas nao tem ordem.
        std::sort(nomes.begin(), nomes.end());
        const std::string tipo = Projetil(id);
        const bool tem = std::binary_search(nomes.begin(), nomes.end(), tipo);
        ProjectileFactory* fabrica = chefe->GetProjectileFactory(tem ? tipo : nomes.front());
        if (!fabrica) return nullptr;
        std::unique_ptr<Projectile> projetil = fabrica->Acquire(chefe->GetScene(), chefe);
        auto* tiro = dynamic_cast<BossProjectile*>(projetil.get());
        if (!tiro) return nullptr;
        tiro->SetPosition(onde);
        if (auto* corpo = tiro->GetComponent<RigidBodyComponent>()) corpo->SetVelocity(velocidade);
        tiro->DefinirDerrubavel(Derrubavel(contagem++));
        tiro->DefinirAlvo(0);
        projetil.release();
        std::vector<std::unique_ptr<BossProjectile>> leva;
        leva.emplace_back(tiro);
        gerente->AddBossProjectiles(std::move(leva));
        return tiro;
    }

    std::size_t AlunoDaVez(const std::vector<Player*>& alunos, const int vez) {
        const std::size_t n = alunos.size();
        for (std::size_t k = 0; k < n; ++k) {
            const std::size_t quem = (static_cast<std::size_t>(vez) + k) % n;
            if (alunos[quem] && alunos[quem]->GetState() == ActorState::Active) return quem;
        }
        return 0;
    }

    void Seguidos::Seguir(BossProjectile* tiro) {
        if (tiro) mIdades[tiro] = tiro->TempoDeVida();
    }

    void Seguidos::Conferir(const std::vector<BossProjectile*>& soltos) {
        std::unordered_map<const BossProjectile*, float> vivos;
        for (const BossProjectile* tiro : soltos) {
            const auto antes = mIdades.find(tiro);
            if (antes != mIdades.end() && tiro->TempoDeVida() >= antes->second) vivos.emplace(tiro, tiro->TempoDeVida());
        }
        mIdades = std::move(vivos);
    }
}

AgravanteEmCampo::AgravanteEmCampo(Battle& batalha, const std::vector<Player*>& alunos, const Agravantes::Id id,
                                   const int nivel)
    : mCampo(std::make_unique<PoderesDoAluno::Campo>(batalha, *alunos.front(), kOrdem)) {
    switch (id) {
        case Agravantes::Id::MapaDeCalor: mAgravante = Agravantes::CriarMapaDeCalor(nivel, alunos); break;
        case Agravantes::Id::Overfitting: mAgravante = Agravantes::CriarOverfitting(nivel, alunos); break;
        case Agravantes::Id::Deadlock:    mAgravante = Agravantes::CriarDeadlock(nivel); break;
        case Agravantes::Id::Paginacao:   mAgravante = Agravantes::CriarPaginacao(nivel); break;
        case Agravantes::Id::Convolucao:  mAgravante = Agravantes::CriarConvolucao(nivel); break;
        case Agravantes::Id::LacoInfinito: mAgravante = Agravantes::CriarLacoInfinito(nivel); break;
        case Agravantes::Id::Vazamento:   mAgravante = Agravantes::CriarVazamento(nivel); break;
        case Agravantes::Id::Mutacao:     mAgravante = Agravantes::CriarMutacao(nivel, alunos); break;
        case Agravantes::Id::ScopeCreep:  mAgravante = Agravantes::CriarScopeCreep(nivel); break;
        case Agravantes::Id::Recursao:    mAgravante = Agravantes::CriarRecursao(nivel); break;
        case Agravantes::Id::Fita:        mAgravante = Agravantes::CriarFita(nivel); break;
        case Agravantes::Id::PopUp:       mAgravante = Agravantes::CriarPopUp(nivel, alunos); break;
        case Agravantes::Id::Barramento:  mAgravante = Agravantes::CriarBarramento(nivel); break;
        case Agravantes::Id::PlanoDeCorte: mAgravante = Agravantes::CriarPlanoDeCorte(nivel); break;
    }
    if (Agravantes::Zonas::Periodo(id) <= 0.0f) return;
    mZonas = std::make_unique<ZonasEmCampo>(*mCampo, alunos, id, nivel);
    batalha.DefinirZonas(mZonas.get());
}

AgravanteEmCampo::~AgravanteEmCampo() = default;

void AgravanteEmCampo::AoPassarOTempo(Battle& /*b*/, const float deltaTime, const bool emPausa) {
    // So na luta valendo: a batalha nao avisa sem pausa no carregamento nem no fim.
    if (emPausa || !mAgravante) return;
    mCampo->Andar(deltaTime);
    mAgravante->Atualizar(*mCampo, deltaTime);
    if (mZonas) mZonas->Atualizar(*mCampo, *mAgravante, deltaTime);
}

void AgravanteEmCampo::AoAntesDasColisoes(Battle& b) {
    if (mZonas) mZonas->Golpear(b);
}

void AgravanteEmCampo::AoTrocarDeFase(Battle& /*b*/, const std::string& /*fase*/, const std::string& /*anuncio*/) {
    if (mZonas) mZonas->AoTrocarDeFase();
}

void AgravanteEmCampo::AoFimDoQuadro(Battle& /*b*/) {
    mCampo->Linhas().Limpar();
    if (mZonas) mZonas->Desenhar(*mCampo);
    if (mAgravante) mAgravante->Desenhar(*mCampo);
}
