//
// O titulo do menu em pecas: o D, o P, o I e o "Bullet Hell", cada um no seu lugar.
//

#pragma once

#include <cstddef>
#include <vector>

/// A arte do titulo e uma imagem so, e cada letra e um quadro dela (Assets/DPIBHTitleMainMenu.json,
/// Ferramentas/gerar_titulo.py). Aqui se decide onde cada quadro vai: no lugar dele na imagem, como
/// sempre foi, ou - em dezembro - com a linha do DPI menor e mais baixa, para o gorro do D caber
/// em cima da letra (Natal.h). Puro: so numeros, em pixels da imagem.
namespace Titulo {

    /// Um quadro da imagem, em pixels dela.
    struct Retangulo {
        float x = 0.0f;
        float y = 0.0f;
        float w = 0.0f;
        float h = 0.0f;
    };

    /// Onde uma peca vai: o meio dela, relativo ao meio da imagem inteira, e a escala.
    struct Colocada {
        float x = 0.0f;
        float y = 0.0f;
        float escala = 1.0f;
    };

    /// Em dezembro, a linha de cima (as letras que comecam na metade de cima da imagem) fica com esta
    /// escala, e o topo dela desce isto, em pixels da imagem. Sobra espaco: entre o DPI e o "Bullet
    /// Hell" ha quase 100 pixels vazios. Tres quartos porque a arte e feita de blocos de 8 pixels:
    /// cada bloco vira 6, inteiro, e a pixel art nao fica torta.
    constexpr float kEscalaNoNatal = 0.75f;
    constexpr float kDescidaNoNatal = 95.0f;

    /// Onde cada quadro vai, na ordem dos quadros. Sem Natal, cada um fica onde esta na imagem; com
    /// ele, a linha de cima encolhe em volta do proprio meio e desce, e a de baixo nao se mexe.
    std::vector<Colocada> Montar(const std::vector<Retangulo>& quadros, float largura, float altura, bool natal);

    /// O quadro da primeira letra - o mais a esquerda da linha de cima -, onde vai o gorro. O
    /// tamanho da lista se nao houver nenhum.
    size_t PrimeiraLetra(const std::vector<Retangulo>& quadros, float altura);

    // ---- O titulo parado nao fica parado ----

    /// Os quadros que vem depois destes sao a bala (Ferramentas/gerar_titulo.py): o D, o P, o I e o
    /// "Bullet Hell" sao os quatro primeiros.
    constexpr size_t kPecasFixas = 4;

    /// As letras do DPI sobem e descem, uma atras da outra, como uma onda: ate tantos pixels de
    /// tela para cada lado, uma volta a cada tantos segundos, e cada letra um tanto da volta atras
    /// da anterior. Pouco: o vao ate a bala tem 8 pixels, e o DPI de dezembro desce ate quase ela.
    constexpr float kAlturaDoBalanco = 4.0f;
    constexpr float kPeriodoDoBalanco = 2.4f;
    constexpr float kAtrasoEntreLetras = 0.15f;   ///< da volta

    /// Quanto a letra 'letra' (0 e o D) esta acima (negativo) ou abaixo do lugar dela, em pixels
    /// inteiros de tela - a pixel art nao fica borrada. Zero no comeco.
    int Balanco(float tempo, size_t letra);

    /// As balas cruzam a tela da esquerda para a direita, no vao entre o DPI e o "Bullet Hell", e
    /// voltam por tras: todas na mesma velocidade, igualmente espacadas, para uma nunca passar por
    /// cima da outra.
    constexpr int kBalas = 3;
    constexpr float kVelocidadeDasBalas = 260.0f;   ///< pixels de tela por segundo

    /// O canto esquerdo da bala 'bala' na tela, em pixels inteiros: de fora pela esquerda
    /// (-larguraDaBala) ate a borda direita, e de novo.
    int XDaBala(float tempo, int bala, float larguraDaTela, float larguraDaBala);
}
