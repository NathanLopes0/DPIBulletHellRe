//
// O impulso dos poderes de movimento (Impulso.h).
//

#include "Impulso.h"

#include <algorithm>
#include <cstdlib>

namespace Aprendizados {

    bool Impulso::PodeRenovar(const bool impulsionado, const float fatorValendo, const float meu, const bool dele) {
        return !impulsionado || (dele && fatorValendo == meu);
    }

    void Impulso::Embalo::Andar(const float dt, const int direcao) {
        if (direcao == 0) {
            mSolta += dt;
            if (mSolta > kSolta) *this = Embalo{};
            return;
        }
        mSolta = 0.0f;
        const int longe = std::abs(direcao - mDirecao);
        const bool segue = mDirecao != 0 && std::min(longe, 8 - longe) <= 1;
        mSegura = segue ? mSegura + dt : 0.0f;
        mDirecao = direcao;
    }

    bool Impulso::Carga::Raspou() {
        const int antes = duvidas;
        duvidas = std::min(kCabem, duvidas + kPorRaspao);
        return duvidas > antes;
    }

    bool Impulso::Carga::Gastar() {
        if (duvidas <= 0) return false;
        --duvidas;
        return true;
    }
}
