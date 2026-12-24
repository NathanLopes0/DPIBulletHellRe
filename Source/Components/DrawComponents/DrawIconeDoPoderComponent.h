//
// O desenho de um numero da carta do aprendizado: o relogio, a ampulheta, a Duvida...
//

#pragma once

#include "DrawComponent.h"

#include "../../Curso/Aprendizados/Catalogo.h"

/// O icone 'icone', centrado no ator, em pixels grandes (Pixels.h), nas cores que a previa da carta e a batalha dao a
/// mesma coisa: a Duvida branca, o tiro do professor vermelho, o professor lilas, a estrela amarela.
class DrawIconeDoPoderComponent : public DrawComponent {

public:
    DrawIconeDoPoderComponent(class Actor* owner, Aprendizados::Icone icone, int drawOrder);
    void Draw(SDL_Renderer* renderer) override;

private:
    Aprendizados::Icone mIcone;
};
