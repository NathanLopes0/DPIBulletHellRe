//
// O desenho do fundo de cada batalha: um por materia.
//

#pragma once

#include <string>

#include "../../Interface/FundoDoCampo.h"

class PincelDoFundo;

/// Cada materia tem um tom de fundo, duas cores e uma cena. A cena nao repete o que os ataques da
/// materia ja desenham no campo (o automato da INF 331, a helice da INF 491...): quem joga nao pode
/// confundir uma com a outra. Materia nova: uma linha na tabela e uma funcao em CenasDoFundo.cpp.
namespace CenasDoFundo {

    struct Cena {
        FundoDoCampo::Tom tom;        ///< O degrade do caderno, a luta toda.
        FundoDoCampo::Rgb a, b;       ///< As cores do desenho.
        void (*desenhar)(const PincelDoFundo&);
    };

    /// A cena da materia de 'codigo' ("INF110"), ou nullptr: o caderno de sempre.
    const Cena* Da(const std::string& codigo);
}
