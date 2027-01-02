//
// A ponte entre o Natal e as imagens: o alfa de um quadro, lido do disco.
//

#include "NatalArquivo.h"

#include <algorithm>
#include <cstddef>
#include <map>

#include <SDL_image.h>
#include <SDL_log.h>

namespace NatalArquivo {

namespace {

    /// O alfa do retangulo (x, y, w, h) da imagem, cortado ao que existe dela. Vazio se nao abrir.
    std::optional<Natal::Alfa> LerAlfa(const std::string& caminho, int x, int y, int w, int h, const bool inteira) {
        SDL_Surface* lida = IMG_Load(caminho.c_str());
        if (!lida) {
            SDL_Log("NATAL: nao consegui ler %s para por o gorro (%s).", caminho.c_str(), IMG_GetError());
            return std::nullopt;
        }
        // RGBA32 e R, G, B, A nessa ordem na memoria, em qualquer maquina.
        SDL_Surface* rgba = SDL_ConvertSurfaceFormat(lida, SDL_PIXELFORMAT_RGBA32, 0);
        SDL_FreeSurface(lida);
        if (!rgba) return std::nullopt;

        if (inteira) {
            x = 0;
            y = 0;
            w = rgba->w;
            h = rgba->h;
        }
        x = std::clamp(x, 0, rgba->w);
        y = std::clamp(y, 0, rgba->h);
        w = std::clamp(w, 0, rgba->w - x);
        h = std::clamp(h, 0, rgba->h - y);

        Natal::Alfa alfa;
        alfa.largura = w;
        alfa.altura = h;
        alfa.valores.resize(static_cast<size_t>(w) * static_cast<size_t>(h));
        if (SDL_LockSurface(rgba) == 0) {
            for (int j = 0; j < h; ++j) {
                const auto* linha = static_cast<const Uint8*>(rgba->pixels) + (y + j) * rgba->pitch;
                for (int i = 0; i < w; ++i) {
                    alfa.valores[static_cast<size_t>(j) * static_cast<size_t>(w) + static_cast<size_t>(i)] =
                        linha[4 * (x + i) + 3];
                }
            }
            SDL_UnlockSurface(rgba);
        }
        SDL_FreeSurface(rgba);
        return alfa;
    }

    /// O alfa da folha inteira, lida do disco uma vez: a folha de um professor tem dezenas de quadros, e o
    /// gorro de cada um e pedido no meio da luta.
    const std::optional<Natal::Alfa>& FolhaInteira(const std::string& caminho) {
        static std::map<std::string, std::optional<Natal::Alfa>> folhas;
        const auto it = folhas.find(caminho);
        return it != folhas.end() ? it->second : folhas.emplace(caminho, LerAlfa(caminho, 0, 0, 0, 0, true)).first->second;
    }

    /// O pedaco (x, y, w, h) de um alfa, cortado ao que existe dele.
    Natal::Alfa Recortar(const Natal::Alfa& folha, int x, int y, int w, int h) {
        x = std::clamp(x, 0, folha.largura);
        y = std::clamp(y, 0, folha.altura);
        w = std::clamp(w, 0, folha.largura - x);
        h = std::clamp(h, 0, folha.altura - y);
        Natal::Alfa alfa;
        alfa.largura = w;
        alfa.altura = h;
        alfa.valores.reserve(static_cast<size_t>(w) * static_cast<size_t>(h));
        for (int j = 0; j < h; ++j) {
            const auto linha = folha.valores.begin() + static_cast<std::ptrdiff_t>(y + j) * folha.largura + x;
            alfa.valores.insert(alfa.valores.end(), linha, linha + w);
        }
        return alfa;
    }

    std::map<std::string, std::optional<Natal::Gorro>>& Guardados() {
        static std::map<std::string, std::optional<Natal::Gorro>> guardados;
        return guardados;
    }
}

std::optional<Natal::Gorro> DoProfessor(const std::string& caminho, const int x, const int y, const int w, const int h) {
    const std::string chave = caminho + "#" + std::to_string(x) + "," + std::to_string(y) + "," + std::to_string(w) +
                              "," + std::to_string(h);
    auto& guardados = Guardados();
    if (const auto it = guardados.find(chave); it != guardados.end()) return it->second;

    std::optional<Natal::Gorro> gorro;
    if (const auto& folha = FolhaInteira(caminho)) gorro = Natal::NaCabeca(Recortar(*folha, x, y, w, h));
    guardados.emplace(chave, gorro);
    return gorro;
}

std::optional<Natal::Gorro> NaLetra(const std::string& caminho, const int x, const int y, const int w, const int h,
                                    const float topoVisivel, const Natal::Chapeu& chapeu) {
    const std::string chave = caminho + "#letra" + std::to_string(x) + "," + std::to_string(y) + "," +
                              std::to_string(w) + "," + std::to_string(h) + "@" + std::to_string(topoVisivel) + chapeu.arte;
    auto& guardados = Guardados();
    if (const auto it = guardados.find(chave); it != guardados.end()) return it->second;

    std::optional<Natal::Gorro> gorro;
    if (const auto alfa = LerAlfa(caminho, x, y, w, h, false)) gorro = Natal::NaPrimeiraLetra(*alfa, topoVisivel, chapeu);
    guardados.emplace(chave, gorro);
    return gorro;
}

}
