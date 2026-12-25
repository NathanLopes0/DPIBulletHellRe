//
// As planilhas que o jogo escreve em Saves/ (as tentativas e os dados do semestre): acrescentar e regravar.
//

#include "PlanilhaNoDisco.h"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <system_error>
#include <SDL_log.h>

#include "Tentativas.h"
#include "../Motor/Relogio.h"

namespace PlanilhaNoDisco {

namespace {

    /// O arquivo de um formato anterior passa para o atual antes de receber linhas novas: so o
    /// cabecalho muda, e as linhas antigas ficam como estavam (Tentativas::TrocarCabecalho). Um
    /// arquivo que nao e de formato anterior nenhum e guardado de lado, com outro nome, e o novo
    /// comeca do zero - nada se perde, e nada fica com colunas trocadas.
    void AtualizarFormato(const std::string& caminho, const std::string& cabecalho) {
        const std::string conteudo = LerTudo(caminho);
        if (conteudo.empty()) return;
        const auto atualizado = Tentativas::TrocarCabecalho(conteudo, cabecalho);
        if (atualizado) {
            if (*atualizado != conteudo && !Regravar(caminho, *atualizado)) {
                SDL_Log("PLANILHA: nao consegui atualizar o cabecalho de %s.", caminho.c_str());
            }
            return;
        }
        std::filesystem::path antigo(caminho);
        antigo.replace_filename(antigo.stem().string() + "_de_outro_formato_" +
                                Tentativas::NovoId(Relogio::Agora(), 0).substr(0, 15) + ".csv");
        std::error_code ec;
        std::filesystem::rename(caminho, antigo, ec);
        SDL_Log("PLANILHA: %s tinha outras colunas; foi guardado como %s.", caminho.c_str(),
                antigo.string().c_str());
    }

    /// Uma queda de energia pode cortar a ultima linha no meio: a nova nao se emenda nela.
    bool TerminaEmLinha(const std::string& caminho) {
        std::ifstream entrada(caminho, std::ios::binary | std::ios::ate);
        if (!entrada.is_open() || entrada.tellg() <= 0) return true;
        entrada.seekg(-1, std::ios::end);
        return entrada.get() == '\n';
    }
}

std::string LerTudo(const std::string& caminho) {
    std::ifstream entrada(caminho, std::ios::binary);
    if (!entrada.is_open()) return "";
    std::ostringstream conteudo;
    conteudo << entrada.rdbuf();
    return conteudo.str();
}

bool Acrescentar(const std::string& caminho, const std::string& cabecalho,
                 const std::vector<std::string>& linhas) {
    std::error_code ec;
    if (std::filesystem::exists(caminho, ec)) AtualizarFormato(caminho, cabecalho);
    const bool novo = !std::filesystem::exists(caminho, ec)
                   || std::filesystem::file_size(caminho, ec) == 0;
    const auto antes = novo ? 0 : std::filesystem::file_size(caminho, ec);
    const bool cortado = !novo && !TerminaEmLinha(caminho);
    std::ofstream saida(caminho, std::ios::app | std::ios::binary);
    if (!saida.is_open()) {
        SDL_Log("PLANILHA: nao consegui abrir %s.", caminho.c_str());
        return false;
    }
    if (novo) saida << cabecalho << '\n';
    if (cortado) saida << '\n';
    for (const auto& linha : linhas) saida << linha << '\n';
    saida.close();
    if (!saida.good()) {
        // O disco encheu no meio: sai o que entrou pela metade, para quem tentar de novo nao repetir linha.
        std::filesystem::resize_file(caminho, antes, ec);
        SDL_Log("PLANILHA: erro ao escrever %s.", caminho.c_str());
        return false;
    }
    return true;
}

bool Regravar(const std::string& caminho, const std::string& conteudo) {
    const std::string temporario = caminho + ".tmp";
    {
        std::ofstream saida(temporario, std::ios::trunc | std::ios::binary);
        if (!saida.is_open()) return false;
        saida << conteudo;
        saida.close();   // o disco cheio so aparece aqui, e o arquivo pela metade nao pode entrar no lugar do bom
        if (!saida.good()) return false;
    }
    std::error_code ec;
    std::filesystem::rename(temporario, caminho, ec);
    if (ec) {
        SDL_Log("PLANILHA: nao consegui trocar %s (%s).", caminho.c_str(), ec.message().c_str());
        std::filesystem::remove(temporario, ec);
        return false;
    }
    return true;
}

}
