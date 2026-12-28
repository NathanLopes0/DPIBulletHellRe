//
// Monta as camadas da personagem numa textura unica.
//

#include "ComporPersonagem.h"

#include <SDL_image.h>

#include "../Motor/CaminhosArquivo.h"
#include "../Motor/Daltonizar.h"
#include "../Motor/Game.h"

namespace {

    /// Multiplica cada pixel pela cor da camada naquele ponto, preservando o alfa.
    void Tingir(SDL_Surface* s, const Personagens::Camada& camada) {

        if (SDL_MUSTLOCK(s) && SDL_LockSurface(s) != 0) return;

        for (int y = 0; y < s->h; ++y) {

            auto* linha = reinterpret_cast<Uint32*>(
                static_cast<Uint8*>(s->pixels) + static_cast<size_t>(y) * s->pitch);

            for (int x = 0; x < s->w; ++x) {
                Uint8 pr, pg, pb, pa;
                SDL_GetRGBA(linha[x], s->format, &pr, &pg, &pb, &pa);
                if (pa == 0) continue;

                const Personagens::Rgb cor = camada.CorEm(x, y);
                linha[x] = SDL_MapRGBA(s->format,
                                       Personagens::Multiplicar(pr, cor[0]),
                                       Personagens::Multiplicar(pg, cor[1]),
                                       Personagens::Multiplicar(pb, cor[2]),
                                       pa);
            }
        }

        if (SDL_MUSTLOCK(s)) SDL_UnlockSurface(s);
    }

    /// Abre um PNG ja no formato em que a conta de tingir funciona.
    SDL_Surface* AbrirComo32(const std::string& caminho) {

        SDL_Surface* bruta = IMG_Load(caminho.c_str());
        if (bruta == nullptr) {
            SDL_Log("PERSONAGEM: nao consegui abrir a camada %s (%s)",
                    caminho.c_str(), IMG_GetError());
            return nullptr;
        }

        SDL_Surface* convertida = SDL_ConvertSurfaceFormat(bruta, SDL_PIXELFORMAT_RGBA32, 0);
        SDL_FreeSurface(bruta);

        if (convertida == nullptr) {
            SDL_Log("PERSONAGEM: nao consegui converter %s (%s)",
                    caminho.c_str(), SDL_GetError());
        }
        return convertida;
    }
}

namespace Personagens {

Composta Compor(Game* game, const Catalogo& catalogo, const Aparencia& aparencia, const bool formado) {

    Composta saida;

    if (game == nullptr || game->GetRenderer() == nullptr) return saida;

    const std::vector<Camada> camadas = catalogo.Camadas(aparencia, formado);
    if (camadas.empty()) {
        SDL_Log("PERSONAGEM: esta aparencia nao tem camada nenhuma; nada a compor.");
        return saida;
    }

    saida.chaveDaTextura = ChaveDaAparencia(catalogo.Resolver(aparencia), formado);
    saida.atlas = Caminhos::Asset(camadas.front().arte + ".json");

    if (game->TexturaGuardada(saida.chaveDaTextura) != nullptr) {
        saida.ok = true;
        return saida;
    }

    SDL_Surface* destino = nullptr;

    for (const auto& camada : camadas) {

        SDL_Surface* peca = AbrirComo32(Caminhos::Asset(camada.arte + ".png"));
        if (peca == nullptr) continue;   // ja relatado; as outras camadas seguem

        if (camada.tingida) Tingir(peca, camada);

        if (destino == nullptr) {
            // O tamanho vem da primeira camada que abriu, e nao de um numero fixo aqui.
            destino = SDL_CreateRGBSurfaceWithFormat(0, peca->w, peca->h, 32,
                                                     SDL_PIXELFORMAT_RGBA32);
            if (destino == nullptr) {
                SDL_Log("PERSONAGEM: nao consegui criar a superficie de destino (%s)",
                        SDL_GetError());
                SDL_FreeSurface(peca);
                return saida;
            }
            SDL_FillRect(destino, nullptr, SDL_MapRGBA(destino->format, 0, 0, 0, 0));
        }
        else if (peca->w != destino->w || peca->h != destino->h) {
            SDL_Log("PERSONAGEM: a camada %s tem %dx%d e as outras tem %dx%d; ela vai sair "
                    "desalinhada. Todas as pecas precisam do mesmo recorte.",
                    camada.arte.c_str(), peca->w, peca->h, destino->w, destino->h);
        }

        SDL_SetSurfaceBlendMode(peca, SDL_BLENDMODE_BLEND);
        SDL_BlitSurface(peca, nullptr, destino, nullptr);
        SDL_FreeSurface(peca);
    }

    if (destino == nullptr) {
        SDL_Log("PERSONAGEM: nenhuma camada pode ser aberta; a personagem nao foi composta.");
        return saida;
    }

    Daltonizar::Superficie(destino);
    SDL_Texture* textura = SDL_CreateTextureFromSurface(game->GetRenderer(), destino);
    // A silhueta tambem, enquanto ha superficie: a composta nao tem arquivo para LoadSilhueta ler, e
    // o rastro do Elixir do Lucas e feito dela (DrawAnimatedComponent::DefinirRastroDeCor).
    if (textura != nullptr) game->GuardarSilhueta(saida.chaveDaTextura, destino);
    SDL_FreeSurface(destino);

    if (textura == nullptr) {
        SDL_Log("PERSONAGEM: nao consegui criar a textura composta (%s)", SDL_GetError());
        return saida;
    }

    game->GuardarTextura(saida.chaveDaTextura, textura);
    saida.ok = true;
    return saida;
}

}
