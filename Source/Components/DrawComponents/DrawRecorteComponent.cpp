//
// A janela por onde se ve o que uma lista desenha.
//

#include "DrawRecorteComponent.h"

#include <SDL_render.h>

DrawRecorteComponent::DrawRecorteComponent(Actor* owner, const std::optional<SDL_Rect> janela, const int drawOrder)
    : DrawComponent(owner, drawOrder), mJanela(janela) {}

void DrawRecorteComponent::Draw(SDL_Renderer* renderer) { SDL_RenderSetClipRect(renderer, mJanela ? &*mJanela : nullptr); }
