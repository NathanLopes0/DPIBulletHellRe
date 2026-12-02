//
// A ponte entre o Natal e as imagens: o alfa de um quadro, lido do disco.
//

#pragma once

#include <optional>
#include <string>

#include "Natal.h"

/// Le a imagem uma vez, tira o alfa do quadro pedido e pergunta a Natal.h onde o gorro vai. O
/// resultado fica guardado por quadro: a selecao de fases e a batalha criam o mesmo professor muitas
/// vezes, e a imagem nao e lida de novo.
namespace NatalArquivo {

    /// O gorro do quadro (x, y, w, h) da folha 'caminho' (Natal::NaCabeca); vazio se a imagem nao
    /// abrir ou o quadro for transparente.
    std::optional<Natal::Gorro> DoProfessor(const std::string& caminho, int x, int y, int w, int h);

    /// O gorro do titulo, na primeira letra da imagem inteira (Natal::NaPrimeiraLetra), com a linha
    /// da imagem que fica na borda de cima da tela.
    std::optional<Natal::Gorro> DoTitulo(const std::string& caminho, float topoVisivel);
}
