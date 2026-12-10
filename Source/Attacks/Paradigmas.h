//
// A fase 2 do Arroyo: uma tecnica de projeto de algoritmos, sorteada por luta.
//

#pragma once

#include <array>
#include <string>
#include <utility>
#include <vector>

#include "../Motor/Math.h"
#include "../Regras/Dificuldade.h"
#include "../Regras/Variacao.h"
#include "Fase.h"

/// Cada luta sorteia UMA tecnica - a que o aluno tem de lembrar naquela prova -, e a fase inteira e
/// ela, com o problema de sala dela:
///   - Guloso: o troco. Cada rodada sorteia um sistema de moedas e um valor; as moedas saem da maior
///     para a menor, cada uma de um ponto do alto do campo (o caixa despejando o troco), e cada
///     uma persegue o aluno - escolher o melhor agora. O professor tambem e
///     guloso: vai sempre para cima do aluno. Quando o sistema e ruim, o guloso da moeda a mais, e o
///     desperdicio estoura.
///   - Divisao e conquista: o quicksort, com o pivo sorteado. Cada nivel da recursao desce uma
///     linha: o pivo atira as comparacoes da particao, os menores vao para um lado e os maiores para
///     o outro. Pivo ruim e recursao funda - o pior caso desce ate o aluno.
///   - Programacao dinamica: a tabela da maior subsequencia comum de duas palavras sorteadas,
///     preenchida em diagonal - a frente de onda das dependencias. Cada casa chove; a que casa letra
///     com letra chove em leque; pronta a tabela, o caminho de volta acende a resposta.
namespace Paradigmas {

    /// Os nomes que o codigo e os dados dividem. Um teste confere cada um.
    constexpr const char* kFase = "StateTwo";
    constexpr const char* kGatilhoDaMoeda = "moeda";
    constexpr const char* kGatilhoDoDesperdicio = "anel";
    constexpr const char* kGatilhoDoValor = "valor";
    constexpr const char* kGatilhoDoPivo = "leque";
    constexpr const char* kGatilhoDoLugar = "queda";
    constexpr const char* kGatilhoDaCelula = "celula";
    constexpr const char* kGatilhoDaChuva = "chuva";
    constexpr const char* kGatilhoDoCasou = "casou";
    constexpr const char* kGatilhoDoCaminho = "solucao";

    enum class Tecnica { Guloso, DivisaoEConquista, Dinamica };
    constexpr int kTecnicas = 3;

    /// A tecnica desta luta: as tres com a mesma chance.
    Tecnica Sortear(Variacao::Sorteio& s);

    /// O que o quadro mostra a fase inteira: "Guloso: o troco"...
    std::string Titulo(Tecnica t);

    // ---- Guloso: o troco ----

    struct Troco {
        int valor = 0;
        std::vector<int> moedas;   ///< o sistema, da maior para a menor
    };

    /// Os sistemas de moedas: o real (o guloso acerta sempre) e os ruins (ele erra).
    const std::vector<std::vector<int>>& Sistemas();

    /// O troco da rodada 'vez': a primeira e sempre o real (o conceito primeiro); as outras sorteiam
    /// o sistema e o valor - nos ruins, de preferencia um valor em que o guloso erra. O guloso nunca
    /// da mais que kMaximoDeMoedas: as moedas e o estouro do desperdicio cabem na rodada.
    Troco SortearTroco(Variacao::Sorteio& s, int vez);

    /// As moedas que o guloso da: a maior que cabe, de novo e de novo.
    std::vector<int> Guloso(const Troco& t);

    /// O menor numero de moedas possivel - a programacao dinamica que o guloso nao fez.
    int Otimo(const Troco& t);

    /// A cara da moeda em projeteis.json: "M100", "M25", "M4"...
    std::string CaraDaMoeda(int valor);

    /// O tamanho da moeda (a escala do projetil): a maior e a maior.
    float EscalaDaMoeda(int valor);

    constexpr float kEntreMoedas = 0.2f;     ///< segundos entre duas moedas do mesmo troco
    constexpr float kDuracaoDoTroco = 2.5f;  ///< cada rodada do troco
    constexpr int kTrocos = 8;               ///< rodadas que cabem na fase
    constexpr float kPrimeiraMoeda = 0.3f;   ///< segundos da rodada ate a primeira moeda
    constexpr float kAntesDoDesperdicio = 0.2f;  ///< da ultima moeda ao estouro do desperdicio
    constexpr int kMaximoDeMoedas = 9;       ///< as que cabem: 0,3 + 9 x 0,2 + 0,2 = 2,3 s

    // ---- Divisao e conquista: o quicksort ----

