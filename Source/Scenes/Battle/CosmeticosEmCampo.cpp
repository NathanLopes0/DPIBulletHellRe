//
// Os cosmeticos dos alunos na luta.
//

#include "CosmeticosEmCampo.h"

#include <algorithm>

#include "Battle.h"
#include "ProjectileManager.h"
#include "../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../Actors/Player/Player.h"
#include "../../Aluno/CosmeticosArquivo.h"
#include "../../Motor/Game.h"

namespace {
    /// Na frente do fundo e atras dos poderes do semestre (30), dos tiros e do aluno: nada daqui esconde um
    /// projetil.
    constexpr int kOrdem = 26;

    std::vector<const Cosmeticos::Item*> DoAluno(const Battle& batalha, const std::size_t quem) {
        return Cosmeticos::Usando(Cosmeticos::Carregados(), batalha.GetGame()->ArmarioDe(quem));
    }
}

bool CosmeticosEmCampo::Ha(const Battle& batalha) {
    for (std::size_t quem = 0; quem < batalha.Jogadores().size(); ++quem) {
        if (!DoAluno(batalha, quem).empty()) return true;
    }
    return false;
}

CosmeticosEmCampo::CosmeticosEmCampo(Battle& batalha) {
    for (std::size_t quem = 0; quem < batalha.Jogadores().size(); ++quem) {
        mAlunos.push_back(nullptr);
        const auto usa = DoAluno(batalha, quem);
        if (usa.empty() || !batalha.Jogadores()[quem]) continue;
        mAlunos.back() = std::make_unique<EnfeitesDoAluno>(batalha, batalha.FonteDoPlacar(), *batalha.Jogadores()[quem], kOrdem);
        mAlunos.back()->Vestir(usa);
    }
}

void CosmeticosEmCampo::AoPassarOTempo(Battle& b, const float deltaTime, const bool emPausa) {
    if (emPausa) return;
    auto* projeteis = b.GerenteDeProjeteis();
    for (const auto& aluno : mAlunos) {
        if (!aluno) continue;
        aluno->Atualizar(deltaTime);
        if (!projeteis) continue;
        const auto& tiros = projeteis->GetBossProjectiles();
        aluno->MostrarAtrasDoChapeu(std::any_of(tiros.begin(), tiros.end(), [&](const auto& t) {
            return t && t->GetState() == ActorState::Active && aluno->AtrasDoChapeu(t->GetPosition());
        }));
    }
}

void CosmeticosEmCampo::AoDecidir(Battle& /*b*/, const bool /*aprovado*/) {
    for (const auto& aluno : mAlunos) {
        if (aluno) aluno->MostrarAtrasDoChapeu(false);
    }
}

void CosmeticosEmCampo::AoSerAcertado(Battle& /*b*/, const Player& aluno, const bool /*porUmTiro*/) {
    if (aluno.Quem() < mAlunos.size() && mAlunos[aluno.Quem()]) mAlunos[aluno.Quem()]->FoiAcertado();
}
