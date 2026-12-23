//
// Os dois sons dos menus: o de mudar de opcao e o de confirmar.
//

#pragma once

class Game;

/// Os mesmos em todas as telas de escolha, para o ouvido saber o que aconteceu. Os arquivos saem de
/// Ferramentas/gerar_sons.py, e o volume e o dos efeitos (Opcoes).
namespace SonsDeMenu {
    void Mudar(Game* jogo);
    void Confirmar(Game* jogo);
}
