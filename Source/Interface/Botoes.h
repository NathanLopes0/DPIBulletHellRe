//
// Os botoes do painel desenhados com linhas: o tutorial e os convites da dupla.
//

#pragma once

#include <utility>
#include <vector>

#include "../Motor/Math.h"

/// O jogo ensina sem palavras desenhando o botao a apertar: no gabinete, um disco com o numero dele em
/// sete segmentos; no computador, uma tecla com a letra. Aqui ficam os tracos; quem desenha (o
/// BotaoEmLinhas, o professor do tutorial) os passa para um DrawLinhasComponent. Nao conhece SDL nem cena.
namespace Botoes {

    using Segmento = std::pair<Vector2, Vector2>;

    /// Os tracos do algarismo 'd' ('1' a '4'), de 'altura' pixels, centrado em 'centro'. Cada
    /// segmento vem grosso - tres tracos paralelos, um pixel de cada lado -, e o '1' tem a serifa.
    /// Outro caractere: nenhum traco.
    std::vector<Segmento> Algarismo(char d, Vector2 centro, float altura);

    /// O mesmo, para o que Painel::Simbolo devolve: os algarismos, as letras das teclas de jogo (B, N, F, E e
    /// H), a barra de espaco ('_') e os botoes dos controles (A, X e Y, e 'x', 'o', 'q' e 't' para a cruz, o
    /// circulo, o quadrado e o triangulo). Outro caractere: nenhum traco.
    std::vector<Segmento> Tracos(char simbolo, Vector2 centro, float altura);
}
