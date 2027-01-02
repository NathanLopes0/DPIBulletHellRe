//
// O titulo "DPI Bullet Hell" das telas de menu, em pecas.
//

#pragma once

#include <vector>

#include "../Motor/Math.h"

class Scene;
class DrawComponent;

/// Poe o titulo na cena com o meio da imagem em 'centro': um ator por quadro (o D, o P, o I e o
/// "Bullet Hell", Interface/Titulo.h), para as letras poderem se mexer sozinhas. Numa data
/// festiva a linha do DPI desce e o D ganha o chapeu dela (DatasDoAno.h); no 1o de abril, as letras ainda
/// trocam de lugar. Devolve os desenhos, para quem precisa acende-los e
/// apaga-los juntos (a Atracao). Sem o arquivo dos quadros, a imagem inteira, como antes.
/// As letras do DPI balancam e as balas cruzam a tela em volta do "Bullet Hell" (Titulo::kFaixas);
/// 'balasAtrasDoMenu' liga a faixa que passa por baixo da placa das opcoes, so do menu principal.
std::vector<DrawComponent*> CriarTitulo(Scene& cena, const Vector2& centro, int ordem,
                                        bool balasAtrasDoMenu = false);
