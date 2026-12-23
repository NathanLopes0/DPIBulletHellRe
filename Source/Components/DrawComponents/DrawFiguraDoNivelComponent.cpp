//
// A figura de cada nivel na escolha da dificuldade.
//

#include "DrawFiguraDoNivelComponent.h"

#include "Pixels.h"
#include "../../Actors/Actor.h"
#include "../../Interface/Destaque.h"

namespace {
    constexpr int kLargura = 13;
    constexpr int kAltura = 12;
    using Quadro = const char* const[kAltura];

    // '#' o contorno, 'b' a folha, 'l' a linha escrita, 'c' a capa, 's' a folha que vira.
    constexpr Quadro kLivro[] = {
        {".............",
         ".............",
         "#####...#####",
         "#bbbb#.#bbbb#",
         "#bllbb#bbllb#",
         "#bbbbb#bbbbb#",
         "#bllbb#bbllb#",
         "#bbbbb#bbbbb#",
         "#cbbbb#bbbbc#",
         "#ccccccccccc#",
         "#############",
         "............."},
        {".............",
         "........####.",
         "#####..#sss#.",
         "#bbbb##sss###",
         "#bllbb#ss#lb#",
         "#bbbbb#s#bbb#",
         "#bllbb##bllb#",
         "#bbbbb#bbbbb#",
         "#cbbbb#bbbbc#",
         "#ccccccccccc#",
         "#############",
         "............."},
        {".....###.....",
         ".....#s#.....",
         "######s######",
         "#bbbb#s#bbbb#",
         "#bllb#s#bllb#",
         "#bbbb#s#bbbb#",
         "#bllb#s#bllb#",
         "#bbbbb#bbbbb#",
         "#cbbbb#bbbbc#",
         "#ccccccccccc#",
         "#############",
         "............."},
        {".............",
         ".####........",
         ".#sss#..#####",
         "###sss##bbbb#",
         "#bl#ss#bbllb#",
         "#bbb#s#bbbbb#",
         "#bllb##bbllb#",
         "#bbbbb#bbbbb#",
         "#cbbbb#bbbbc#",
         "#ccccccccccc#",
         "#############",
         "............."},
    };
    // 'v' o vermelho, 'o' o laranja, 'a' o amarelo do miolo.
    constexpr Quadro kChama[] = {
        {"......#......",
         ".....#v#.....",
         ".....#vv#....",
         "..#.#vvv#....",
         ".#v##vvvv#...",
         ".#vvvvovv#.#.",
         "#vvvvoovvv#v#",
         "#vvooooovvvv#",
         "#vvoaaaoovvv#",
         ".#voaaaaovv#.",
         ".#vooaaaovv#.",
         "..#########.."},
        {".............",
         "......##.....",
         ".....#vv#....",
         "....#vvv#.#..",
         "...#vvvv##v#.",
         ".#.#vvovvvv#.",
         "#v#vvvoovvvv#",
         "#vvvvoooovvv#",
         "#vvvooaaaovv#",
         ".#vvoaaaaov#.",
         ".#vvoaaaoov#.",
         "..#########.."},
        {".....#.......",
         "....#v#......",
         "....#vv#.#...",
         "....#vvv#v#..",
         "...#vvvvvvv#.",
         ".#.#vvovvvv#.",
         "#v#vvooovvv#.",
         "#vvvvooaovvv#",
         "#vvvooaaaovv#",
         ".#vvoaaaaov#.",
         ".#vvooaaoov#.",
         "..#########.."},
    };

    SDL_Color CorDaLetra(const char letra) {
        switch (letra) {
            case 'b': return {236, 240, 252, 255};
            case 's': return {202, 216, 250, 255};
            case 'l': return {94, 150, 214, 255};
            case 'c': return {38, 92, 160, 255};
            case 'v': return {226, 58, 52, 255};
            case 'o': return {255, 140, 46, 255};
            case 'a': return {255, 222, 98, 255};
            default:  return Pixels::kMarinho;
        }
    }
}

DrawFiguraDoNivelComponent::DrawFiguraDoNivelComponent(Actor* owner, const Dificuldade::Nivel nivel, const int drawOrder)
    : DrawComponent(owner, drawOrder), mNivel(nivel)
{
}

void DrawFiguraDoNivelComponent::Draw(SDL_Renderer* renderer) {
    if (!IsVisible()) return;
    const Pincel::Misturando misturando(renderer);
    const int x = static_cast<int>(mOwner->GetPosition().x) - kLargura * Pixels::kLado / 2;
    const int y = static_cast<int>(mOwner->GetPosition().y) - kAltura * Pixels::kLado / 2;
    const bool emFoco = mFoco > 0.5f;
    const float alfa = emFoco ? 1.0f : 0.5f;
    // O livro fica aberto, vira a pagina, e espera de novo; a chama nao para.
    if (mNivel == Dificuldade::Nivel::Dificil) {
        const int q = emFoco ? Destaque::QuadroEm(mTempo, 7.0f, 3) : 0;
        Pixels::Desenho(renderer, x, y, Pixels::kLado, kChama[q], CorDaLetra, alfa);
    } else {
        const int passo = emFoco ? Destaque::QuadroEm(mTempo, 9.0f, 12) : 0;
        Pixels::Desenho(renderer, x, y, Pixels::kLado, kLivro[passo < 4 ? passo : 0], CorDaLetra, alfa);
    }
}
