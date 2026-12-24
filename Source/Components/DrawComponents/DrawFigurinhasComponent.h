//
// Pedacos de imagem soltos na tela: o mascote, o rastro e as duvidas do provador dos cosmeticos.
//

#pragma once

#include <vector>

#include <SDL_rect.h>
#include <SDL_render.h>

#include "DrawComponent.h"

/// Desenha uma lista de recortes de textura, em coordenadas de tela, na ordem em que entraram. Quem a enche
/// refaz a lista a cada quadro.
class DrawFigurinhasComponent : public DrawComponent {
public:
    struct Figurinha {
        SDL_Texture* textura = nullptr;
        SDL_Rect quadro{};           ///< o recorte
        SDL_Rect destino{};
        float luz = 1.0f;            ///< a opacidade, de 0 a 1
        bool espelhada = false;
    };

    DrawFigurinhasComponent(class Actor* owner, int drawOrder);
    void Draw(SDL_Renderer* renderer) override;

    void Limpar() { mFigurinhas.clear(); }
    void Acrescentar(const Figurinha& f) { mFigurinhas.push_back(f); }

private:
    std::vector<Figurinha> mFigurinhas;
};
