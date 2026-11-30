//
// Os botoes do painel desenhados com linhas: o tutorial e os convites da dupla.
//

#pragma once

#include <utility>
#include <vector>

#include "../Motor/Math.h"

/// O jogo ensina sem palavras desenhando o botao a apertar: um disco com o numero dele em sete
/// segmentos. Aqui ficam os tracos do numero; quem desenha (o professor do tutorial, o desenho sobre
/// os alunos) os passa para um DrawLinhasComponent. Nao conhece SDL nem cena.
namespace Botoes {

    using Segmento = std::pair<Vector2, Vector2>;

    /// Os tracos do algarismo 'd' ('1' a '4'), de 'altura' pixels, centrado em 'centro'. Cada
    /// segmento vem grosso - tres tracos paralelos, um pixel de cada lado -, e o '1' tem a serifa.
    /// Outro caractere: nenhum traco.
    std::vector<Segmento> Algarismo(char d, Vector2 centro, float altura);
}
