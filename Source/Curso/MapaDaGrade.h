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
    };

    struct Ponto {
        float x = 0.0f;
        float y = 0.0f;
    };

    /// Uma coluna no lugar (a pagina p comeca em p * largura da tela).
    struct Coluna {
        int pagina = 0;
        bool optativa = false;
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

    // ---- As ligacoes que acendem ----

    /// Um pedaco das ligacoes entre duas colunas: um pedaco do tronco (botao -1), que vai de y0 a
    /// y1, ou o ramo de um botao ate ele, na altura y0 do botao. 'tronco' e o numero do par de
    /// colunas, igual no tronco e nos ramos dele.
    struct Trecho {
        int tronco = 0;
        int botao = -1;
        float y0 = 0.0f;
        float y1 = 0.0f;
    };

    /// Um trecho que acende, e quantos segundos depois da troca de foco.
    struct Aceso {
        size_t trecho = 0;
        float atraso = 0.0f;
    };

    /// O caminho que acende quando o foco vai de 'anterior' para 'novo': so o que liga os dois, o
    /// ramo de quem saiu, os pedacos do tronco entre as alturas dos dois e o ramo de quem chegou -
    /// a luz corre de um ao outro, comecando em quem saiu e chegando 2 'passos' depois. Um tronco que os dois tocam dos dois lados (a mesma coluna) e o da direita,
    /// rumo ao que vem depois. Sem tronco comum (ou anterior -1, ao abrir a tela), nada acende.
    std::vector<Aceso> Caminho(const std::vector<Trecho>& trechos, int anterior, int novo, float passo);

    /// Os segundos entre um trecho acender e o seguinte.
    constexpr float kPassoDaLuz = 0.06f;

    /// A luz de um trecho, de 0 a 1, 't' segundos depois de ele acender: sobe em kSubidaDaLuz, fica
    /// cheia kLuzCheia e some em kDescidaDaLuz. Efemera: antes de 0 e depois do fim, 0.
    float Luz(float t);
    constexpr float kSubidaDaLuz = 0.05f;
    constexpr float kLuzCheia = 0.12f;
    constexpr float kDescidaDaLuz = 0.45f;
}
