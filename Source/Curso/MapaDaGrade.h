//
// Onde fica cada coluna da grade na selecao de fases, e em que pagina.
//
#pragma once

#include <vector>

/// A grade e um mapa mais largo que a tela: as obrigatorias, tantas paginas quantas precisarem, e depois a
/// ala das optativas. Ninguem escreve posicao em lugar nenhum: ela sai de quantas materias ha em cada coluna.
/// Puro: so contas de posicao; quem move os botoes e a StageSelect.
namespace MapaDaGrade {

    constexpr float kLarguraDoBotao = 128.0f;

    /// Um cartao que cobre um canto da tela: nenhum losango vai para baixo do topo dele.
    struct Cartao {
        float esquerda = 0.0f;
        float direita = 0.0f;
        float topo = 0.0f;
    };

    struct Tela {
        float largura = 0.0f;
        float altura = 0.0f;
        std::vector<Cartao> cartoes;
    };

    /// O que se sabe de uma coluna antes de lhe dar lugar.
    struct Pedido {
        int materias = 0;        ///< quantas aparecem nela
        bool optativa = false;
        bool secreta = false;    ///< so entre as optativas: fica no lugar separado
    };

    struct Ponto {
        float x = 0.0f;
        float y = 0.0f;
    };

    /// Uma coluna no lugar (a pagina p comeca em p * largura da tela).
    struct Coluna {
        int pagina = 0;
        bool optativa = false;
        bool secreta = false;
        std::vector<Ponto> lugares;   ///< o centro de cada materia, de cima para baixo
        bool zigueZague = false;      ///< as materias se alternam dos dois lados do meio da coluna
        bool apertada = false;        ///< nem assim cabem: os losangos se encostam
    };

    /// As colunas nos lugares, na ordem dos pedidos. Uma pagina leva as obrigatorias que couberem, com o
    /// mesmo vao entre elas. Numa coluna, as materias se espacam por igual em volta do meio; quando nao cabem
    /// uma embaixo da outra, vao em zigue-zague; e se isso ainda aperta alguma, a pagina leva menos colunas. Em
    /// qualquer lugar da grade cabem seis numa coluna, e longe dos cartoes, nove. A coluna sem materia nao
    /// ocupa lugar.
    std::vector<Coluna> Montar(const std::vector<Pedido>& pedidos, const Tela& tela);

    /// A ala das optativas: quantas colunas tem uma pagina, e quantas linhas ela enche antes da pagina
    /// seguinte. O lugar da esquerda fica livre, porque e onde esta o cartao da materia.
    constexpr int kOptativasPorLinha = 4;
    constexpr int kLinhasDasOptativas = 3;
    /// A coluna, dentro da ala, da optativa de numero 'lugar' (de 0 em diante).
    int ColunaDaOptativa(int lugar);

    /// A optativa secreta nao entra nessas linhas: fica sozinha, embaixo delas e no meio, na ultima pagina da ala.
    /// Enquanto ela aparece, as optativas da pagina sobem para lhe dar lugar. Mais de uma, lado a lado.
    constexpr float kAlturaDaSecreta = 0.55f;
    constexpr float kFundoAcimaDaSecreta = 0.4075f;

    /// Onde a grade comeca e termina, em fracao da altura; na ala das optativas, acima dos dois cartoes.
    constexpr float kTopo = 0.19f;
    constexpr float kFundo = 0.78f;
    constexpr float kFundoDasOptativas = 0.56f;

    /// O passo de uma materia para a de baixo: nunca mais que o maximo. Abaixo do minimo o nome de uma fechada
    /// encostaria na de baixo, e a coluna vai em zigue-zague, que aguenta ate o minimo dele.
    constexpr float kPassoMaximo = 118.0f;
    constexpr float kPassoMinimo = 86.0f;
    constexpr float kPassoMinimoEmZigueZague = 56.0f;
    /// Quanto o zigue-zague afasta cada materia do meio da coluna.
    constexpr float kDesvio = 50.0f;
    /// O menor vao entre duas colunas vizinhas: a linha que as liga ainda passa.
    constexpr float kVaoMinimo = 38.0f;
    /// Do centro de um losango ate embaixo do nome dele, com uma folga para o cartao.
    constexpr float kAbaixoDoCentro = 64.0f;
    /// O que a segunda pagina das obrigatorias deixa livre a esquerda, para a seta de voltar.
    constexpr float kLugarDaSeta = 118.0f;
    /// Entre a beira de um cartao e a coluna que passa ao lado dele.
    constexpr float kFolgaDoCartao = 4.0f;

    /// Quantas paginas o mapa tem (pelo menos uma).
    int Paginas(const std::vector<Coluna>& colunas);

    /// O deslocamento horizontal que mostra a pagina 'pagina'.
    float DeslocamentoDa(int pagina, float largura);

    /// Um passo da camera rumo ao alvo: chega depressa no comeco e devagar no fim, e encosta quando
    /// falta menos de meio pixel.
    float Aproximar(float atual, float alvo, float deltaTime);

    /// Quanto da distancia a camera anda por segundo (a taxa da exponencial).
    constexpr float kRapidez = 9.0f;
}
