//
// A ponte entre as regras do semestre lidas de arquivo e o jogo.
//

#include "SemestreArquivo.h"

#include <SDL_log.h>

#include "MateriasArquivo.h"
#include "../Motor/CaminhosArquivo.h"

namespace Semestre {

const Regras& Carregadas() {

    // Construida na primeira chamada, depois das materias, de que ela depende.
    static const Regras regras = [] {

        const std::string caminho = Caminhos::Asset("semestre.json");

        const std::optional<std::string> texto = Caminhos::LerTexto(caminho);
        if (!texto) {
            SDL_Log("SEMESTRE: nao consegui abrir %s. O Modo Semestre fica fechado.", caminho.c_str());
            Regras vazias;
            vazias.problemas.push_back("sem o arquivo " + caminho);
            return vazias;
        }

        Regras lidas = LerRegras(*texto, Materias::Carregadas());
        for (const auto& p : lidas.problemas) {
            SDL_Log("SEMESTRE: %s", p.c_str());
        }
        SDL_Log("SEMESTRE: %zu grupo(s) e %zu etapa(s) de %s", lidas.grupos.size(), lidas.etapas.size(),
                caminho.c_str());
        return lidas;
    }();

    return regras;
}

}
