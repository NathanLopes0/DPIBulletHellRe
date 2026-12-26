//
// A ponte entre a montagem de caminhos e o disco.
//

#include "CaminhosArquivo.h"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <SDL.h>
#include <SDL_log.h>

#include "Caminhos.h"

namespace {

    /// Quantos niveis subir procurando a base.
    constexpr int kMaxNiveis = 5;

    /// A pasta cuja presenca identifica a base. Assets e o unico diretorio que o jogo precisa
    /// achar, entao serve de marco sem inventar um arquivo novo.
    const char* kMarcador = "Assets";

    std::string gBase;
    /// Onde fica a pasta Saves; vazia, e a gBase.
    std::string gBaseDosSaves;
    bool gInicializado = false;

    /// Esta e a unica funcao que olha o disco.
    bool TemAssets(const std::string& diretorio) {
        std::error_code ec;
        return std::filesystem::is_directory(Caminhos::Juntar(diretorio, kMarcador), ec);
    }

}

namespace Caminhos {

bool Inicializar() {

    gInicializado = true;

    // 1.
    if (char* doExe = SDL_GetBasePath()) {
        const std::string partida(doExe);
        SDL_free(doExe);
        gBase = ProcurarSubindo(partida, kMaxNiveis, TemAssets);
        if (!gBase.empty()) {
            SDL_Log("CAMINHOS: base em %s (achada a partir do executavel)", gBase.c_str());
#ifdef __APPLE__
            // ~/Library/Application Support/DPIBulletHellRe/
            if (DentroDeUmApp(gBase)) {
                if (char* daConta = SDL_GetPrefPath(nullptr, "DPIBulletHellRe")) {
                    gBaseDosSaves = daConta;
                    SDL_free(daConta);
                }
            }
#endif
            return true;
        }
    }

    // 2.
    std::error_code ec;
    const std::string trabalho = std::filesystem::current_path(ec).string();
    if (!ec) {
        gBase = ProcurarSubindo(trabalho, kMaxNiveis, TemAssets);
        if (!gBase.empty()) {
            SDL_Log("CAMINHOS: base em %s (achada a partir do diretorio de trabalho)",
                    gBase.c_str());
            return true;
        }
    }

    // 3.
    gBase = "..";
    SDL_Log("CAMINHOS: nao achei uma pasta com \"%s\" dentro, nem subindo %d niveis "
            "a partir do executavel, nem a partir do diretorio de trabalho (%s). "
            "Usando \"..\", que e o comportamento antigo: o jogo so vai achar os "
            "arquivos se for lancado de um nivel abaixo da pasta que contem %s.",
            kMarcador, kMaxNiveis, trabalho.c_str(), kMarcador);
    return false;
}

std::string Asset(const std::string& relativo) {
    if (!gInicializado) {
        // Avisa uma vez.
        static bool avisado = false;
        if (!avisado) {
            avisado = true;
            SDL_Log("CAMINHOS: Asset(\"%s\") foi chamado antes de Inicializar(). "
                    "Usando \"..\" por enquanto.", relativo.c_str());
        }
        gBase = "..";
    }
    return Juntar(Juntar(gBase, kMarcador), relativo);
}

std::string Save(const std::string& relativo) {

    const std::string& base = gBaseDosSaves.empty() ? gBase : gBaseDosSaves;
    const std::string pasta = Juntar(base.empty() ? ".." : base, "Saves");

    std::error_code ec;
    std::filesystem::create_directories(pasta, ec);
    if (ec) {
        // Nao lanca: quem chama trata o arquivo que nao abre.
        SDL_Log("CAMINHOS: nao consegui criar a pasta de saves %s (%s). "
                "O progresso dos alunos nao vai ser gravado.",
                pasta.c_str(), ec.message().c_str());
    }
    return Juntar(pasta, relativo);
}

std::optional<std::string> LerTexto(const std::string& caminho) {
    std::ifstream arquivo(caminho);
    if (!arquivo.is_open()) return std::nullopt;
    std::ostringstream conteudo;
    conteudo << arquivo.rdbuf();
    return conteudo.str();
}

}
