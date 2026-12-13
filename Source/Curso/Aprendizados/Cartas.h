//
// As cartas de cada escolha do semestre.
//

#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "Caderno.h"

namespace Aprendizados {

    /// As cartas da escolha depois de aprovar a materia 'materia' (o codigo), para quem tem 'caderno'
    /// (D8, D14, S4): kCartas sorteadas com 'semente' entre os aprendizados dela que ele ainda nao tem,
    /// e na ordem do catalogo. Com kCartas ou menos, saem todos, e a semente nao muda nada; sem
    /// nenhum, vazio, e a escolha e pulada. A mesma semente da sempre as mesmas cartas.
    std::vector<Id> Cartas(const Caderno& caderno, const std::string& materia, std::uint32_t semente);
    constexpr int kCartas = 3;
}
