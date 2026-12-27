//
// Onde moram os arquivos de ataque de um chefe.
//

#pragma once

#include <string>

/// A convencao de pastas dos arquivos de ataque, num lugar so.
namespace PastaDoChefe {

constexpr const char* kFases = "fases.json";
/// As fases a mais do Modo Semestre (FasesExtras.h). So quem as tem tem o arquivo.
constexpr const char* kFasesExtras = "fases-semestre.json";
/// As fases da prova final do semestre (requisitos-semestre.md, D21). So quem a da tem o arquivo.
constexpr const char* kFasesDaFinal = "fases-final.json";
constexpr const char* kRegras = "regras.json";
constexpr const char* kProjeteis = "projeteis.json";

/// O caminho de um arquivo de ataque, relativo a Assets/. Arquivo("thiago", kFases) ->
/// "Attacks/thiago/fases.json"
[[nodiscard]] std::string Arquivo(const std::string& chefe, const std::string& arquivo);

} // namespace PastaDoChefe
