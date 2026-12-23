//
// Em quais projeteis do professor os poderes do aluno mexem, e quais so sao perigo.
//

#include "Alvos.h"

#include <algorithm>
#include <cstddef>

namespace Aprendizados::Alvos {

    bool Perigo(const Marcas& m) { return !m.emPosto && !m.enfeite && !m.abrigo && !m.falso; }

    bool Solto(const Marcas& m) { return Perigo(m) && !m.cenario; }

    int MaisPerto(const Vector2 de, const std::vector<Vector2>& onde, const float alcance) {
        int melhor = -1;
        float perto = alcance * alcance;
        for (std::size_t k = 0; k < onde.size(); ++k) {
            const float d = (onde[k] - de).LengthSq();
            if (d > perto || (melhor >= 0 && d == perto)) continue;
            perto = d;
            melhor = static_cast<int>(k);
        }
        return melhor;
    }

    std::vector<std::size_t> OsMaisPerto(const Vector2 de, const std::vector<Vector2>& onde, const float alcance,
                                         const int quantos) {
        std::vector<std::size_t> perto;
        for (std::size_t k = 0; k < onde.size(); ++k) {
            if ((onde[k] - de).LengthSq() <= alcance * alcance) perto.push_back(k);
        }
        std::stable_sort(perto.begin(), perto.end(), [&](const std::size_t a, const std::size_t b) {
            return (onde[a] - de).LengthSq() < (onde[b] - de).LengthSq();
        });
        const auto cabem = static_cast<std::size_t>(std::max(0, quantos));
        if (perto.size() > cabem) perto.resize(cabem);
        return perto;
    }
}
