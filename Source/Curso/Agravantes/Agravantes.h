//
// As regras puras dos agravantes do semestre (requisitos-semestre.md, S7 e secao 5.4): a mecanica a mais
// da terceira etapa em diante, uma por materia, com tres niveis - mais coisa, mais rapido, mais vezes. O
// lado SDL esta em Scenes/Battle/Agravantes/.
//

#pragma once

#include <cstddef>
#include <deque>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../../Motor/Math.h"

namespace Agravantes {

    /// Os agravantes que ja existem, um por materia.
    enum class Id {
        MapaDeCalor, Overfitting, Deadlock, Paginacao, Convolucao, LacoInfinito, Vazamento, Mutacao, ScopeCreep,
        Recursao, Fita, PopUp, Barramento, PlanoDeCorte
    };

    /// O agravante da materia de codigo 'codigo' ("INF420"); sem um ainda, nada - a etapa vale so pelo
    /// nivel.
    std::optional<Id> DaMateria(const std::string& codigo);

    /// O tipo de projetil do chefe (o nome em projeteis.json) que o agravante solta. Vazio nos dois que so
    /// mexem nos tiros do proprio chefe (o laco infinito e o vazamento).
    std::string Projetil(Id id);

    /// O nivel (1 a 3) dentro do que existe: abaixo de 1, 1; acima de 3, 3.
    int Nivel(int nivel);

    /// Parte dos tiros de cada agravante e derrubavel (o contorno vermelho): um em cada tanto.
    constexpr int kDerrubavelACada = 3;
    /// Se o tiro de numero 'n' (0, 1, 2...) de um agravante e derrubavel.
    bool Derrubavel(int n);

    // ---- O mapa de calor (INF 420, o Julio): o professor aprende onde o aluno fica ----
    namespace MapaDeCalor {
        /// O campo vira uma grade de kColunas por kLinhas, e cada celula guarda o calor: os segundos que
        /// o aluno passou nela, esquecidos aos poucos (a metade a cada kMeiaVida s).
        constexpr int kColunas = 8;
        constexpr int kLinhas = 6;
        constexpr float kMeiaVida = 8.0f;
        /// De tempos em tempos (Zonas::Periodo), ele fecha as Celulas mais quentes (Zonas.h), por nivel, com pelo
        /// menos kMorna (s) de calor. Quando elas fecham, Tiros tiros lentos caem do alto da coluna da mais
        /// quente, espalhados na largura dela, a Rapidez (px/s).
        constexpr float kMorna = 0.5f;
        std::size_t Celulas(int nivel);
        int Tiros(int nivel);
        float Rapidez(int nivel);

        class Mapa {
        public:
            Mapa();
            /// O aluno ficou 'dt' s na celula ('coluna', 'linha'); o calor de todas esquece um pouco.
            void Aquecer(int coluna, int linha, float dt);
            [[nodiscard]] float Calor(int coluna, int linha) const;
            /// As celulas (coluna, linha) com pelo menos 'minimo' (s) de calor, ate 'quantas', da mais quente
            /// para a menos; no empate, a de cima, da esquerda.
            [[nodiscard]] std::vector<std::pair<int, int>> MaisQuentes(std::size_t quantas, float minimo) const;

        private:
            std::vector<float> mCalor;
        };

        /// A celula de 'onde' no campo de 'minimo' a 'maximo' (coluna, linha), presa dentro da grade.
        std::pair<int, int> Celula(Vector2 onde, Vector2 minimo, Vector2 maximo);
    }

    // ---- O overfitting (INF 425, o Daniel): os tiros se juntam em cima do caminho do aluno ----
    namespace Overfitting {
        /// O caminho e o do ultimo kJanela (s), um ponto a cada kPasso (s); os pontos de menos de kFolga (s)
        /// atras nao contam - o tiro mira onde o aluno esteve, e nao onde ele esta.
        constexpr float kJanela = 3.0f;
        constexpr float kPasso = 0.25f;
        constexpr float kFolga = 1.0f;
        /// A cada tanto (s), por nivel, kTiros tiros saem da parede mais perto de cada ponto escolhido,
        /// mirando nele, a kRapidez (px/s).
        float Periodo(int nivel);
        int Tiros(int nivel);
        float Rapidez(int nivel);

        class Caminho {
        public:
            /// O aluno esta em 'onde' aos 't' s; guarda um ponto a cada kPasso, os do ultimo kJanela.
            void Guardar(float t, Vector2 onde);
            /// Ate 'n' pontos do caminho aos 't' s, espalhados do mais velho ao mais novo, sem os de menos
            /// de kFolga atras. Sem ponto que conte, nada.
            [[nodiscard]] std::vector<Vector2> Escolher(float t, int n) const;
            [[nodiscard]] std::size_t Tamanho() const { return mPontos.size(); }

