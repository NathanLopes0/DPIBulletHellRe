//
// O medidor da dupla.
//

#include "Ajuda.h"

namespace Ajuda {

    float Pontos(const Tipo t) {
        switch (t) {
            case Tipo::Cobertura:  return 1.0f;
            case Tipo::Corte:      return 0.5f;
            // A turma acerta varias vezes por segundo: cada Duvida enche pouco (requisitos-coop-2.md, 2.5).
            case Tipo::Turma:      return 0.05f;
            case Tipo::Sincronia:  return 3.0f;
            case Tipo::Explicacao: return 3.0f;
            case Tipo::Cadeado:    return 3.0f;
            case Tipo::Cerco:      return 3.0f;
        }
        return 0.0f;
    }

    bool Medidor::Somar(const std::size_t quem, const float pontos) {
        if (quem > 1 || pontos <= 0.0f) return false;
        mLados[quem] += pontos;
        if (mLados[0] + mLados[1] < kCapacidade) return false;
        // Cheio: a dupla ganha o estudo em grupo, e o medidor recomeca do zero - o que passou da
        // capacidade nao fica guardado, para o proximo nao vir de graca.
        Esvaziar();
        return true;
    }
}
