//
// Os cosmeticos dos alunos na luta.
//

#pragma once

#include <memory>
#include <vector>

#include "OuvinteDaBatalha.h"
#include "../EnfeitesDoAluno.h"

/// O que cada aluno usa (Game::ArmarioDe) durante a prova: em volta dele, e a moldura do campo e a barra da nota,
/// que em dupla sao metade de cada um (Cosmeticos::PorLado). So olha e desenha: nao mexe em nota, tiro nem
/// sorteio. So nasce com alguem usando alguma coisa.
class CosmeticosEmCampo : public OuvinteDaBatalha {
public:
    explicit CosmeticosEmCampo(Battle& batalha);

    void AoPassarOTempo(Battle& b, float deltaTime, bool emPausa) override;
    void AoSerAcertado(Battle& b, const Player& aluno, bool porUmTiro) override;
    /// A luta acabou: o chapeu volta inteiro, porque o tempo para de passar.
    void AoDecidir(Battle& b, bool aprovado) override;

    /// Se algum aluno em jogo usa algum.
    static bool Ha(const Battle& batalha);

private:
    static void VestirATela(Battle& batalha);

    /// Um por aluno, na ordem de Battle::Jogadores; nulo em quem nao usa nada.
    std::vector<std::unique_ptr<EnfeitesDoAluno>> mAlunos;
};
