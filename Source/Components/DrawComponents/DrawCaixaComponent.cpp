//
// Uma caixa desenhada: moldura, e preenchimento opcional.
//

#include "DrawCaixaComponent.h"
#include "../../Motor/Daltonizar.h"

#include <SDL_render.h>

#include "../../Actors/Actor.h"

DrawCaixaComponent::DrawCaixaComponent(Actor* owner, const int largura, const int altura,
                                       const SDL_Color moldura, const SDL_Color fundo,
                                       const int espessura, const int drawOrder)
    : DrawComponent(owner, drawOrder),
      mLargura(largura), mAltura(altura),
      mMoldura(moldura), mFundo(fundo), mEspessura(espessura)
{
}

void DrawCaixaComponent::Draw(SDL_Renderer* renderer) {

    if (!IsVisible()) return;

    const Vector2 pos = mOwner->GetPosition();
    const SDL_Rect fora = {static_cast<int>(pos.x) - mLargura / 2,
                           static_cast<int>(pos.y) - mAltura / 2,
                           mLargura, mAltura};

    // A mistura precisa estar ligada para fundo com alfa funcionar.
    SDL_BlendMode anterior;
    SDL_GetRenderDrawBlendMode(renderer, &anterior);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

    if (!mFaixas.empty()) {
        // Pelo miolo, e nao pela caixa toda: a moldura cobriria parte da primeira e da ultima.
        const int n = static_cast<int>(mFaixas.size());
        const int miolo = fora.w - 2 * mEspessura;
        for (int i = 0; i < n; ++i) {
            const int x0 = miolo * i / n, x1 = miolo * (i + 1) / n;
            const SDL_Rect faixa = {fora.x + mEspessura + x0, fora.y, x1 - x0, fora.h};
            const SDL_Color& cor = mFaixas[static_cast<size_t>(i)];
            Daltonizar::CorDeDesenho(renderer, cor.r, cor.g, cor.b, cor.a);
            SDL_RenderFillRect(renderer, &faixa);
        }
    }
    else if (mFundo.a > 0) {
        Daltonizar::CorDeDesenho(renderer, mFundo.r, mFundo.g, mFundo.b, mFundo.a);
        SDL_RenderFillRect(renderer, &fora);
    }

    Daltonizar::CorDeDesenho(renderer, mMoldura.r, mMoldura.g, mMoldura.b, mMoldura.a);
    const SDL_Rect lados[4] = {
        {fora.x, fora.y, fora.w, mEspessura},                          // topo
        {fora.x, fora.y + fora.h - mEspessura, fora.w, mEspessura},     // base
        {fora.x, fora.y, mEspessura, fora.h},                           // esquerda
        {fora.x + fora.w - mEspessura, fora.y, mEspessura, fora.h}      // direita
    };
    SDL_RenderFillRects(renderer, lados, 4);

    SDL_SetRenderDrawBlendMode(renderer, anterior);
}
