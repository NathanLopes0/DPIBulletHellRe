//
// O simbolo do botao que troca a carta do aprendizado.
//

#include "DrawSimboloDaTrocaComponent.h"

#include <array>

#include <SDL_render.h>

#include "Pixels.h"
#include "../../Actors/Actor.h"

namespace {
    constexpr int kLado = 2;
    constexpr int kPixels = 13;
    /// Uma seta e a outra de cabeca para baixo.
    constexpr std::array<const char*, kPixels> kSetas{
        "....#####....",
        "..#########.#",
        ".###.....####",
        ".##.......###",
        "##.......####",
        "##...........",
        ".............",
        "...........##",
        "####.......##",
        "###.......##.",
        "####.....###.",
        "#.#########..",
        "....#####....",
    };
}

DrawSimboloDaTrocaComponent::DrawSimboloDaTrocaComponent(Actor* owner, const int drawOrder)
    : DrawComponent(owner, drawOrder)
{
}

void DrawSimboloDaTrocaComponent::Draw(SDL_Renderer* renderer) {
    if (!IsVisible()) return;
    const Pincel::Misturando misturando(renderer);
    const Vector2 meio = mOwner->GetPosition();
    constexpr int kMetade = kPixels * kLado / 2;
    Pixels::Desenho(renderer, static_cast<int>(meio.x) - kMetade, static_cast<int>(meio.y) - kMetade, kLado, kSetas,
                    [this](char) { return mCor; });
}