        private:
            std::deque<std::pair<float, Vector2>> mPontos;
        };

        /// De que parede sai o tiro que mira em 'x', no campo de 'esquerda' a 'direita': -1 a da esquerda, 1
        /// a da direita (a mais perto; no meio, a da esquerda).
        int Parede(float x, float esquerda, float direita);
    }

    // ---- O deadlock (INF 310, o Vitor): duas cortinas lentas fecham pelos lados ----
    namespace Deadlock {
        /// Cada cortina e uma coluna de kVagas lugares, de cima a baixo, com um tiro em cada, menos nos
        /// corredores. A cada tanto (s), por nivel, sai uma de cada parede, andando para o meio a kRapidez
        /// (px/s); os corredores das duas nao batem, e mudam a cada vez.
        constexpr int kVagas = 12;
        float Periodo(int nivel);
        float Rapidez(int nivel);
        int Corredores(int nivel);
        /// As vagas com tiro (0 a kVagas - 1) da cortina da 'parede' (-1 a esquerda, 1 a direita) na vez
        /// 'vez' (0, 1, 2...), no 'nivel'. Cada corredor tem duas vagas.
        std::vector<int> Vagas(int nivel, int parede, int vez);
    }

    // ---- A paginacao (INF 451, o Goulart): a pagina que sai da memoria e uma zona da arena ----
    namespace Paginacao {
        /// O campo vira kPaginas colunas. A que sai da memoria, em rodizio, e uma zona (Zonas.h); quando ela
        /// fecha, Tiros tiros lentos comecam a cair do alto dela, espalhados na largura, a Rapidez (px/s): e
        /// com eles que a coluna reabre.
        constexpr int kPaginas = 4;
        int Tiros(int nivel);
        float Rapidez(int nivel);
        /// A pagina que sai na vez 'vez' (0, 1, 2...): o rodizio, da esquerda para a direita.
        int Fora(int vez);
    }

    namespace Convolucao {
        /// Um kernel de kLado x kLado tiros lentos, a kEspaco (px) um do outro, varre o campo de lado a
        /// lado. O campo e dividido em kFaixas faixas; a cada tanto (s), por nivel, o kernel passa na
        /// proxima, de cima para baixo (o "stride"), alternando o lado de onde vem, a kRapidez (px/s).
        constexpr int kLado = 3;
        constexpr int kFaixas = 4;
        constexpr float kEspaco = 30.0f;
        float Periodo(int nivel);
        float Rapidez(int nivel);
        /// A faixa da vez 'vez' (0, 1, 2...), em rodizio de cima para baixo.
        int Faixa(int vez);
        /// Se o kernel da vez entra pela esquerda (senao, pela direita).
        bool DaEsquerda(int vez);
        /// As celulas do kernel da vez (0 a kLado*kLado - 1, linha a linha), menos os furos, por onde o
        /// aluno atravessa: dois nos niveis 1 e 2, um no 3. Os furos mudam de lugar a cada vez.
        std::vector<int> Celulas(int nivel, int vez);
    }

    namespace LacoInfinito {
        /// Dos tiros do chefe que saem do campo, um em cada ACada (por nivel) da a volta: reaparece na
        /// borda oposta, com a mesma velocidade. Cada tiro da a volta uma vez so.
        int ACada(int nivel);
        /// Se o n-esimo tiro que sai (0, 1, 2...) da a volta: o ultimo de cada ACada.
        bool Volta(int nivel, int n);
        /// Onde o tiro em 'p', andando a 'v', reaparece no campo (x, y, w, h): passou de uma borda indo para
        /// fora dela, entra pela oposta, tanto quanto tinha passado. Dentro do campo, ou voltando para ele,
        /// nada.
        std::optional<Vector2> Dobrar(Vector2 p, Vector2 v, float x, float y, float w, float h);
    }

    namespace Vazamento {
        /// Dos tiros do chefe que saem do campo (LacoInfinito::Dobrar), um em cada ACada (por nivel) nao
        /// some: volta para dentro da borda e fica boiando para o meio, a Rapidez (px/s), derrubavel, por
        /// kVida (s). Nunca ha mais de Maximo deles ao mesmo tempo.
        constexpr float kVida = 12.0f;
        /// Quanto (px) para dentro da borda o tiro vazado fica.
        constexpr float kDentro = 6.0f;
        int ACada(int nivel);
        float Rapidez(int nivel);
        int Maximo(int nivel);
        /// Se o n-esimo tiro que sai (0, 1, 2...) vaza: o ultimo de cada ACada.
        bool Vaza(int nivel, int n);
        /// O ponto 'p' trazido para dentro do campo (x, y, w, h), a kDentro das bordas.
        Vector2 Dentro(Vector2 p, float x, float y, float w, float h);
        /// A velocidade de quem boia: de volta por onde veio ('v' ao contrario), a 'rapidez'. Parado, nada.
        Vector2 Boiar(Vector2 v, float rapidez);
    }

