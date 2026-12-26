//
// Um eixo do manche: com os dois lados apertados juntos, vale o ultimo.
//

#pragma once

/// No teclado da para apertar esquerda e direita ao mesmo tempo, e quem vira depressa faz isso sem querer:
/// aperta a nova antes de soltar a velha. Vale a nova. Se ela solta primeiro, a velha volta a valer.
class EixoDoManche {
public:
    /// O lado deste quadro: -1 (esquerda ou cima), 1 (direita ou baixo) ou 0. Se os dois chegam no mesmo
    /// quadro, -1.
    int Ler(const bool menos, const bool mais) {
        if (menos != mais) mLado = menos ? -1 : 1;
        else if (!menos) mLado = 0;
        else if (!mOsDois) mLado = mLado == 0 ? -1 : -mLado;   // o outro lado acabou de chegar
        mOsDois = menos && mais;
        return mLado;
    }

private:
    int mLado = 0;
    bool mOsDois = false;
};
