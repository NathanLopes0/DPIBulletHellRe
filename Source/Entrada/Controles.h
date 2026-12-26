//
// Que controle e este: os botoes que a tela mostra sao os que estao impressos nele.
//

#pragma once

#include <string>

#include "Painel.h"

/// Reconhece o controle pelo que ele diz de si (o fabricante, o produto e o nome). Vale quando o SDL nao
/// sabe o tipo dele (Manches.cpp pergunta antes ao SDL, que conhece muito mais modelos). Nao conhece SDL.
namespace Controles {

    /// O jeito dos botoes dele; SoOPainel quando nao se reconhece: ai valem os numeros do painel.json, que
    /// sao os que os controles sem marca trazem impressos.
    [[nodiscard]] Painel::Jeito Reconhecer(int fabricante, int produto, const std::string& nome);
}
