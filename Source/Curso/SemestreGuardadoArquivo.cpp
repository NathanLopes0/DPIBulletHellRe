//
// A ponte entre o semestre guardado e o disco.
//

#include "SemestreGuardadoArquivo.h"

#include <filesystem>
#include <fstream>
#include <system_error>
#include <SDL_log.h>

#include "MateriasArquivo.h"
#include "../Motor/CaminhosArquivo.h"

namespace SemestreGuardadoArquivo {

std::optional<SemestreGuardado::Dados> Carregar(const std::vector<std::string>& matriculas) {
    const std::string nome = SemestreGuardado::NomeDoArquivo(matriculas);
    if (nome.empty()) return std::nullopt;
    const std::optional<std::string> texto = Caminhos::LerTexto(Caminhos::Save(nome));
    if (!texto) return std::nullopt;   // o caso normal: nenhum semestre no meio
    const auto lido = SemestreGuardado::Desserializar(*texto, Materias::Carregadas());
    const auto dados = lido ? SemestreGuardado::NaOrdemDe(*lido, matriculas) : std::nullopt;
    if (!dados) SDL_Log("SEMESTRE: o %s nao pode ser lido; o proximo semestre comeca do zero.", nome.c_str());
    return dados;
}

bool Gravar(const SemestreGuardado::Dados& dados) {
    const std::string nome = SemestreGuardado::NomeDoArquivo(dados.matriculas);
    if (nome.empty()) return false;
    const std::string caminho = Caminhos::Save(nome);
    const std::string temporario = caminho + ".tmp";
    bool escreveu = false;
    {
        std::ofstream saida(temporario, std::ios::trunc);
        saida << SemestreGuardado::Serializar(dados, Materias::Carregadas());
        saida.flush();
        escreveu = saida.good();
    }   // fecha antes de renomear
    // A troca so acontece com o arquivo novo ja inteiro no disco.
    std::error_code ec;
    if (escreveu) std::filesystem::rename(temporario, caminho, ec);
    if (escreveu && !ec) return true;
    SDL_Log("SEMESTRE: nao consegui gravar o %s. Sair agora nao guarda o semestre.", nome.c_str());
    std::filesystem::remove(temporario, ec);
    return false;
}

bool Apagar(const std::vector<std::string>& matriculas) {
    const std::string nome = SemestreGuardado::NomeDoArquivo(matriculas);
    if (nome.empty()) return true;
    std::error_code ec;
    std::filesystem::remove(Caminhos::Save(nome), ec);
    if (ec) SDL_Log("SEMESTRE: nao consegui apagar o %s (%s).", nome.c_str(), ec.message().c_str());
    return !ec;
}

}
