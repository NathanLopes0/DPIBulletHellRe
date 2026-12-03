//
// As batidas dos menus da batalha: a pausa e o resultado.
//

#pragma once

#include <SDL.h>

#include "../../Entrada/Borda.h"

/// Cima, baixo, os lados e confirmar, de qualquer um dos dois paineis (e o Enter, de quem testa no
/// teclado). So o que acabou de ser apertado neste quadro conta. Os lados ajustam as linhas que tem
/// valor (a musica e as opcoes da camera da INF 216, ExtrasDaPausa).
class LeitorDoMenu {
public:
    struct Batidas {
        bool cima = false;
        bool baixo = false;
        bool esquerda = false;
        bool direita = false;
        bool confirmar = false;
    };

    Batidas Ler(const Uint8* keyState);

    /// O que ja esta apertado agora nao conta: quem vinha segurando o manche ou o tiro quando o menu
    /// abriu nao anda nele por isso.
    void Segurar() {
        mCima.Segurar();
        mBaixo.Segurar();
        mEsquerda.Segurar();
        mDireita.Segurar();
        mConfirmar.Segurar();
    }

private:
    Borda mCima{true};
    Borda mBaixo{true};
    Borda mEsquerda{true};
    Borda mDireita{true};
    Borda mConfirmar{true};
};
