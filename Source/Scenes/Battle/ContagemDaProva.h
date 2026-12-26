//
// O que a prova contou, para os desafios.
//

#pragma once

#include "OuvinteDaBatalha.h"

/// Ouve a batalha (OuvinteDaBatalha) e conta o que os desafios perguntam (Mencoes.h) e mais ninguem
/// guarda: os tiros dos alunos que acertaram o professor, e os feitos de perto. Da dupla inteira: a
/// prova e dos dois.
class ContagemDaProva : public OuvinteDaBatalha {
public:
    /// O tiro do orientador nao conta: a mira e a do aluno.
    void AoAcertarOProfessor(Battle&, const Actor* quemAtirou, bool ouviu) override;
    void AoAcertarDePerto(Battle&, const Player&) override { ++mAcertosDePerto; }

    [[nodiscard]] int AcertosNoProfessor() const { return mAcertosNoProfessor; }
    [[nodiscard]] int AcertosDePerto() const { return mAcertosDePerto; }

private:
    int mAcertosNoProfessor = 0;
    int mAcertosDePerto = 0;
};
