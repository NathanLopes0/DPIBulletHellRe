//
// A dica do Botao 3 na criacao de personagem.
//

#include "DicaDaColuna.h"

#include <algorithm>
#include <cmath>

namespace DicaDaColuna {

    bool Aceso(const float desdeQueChegou, const float desdeQueApertou, const bool jaUsou) {
        // Apertado de verdade, acende - para quem ja sabe, e o unico aceso que sobra.
        if (desdeQueApertou >= 0.0f && desdeQueApertou < kApertado) return true;
        if (jaUsou) return false;
        if (desdeQueChegou < 0.0f || desdeQueChegou >= kPiscando) return false;
        // Comeca aceso: e na chegada que o olho esta procurando.
        return std::fmod(desdeQueChegou, kPeriodo) < kPeriodo / 2.0f;
    }

    float Deslize(const float desde) {
        const float t = std::clamp(desde / kDeslize, 0.0f, 1.0f);
        const float falta = 1.0f - t;
        return 1.0f - falta * falta * falta;
    }
}
