//
// Um botao pequeno desenhado com linhas, no meio do que a cena ja desenha.
//

#pragma once

#include <SDL_pixels.h>

#include "../../Motor/Math.h"

class DrawLinhasComponent;

/// O botao a apertar, na beira de um aluno ou de um campo da tela: no gabinete um disco com o numero, no
/// computador uma tecla com a letra. Apertado, afunda e acende. O do rodape e o DrawRodapeComponent.
namespace BotaoEmLinhas {
    struct Jeito {
        float raio = 13.0f;       ///< metade do lado, na tecla
        float letra = 14.0f;      ///< a altura do simbolo
        SDL_Color apagado{150, 156, 176, 220};
    };

    /// 'simbolo': Painel::Simbolo. 'tecla': o computador.
    void Desenhar(DrawLinhasComponent& linhas, Vector2 centro, char simbolo, bool tecla, bool apertado, const Jeito& jeito);
}
