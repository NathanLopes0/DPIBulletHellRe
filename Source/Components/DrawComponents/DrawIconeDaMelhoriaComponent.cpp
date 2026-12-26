//
// O icone de uma melhoria das horas complementares.
//

#include "DrawIconeDaMelhoriaComponent.h"

#include <array>

#include <SDL_render.h>

#include "Pixels.h"
#include "../../Actors/Actor.h"

namespace {
    constexpr int kPixels = DrawIconeDaMelhoriaComponent::kTamanho / Pixels::kLado;
    using Desenho = std::array<const char*, kPixels>;

    /// As duas setas do botao da troca (DrawSimboloDaTrocaComponent), uma de cada cor.
    constexpr Desenho kSetas{
        ".....aaaa.....",
        "...aaaaaaaa.a.",
        "..aaa....aaaa.",
        "..aa......aaa.",
        ".aa......aaaa.",
        ".aa...........",
        "..............",
        "..............",
        "...........bb.",
        ".bbbb......bb.",
        ".bbb......bb..",
        ".bbbb....bbb..",
        ".b.bbbbbbbb...",
        ".....bbbb.....",
    };
    /// A folha da prova, com o 2 de quem a faz de novo.
    constexpr Desenho kSegundaChamada{
        "..ppppppppp...",
        "..pppppppppp..",
        "..ppppvvvpppp.",
        "..pppvpppvpps.",
        "..pppppppvpps.",
        "..ppppppvppps.",
        "..pppppvpppps.",
        "..ppppvppppps.",
        "..pppvvvvvpps.",
        "..pppppppppps.",
        "..pllllllllps.",
        "..pppppppppps.",
        "..plllllpppps.",
        "...ssssssssss.",
    };
    /// O frasco do laboratorio.
    constexpr Desenho kFrasco{
        "....cccccc....",
        ".....c..c.....",
        ".....c..c.....",
        ".....c..c.....",
        ".....c..c.....",
        "....c....c....",
        "....c....c....",
        "...cgggwggc...",
        "...cggggggc...",
        "..cgwggggggc..",
        "..cgggggwggc..",
        ".cggggggggggc.",
        ".cggwgggggggc.",
        ".cccccccccccc.",
    };
    /// O papel com a cruz.
    constexpr Desenho kPapelDoMedico{
        "..ppppppppp...",
        "..pppppppppp..",
        "..pppppggpppp.",
        "..pppppggppps.",
        "..pppggggggps.",
        "..pppggggggps.",
        "..pppppggppps.",
        "..pppppggppps.",
        "..pppppppppps.",
        "..pllllllllps.",
        "..pppppppppps.",
        "..pllllppppps.",
        "..pppppppppps.",
        "...ssssssssss.",
    };
    /// As divisas de quem ja serviu, com a estrela.
    constexpr Desenho kDivisas{
        "......bb......",
        "......bb......",
        "...bbbbbbbb...",
        "....bbbbbb....",
        "....bb..bb....",
        "..............",
        ".bb........bb.",
        ".bbbb....bbbb.",
        "...bbbbbbbb...",
        ".oo..bbbb..oo.",
        ".oooo.bb.oooo.",
        "...oooooooo...",
        ".....oooo.....",
        "......oo......",
    };

    const Desenho& Do(const HorasDoSemestre::Melhoria m) {
        using HorasDoSemestre::Melhoria;
        switch (m) {
            case Melhoria::Monitoria:    return kSetas;
            case Melhoria::Substitutiva: return kSegundaChamada;
            case Melhoria::Bolsa:        return kFrasco;
            case Melhoria::Atestado:     return kPapelDoMedico;
            case Melhoria::Veterano:     return kDivisas;
        }
        return kSetas;
    }

    SDL_Color CorDe(const char letra) {
        switch (letra) {
            case 'a': return {110, 190, 255, 255};   // o azul do aluno
            case 'b': return {255, 214, 90, 255};    // o dourado do foco
            case 'o': return {214, 150, 20, 255};
            case 'p': return {238, 234, 220, 255};   // o papel, a sombra dele e as linhas escritas
            case 's': return {176, 170, 150, 255};
            case 'l': return {140, 146, 166, 255};
            case 'v': return {226, 82, 74, 255};     // a caneta vermelha
            case 'g': return {96, 200, 128, 255};
            case 'c': return {206, 226, 236, 255};   // o vidro
            default:  return {255, 255, 255, 255};
        }
    }
}

DrawIconeDaMelhoriaComponent::DrawIconeDaMelhoriaComponent(Actor* owner, const HorasDoSemestre::Melhoria melhoria,
                                                           const int drawOrder)
    : DrawComponent(owner, drawOrder), mMelhoria(melhoria)
{
}

void DrawIconeDaMelhoriaComponent::Draw(SDL_Renderer* renderer) {
    if (!IsVisible()) return;
    const Pincel::Misturando misturando(renderer);
    const Vector2 meio = mOwner->GetPosition();
    Pixels::Desenho(renderer, static_cast<int>(meio.x) - kTamanho / 2, static_cast<int>(meio.y) - kTamanho / 2,
                    Pixels::kLado, Do(mMelhoria), CorDe);
}
