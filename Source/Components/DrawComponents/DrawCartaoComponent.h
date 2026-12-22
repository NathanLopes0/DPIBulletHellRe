//
// O cartao das telas de escolha: a caixa que cresce, brilha e pulsa quando o cursor chega.
//

#pragma once

#include <SDL_pixels.h>

#include "DrawComponent.h"

/// Uma caixa de pontas redondas centrada no ator, com um degrade leve e uma moldura. Em foco ela
/// cresce (Destaque::kCresce), passa para as cores do foco e ganha um brilho em volta, que respira
/// com o pulso. Quem anda com o foco e com o pulso e a cena (Interface/Destaque.h).
class DrawCartaoComponent : public DrawComponent {

public:
    struct Cores {
        SDL_Color moldura;
        SDL_Color fundo;
    };

    DrawCartaoComponent(class Actor* owner, int largura, int altura, Cores parado, Cores emFoco,
                        int drawOrder = 100);

    void Draw(SDL_Renderer* renderer) override;

    /// O foco (0 a 1) e o pulso da moldura (0 a 1).
    void SetFoco(const float foco, const float pulso) { mFoco = foco; mPulso = pulso; }
    void SetCores(const Cores parado, const Cores emFoco) { mParado = parado; mEmFoco = emFoco; }

private:
    int mLargura;
    int mAltura;
    Cores mParado;
    Cores mEmFoco;
    float mFoco = 0.0f;
    float mPulso = 0.0f;
};
