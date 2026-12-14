//
// As regras puras dos agravantes do semestre (requisitos-semestre.md, S7 e secao 5.4): a mecanica a mais
// das tres ultimas etapas, uma por materia, com tres niveis - mais coisa, mais rapido, mais vezes. O lado
// SDL esta em Scenes/Battle/Agravantes/.
//

#pragma once

#include <deque>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../../Motor/Math.h"

namespace Agravantes {

    /// Os agravantes que ja existem, um por materia.
    enum class Id { MapaDeCalor, Overfitting, Deadlock, Paginacao, Convolucao, LacoInfinito, Vazamento, Mutacao, ScopeCreep };

    /// O agravante da materia de codigo 'codigo' ("INF420"); sem um ainda, nada - a etapa vale so pelo
    /// nivel.
    std::optional<Id> DaMateria(const std::string& codigo);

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
        /// Antes de kAprende (s) de luta, o professor ainda nao aprendeu nada.
        constexpr float kAprende = 6.0f;
        /// A cada tanto (s), por nivel, ele enche a celula mais quente: kTiros tiros lentos caem do alto
        /// da coluna dela, espalhados na largura da celula, a kRapidez (px/s).
        float Periodo(int nivel);
        int Tiros(int nivel);
        float Rapidez(int nivel);

        class Mapa {
        public:
            Mapa();
            /// O aluno ficou 'dt' s na celula ('coluna', 'linha'); o calor de todas esquece um pouco.
            void Aquecer(int coluna, int linha, float dt);
            [[nodiscard]] float Calor(int coluna, int linha) const;
            /// A celula mais quente (coluna, linha); no empate, a primeira (de cima, da esquerda). Sem
            /// calor nenhum, nada.
            [[nodiscard]] std::optional<std::pair<int, int>> MaisQuente() const;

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

    // ---- A paginacao (INF 451, o Goulart): a pagina que sai da memoria se enche de tiros ----
    namespace Paginacao {
        /// O campo vira kPaginas colunas. A cada tanto (s), por nivel, uma sai da memoria, em rodizio, e
        /// kTiros tiros lentos caem do alto dela, espalhados na largura, a kRapidez (px/s).
        constexpr int kPaginas = 4;
        float Periodo(int nivel);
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
}
