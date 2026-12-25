//
// A versao publicada e a da pasta: o que decide se o jogo se atualiza ao abrir.
//

#include "Atualizacao.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <sstream>

namespace {
    /// Um numero de versao ou um commit; nada maior que isso e uma versao.
    constexpr size_t kMaiorNumero = 20;

    bool PareceVersao(const std::string& numero) {
        return !numero.empty() && numero.size() <= kMaiorNumero &&
               std::all_of(numero.begin(), numero.end(), [](const unsigned char c) { return std::isalnum(c) || c == '.'; });
    }

    std::string EmMegabytes(const long long bytes) {
        char texto[32];
        std::snprintf(texto, sizeof(texto), "%.1f", static_cast<double>(bytes) / (1024.0 * 1024.0));
        std::string resultado(texto);
        std::replace(resultado.begin(), resultado.end(), '.', ',');
        return resultado;
    }
}

namespace Atualizacao {

Versao Ler(const std::string& texto) {
    Versao versao;
    std::istringstream linhas(texto);
    std::string linha;
    for (bool primeira = true; std::getline(linhas, linha); primeira = false) {
        while (!linha.empty() && std::isspace(static_cast<unsigned char>(linha.back()))) linha.pop_back();
        static const std::string kDownload = "download: ";
        if (primeira) versao.numero = linha;
        else if (linha.compare(0, kDownload.size(), kDownload) == 0) {
            versao.download = std::strtoll(linha.c_str() + kDownload.size(), nullptr, 10);
        }
    }
    return versao;
}

bool DeveProcurar(const std::vector<std::string>& argumentos) {
    return std::all_of(argumentos.begin(), argumentos.end(), [](const std::string& a) { return a == "--semestre"; });
}

bool HaNova(const Versao& daPasta, const Versao& publicada) {
    return PareceVersao(publicada.numero) && publicada.download > 0 && publicada.numero != daPasta.numero;
}

float Fracao(const long long baixados, const long long total) {
    if (total <= 0) return 0.0f;
    return std::clamp(static_cast<float>(static_cast<double>(baixados) / static_cast<double>(total)), 0.0f, 1.0f);
}

std::string Andamento(const long long baixados, const long long total) {
    return EmMegabytes(std::clamp(baixados, 0LL, std::max(total, 0LL))) + " de " + EmMegabytes(total) + " MB";
}

}
