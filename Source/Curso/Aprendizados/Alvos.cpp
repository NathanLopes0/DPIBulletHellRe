//
// Em quais projeteis do professor os poderes do aluno mexem, e quais so sao perigo.
//

#include "Alvos.h"

namespace Aprendizados::Alvos {

    bool Perigo(const Marcas& m) { return !m.emPosto && !m.enfeite && !m.abrigo && !m.falso; }

    bool Solto(const Marcas& m) { return Perigo(m) && !m.cenario; }
}
