//
// Os cartoes de uma tela de escolha entrando um depois do outro.
//

#include "EntradaEmFila.h"

#include "../Actors/Actor.h"
#include "../Components/DrawComponents/DrawComponent.h"
#include "../Interface/Destaque.h"

void EntradaEmFila::Acrescentar(Actor* ator, const int fila) {
    if (!ator) return;
    mPecas.push_back({ator, ator->GetPosition(), fila});
    mTerminou = false;
}

void EntradaEmFila::Atualizar(const float t) {
    if (mTerminou) return;
    mTerminou = true;
    for (const Peca& p : mPecas) {
        const float andamento = Destaque::Entrada(t, p.fila);
        if (andamento < 1.0f) mTerminou = false;
        p.ator->SetPosition(p.lugar + Vector2(0.0f, Destaque::DeslocamentoDaEntrada(andamento)));
        if (auto* desenho = p.ator->GetComponent<DrawComponent>()) desenho->SetIsVisible(andamento > 0.0f);
    }
}
