//
// O Modo Foco no semestre (Foco.h).
//

#include "Foco.h"

#include <algorithm>
#include <utility>

#include "Combos.h"

namespace Aprendizados {

    bool Foco::Liberado(const Caderno& caderno) { return Combos::DaClasse(caderno, Tipo::Foco) > 0; }

    bool Foco::Libera(const Caderno& caderno, const Id carta) {
        return Da(carta).tipo == Tipo::Foco && !Liberado(caderno);
    }

    void Foco::Conta::Andar(const float dt) { mSegundos = std::min(mCheia, mSegundos + std::max(0.0f, dt)); }

    void Foco::Conta::Encher(const float fracao) { Andar(fracao * mCheia); }

    float Foco::Conta::Esvaziar() { return std::exchange(mSegundos, 0.0f); }

    void Foco::Abertura::Andar(const bool aberto, const float dt) {
        const float passo = dt / mTempo;
        mQuanto = std::clamp(mQuanto + (aberto ? passo : -passo), 0.0f, 1.0f);
    }
}
