//
// O agravante da prova do semestre valendo na luta. Ver AgravanteEmCampo.h.
//

#include "AgravanteEmCampo.h"

#include <algorithm>
#include <string>
#include <vector>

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

    BossProjectile* Lancar(Battle& batalha, const Vector2 onde, const Vector2 velocidade, int& contagem) {
        Boss* chefe = batalha.Chefe();
        ProjectileManager* gerente = batalha.GerenteDeProjeteis();
        if (!chefe || !gerente) return nullptr;
        std::vector<std::string> nomes = chefe->GetProjectileFactoryNames();
        if (nomes.empty()) return nullptr;
        // O primeiro pelo nome: o mapa das fabricas nao tem ordem.
        std::sort(nomes.begin(), nomes.end());
        ProjectileFactory* fabrica = chefe->GetProjectileFactory(nomes.front());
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
}

AgravanteEmCampo::AgravanteEmCampo(Battle& batalha, Player& aluno, const Agravantes::Id id, const int nivel)
    : mCampo(std::make_unique<PoderesDoAluno::Campo>(batalha, aluno, kOrdem)) {
    switch (id) {
        case Agravantes::Id::MapaDeCalor: mAgravante = Agravantes::CriarMapaDeCalor(nivel); break;
        case Agravantes::Id::Overfitting: mAgravante = Agravantes::CriarOverfitting(nivel); break;
        case Agravantes::Id::Deadlock:    mAgravante = Agravantes::CriarDeadlock(nivel); break;
        case Agravantes::Id::Paginacao:   mAgravante = Agravantes::CriarPaginacao(nivel); break;
        case Agravantes::Id::Convolucao:  mAgravante = Agravantes::CriarConvolucao(nivel); break;
        case Agravantes::Id::LacoInfinito: mAgravante = Agravantes::CriarLacoInfinito(nivel); break;
        case Agravantes::Id::Vazamento:   mAgravante = Agravantes::CriarVazamento(nivel); break;
        case Agravantes::Id::Mutacao:     mAgravante = Agravantes::CriarMutacao(nivel); break;
        case Agravantes::Id::ScopeCreep:  mAgravante = Agravantes::CriarScopeCreep(nivel); break;
    }
}

AgravanteEmCampo::~AgravanteEmCampo() = default;

void AgravanteEmCampo::AoPassarOTempo(Battle& /*b*/, const float deltaTime, const bool emPausa) {
    // So na luta valendo: a batalha nao avisa sem pausa no carregamento nem no fim.
    if (emPausa || !mAgravante) return;
    mCampo->Andar(deltaTime);
    mAgravante->Atualizar(*mCampo, deltaTime);
}

void AgravanteEmCampo::AoFimDoQuadro(Battle& /*b*/) {
    mCampo->Linhas().Limpar();
    if (mAgravante) mAgravante->Desenhar(*mCampo);
}