    constexpr int kElementos = 8;

    /// Um nivel da recursao: as particoes que acontecem juntas.
    struct Nivel {
        std::vector<int> pivos;          ///< os valores sorteados para pivo
        std::vector<int> comparacoes;    ///< por pivo, quantas comparacoes a particao fez
        std::vector<int> depois;         ///< o vetor (o valor de cada casa) depois do nivel
        std::vector<int> linha;          ///< a linha de cada valor (indice valor - 1) depois do nivel
        std::vector<int> finais;         ///< os valores que chegaram ao lugar neste nivel
    };

    struct Ordenacao {
        std::vector<int> inicio;         ///< o vetor embaralhado, na linha 0
        std::vector<Nivel> niveis;
    };

    /// O quicksort de 'valores' (1 a n, numa ordem qualquer), nivel a nivel, com o pivo de cada
    /// particao sorteado. A particao e estavel: os menores ficam na ordem em que estavam.
    Ordenacao Quicksort(Variacao::Sorteio& s, std::vector<int> valores);

    /// Um vetor de 1 a kElementos embaralhado, que nao comeca ordenado.
    std::vector<int> Embaralhado(Variacao::Sorteio& s);

    /// O x da casa 'casa' e o y da linha 'linha', no campo (x, largura) e a partir de 'topo'.
    float XDaCasa(int casa, float esquerda, float largura);
    float YDaLinha(int linha, float topo);
    constexpr float kAlturaDaLinha = 62.0f;

    /// A pausa do pivo aceso antes da particao, e a pausa da ordenacao pronta.
    constexpr float kAcender = 0.4f;
    constexpr float kOrdenado = 0.7f;

    // ---- Programacao dinamica: a tabela ----

    struct Par {
        const char* a = "";
        const char* b = "";
    };

    /// As duas palavras de cada tabela. A primeira, a piada de sala (algoritmo e logaritmo sao quase
    /// anagramas), abre toda luta. Nenhuma passa de nove letras: a casa mostra de 0 a 9.
    const std::vector<Par>& Pares();

    /// A ordem das tabelas desta luta: a primeira fixa, as outras embaralhadas.
    std::vector<int> OrdemDosPares(Variacao::Sorteio& s);

    /// A tabela da maior subsequencia comum de a e b: (|a| + 1) x (|b| + 1), a linha e a coluna 0
    /// valendo zero.
    std::vector<std::vector<int>> Tabela(const std::string& a, const std::string& b);

    /// A casa (i, j) (de 1 em diante) veio da diagonal - a letra i de a e a letra j de b casam?
    bool Casou(const std::string& a, const std::string& b, int i, int j);

    /// As casas de 1 a 'linhas' x 1 a 'colunas', em ondas: a onda d tem as casas com i + j = d + 2 -
    /// todas as dependencias de uma casa estao em ondas anteriores.
    std::vector<std::vector<std::pair<int, int>>> Ondas(int linhas, int colunas);

    /// O caminho de volta: as casas em que uma letra entrou na resposta, da ultima para a primeira.
    std::vector<std::pair<int, int>> Caminho(const std::string& a, const std::string& b);

    /// A maior subsequencia comum, lida pelo caminho de volta.
    std::string Subsequencia(const std::string& a, const std::string& b);

    /// O lugar da casa (i, j) na tela, com a tabela centrada em 'centroX' e o topo em 'topo'.
    Vector2 LugarDaCasa(int i, int j, int colunas, float centroX, float topo);
    constexpr float kLarguraDaCasa = 34.0f;
    constexpr float kAlturaDaCasa = 26.0f;

    /// A cara da casa: "V0".."V9" (calculada) ou "C1".."C9" (casou letra com letra).
    std::string CaraDaCasa(int valor, bool casou);

    /// Onde a tabela da vez fica: tres lugares na largura, sem repetir o da anterior.
    constexpr std::array<float, 3> kLugaresDaTabela = {0.26f, 0.5f, 0.74f};

    /// A pausa entre uma casa do caminho e a seguinte, e a da tabela pronta antes da seguinte.
    constexpr float kPorCasaDoCaminho = 0.17f;
    constexpr float kEntreTabelas = 0.45f;

    /// O que o Dificil muda.
    struct Degrau {
        float velocidadeDaMoeda = 230.0f;
        float porNivel = 0.85f;       ///< segundos de um nivel do quicksort, com o pivo aceso
        float porOnda = 0.3f;         ///< segundos entre duas ondas da tabela
        int tirosAMais = 0;           ///< nos leques do pivo
    };
    Degrau DegrauDo(Dificuldade::Nivel n);
}
