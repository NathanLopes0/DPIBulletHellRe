//
// O cadeado duplo.
//

#include "Cadeado.h"

#include <algorithm>

namespace Cadeado {

    std::size_t Metade(const float x, const float centroX) {
        return x < centroX ? 0 : 1;
    }

    void Estado::Fechar(const int marcas) {
        mMarcas = std::max(1, marcas);
        mAcesas = {0, 0};
        mAviso = kAviso;
        mResto = kTempo;
    }

    bool Estado::Acertar(const std::size_t quem, const std::size_t metade) {
        if (!Valendo() || quem > 1 || metade > 1 || quem != metade) return false;
        if (mAcesas[metade] >= mMarcas) return false;
        ++mAcesas[metade];
        return true;
    }

    Fim Estado::Avancar(const float dt) {
        if (!Fechado()) return Fim::Nao;
        if (mAviso > 0.0f) {
            mAviso = std::max(0.0f, mAviso - dt);
            return Fim::Nao;
        }
        // Aceso no ultimo quadro ainda vale: a conta das marcas vem antes da do tempo.
        if (Cheia(0) && Cheia(1)) {
            Cancelar();
            return Fim::Aberto;
        }
        mResto -= dt;
        if (mResto <= 0.0f) {
            Cancelar();
            return Fim::Desfeito;
        }
        return Fim::Nao;
    }

    void Estado::Cancelar() {
        mMarcas = 0;
        mAcesas = {0, 0};
        mAviso = 0.0f;
        mResto = 0.0f;
    }
}
