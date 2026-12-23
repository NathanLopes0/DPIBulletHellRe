//
// Em quais projeteis do professor os poderes do aluno mexem, e quais so sao perigo.
//

#include "Alvos.h"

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
}
