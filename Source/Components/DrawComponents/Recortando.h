//
// Um pedaco da tela em que se desenha por um instante.
//

#pragma once

#include <SDL_rect.h>
#include <SDL_render.h>

/// Enquanto existe, so se desenha dentro de 'janela', e dentro do recorte que ja valia. No fim, ele volta.
class Recortando {
public:
    Recortando(SDL_Renderer* r, const SDL_Rect& janela) : mR(r), mHavia(SDL_RenderIsClipEnabled(r) == SDL_TRUE) {
        SDL_Rect corte = janela;
        if (mHavia) {
            SDL_RenderGetClipRect(r, &mAntes);
            // Sem nada em comum, um recorte de lado zero, que nao deixa desenhar.
            if (!SDL_IntersectRect(&mAntes, &janela, &corte)) corte = {janela.x, janela.y, 0, 0};
        }
        SDL_RenderSetClipRect(r, &corte);
    }
    ~Recortando() { SDL_RenderSetClipRect(mR, mHavia ? &mAntes : nullptr); }
    Recortando(const Recortando&) = delete;
    Recortando& operator=(const Recortando&) = delete;

private:
    SDL_Renderer* mR;
    bool mHavia;
    SDL_Rect mAntes{};
};
