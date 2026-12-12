//
// A ponte entre as regras do semestre lidas de arquivo e o jogo.
//

#pragma once

#include "Semestre.h"

namespace Semestre {

    /// As regras do Modo Semestre, lidas de Assets/semestre.json na primeira chamada. Com algum
    /// problema (que vai para o log), o plano sai vazio e o modo nao comeca.
    const Regras& Carregadas();
}
