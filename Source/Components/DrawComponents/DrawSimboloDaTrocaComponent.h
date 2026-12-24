//
// O simbolo do botao que troca a carta do aprendizado: duas setas em roda.
//

#pragma once

#include "DrawComponent.h"

#include <SDL_pixels.h>

/// As duas setas em roda, centradas no ator, em pixels grandes (Pixels.h).
class DrawSimboloDaTrocaComponent : public DrawComponent {

public:
    explicit DrawSimboloDaTrocaComponent(class Actor* owner, int drawOrder);
    void Draw(SDL_Renderer* renderer) override;

    void SetCor(const SDL_Color cor) { mCor = cor; }

private:
    SDL_Color mCor{255, 255, 255, 255};
};
