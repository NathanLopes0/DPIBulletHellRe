// PROTOTIPO: os fundos tematicos das batalhas (nao publicado).
#pragma once
#include <SDL.h>
namespace FundoDaMateria {
    /// Desenha o fundo de FUNDO_MATERIA no estilo de FUNDO_ESTILO (1 caderno, 2 cenario). Falso: o de sempre.
    bool Desenhar(SDL_Renderer* r, const SDL_FRect& campo, float escala);
}
