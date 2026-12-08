//
// O fundo do campo da batalha (FundoDoCampo.h), desenhado na resolucao da tela.
//

#pragma once

#include <SDL_rect.h>

#include "DrawComponent.h"
#include "../../Motor/Math.h"

/// Pinta o fundo uma vez numa textura do tamanho real da tela, e de novo so quando a tela muda.
class DrawFundoDoCampoComponent : public DrawComponent {
public:
    DrawFundoDoCampoComponent(class Actor* owner, SDL_FRect campo, int drawOrder);
    ~DrawFundoDoCampoComponent() override;

    void Draw(SDL_Renderer* renderer) override;

    /// A camera andou 'd' pixels do jogo (a do Lucas Ferreira): a grade do caderno anda com ela, ao
    /// contrario na tela. Zero, o fundo de sempre.
    void Deslocar(Vector2 d) { mDeslocamento = d; }

private:
    SDL_FRect mCampo;
    struct SDL_Texture* mTextura = nullptr;
    /// Com a camera andando: o fundo sem a grade e a grade sozinha, um periodo maior que o campo.
    struct SDL_Texture* mSemGrade = nullptr;
    struct SDL_Texture* mGrade = nullptr;
    float mEscala = 0.0f;
    Vector2 mDeslocamento = Vector2::Zero;
    void Soltar();
};
