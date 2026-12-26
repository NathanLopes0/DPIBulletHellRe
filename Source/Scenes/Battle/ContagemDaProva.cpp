//
// O que a prova contou, para os desafios.
//

#include "ContagemDaProva.h"

#include "../../Actors/Player/Player.h"

void ContagemDaProva::AoAcertarOProfessor(Battle&, const Actor* quemAtirou, bool) {
    if (dynamic_cast<const Player*>(quemAtirou)) ++mAcertosNoProfessor;
}

