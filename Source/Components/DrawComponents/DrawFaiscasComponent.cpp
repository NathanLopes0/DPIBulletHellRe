//
// As faiscas em volta de uma caixa, e as ondas que saem dela.
//

#include "DrawFaiscasComponent.h"

#include <cmath>

#include <SDL_render.h>

#include "Pincel.h"
#include "../../Actors/Actor.h"
#include "../../Interface/Destaque.h"

namespace {
    constexpr float kVoltaDaFaisca = 1.5f;
    constexpr float kLongeDaCaixa = 4.0f;    ///< a mais perto; a mais longe fica a kEspalhadas a mais
    constexpr float kEspalhadas = 11.0f;
    constexpr int kRaioDaOnda = 14;
    constexpr int kEspessuraDaOnda = 4;

    /// Um numero de 0 a 1 que so depende de 'k' e de 'semente': cada faisca tem o seu lugar.
    float Sorteio(const int k, const int semente) {
        const float x = std::sin(static_cast<float>(k) * 12.9898f + static_cast<float>(semente) * 78.233f) * 43758.5453f;
        return x - std::floor(x);
    }

    int Px(const float x) { return static_cast<int>(std::lround(x)); }
}

DrawFaiscasComponent::DrawFaiscasComponent(Actor* owner, const int largura, const int altura, const SDL_Color cor,
                                           const int quantas, const int drawOrder)
    : DrawComponent(owner, drawOrder), mLargura(largura), mAltura(altura), mCor(cor), mQuantas(quantas)
{
}

void DrawFaiscasComponent::Draw(SDL_Renderer* renderer) {

    if (!IsVisible()) return;

    const Pincel::Misturando misturando(renderer);
    const auto w = static_cast<float>(mLargura);
    const auto h = static_cast<float>(mAltura);
    const Vector2 canto = mOwner->GetPosition() - Vector2(w / 2.0f, h / 2.0f);

    for (int k = 0; k < Destaque::kOndas && mOndas >= 0.0f; ++k) {
        const Destaque::Onda onda = Destaque::OndaDaCarta(mOndas, k);
        if (onda.opacidade <= 0.0f) continue;
        const int folga = Px(onda.folga);
        Pincel::Moldura(renderer, Px(canto.x) - folga, Px(canto.y) - folga, mLargura + 2 * folga, mAltura + 2 * folga,
                        kRaioDaOnda + folga / 3, kEspessuraDaOnda, mCor, 0.85f * onda.opacidade);
    }

    // As cruzinhas: a cada volta, noutro lugar da beirada.
    for (int k = 0; k < mQuantas && mForca > 0.0f; ++k) {
        const float fase = mTempo / kVoltaDaFaisca + Sorteio(k, 1);
        const int volta = static_cast<int>(std::floor(fase));
        const float brilho = std::sin(Math::Pi * (fase - std::floor(fase)));
        const float longe = kLongeDaCaixa + kEspalhadas * Sorteio(k + volta, 4);
        // Um ponto do contorno, andando dele: em cima, a direita, embaixo e a esquerda.
        float ao = Sorteio(k * 31 + volta, 2) * 2.0f * (w + h);
        Vector2 onde;
        if (ao < w) onde = Vector2(ao, -longe);
        else if ((ao -= w) < h) onde = Vector2(w + longe, ao);
        else if ((ao -= h) < w) onde = Vector2(ao, h + longe);
        else onde = Vector2(-longe, ao - w);
        const int cx = Px(canto.x + onde.x);
        const int cy = Px(canto.y + onde.y);
        const int braco = 1 + Px(4.0f * brilho);
        Pincel::Cor(renderer, k % 3 == 0 ? Pincel::Clarear(mCor, 0.8f) : mCor, brilho * mForca);
        const SDL_Rect deitada{cx - braco, cy - 1, 2 * braco + 1, 2};
        const SDL_Rect emPe{cx - 1, cy - braco, 2, 2 * braco + 1};
        SDL_RenderFillRect(renderer, &deitada);
        SDL_RenderFillRect(renderer, &emPe);
    }
}
