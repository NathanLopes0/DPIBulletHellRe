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
        return 0;
    }

    Plano DaFase(const std::uint32_t semente, const int ordem, const int vez) {
        if (ordem < 1 || ordem > 3) return Plano{};
        const std::uint32_t daFase = static_cast<std::uint32_t>(ordem) * 1009u + static_cast<std::uint32_t>(vez) * 7919u;
        Variacao::Sorteio sorteio(Variacao::Misturar(Variacao::Misturar(semente, Variacao::Rotulo("momentos")), daFase));
        Plano plano;
        plano.quando = kComeco + sorteio.Real(0.0f, kFolga);
        plano.visado = static_cast<std::size_t>(sorteio.Inteiro(0, 1));
        // O sorteio da terceira sai sempre, para o instante e o visado nao dependerem da fase.
        const bool cadeadoNaTerceira = sorteio.Chance(0.5f);
        plano.tipo = ordem == 1 ? Tipo::Cadeado : ordem == 2 ? Tipo::Cerco : (cadeadoNaTerceira ? Tipo::Cadeado : Tipo::Cerco);
        return plano;
    }
}
