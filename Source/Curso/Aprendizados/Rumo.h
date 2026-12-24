//
// Para onde o aluno anda: a direcao que os poderes leem da velocidade dele.
//

#pragma once

#include "../../Motor/Math.h"

namespace Aprendizados::Rumo {

    /// Abaixo disto (px/s), o aluno esta parado.
    constexpr float kParado = 20.0f;
    /// Parado por menos que isto (s), ele so esta entre duas teclas: ainda anda.
    constexpr float kTolerancia = 0.12f;
    /// O lado para onde ele anda: 0 parado, e de 1 a 8 as oito direcoes, a cada 45 graus.
    int Direcao(Vector2 velocidade);
}
