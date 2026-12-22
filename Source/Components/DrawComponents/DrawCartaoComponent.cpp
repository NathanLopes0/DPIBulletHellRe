//
// O cartao das telas de escolha.
//

#include "DrawCartaoComponent.h"

#include <cmath>

#include <SDL_render.h>

#include "Pincel.h"
#include "../../Actors/Actor.h"
#include "../../Interface/Destaque.h"

namespace {
    constexpr int kRaio = 14;
    constexpr int kEspessura = 3;
    /// O brilho em volta: tantas molduras, cada uma mais para fora e mais fraca.
    constexpr int kAneisDoBrilho = 6;
    constexpr int kEntreAneis = 2;
    constexpr float kForcaDoBrilho = 0.34f;
}

DrawCartaoComponent::DrawCartaoComponent(Actor* owner, const int largura, const int altura, const Cores parado,
                                         const Cores emFoco, const int drawOrder)
    : DrawComponent(owner, drawOrder),
      mLargura(largura), mAltura(altura), mParado(parado), mEmFoco(emFoco)
{
}

void DrawCartaoComponent::Draw(SDL_Renderer* renderer) {

    if (!IsVisible()) return;

    const Pincel::Misturando misturando(renderer);
    const float foco = Destaque::Suave(mFoco);
    const int cresce = static_cast<int>(std::lround(static_cast<float>(Destaque::kCresce) * foco));
    const int w = mLargura + 2 * cresce;
    const int h = mAltura + 2 * cresce;
    const int x = static_cast<int>(mOwner->GetPosition().x) - w / 2;
    const int y = static_cast<int>(mOwner->GetPosition().y) - h / 2;
    const SDL_Color moldura = Pincel::Misturar(mParado.moldura, mEmFoco.moldura, foco);
    const SDL_Color fundo = Pincel::Misturar(mParado.fundo, mEmFoco.fundo, foco);

    // O brilho, por fora: some com o foco, e respira com o pulso.
    for (int k = 1; k <= kAneisDoBrilho && foco > 0.0f; ++k) {
        const int folga = kEntreAneis * k;
        const float longe = static_cast<float>(k) / static_cast<float>(kAneisDoBrilho + 1);
        Pincel::Moldura(renderer, x - folga, y - folga, w + 2 * folga, h + 2 * folga, kRaio + folga, kEntreAneis,
                        moldura, kForcaDoBrilho * foco * (1.0f - longe) * (0.45f + 0.55f * mPulso));
    }

    // O fundo, um pouco mais claro em cima, e a moldura por cima.
    if (fundo.a > 0) {
        Pincel::Caixa(renderer, x, y, w, h, kRaio, [fundo](const float t) {
            return t < 0.5f ? Pincel::Clarear(fundo, 0.10f * (1.0f - 2.0f * t))
                            : Pincel::Escurecer(fundo, 0.30f * (2.0f * t - 1.0f));
        });
    }
    Pincel::Moldura(renderer, x, y, w, h, kRaio, kEspessura, moldura, 1.0f - 0.25f * foco * (1.0f - mPulso));
}
