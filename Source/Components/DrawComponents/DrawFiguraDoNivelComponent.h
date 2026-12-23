//
// A figura de cada nivel na escolha da dificuldade: um livro no Normal, uma chama no Dificil.
//

#pragma once

#include "DrawComponent.h"
#include "../../Regras/Dificuldade.h"

/// Pixel art centrada no ator. Sem o cursor, parada e apagada; em foco, acesa e em movimento: o livro
/// vira a pagina, a chama tremula. Quem anda com o foco e com o tempo e a cena.
class DrawFiguraDoNivelComponent : public DrawComponent {

public:
    DrawFiguraDoNivelComponent(class Actor* owner, Dificuldade::Nivel nivel, int drawOrder);

    void Draw(SDL_Renderer* renderer) override;

    void SetFoco(const float foco, const float tempo) { mFoco = foco; mTempo = tempo; }

private:
    Dificuldade::Nivel mNivel;
    float mFoco = 0.0f;
    float mTempo = 0.0f;
};
