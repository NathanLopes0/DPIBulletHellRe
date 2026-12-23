//
// As regras puras dos poderes da INF 332: a divisao e conquista, o algoritmo guloso, a analise
// amortizada, as n-rainhas, a particao e o problema da mochila. O lado SDL de cada um esta em
// Scenes/Battle/PoderesDoAluno/, e a previa da carta em Previas/INF332.cpp.
//

#pragma once

#include <array>
#include <cstddef>
#include <utility>
#include <vector>

#include "../../../Motor/Math.h"
#include "../Ritmo.h"

namespace Aprendizados {

    // ---- A divisao e conquista (INF 332): a Duvida se divide no meio do voo ----
    namespace Divisao {
        /// Uma Duvida em cada tanto se divide: depois de kVoo (s) de voo, em duas, abertas de kAbertura
        /// (rad) para cada lado; cada filha se divide de novo depois do mesmo tempo, ate kNiveis.
        constexpr int kCadaQuantas = 4;
        constexpr float kVoo = 0.15f;
        constexpr float kAbertura = 0.22f;
        constexpr int kNiveis = 2;
        /// A Duvida que some a ate tanto (px) de um derrubavel que sumiu junto o derrubou: ela tambem se
        /// divide, ali, em duas que nao se dividem mais.
        constexpr float kDerrubou = 40.0f;
        /// Se a 'n'-esima Duvida do aluno (0, 1, 2...) se divide.
        bool SeDivide(int n);
        /// Os rumos das duas filhas de quem ia em 'rumo' (unitario).
        std::pair<Vector2, Vector2> Filhas(Vector2 rumo);
    }

    // ---- O algoritmo guloso (INF 332): a Duvida vai sempre no derrubavel mais perto ----
    namespace Guloso {
        /// Uma Duvida em cada tanto e gulosa; ela ve os derrubaveis ate kVista (px).
        constexpr int kCadaQuantas = 3;
        constexpr float kVista = 260.0f;
        bool Gulosa(int n);
        /// O alvo da vez da Duvida em 'duvida': o indice do derrubavel mais perto dela, ate kVista; -1 sem
        /// nenhum a vista (ela vai no professor).
        int Alvo(Vector2 duvida, const std::vector<Vector2>& derrubaveis);
    }

    // ---- A analise amortizada (INF 332): parado, o aluno junta credito; andando, gasta e corre ----
    namespace Amortizada {
        /// Uma moeda a cada kJuntar (s) parado, ate kMoedas; cada uma paga kPorMoeda (s) de corrida kFator
        /// vezes mais rapida.
        constexpr float kJuntar = 0.5f;
        constexpr int kMoedas = 4;
        constexpr float kPorMoeda = 0.5f;
        constexpr float kFator = 1.5f;
        /// As moedas (o potencial), o tempo juntando a proxima e o que falta da que se gasta (s).
        struct Conta {
            int moedas = 0;
            float juntando = 0.0f;
            float gastando = 0.0f;
        };
        /// A conta depois de 'dt' s: parado, junta; andando, a moeda da vez paga a corrida, e acabada entra
        /// a proxima. Cada um so anda o seu relogio: parar nao perde a moeda que se gasta.
        Conta Passar(Conta c, bool andando, float dt);
        /// Andando, se o aluno corre: ha moeda sendo gasta.
        bool Corre(const Conta& c);
    }

    // ---- As n-rainhas (INF 332): quatro rainhas em volta do aluno apagam os tiros nas linhas delas ----
    namespace NRainhas {
        /// A cada 10 s; a vez e o tabuleiro aceso.
        constexpr Ritmo kRitmo{5.0f, 10.0f, 0.6f};
        /// O tabuleiro: kN por kN casas de kCasa (px), com o aluno no meio.
        constexpr int kN = 4;
        constexpr float kCasa = 40.0f;
        /// A coluna da rainha de cada linha.
        using Tabuleiro = std::array<int, kN>;
        /// As rainhas da vez 'vez' (0, 1, 2...): as duas solucoes das quatro rainhas, alternadas.
        Tabuleiro Solucao(int vez);
        /// Se alguma rainha de 't' ataca outra: na mesma coluna ou na mesma diagonal.
        bool SeAtacam(const Tabuleiro& t);
        /// Se o ponto 'p' (px, do canto de cima a esquerda do tabuleiro) esta dentro dele e a ate 'folga'
        /// px da linha, da coluna ou de uma diagonal de alguma rainha.
        bool NaMira(const Tabuleiro& t, Vector2 p, float folga);
    }

    // ---- A particao (INF 332): o aluno vira o pivo, e os tiros acima dele deslizam para os lados ----
    namespace Particao {
        /// A cada 12 s, por 1,5 s.
        constexpr Ritmo kRitmo{6.0f, 12.0f, 1.5f};
        /// A faixa acima do aluno (px), a meia largura do corredor (px) e a rapidez do deslize (px/s).
        constexpr float kFaixa = 240.0f;
        constexpr float kCorredor = 44.0f;
        constexpr float kDesliza = 480.0f;
        /// O x de um tiro em 'x', 'acima' px acima do pivo em 'pivo', depois de 'dt' s: na faixa e dentro
        /// do corredor, desliza para o seu lado (o do meio, para a esquerda), sem passar da borda.
        float Desliza(float x, float acima, float pivo, float dt);
    }

    // ---- O problema da mochila (INF 332): gastar o Ponto Extra leva os tiros mais perto ----
    namespace Mochila {
        /// Cabem tantos: cada um some e volta como Duvida, no professor.
        constexpr int kCabem = 12;
        /// Os que entram, pelos indices em 'tiros': os que mais valem para quem esta em 'aluno' - os mais
        /// perto -, do mais perto ao mais longe, ate encher: cabem 'cabem'.
        std::vector<std::size_t> Encher(Vector2 aluno, const std::vector<Vector2>& tiros, int cabem = kCabem);
    }
}
