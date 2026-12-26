//
// A ponte entre o semestre guardado e o disco.
//

#pragma once

#include <optional>
#include <string>
#include <vector>

#include "SemestreGuardado.h"

/// Na pasta dos saves, ao lado das fichas (SemestreGuardado::NomeDoArquivo).
namespace SemestreGuardadoArquivo {

    /// O semestre guardado destas matriculas, na ordem delas; vazio sem nenhum, ou se o arquivo nao se le.
    std::optional<SemestreGuardado::Dados> Carregar(const std::vector<std::string>& matriculas);

    /// Devolve se gravou.
    bool Gravar(const SemestreGuardado::Dados& dados);

    /// Ele deixou de valer. Devolve se nao ha mais nenhum.
    bool Apagar(const std::vector<std::string>& matriculas);
}
