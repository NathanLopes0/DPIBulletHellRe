//
// O 100 que se quebra.
//

#include "DrawCemPerdidoComponent.h"

#include <array>
#include <cmath>
#include <string_view>

#include "../../Actors/Actor.h"
#include "../../Interface/BarraDaNota.h"
#include "Pincel.h"

namespace {
    constexpr int kColunas = 17;
    constexpr int kLinhas = 7;
    /// O lado de cada quadradinho, em pixels.
    constexpr int kLado = 5;
    constexpr std::array<std::string_view, kLinhas> kCem = {
        "..#....###...###.",
        ".##...#...#.#...#",
        "..#...#...#.#...#",
        "..#...#...#.#...#",
        "..#...#...#.#...#",
        "..#...#...#.#...#",
        ".###...###...###.",
    };
    /// Em cada linha, a primeira coluna da metade direita: a rachadura em ziguezague, no meio do zero.
    constexpr std::array<int, kLinhas> kRachadura = {9, 8, 9, 7, 8, 7, 8};

    constexpr SDL_Color kOuro{255, 215, 80, 255};
    constexpr SDL_Color kApagado{120, 122, 135, 255};
    constexpr SDL_Color kSombra{10, 10, 18, 220};
}

using namespace Pincel;

DrawCemPerdidoComponent::DrawCemPerdidoComponent(Actor* owner, const int drawOrder) : DrawComponent(owner, drawOrder) {}

void DrawCemPerdidoComponent::Update(const float deltaTime) {
    if (mTempo < 0.0f) return;
    mTempo += deltaTime;
    if (mTempo >= BarraDaNota::kDuracaoDaQuebra) mTempo = -1.0f;
}

void DrawCemPerdidoComponent::Draw(SDL_Renderer* renderer) {
    if (!mIsVisible || mTempo < 0.0f) return;
    const Misturando misturando(renderer);
    const BarraDaNota::Quebra q = BarraDaNota::QuebraDoCem(mTempo);
    const Vector2 centro = mOwner->GetPosition();
    const SDL_Color cor = Misturar(kOuro, kApagado, q.cinza);

    // A sombra inteira antes, para o contorno de um quadradinho nao cobrir o vizinho.
    for (const bool sombra : {true, false}) {
        const int borda = sombra ? 2 : 0;
        Cor(renderer, sombra ? kSombra : cor, q.opacidade);
        for (int l = 0; l < kLinhas; ++l) {
            for (int c = 0; c < kColunas; ++c) {
                if (kCem[static_cast<std::size_t>(l)][static_cast<std::size_t>(c)] != '#') continue;
                // Cada metade gira em volta do proprio meio, e anda para o lado dela.
                const float lado = c < kRachadura[static_cast<std::size_t>(l)] ? -1.0f : 1.0f;
                const float eixo = lado * static_cast<float>(kColunas * kLado) / 4.0f;
                const float x = (static_cast<float>(c) - static_cast<float>(kColunas - 1) / 2.0f) * kLado - eixo;
                const float y = (static_cast<float>(l) - static_cast<float>(kLinhas - 1) / 2.0f) * kLado;
                const float seno = std::sin(q.giro * lado), cosseno = std::cos(q.giro * lado);
                const float px = centro.x + eixo + lado * q.afastamento + x * cosseno - y * seno;
                const float py = centro.y + q.queda + x * seno + y * cosseno;
                const SDL_Rect quadradinho{static_cast<int>(std::lround(px)) - kLado / 2 - borda,
                                           static_cast<int>(std::lround(py)) - kLado / 2 - borda,
                                           kLado + 2 * borda, kLado + 2 * borda};
                SDL_RenderFillRect(renderer, &quadradinho);
            }
        }
    }
}