    namespace Mutacao {
        /// A cada Periodo (s), por nivel, Quantos tiros soltos do chefe, dentro do campo e a mais de kLonge
        /// (px) do aluno, mudam de tipo no ar, cada um uma vez so: ficam kMaior vezes maiores, kMaisRapido
        /// vezes mais rapidos, ou se dividem em dois, abertos kAngulo (graus) para cada lado.
        enum class Tipo { Maior, MaisRapido, Dividido };
        constexpr float kMaior = 1.6f;
        constexpr float kMaisRapido = 1.5f;
        constexpr float kAngulo = 25.0f;
        constexpr float kLonge = 150.0f;
        float Periodo(int nivel);
        int Quantos(int nivel);
        /// A mutacao do k-esimo tiro da vez 'vez': em rodizio, para nao virem todas iguais.
        Tipo DaVez(int vez, int k);
        /// Quais dos 'candidatos' tiros (pela ordem) mudam: ate 'quantos', espalhados entre eles.
        std::vector<int> Escolher(int candidatos, int quantos);
        /// 'v' girado de 'graus' (sentido do relogio na tela, com y para baixo).
        Vector2 Girar(Vector2 v, float graus);
    }

    namespace ScopeCreep {
        /// O escopo cresce: o agravante guarda as rajadas que o chefe solta em cada fase e, a partir da
        /// segunda, a cada Periodo (s), por nivel, repete uma das fases anteriores, a partir de onde o
        /// chefe esta, kLento vezes mais devagar. Guarda ate kGuardadas rajadas por fase, de ate kTiros
        /// tiros cada.
        constexpr int kGuardadas = 8;
        constexpr int kTiros = 12;
        constexpr float kLento = 0.7f;
        float Periodo(int nivel);

        /// Um tiro da rajada: de onde saiu, em relacao ao chefe, e a velocidade.
        struct Tiro {
            Vector2 deOnde;
            Vector2 velocidade;
        };
        using Rajada = std::vector<Tiro>;

        class Memoria {
        public:
            /// Guarda a rajada da fase 'fase' (0, 1, 2...), cortada em kTiros; cheia, a nova toma o lugar
            /// da mais velha. Rajada vazia, nada.
            void Guardar(int fase, Rajada rajada);
            /// A rajada a repetir na vez 'vez' (0, 1, 2...) da fase 'atual': as fases anteriores em
            /// rodizio, e as rajadas de cada uma tambem. Nada na primeira fase ou sem rajada guardada.
            [[nodiscard]] const Rajada* DaVez(int atual, int vez) const;
            [[nodiscard]] int Guardadas(int fase) const;

        private:
            std::vector<std::vector<Rajada>> mPorFase;
            std::vector<int> mProxima;
        };
    }

    // ---- A recursao (INF 332, o Arroyo): a chamada lenta se divide em duas menores, ate o caso base ----
    namespace Recursao {
        /// A cada tanto (s), por nivel, uma chamada cai do alto, a Rapidez (px/s). Passado kAteChamar (s),
        /// ela vira duas menores, abertas para os lados, e cada uma de novo, Profundidade vezes. A chamada
        /// derrubada antes de se dividir nao chama mais ninguem.
        constexpr float kAteChamar = 1.5f;
        float Periodo(int nivel);
        float Rapidez(int nivel);
        int Profundidade(int nivel);
        /// Quantas vezes o tamanho do tiro tem a chamada que ja se dividiu 'divisoes' vezes: a raiz e a
        /// maior, e o caso base tem o tamanho de sempre.
        float Tamanho(int nivel, int divisoes);
        /// Quanto (graus) cada uma das duas abre para o seu lado na divisao de numero 'divisao' (0, 1...): a
        /// metade da anterior, para os casos base sairem em leque, sem um por cima do outro.
        float Abertura(int divisao);
        /// De onde a chamada da vez 'vez' (0, 1, 2...) cai: a fracao (0 a 1) da largura do campo.
        float Coluna(int vez);
    }

