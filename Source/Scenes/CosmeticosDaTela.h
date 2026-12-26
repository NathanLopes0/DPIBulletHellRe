//
// Os cosmeticos da tela da prova, prontos para desenhar: a moldura e a barra da nota.
//

#pragma once

#include "../Aluno/Cosmeticos.h"
#include "../Components/DrawComponents/DrawBarraDaNotaComponent.h"
#include "../Components/DrawComponents/DrawMolduraEnfeitadaComponent.h"

class Game;

/// Do item do catalogo, com a arte dele, para o que cada desenho entende. Na luta quem usa e o CosmeticosEmCampo,
/// e na loja, a ListaDeCosmeticos. Um item nulo da o desenho de sempre.
namespace CosmeticosDaTela {
    DrawMolduraEnfeitadaComponent::Lado Moldura(Game& jogo, const Cosmeticos::Item* item);
    DrawBarraDaNotaComponent::Roupa Barra(Game& jogo, const Cosmeticos::Item* item);
}
