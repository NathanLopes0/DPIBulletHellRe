//
// A pausa da batalha, no computador.
//

#include "Pausa.h"

#include <cmath>

namespace Pausa {

    const char* Texto(const Opcao o) {
        switch (o) {
            case Opcao::Continuar: return "Continuar";
            case Opcao::Opcoes:    return "Opções";
            case Opcao::Recomecar: return "Recomeçar a fase";
            case Opcao::Sair:      return "Sair da fase";
        }
        return "";
    }

    bool PodePausar(const bool /*arcade*/, const bool emCombate) {
        return emCombate;
    }

    void Abrir(Menu& m) {
        m.aberto = true;
        m.selecionada = 0;
    }

    void Fechar(Menu& m) {
        m.aberto = false;
    }

    void Mover(Menu& m, const int passo, const int quantas) {
        if (quantas <= 0) return;
        // O resto de um negativo e negativo em C++: soma 'quantas' antes.
        const int r = (m.selecionada + passo) % quantas;
        m.selecionada = r < 0 ? r + quantas : r;
    }

    Opcao Escolhida(const Menu& m) {
        if (m.selecionada < 0 || m.selecionada >= kQuantas) return Opcao::Continuar;
        return kOpcoes[m.selecionada];
    }

    int Contagem(const float restante) {
        if (restante <= 0.0f) return 0;
        const int n = static_cast<int>(std::ceil(restante));
        return n > static_cast<int>(kRetomada) ? static_cast<int>(kRetomada) : n;
    }

    bool PausaAoPerderOFoco(const bool arcade, const bool emCombate, const bool jaPausada) {
        return !jaPausada && !arcade && PodePausar(arcade, emCombate);
    }
}
