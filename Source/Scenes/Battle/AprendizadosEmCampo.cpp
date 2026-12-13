//
// Os aprendizados do Modo Semestre valendo na luta (AprendizadosEmCampo.h).
//

#include "AprendizadosEmCampo.h"

#include "Battle.h"
#include "PoderesDoAluno/Campo.h"
#include "../../Actors/Player/Player.h"
#include "../../Components/DrawComponents/DrawLinhasComponent.h"

AprendizadosEmCampo::AprendizadosEmCampo(Battle& batalha, Player& aluno, const Aprendizados::Caderno& caderno)
    : mAluno(aluno), mCampo(std::make_unique<PoderesDoAluno::Campo>(batalha, aluno, kOrdem)) {
    for (const Aprendizados::Id id : caderno.Itens()) {
        if (auto poder = PoderesDoAluno::Criar(id, *mCampo)) mPoderes.push_back(std::move(poder));
    }
}

AprendizadosEmCampo::~AprendizadosEmCampo() = default;

bool AprendizadosEmCampo::DesfazerOAcerto(const Player& aluno) {
    if (&aluno != &mAluno) return false;
    for (const auto& poder : mPoderes) {
        if (poder->DesfazerOAcerto(*mCampo)) return true;
    }
    return false;
}

std::vector<Aprendizados::Recarga> AprendizadosEmCampo::Recargas() const {
    std::vector<Aprendizados::Recarga> recargas;
    recargas.reserve(mPoderes.size());
    for (const auto& poder : mPoderes) recargas.push_back(poder->Recarga(*mCampo));
    return recargas;
}

void AprendizadosEmCampo::AoPassarOTempo(Battle& /*b*/, const float deltaTime, const bool emPausa) {
    // So na luta valendo: a batalha nao avisa sem pausa no carregamento nem no fim.
    if (emPausa) return;
    mCampo->Andar(deltaTime);
    for (const auto& poder : mPoderes) poder->Atualizar(*mCampo, deltaTime);
}

void AprendizadosEmCampo::AoAntesDasColisoes(Battle& /*b*/) {
    for (const auto& poder : mPoderes) poder->AntesDasColisoes(*mCampo);
}

void AprendizadosEmCampo::AoFimDoQuadro(Battle& /*b*/) {
    mCampo->Linhas().Limpar();
    for (const auto& poder : mPoderes) poder->Desenhar(*mCampo);
}

void AprendizadosEmCampo::AoSerAcertado(Battle& /*b*/, const Player& aluno, const bool /*porUmTiro*/) {
    if (&aluno != &mAluno) return;
    for (const auto& poder : mPoderes) poder->AoSerAcertado(*mCampo);
}
