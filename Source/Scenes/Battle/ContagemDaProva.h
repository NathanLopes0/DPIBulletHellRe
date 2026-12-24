//
// O que a prova contou, para as horas complementares.
//

#pragma once

#include "OuvinteDaBatalha.h"

/// Ouve a batalha (OuvinteDaBatalha) e conta o que as atividades complementares perguntam (Horas.h)
/// e mais ninguem guarda: os raspoes, os pontos extras usados, as coberturas e a menor nota a que a
/// prova chegou. Da dupla inteira: a prova e dos dois.
class ContagemDaProva : public OuvinteDaBatalha {
public:
    void AoFimDoQuadro(Battle& b) override;
    void AoRaspar(Battle&, const Player&, const BossProjectile&) override { ++mRaspoes; }
    void AoUsarPontoExtra(Battle&, const Player&) override { ++mPontosExtras; }
    void AoCobrir(Battle&, const Player&, const Player&) override { ++mCoberturas; }
    /// Os desafios (Mencoes.h): os tiros dos alunos que acertaram o professor, e os feitos de perto. O
    /// tiro do orientador nao conta - a mira e a do aluno.
    void AoAcertarOProfessor(Battle&, const Actor* quemAtirou, bool ouviu) override;
    void AoAcertarDePerto(Battle&, const Player&) override { ++mAcertosDePerto; }

    [[nodiscard]] int Raspoes() const { return mRaspoes; }
    [[nodiscard]] int PontosExtras() const { return mPontosExtras; }
    [[nodiscard]] int Coberturas() const { return mCoberturas; }
    [[nodiscard]] float MenorNota() const { return mMenorNota; }
    [[nodiscard]] int AcertosNoProfessor() const { return mAcertosNoProfessor; }
    [[nodiscard]] int AcertosDePerto() const { return mAcertosDePerto; }

private:
    int mRaspoes = 0;
    int mPontosExtras = 0;
    int mCoberturas = 0;
    float mMenorNota = 100.0f;
    int mAcertosNoProfessor = 0;
    int mAcertosDePerto = 0;
};
