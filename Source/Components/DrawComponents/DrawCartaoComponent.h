//
// O cartao das telas de escolha: a caixa de pixels que cresce e ganha a mira quando o cursor chega.
//

#pragma once

#include <SDL_pixels.h>

#include "DrawComponent.h"

/// Uma caixa de canto em degraus centrada no ator (Pixels.h), de cores chapadas. Em foco ela cresce em
/// poucos quadros (Destaque::kCresce), passa para as cores do foco, e a mira nos cantos abre e fecha com
/// o pulso. Quem anda com o foco e com o pulso e a cena (Interface/Destaque.h).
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
    /// A caixa de outro tamanho: a janela que se abre (Interface/SemestreAparece.h).
    void SetTamanho(const int largura, const int altura) { mLargura = largura; mAltura = altura; }
    /// Aceso: a caixa clareia inteira, no pisca de quem foi escolhido (Interface/Confirmacao.h).
    void SetClarao(const bool aceso) { mClarao = aceso; }
    /// Sem a mira: para os cartoes que ficam encostados.
    void SetCantoneiras(const bool tem) { mCantoneiras = tem; }

private:
    int mLargura;
    int mAltura;
    Cores mParado;
    Cores mEmFoco;
    float mFoco = 0.0f;
    float mPulso = 0.0f;
    bool mClarao = false;
    bool mCantoneiras = true;
};
