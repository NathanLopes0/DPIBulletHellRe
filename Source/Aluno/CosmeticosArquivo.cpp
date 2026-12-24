//
// A ponte entre o catalogo dos cosmeticos lido de arquivo e o jogo.
//

#include "CosmeticosArquivo.h"

#include <SDL_log.h>

#include "../Motor/CaminhosArquivo.h"

namespace Cosmeticos {

const Catalogo& Carregados() {
    static const Catalogo catalogo = [] {
        const std::string caminho = Caminhos::Asset("cosmeticos.json");
        const std::optional<std::string> texto = Caminhos::LerTexto(caminho);
        if (!texto) {
            SDL_Log("COSMETICOS: nao consegui abrir %s; a loja fica vazia.", caminho.c_str());
            return Catalogo{};
        }
        Catalogo lido = LerCatalogo(*texto);
        for (const std::string& p : lido.problemas) SDL_Log("COSMETICOS: %s", p.c_str());
        return lido;
    }();
    return catalogo;
}

}
