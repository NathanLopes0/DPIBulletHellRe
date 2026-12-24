//
// Os combos em campo (CombosEmCampo.h).
//

#include "CombosEmCampo.h"

#include <algorithm>
#include <cstddef>

#include "../Combos.h"

namespace Aprendizados {

    int Compilacao::Vale(const Caderno& caderno) {
        return std::max(Combos::kParaCombo, Combos::DaClasse(caderno, Tipo::Tiro));
    }

    int Redundancia::MaisVazio(const std::vector<Recarga>& recargas, const int quem) {
        int melhor = -1;
        for (int k = 0; k < static_cast<int>(recargas.size()); ++k) {
            const Recarga& r = recargas[static_cast<size_t>(k)];
            if (k == quem || r.agindo || r.cheia >= 1.0f) continue;
            if (melhor < 0 || r.cheia < recargas[static_cast<size_t>(melhor)].cheia) melhor = k;
        }
        return melhor;
    }
}
