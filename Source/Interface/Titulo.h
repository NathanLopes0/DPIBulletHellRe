//
// O titulo do menu em pecas: o D, o P, o I e o "Bullet Hell", cada um no seu lugar.
//

#pragma once

#include <cstddef>
#include <vector>

/// A arte do titulo e uma imagem so, e cada letra e um quadro dela (Assets/DPIBHTitleMainMenu.json,
/// Ferramentas/gerar_titulo.py). Aqui se decide onde cada quadro vai: no lugar dele na imagem, como
/// sempre foi, ou - nas datas do ano - com a linha do DPI menor e mais baixa, para o chapeu do D
/// caber em cima da letra (Natal.h). Puro: so numeros, em pixels da imagem.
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

    /// Com chapeu, a linha de cima (as letras que comecam na metade de cima da imagem) fica com esta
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
    /// da anterior. Pouco: o vao ate a bala tem 8 pixels, e o DPI de chapeu desce ate quase ela.
    constexpr float kAlturaDoBalanco = 4.0f;
    constexpr float kPeriodoDoBalanco = 2.4f;
    constexpr float kAtrasoEntreLetras = 0.15f;   ///< da volta

    /// Quanto a letra 'letra' (0 e o D) esta acima (negativo) ou abaixo do lugar dela, em pixels
    /// inteiros de tela - a pixel art nao fica borrada. Zero no comeco.
    int Balanco(float tempo, size_t letra);

    /// As balas cruzam a tela em faixas, e saem por um lado para voltar pelo outro. Numa faixa,
    /// todas na mesma velocidade e igualmente espacadas: uma nunca passa por cima da outra.
    struct Faixa {
        float descida;      ///< pixels de tela abaixo do lugar da bala na folha
        bool paraDireita;   ///< para a esquerda, a bala vai virada
        int balas;
        float velocidade;   ///< pixels de tela por segundo
        float atraso;       ///< da volta, para as faixas nao andarem emparelhadas
        bool atrasDoMenu;   ///< so no menu principal, por baixo da placa das opcoes
    };

    /// Em volta do "Bullet Hell": em cima dele (o vao ate o DPI) para a direita, embaixo dele (antes
    /// da placa do menu) de volta para a esquerda, e - so no menu - atras das opcoes, mais devagar. A
    /// placa e escura e quase opaca: atras dela, a bala quase some e a letra continua legivel. Na
    /// atracao a frase fica onde passaria a terceira, e ela nao entra.
    /// Poucas de cada vez - quatro no menu, tres na atracao -, uma ou duas por faixa: mais que isso
    /// e informacao demais na tela.
    inline constexpr Faixa kFaixas[] = {
        {0.0f, true, 2, 260.0f, 0.0f, false},
        {164.0f, false, 1, 260.0f, 0.3f, false},
        {306.0f, true, 1, 170.0f, 0.65f, true},
    };

    /// O canto esquerdo da bala 'bala' da faixa na tela, em pixels inteiros, sempre entre fora da
    /// tela pela esquerda (-larguraDaBala) e a borda direita.
    int XDaBala(float tempo, const Faixa& faixa, int bala, float larguraDaTela, float larguraDaBala);
}
