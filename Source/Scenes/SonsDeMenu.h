//
// Os sons dos menus: o de mudar de opcao, o de confirmar e o do carimbo.
//

#pragma once

class Game;

/// Os mesmos em todas as telas de escolha, para o ouvido saber o que aconteceu. O volume e o dos
/// efeitos (Opcoes).
namespace SonsDeMenu {
    void Mudar(Game* jogo);
    void Confirmar(Game* jogo);
    /// A batida do "MATRICULADO" (Selecao/CarimboDaMatricula.h).
    void Carimbar(Game* jogo);
}
