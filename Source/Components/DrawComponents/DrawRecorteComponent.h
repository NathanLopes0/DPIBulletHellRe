//
// A janela por onde se ve o que uma lista desenha.
//

#pragma once

#include <optional>

#include <SDL_rect.h>

#include "DrawComponent.h"

/// Da ordem dele em diante, a cena so desenha dentro da janela; sem janela, volta a desenhar em tudo. Vai aos
/// pares: um antes e um depois do que se quer cortar.
class DrawRecorteComponent : public DrawComponent {
public:
    DrawRecorteComponent(class Actor* owner, std::optional<SDL_Rect> janela, int drawOrder);
    void Draw(SDL_Renderer* renderer) override;

private:
    std::optional<SDL_Rect> mJanela;
};
