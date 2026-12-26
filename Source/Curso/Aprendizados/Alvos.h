//
// Em quais projeteis do professor os poderes do aluno mexem, e quais so sao perigo.
//

#pragma once

#include <cstddef>
#include <vector>

#include "../../Motor/Math.h"

namespace Aprendizados::Alvos {

    /// O que um projetil do professor e, para os poderes do aluno (os nomes de BossProjectile).
    struct Marcas {
        bool emPosto = false;   ///< parado num posto de onde o chefe atira
        bool enfeite = false;
        bool abrigo = false;
        bool falso = false;     ///< da alucinacao
        bool cenario = false;   ///< pedaco de uma coisa que o chefe repoe a cada quadro (a <div> do Lucas)
    };

    /// Um tiro de verdade no campo, solto ou pedaco do cenario: o que o poder que foge do perigo (o
    /// nao-determinismo) tem de ver.
    bool Perigo(const Marcas& m);

    /// Um tiro solto: o que os poderes contam, apagam e desviam. O pedaco do cenario nao e: apagado, o
    /// chefe o repoe no quadro seguinte, e ele gastaria a vez e a cota dos poderes.
    bool Solto(const Marcas& m);

    /// O indice do mais perto de 'de' entre os de 'onde', a ate 'alcance' (px); no empate, o primeiro. -1 sem
    /// nenhum.
    int MaisPerto(Vector2 de, const std::vector<Vector2>& onde, float alcance);

    /// Os indices dos ate 'quantos' mais perto de 'de' entre os de 'onde', a ate 'alcance' (px), do mais perto
    /// ao mais longe; no empate, na ordem de 'onde'.
    std::vector<std::size_t> OsMaisPerto(Vector2 de, const std::vector<Vector2>& onde, float alcance, int quantos);
}
