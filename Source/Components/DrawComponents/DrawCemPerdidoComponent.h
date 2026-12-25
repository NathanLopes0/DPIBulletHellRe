//
// O 100 que se quebra, no acerto que tira a nota cheia do alcance.
//

#pragma once

#include <SDL_render.h>

#include "DrawComponent.h"

/// O "100" dourado que aparece no dono, racha e cai (BarraDaNota::QuebraDoCem). Invisivel ate Quebrar.
class DrawCemPerdidoComponent : public DrawComponent {
public:
    explicit DrawCemPerdidoComponent(class Actor* owner, int drawOrder);

    void Update(float deltaTime) override;
    void Draw(SDL_Renderer* renderer) override;

    /// Comeca (ou recomeca) a quebra.
    void Quebrar() { mTempo = 0.0f; }

private:
    float mTempo = -1.0f;   ///< negativo: nada a mostrar
};
