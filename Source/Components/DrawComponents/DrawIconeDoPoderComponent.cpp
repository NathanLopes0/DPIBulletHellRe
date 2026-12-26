//
// O desenho de um numero da carta do aprendizado.
//

#include "DrawIconeDoPoderComponent.h"

#include <array>

#include <SDL_render.h>

#include "Pixels.h"
#include "SimboloDaClasse.h"
#include "../../Actors/Actor.h"

namespace {
    constexpr int kLado = 2;
    constexpr int kPixels = 11;
    /// '#' e a cor do icone, e '+' o detalhe dele.
    using Desenho = std::array<const char*, kPixels>;

    constexpr Desenho kRelogio{
        "...#####...",
        "..#.....#..",
        ".#...+...#.",
        "#....+....#",
        "#....+....#",
        "#....+++..#",
        "#.........#",
        "#.........#",
        ".#.......#.",
        "..#.....#..",
        "...#####...",
    };
    constexpr Desenho kAmpulheta{
        ".#########.",
        "..#.....#..",
        "..#+++++#..",
        "...#+++#...",
        "....#+#....",
        ".....#.....",
        "....#+#....",
        "...#.+.#...",
        "..#.+++.#..",
        "..#+++++#..",
        ".#########.",
    };
    constexpr Desenho kBalao{
        "...........",
        ".#########.",
        "###########",
        "###########",
        "##+##+##+##",
        "###########",
        "###########",
        ".#########.",
        "..###......",
        "..##.......",
        "..#........",
    };
    constexpr Desenho kMira{
        ".....#.....",
        ".....#.....",
        "...#####...",
        "..#.....#..",
        "..#..+..#..",
        "###.+++.###",
        "..#..+..#..",
        "..#.....#..",
        "...#####...",
        ".....#.....",
        ".....#.....",
    };
    constexpr Desenho kTiro{
        ".....#.....",
        "....###....",
        "....###....",
        "...##+##...",
        ".###+++###.",
        "###+++++###",
        ".###+++###.",
        "...##+##...",
        "....###....",
        "....###....",
        ".....#.....",
    };
    const SDL_Color kAzul{120, 200, 255, 255};
    const SDL_Color kAreia{255, 214, 120, 255};
    const SDL_Color kBranco{235, 240, 255, 255};
    const SDL_Color kMarinho{12, 16, 34, 255};
    const SDL_Color kLilas{178, 150, 250, 255};
    const SDL_Color kVermelho{240, 96, 96, 255};
    const SDL_Color kMiolo{255, 214, 200, 255};
}

DrawIconeDoPoderComponent::DrawIconeDoPoderComponent(Actor* owner, const Aprendizados::Icone icone, const int drawOrder)
    : DrawComponent(owner, drawOrder), mIcone(icone)
{
}

void DrawIconeDoPoderComponent::Draw(SDL_Renderer* renderer) {
    if (!IsVisible()) return;
    const Pincel::Misturando misturando(renderer);
    const Vector2 meio = mOwner->GetPosition();
    const auto pixels = [&](const Desenho& desenho, const SDL_Color cor, const SDL_Color detalhe) {
        constexpr int kMetade = kPixels * kLado / 2;
        Pixels::Desenho(renderer, static_cast<int>(meio.x) - kMetade, static_cast<int>(meio.y) - kMetade, kLado, desenho,
                        [&](const char c) { return c == '+' ? detalhe : cor; });
    };
    // Os que ja tem forma na carta e na luta usam a mesma: o simbolo da classe.
    const auto daClasse = [&](const Aprendizados::Tipo tipo) {
        SimboloDaClasse::Desenhar(renderer, tipo, meio, static_cast<float>(kPixels * kLado) / 2.0f + 2.0f, SimboloDaClasse::Cor(tipo));
    };
    switch (mIcone) {
        case Aprendizados::Icone::Espera:  pixels(kRelogio, kAzul, kBranco); break;
        case Aprendizados::Icone::Duracao: pixels(kAmpulheta, kBranco, kAreia); break;
        case Aprendizados::Icone::Duvida:  pixels(kBalao, kBranco, kMarinho); break;
        case Aprendizados::Icone::Acerto:  pixels(kMira, kLilas, kBranco); break;
        case Aprendizados::Icone::Tiro:    pixels(kTiro, kVermelho, kMiolo); break;
        case Aprendizados::Icone::Raspao:  daClasse(Aprendizados::Tipo::Raspao); break;
        case Aprendizados::Icone::Escudo:  daClasse(Aprendizados::Tipo::Defesa); break;
        case Aprendizados::Icone::Estrela: daClasse(Aprendizados::Tipo::PontoExtra); break;
        case Aprendizados::Icone::Foco:    daClasse(Aprendizados::Tipo::Foco); break;
    }
}
