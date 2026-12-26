//
// O simbolo de cada classe de aprendizado: a forma que diz a classe sem depender da cor.
//

#pragma once

#include <SDL.h>

#include "../../Curso/Aprendizados/Catalogo.h"
#include "../../Motor/Math.h"

/// Uma forma para cada Aprendizados::Tipo, com traco e preenchimento: a seta que sobe (tiro), o aluno com um
/// tiro rente de cada lado (raspao), o escudo (defesa), o alvo (campo), a estrela de quatro pontas (Ponto
/// Extra, a do item que cai do professor) e o visor, com o ponto no meio (foco). E a segunda pista da classe,
/// junto com a cor, na carta e na luta.
namespace SimboloDaClasse {

    /// A cor da classe, a mesma da etiqueta da carta.
    SDL_Color Cor(Aprendizados::Tipo tipo);

    /// Desenha o simbolo centrado em 'centro', cabendo num circulo de raio 'raio'. 'largura' (0 a 1)
    /// estreita so na horizontal: e a carta virando. Quem chama liga a mistura (Pincel::Misturando).
    void Desenhar(SDL_Renderer* renderer, Aprendizados::Tipo tipo, const Vector2& centro, float raio, SDL_Color cor,
                  float alfa = 1.0f, float largura = 1.0f);
}
