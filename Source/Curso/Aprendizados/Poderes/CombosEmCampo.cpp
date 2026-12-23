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

    int Cache::MaisLivre(const std::vector<Vector2>& lugares, const std::vector<Vector2>& tiros) {
        int melhor = -1;
        int menos = 0;
        for (size_t k = 0; k < lugares.size(); ++k) {
            const int perto = static_cast<int>(std::count_if(tiros.begin(), tiros.end(), [&](const Vector2& p) {
                return (p - lugares[k]).LengthSq() < kVizinhanca * kVizinhanca;
            }));
            // No empate, o mais novo: os lugares vem do mais velho ao mais novo.
            if (melhor < 0 || perto <= menos) {
                melhor = static_cast<int>(k);
                menos = perto;
            }
        }
        return melhor;
    }

    int Cache::Destino(const std::vector<Vector2>& lugares, const Vector2 aqui, const std::vector<Vector2>& tiros) {
        std::vector<Vector2> longe;
        std::vector<int> qual;
        for (size_t k = 0; k < lugares.size(); ++k) {
            if ((lugares[k] - aqui).LengthSq() < kLonge * kLonge) continue;
            longe.push_back(lugares[k]);
            qual.push_back(static_cast<int>(k));
        }
        const int livre = MaisLivre(longe, tiros);
        return livre < 0 ? -1 : qual[static_cast<size_t>(livre)];
    }

    bool Cache::Armado(const float t, const float ultimo) {
        return t >= (ultimo < 0.0f ? kPrimeiro : ultimo + kRecarga);
    }

    Recarga Cache::EmT(const float t, const float ultimo) {
        if (Armado(t, ultimo)) return {false, 1.0f};
        return ultimo < 0.0f ? Enchendo(0.0f, kPrimeiro, t) : Enchendo(ultimo, ultimo + kRecarga, t);
    }
}