    // ---- A fita (INF 331, o Vladimir): a cabeca le a fita no alto do campo, e cada 1 lido cai ----
    namespace Fita {
        /// Uma fita de kCasas casas atravessa o campo. A cada tanto (s), por nivel, ela aparece
        /// escrita, com Uns casas em 1 e o resto em 0; kAntes (s) depois, a cabeca a le, uma casa a cada
        /// kPorCasa (s), e o 1 lido solta um tiro, que cai a Rapidez (px/s).
        constexpr int kCasas = 10;
        constexpr float kAntes = 1.0f;
        constexpr float kPorCasa = 0.25f;
        /// Quanto (s) a fita fica no campo: o aviso, a leitura, e um pouco depois dela.
        constexpr float kVida = kAntes + kPorCasa * static_cast<float>(kCasas) + 0.5f;
        float Periodo(int nivel);
        int Uns(int nivel);
        float Rapidez(int nivel);
        /// O que a fita da vez 'vez' (0, 1, 2...) tem em cada casa: se e 1. Muda a cada vez.
        std::vector<bool> Escrita(int nivel, int vez);
        /// Quantas casas a cabeca ja leu aos 't' s da fita, de 0 a kCasas.
        int Lidas(float t);
        /// A casa da leitura de numero 'leitura' (0 a kCasas - 1) na vez 'vez': numa vez, da esquerda para a
        /// direita; na outra, de volta.
        int Casa(int vez, int leitura);
    }

    // ---- O pop-up (INF 321, o Lucas): janelas se abrem em cima do aluno e descem ----
    namespace PopUp {
        /// A cada tanto (s), por nivel, Janelas janelas se abrem no alto do campo, a primeira na coluna do
        /// aluno, e descem a Rapidez (px/s). Cada uma e uma moldura de kLado x kLado tiros, a kEspaco (px) um
        /// do outro, com o meio vazio. O do canto de cima, a direita, e o "x": so ele e derrubavel, e
        /// derruba-lo fecha a janela inteira.
        constexpr int kLado = 3;
        constexpr float kEspaco = 42.0f;
        /// A janela aparece abrindo por tanto (s) antes de ter tiro.
        constexpr float kAbre = 0.8f;
        float Periodo(int nivel);
        int Janelas(int nivel);
        float Rapidez(int nivel);
        /// As celulas da moldura (0 a kLado * kLado - 1, linha a linha), sem a do meio.
        std::vector<int> Moldura();
        /// A celula do "x".
        constexpr int kFechar = kLado - 1;
        /// O x do meio da janela 'k' (0, 1...) de 'quantas', com o aluno em 'aluno', no campo de 'esquerda' a
        /// 'direita': a primeira em cima dele, as outras espalhadas pelo resto, todas inteiras no campo.
        float Onde(int k, int quantas, float aluno, float esquerda, float direita);
    }

    // ---- O barramento (INF 250, o Ricardo): os bits descem as linhas no ritmo do clock ----
    namespace Barramento {
        /// O campo tem kLinhas linhas de dados, de cima a baixo. A cada tanto (s), por nivel, um byte entra
        /// pelo alto: um tiro em cada linha que esta em 1, Uns por byte. Os bits so andam na subida do clock:
        /// a cada Clock (s), descem kPasso (px) em kSubida (s), e esperam a proxima.
        constexpr int kLinhas = 8;
        constexpr float kSubida = 0.25f;
        constexpr float kPasso = 56.0f;
        float Periodo(int nivel);
        float Clock(int nivel);
        int Uns(int nivel);
        /// As linhas em 1 (0 a kLinhas - 1, da esquerda para a direita) do byte da vez 'vez' (0, 1, 2...).
        std::vector<int> Byte(int nivel, int vez);
        /// Se aos 't' s da luta o clock esta na subida: e quando os bits andam.
        bool Subindo(int nivel, float t);
    }

    // ---- O plano de corte (INF 281, o Mauro): uma restricao a mais corta um canto do campo ----
    namespace PlanoDeCorte {
        /// O corte de Gomory: a cada tanto (s), por nivel, uma reta inclinada de Casas ladrilhos desce de um
        /// canto do alto - uma vez do esquerdo, a outra do direito -, a Rapidez (px/s). Os ladrilhos estao a
        /// kEspaco (px) um do outro, e cada um sai kDegrau (s) depois do vizinho do lado do canto: e o que a
        /// inclina. Nela faltam kVao seguidos, e e por ali que se passa.
        constexpr float kEspaco = 58.0f;
        constexpr float kDegrau = 0.16f;
        constexpr int kVao = 2;
        float Periodo(int nivel);
        int Casas(int nivel);
        float Rapidez(int nivel);
        /// Se a reta da vez 'vez' (0, 1, 2...) tem ladrilho na casa 'casa' (0, no canto).
        bool Tem(int nivel, int vez, int casa);
        /// O x da casa 'casa', no campo de 'esquerda' a 'direita'.
        float X(int vez, int casa, float esquerda, float direita);
    }
}
