//
// Os cartoes de uma tela de escolha entrando um depois do outro.
//

#pragma once

#include <vector>

#include "../Motor/Math.h"

class Actor;

/// Poe os atores de cada cartao (a caixa e os textos dela) no lugar em que eles estao na entrada da
/// tela (Destaque::Entrada): cada cartao vem de baixo e estala no lugar, um pouco depois do anterior.
/// So mexe no desenho: a tela le os botoes desde o primeiro quadro.
class EntradaEmFila {
public:
    /// 'ator' e do cartao 'fila' (o 0 entra primeiro). O lugar dele e onde ele esta agora.
    void Acrescentar(Actor* ator, int fila);
    /// Cada ator onde ele esta 't' segundos depois de a tela abrir. Quem ainda nao partiu nao aparece.
    void Atualizar(float t);

private:
    struct Peca {
        Actor* ator = nullptr;
        Vector2 lugar;
        int fila = 0;
    };
    std::vector<Peca> mPecas;
    bool mTerminou = false;
};
