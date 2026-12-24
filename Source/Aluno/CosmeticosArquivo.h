//
// A ponte entre o catalogo dos cosmeticos lido de arquivo e o jogo.
//

#pragma once

#include "Cosmeticos.h"

namespace Cosmeticos {

    /// O catalogo, lido de Assets/cosmeticos.json na primeira chamada. Os problemas vao para o log; sem o
    /// arquivo ele sai vazio, e ninguem usa nada.
    const Catalogo& Carregados();
}
