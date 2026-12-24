//
// Pedacos de imagem soltos na tela.
//

#include "DrawFigurinhasComponent.h"

#include <algorithm>

#include "../../Motor/Daltonizar.h"

DrawFigurinhasComponent::DrawFigurinhasComponent(Actor* owner, const int drawOrder) : DrawComponent(owner, drawOrder) {}

void DrawFigurinhasComponent::Draw(SDL_Renderer* renderer) {
    if (!IsVisible()) return;
    for (const Figurinha& f : mFigurinhas) {
        if (!f.textura) continue;
        // A textura e do cache, e outro desenho pode te-la deixado de outra cor; a luz volta a ser a inteira.
        Daltonizar::Tinto(f.textura, 255, 255, 255);
        SDL_SetTextureAlphaMod(f.textura, static_cast<Uint8>(std::clamp(f.luz, 0.0f, 1.0f) * 255.0f));
        SDL_RenderCopyEx(renderer, f.textura, &f.quadro, &f.destino, 0.0, nullptr,
                         f.espelhada ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
        SDL_SetTextureAlphaMod(f.textura, 255);
    }
}
