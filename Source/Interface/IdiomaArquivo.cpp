//
// A ponte entre o idioma do jogo e o disco.
//

#include "IdiomaArquivo.h"

#include <algorithm>
#include <filesystem>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include <SDL_log.h>

#include "../Motor/CaminhosArquivo.h"

namespace IdiomaArquivo {

void Usar(const Idioma::Lingua l) {
    Idioma::Dicionario traducoes;
    if (l != Idioma::Lingua::Portugues) {
        const std::string pasta = Caminhos::Asset(std::string("Idiomas/") + Idioma::NomeNoArquivo(l));
        std::vector<std::string> arquivos;
        std::error_code erro;
        for (std::filesystem::directory_iterator it(pasta, erro), fim; !erro && it != fim; it.increment(erro)) {
            if (it->path().extension() == ".json") arquivos.push_back(it->path().filename().string());
        }
        std::sort(arquivos.begin(), arquivos.end());

        std::vector<std::string> problemas;
        for (const std::string& nome : arquivos) {
            if (const auto texto = Caminhos::LerTexto(pasta + "/" + nome)) traducoes.Juntar(*texto, nome, problemas);
            else problemas.push_back(nome + ": nao consegui abrir");
        }
        for (const std::string& p : problemas) SDL_Log("IDIOMA: %s", p.c_str());
        if (traducoes.Quantas() == 0) {
            SDL_Log("IDIOMA: nenhuma traducao em %s. O jogo fica em portugues.", pasta.c_str());
            Idioma::Definir(Idioma::Lingua::Portugues, {});
            return;
        }
        SDL_Log("IDIOMA: %s, com %d traducoes.", Idioma::NomeNoArquivo(l), static_cast<int>(traducoes.Quantas()));
    }
    Idioma::Definir(l, std::move(traducoes));
}

std::string Imagem(const std::string& relativo) {
    if (Idioma::Atual() != Idioma::Lingua::Portugues) {
        const std::string dela =
            Caminhos::Asset(std::string("Idiomas/") + Idioma::NomeNoArquivo(Idioma::Atual()) + "/" + relativo);
        std::error_code erro;
        if (std::filesystem::exists(dela, erro)) return dela;
    }
    return Caminhos::Asset(relativo);
}

}
