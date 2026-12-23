//
// Os momentos da dupla.
//

#include "Momentos.h"

#include "Variacao.h"

namespace Momentos {

    bool Cabem(const bool orientacao, const bool secreta, const bool tutorial) {
        return !orientacao && !secreta && !tutorial;
    }

    int Ordem(const std::string& estado) {
        if (estado == "StateOne") return 1;
        if (estado == "StateTwo") return 2;
        if (estado == "StateThree") return 3;
        if (estado == "StateFour") return 4;
        if (estado == "StateFive") return 5;
        return 0;
    }

    Plano DaFase(const std::uint32_t semente, const int ordem, const int vez) {
        if (ordem < 1 || ordem > kUltimaOrdem) return Plano{};
        const std::uint32_t daFase = static_cast<std::uint32_t>(ordem) * 1009u + static_cast<std::uint32_t>(vez) * 7919u;
        Variacao::Sorteio sorteio(Variacao::Misturar(Variacao::Misturar(semente, Variacao::Rotulo("momentos")), daFase));
        Plano plano;
        plano.quando = kComeco + sorteio.Real(0.0f, kFolga);
        // O sorteio da terceira em diante sai sempre, para o instante nao depender da fase.
        const bool sorteado = sorteio.Chance(0.5f);
        const bool temCadeado = ordem == 1 || (ordem >= 3 && sorteado);
        plano.tipo = temCadeado ? Tipo::Cadeado : Tipo::Nenhum;
        return plano;
    }
}
