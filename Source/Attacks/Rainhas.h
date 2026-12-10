//
// A fase 3 do Arroyo: o backtracking das N rainhas, no campo inteiro.
//

#pragma once

#include <array>
#include <vector>

#include "../Motor/Math.h"
#include "../Regras/Dificuldade.h"
#include "../Regras/Variacao.h"
#include "Fase.h"

/// O tabuleiro e o campo: N x N casas do tamanho da tela, e o aluno anda nele. O professor procura
/// um jeito de por N rainhas sem nenhuma atacar outra - linha a linha, de cima para baixo, tirando a
/// rainha de cima quando a linha da vez nao tem saida. A ordem em que ele tenta as colunas de cada
/// linha e sorteada por luta, e por isso a busca (e a solucao) muda de uma luta para a outra.
///
/// A rainha posta acende as linhas que ela ataca (a linha, a coluna e as duas diagonais) e, depois
/// de um aviso, atira pelas oito direcoes - e de novo de tempos em tempos, enquanto fica de pe.
/// A casa segura e a que nenhuma rainha ataca: quanto mais funda a busca, menos delas sobram. Achada
/// a solucao, todas atiram juntas, e a busca recomeca com outra ordem.
namespace Rainhas {

    /// Os nomes que o codigo e os dados dividem. Um teste confere cada um.
    constexpr const char* kFase = "StateThree";
    constexpr const char* kGatilhoDaRainha = "rainha";
    constexpr const char* kGatilhoDoAtaque = "ataque";
    constexpr const char* kGatilhoDaSolucao = "solucao";
    constexpr const char* kGatilhoDaRetirada = "trocar";

    /// Duas rainhas em (l1, c1) e (l2, c2) se atacam: mesma linha, mesma coluna ou mesma diagonal.
    bool Ataca(int l1, int c1, int l2, int c2);

    /// Um passo da busca: a rainha da linha 'linha' entra (ou sai) na coluna 'coluna'.
    struct Passo {
        bool coloca = true;
        int linha = 0;
        int coluna = 0;
    };

    /// A busca em profundidade, com as colunas da linha l tentadas na ordem ordens[l], ate a primeira
    /// solucao ou ate 'limite' passos. 'achou' diz se ela terminou numa solucao.
    std::vector<Passo> Busca(const std::vector<std::vector<int>>& ordens, int limite, bool* achou = nullptr);

    /// As rainhas de pe depois de 'passos' passos: a coluna de cada linha, ou -1.
    std::vector<int> NoTabuleiro(const std::vector<Passo>& busca, int passos, int n);

    /// Quantas vezes a busca voltou atras nos primeiros 'passos' passos.
    int Voltas(const std::vector<Passo>& busca, int passos);

    /// Uma procura inteira: as ordens sorteadas e os passos ate a solucao.
    struct Procura {
        int n = 0;
        std::vector<std::vector<int>> ordens;
        std::vector<Passo> passos;
    };

    /// Sorteia as ordens ate a busca achar a solucao em 'minimo' a 'maximo' passos - curta demais nao
    /// mostra o backtracking, longa demais nao cabe na fase. Se nenhum sorteio servir, fica o mais
    /// perto da faixa.
    Procura Sortear(Variacao::Sorteio& s, int n, int minimo, int maximo);
    constexpr int kMinimoDePassos = 14;
    constexpr int kMaximoDePassos = 44;

    /// O tamanho do tabuleiro desta luta: 6, 7 ou 8.
    constexpr std::array<int, 3> kTamanhos = {6, 7, 8};
    int SortearTamanho(Variacao::Sorteio& s);

    // ---- A geometria: o tabuleiro e o retangulo (x, y, largura, altura) ----

    /// O centro da casa (linha, coluna).
    Vector2 Lugar(int linha, int coluna, int n, float x, float y, float largura, float altura);

    /// As oito direcoes de ataque, em graus (0 e a direita, 90 para baixo), para casas de
    /// 'larguraDaCasa' x 'alturaDaCasa': as diagonais seguem as do tabuleiro, e nao 45 graus.
    std::array<float, 8> Direcoes(float larguraDaCasa, float alturaDaCasa);

    /// O que o Dificil muda.
    struct Degrau {
        float porPasso = 0.32f;       ///< segundos entre dois passos da busca
        float aviso = 0.5f;           ///< segundos entre a rainha aparecer e atirar
        float entrePulsos = 2.6f;     ///< segundos entre dois tiros da mesma rainha de pe
        float velocidade = 165.0f;    ///< px/s dos tiros das rainhas
    };
    Degrau DegrauDo(Dificuldade::Nivel n);

    /// Os tiros da solucao achada sao mais rapidos que os de sempre.
    constexpr float kRapidezDaSolucao = 1.3f;

    /// Quanto a solucao fica na tela antes da busca seguinte.
    constexpr float kSolucaoNaTela = 1.6f;
    /// Quando a primeira busca comeca.
    constexpr float kPrimeiroPasso = 0.6f;
}
