//
// As regras puras dos poderes da INF 332: a divisao e conquista, o algoritmo guloso, o fecho
// convexo, as n-rainhas, a particao, o problema da mochila e a busca binaria. O lado SDL de cada um esta em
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
        /// A segunda divisao tem de caber antes do professor: a 1600 px/s, ela vem uns 260 px acima do aluno.
        constexpr int kCadaQuantas = 4;
        constexpr float kVoo = 0.075f;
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

    // ---- O fecho convexo (INF 332): cada raspao marca um ponto, e o que o contorno cerca some ----
    namespace FechoConvexo {
        /// Cada raspao marca onde o aluno estava; com kRaspoes pontos, o contorno se fecha em kFecha (s), e os tiros
        /// dentro dele, ou a ate kMargem (px), somem. Raspar em lugares diferentes cerca mais.
        constexpr int kRaspoes = 5;
        constexpr float kFecha = 0.3f;
        constexpr float kMargem = 48.0f;
        /// Os cantos do fecho de 'pontos', em volta dele (a cadeia monotona de Andrew). Um ponto so, ou todos no
        /// mesmo lugar, e ele mesmo; todos numa reta, as duas pontas.
        std::vector<Vector2> Fecho(std::vector<Vector2> pontos);
        /// Se 'onde' esta dentro do 'fecho', ou a ate 'margem' (px) dele.
        bool Dentro(const std::vector<Vector2>& fecho, Vector2 onde, float margem = kMargem);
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

    // ---- A busca binaria (INF 332): o professor procura o aluno, e descarta metade do campo por vez ----
    namespace BuscaBinaria {
        /// Um passo a cada kPasso s com o foco segurado: a metade do trecho em que o aluno nao esta e
        /// descartada, com os tiros dela. Depois de kPassos, ou se o aluno saiu do trecho, a busca recomeca do
        /// campo inteiro.
        constexpr float kPasso = 5.0f;
        constexpr int kPassos = 4;
        /// O pedaco do campo, de parede a parede, que a busca ainda olha (px).
        struct Trecho {
            float lo = 0.0f;
            float hi = 0.0f;
            [[nodiscard]] float Meio() const { return (lo + hi) / 2.0f; }
            [[nodiscard]] bool Tem(float x) const { return x >= lo && x <= hi; }
        };
        class Busca {
        public:
            /// Um passo, com o aluno em 'x' e o campo de 'esquerda' a 'direita'. Devolve a metade descartada.
            Trecho Passo(float x, float esquerda, float direita);
            /// O trecho que sobrou, e quantos passos ja foram dados nele; nenhum antes do primeiro.
            [[nodiscard]] const Trecho& Resta() const { return mTrecho; }
            [[nodiscard]] int Passos() const { return mPassos; }
            /// Do campo inteiro, no proximo passo.
            void Recomecar() { mPassos = 0; }

        private:
            Trecho mTrecho;
            int mPassos = 0;
        };
    }
}
