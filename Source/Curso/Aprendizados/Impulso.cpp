//
// O impulso dos poderes de movimento (Impulso.h).
//

#include "Impulso.h"

namespace Aprendizados {

    bool Impulso::PodeRenovar(const bool impulsionado, const float fatorValendo, const float meu, const bool dele) {
        return !impulsionado || (dele && fatorValendo == meu);
    }
}
