//
// O modelo de difusao do Michel: a imagem que sai do ruido.
//

#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "../Motor/Math.h"

/// Um modelo de difusao parte de uma nuvem de ruido e a limpa passo a passo, ate sobrar a imagem que o
/// prompt pediu. Aqui cada pixel do desenho e um tiro: sai do professor, erra pelo campo, vai chegando
/// e para no lugar dele. Todos andam o mesmo tanto - a imagem fica pronta de uma vez, e cai inteira.
namespace Difusao {

    /// Um desenho de Assets/Paths/formas.json ("desenho").
    struct Desenho {
        std::vector<std::string> linhas;   ///< de cima para baixo; cada '#' e um pixel
        float espacamento = 42.0f;         ///< entre um pixel e o vizinho
        float altura = 90.0f;              ///< do professor ate a primeira linha
        float percurso = 640.0f;           ///< quanto cada tiro anda ate o pixel dele
        float queda = 900.0f;              ///< o que ele desce depois de parar
        std::uint32_t semente = 1;         ///< a do ruido: outra semente, outra nuvem
    };

    /// O ponto do caminho em que o tiro esta no pixel dele: o "pararNoPonto" de quem o segura ali.
    constexpr int kPontoDoPixel = 2;
    /// A quanto do pixel o tiro passa no penultimo passo.
    constexpr float kQuase = 80.0f;
    /// O ruido se abre ate tantos graus para cada lado do rumo do tiro: para tras ele sairia da tela.
    constexpr float kAberturaDoRuido = 78.0f;

    /// Os lugares dos pixels em relacao ao professor (x para a direita, y para baixo), na ordem em que
    /// se le: linha por linha, da esquerda para a direita. O desenho fica centrado embaixo dele.
    std::vector<Vector2> Pixels(const Desenho& d);

    /// Um caminho por pixel, na mesma ordem, no espaco do PathBehavior (x e o rumo do tiro, que sai
    /// para baixo): o ruido, o quase, o pixel e a queda. Vazio se o percurso nao da para o pixel mais
    /// longe, ou se nao ha pixel nenhum.
    std::vector<std::vector<Vector2>> Caminhos(const Desenho& d);
}
