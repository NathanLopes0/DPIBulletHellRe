//
// Os acertos de perto em sequencia.
//

#include "SequenciaDePerto.h"

#include <algorithm>

namespace SequenciaDePerto {

    int Acertar(Estado& e) {
        const int antes = e.acertos++;
        e.desde = 0.0f;
        return antes % kAcertosPorToque == 0 ? std::min(antes / kAcertosPorToque + 1, kTons) : 0;
    }

    void Avancar(Estado& e, const float dt) {
        if (e.acertos == 0) return;
        e.desde += dt;
        if (e.desde >= kEspera) e = Estado{};
    }
}
