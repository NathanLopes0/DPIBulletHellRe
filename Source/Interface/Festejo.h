//
// Onde cada enfeite das datas do ano esta em cada instante: o confete, os fogos, as bandeirinhas...
//

#pragma once

#include <array>
#include <cstddef>
#include <map>
#include <string>
#include <vector>

/// As contas dos enfeites (Regras/DatasDoAno.h diz quais valem hoje; Scenes/Festas desenha). Tudo e funcao do
/// tempo, sem guardar nada nem sortear: a mesma hora da sempre o mesmo desenho, e as fotos se repetem. O
/// tempo e double porque o gabinete deixa a mesma tela aberta por dias.
namespace Festejo {

    struct Ponto {
        float x = 0.0f;
        float y = 0.0f;
    };

    /// Um numero de 0 a 1 (sem chegar nele) que so depende de 'i' e de 'qual': a sorte do pedaco 'i'.
    float Sorte(int i, int qual);

    // ---- O que cai: confete, petalas, estrelas; de cabeca para baixo, as fagulhas e os baloes ----

    struct Queda {
        float menorQueda = 30.0f;   ///< pixels por segundo
        float maiorQueda = 80.0f;
        float menorLado = 4.0f;
        float maiorLado = 8.0f;     ///< o maior cai mais rapido, como se estivesse mais perto
        float balanco = 14.0f;      ///< quanto vai para os lados
        float margem = 40.0f;       ///< some e nasce isto fora da tela
    };
    struct Pedaco {
        float x = 0.0f;
        float y = 0.0f;
        float lado = 0.0f;
        float giro = 0.0f;   ///< de 0 a 1, a volta que ele da em si mesmo
    };
    Pedaco Caindo(const Queda& queda, float largura, float altura, int i, double t);

    // ---- Os fogos do Ano-Novo ----

    struct Faisca {
        float x = 0.0f;
        float y = 0.0f;
        float luz = 0.0f;    ///< de 0 a 1
        int cor = 0;         ///< a do fogo, de 0 a kCoresDosFogos - 1
    };
    constexpr int kRojoes = 6;
    constexpr int kFaiscasPorFogo = 36;
    constexpr int kRastroDaFaisca = 4;   ///< cada uma e um risco: ela e mais tres atras, apagando
    constexpr int kCoresDosFogos = 5;
    /// Cada rojao sobe, estoura e recomeca noutro lugar; cada um no seu compasso. Metade estoura a esquerda
    /// e metade a direita: o meio e do titulo.
    std::vector<Faisca> Fogos(float largura, float altura, double t);

    // ---- As bandeirinhas ----

    /// O ponto 'u' (0 a 1) de um varal de 'de' a 'ate', que desce 'barriga' no meio e balanca um pouco.
    Ponto NoVaral(Ponto de, Ponto ate, float barriga, float u, double t);

    // ---- A serpentina do Carnaval ----

    struct Volta {
        float x = 0.0f;
        float y = 0.0f;
        bool frente = false;   ///< a face da frente da fita, ou a de tras
    };
    /// O ponto 'u' (0 a 1) de uma serpentina pendurada em 'de': enrolada, abrindo para baixo.
    Volta NaSerpentina(Ponto de, float comprimento, float raio, float u, double t);

    // ---- O coelho da Pascoa ----

    struct Salto {
        bool aparece = false;
        float x = 0.0f;
        float alto = 0.0f;           ///< quanto ele esta acima do chao
        int pose = 0;                ///< 0 sentado, 1 esticado subindo, 2 caindo
        bool paraEsquerda = false;
    };
    /// Aos pulinhos de um lado ao outro da tela; some, espera um pouco e volta.
    Salto Coelho(float largura, double t);

    // ---- Os morcegos do Halloween ----

    struct Voo {
        float x = 0.0f;
        float y = 0.0f;
        int quadro = 0;              ///< a batida das asas, de 0 a 2
        bool paraEsquerda = false;
        float perto = 0.0f;          ///< de 0 a 1
    };
    Voo Morcego(float largura, float altura, int i, double t);

    // ---- A chuva de bits do Dia do Programador ----

    struct Bit {
        int coluna = 0;
        int linha = 0;
        int valor = 0;        ///< 0 ou 1
        float luz = 0.0f;     ///< de 0 a 1; o da ponta e o mais forte
        bool ponta = false;
    };
    std::vector<Bit> ChuvaDeBits(int colunas, int linhas, double t);

    // ---- O menu "bugado" do 1o de abril ----

    constexpr double kEntreBugues = 6.0;
    constexpr double kUmBugue = 0.5;
    /// No meio de um defeito? Um a cada kEntreBugues, e nenhum logo ao abrir.
    bool Bugado(double t);
    /// O lugar (0, 1 ou 2, da esquerda para a direita) de cada letra do DPI. Elas trocam no meio de cada
    /// defeito: DPI, PDI, IPD... e voltam.
    std::array<std::size_t, 3> LugaresDoDpi(double t);

    // ---- A maquina de Turing de 23 de junho ----

    /// De verdade: duas regras de estado que somam 1 ao numero em binario da fita, sem parar.
    class MaquinaDeTuring {
    public:
        enum class Estado { AcharOFim, Somar };
        static constexpr char kVazio = ' ';

        /// Um passo: le, escreve e anda uma casa.
        void Passo();
        [[nodiscard]] char Ler(int casa) const;
        [[nodiscard]] int Cabeca() const { return mCabeca; }
        [[nodiscard]] Estado Agora() const { return mEstado; }
        /// O que esta escrito, da esquerda para a direita.
        [[nodiscard]] std::string Fita() const;

    private:
        std::map<int, char> mFita{{0, '0'}};
        int mCabeca = 0;
        Estado mEstado = Estado::AcharOFim;
    };
}
