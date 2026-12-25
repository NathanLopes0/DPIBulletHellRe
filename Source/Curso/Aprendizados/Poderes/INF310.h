//
// As regras puras dos poderes da INF 310 (o Vitor): o fork(), o RPC, o deadlock, a condicao de corrida, o
// semaforo, o produtor-consumidor e o mutex. O lado SDL de cada um esta em
// Scenes/Battle/PoderesDoAluno/, e a previa da carta em Previas/INF310.cpp.
//

#pragma once

#include <cstddef>
#include <deque>
#include <optional>
#include <utility>
#include <vector>

#include "../../../Motor/Math.h"
#include "../Ritmo.h"

namespace Aprendizados {

    // ---- O fork() (INF 310, o Vitor): o processo filho repete o caminho do aluno ----
    namespace Fork {
        /// A cada 10 s, por 6 s, o filho: repete o caminho do aluno com kAtraso (s) de atraso, atirando
        /// junto.
        constexpr Ritmo kRitmo{5.0f, 10.0f, 6.0f};
        constexpr float kAtraso = 0.5f;
        /// O pid do filho da vez 'vez' (1, 2...): o pai e o 1.
        int Pid(int vez);

        /// O caminho do aluno: onde ele esteve, e quando (o relogio da luta). Guarda so o que o atraso
        /// ainda pede.
        class Rastro {
        public:
            void Guardar(float t, Vector2 onde);
            /// Onde ele estava aos 't' s: entre os dois guardados em volta, na linha reta; antes do
            /// primeiro, o primeiro; depois do ultimo, o ultimo. Sem nada guardado, nada.
            [[nodiscard]] std::optional<Vector2> Em(float t) const;
            void Esquecer() { mPontos.clear(); }
            [[nodiscard]] std::size_t Tamanho() const { return mPontos.size(); }

        private:
            std::deque<std::pair<float, Vector2>> mPontos;
        };
    }

    // ---- O RPC (INF 310): a Duvida chamada de longe ----
    namespace Rpc {
        /// Uma Duvida do gatilho em cada tanto e remota.
        constexpr int kCadaQuantas = 6;
        bool Remota(int n);
        /// Ela aparece a tanto (px) do professor, entre ele e o aluno.
        constexpr float kDoProfessor = 120.0f;
        /// O tracejado da rede some em tanto (s).
        constexpr float kRede = 0.5f;
        /// Onde a remota de 'aluno' aparece, com o professor em 'professor'. Com o aluno ja mais perto
        /// que isso (ou em cima dele), nada: ela segue de onde esta.
        std::optional<Vector2> Onde(Vector2 aluno, Vector2 professor);
    }

    // ---- O deadlock (INF 310): os tiros em volta esperam uns pelos outros, e ninguem anda ----
    namespace Deadlock {
        constexpr int kRaspoes = 5;
        /// Os kNoCiclo tiros mais perto do aluno, a ate kAlcance (px), travam por kTrava (s), cada um esperando o
        /// seguinte, e morrem juntos. Um processo sozinho nao faz deadlock: com menos de kMinimo, ele espera.
        constexpr float kAlcance = 200.0f;
        constexpr int kNoCiclo = 6;
        constexpr int kMinimo = 2;
        constexpr float kTrava = 1.5f;
        /// A espera circular de quem esta em 'onde': os indices, em volta do meio deles. Cada um espera o seguinte,
        /// e o ultimo, o primeiro.
        std::vector<std::size_t> Ciclo(const std::vector<Vector2>& onde);
    }

    // ---- A condicao de corrida (INF 310): dois tiros no mesmo lugar, na mesma hora, se destroem ----
    namespace CondicaoDeCorrida {
        /// Os tiros que se cruzam a ate kAlcance (px) do aluno, com pelo menos kAngulo (graus) entre os rumos,
        /// se destroem quando se encostam (com kFolga px a mais). Um par a cada kEspera (s).
        constexpr float kAlcance = 200.0f;
        constexpr float kAngulo = 25.0f;
        constexpr float kFolga = 4.0f;
        constexpr float kEspera = 0.4f;
        struct Tiro {
            Vector2 onde;
            Vector2 velocidade;
            float raio = 0.0f;
        };
        /// Se 'a' e 'b' chegam juntos ao mesmo lugar: os que se afastam - os pedacos de um que acabou de se
        /// abrir - nao se cruzam, nem os que andam lado a lado.
        bool Cruzam(const Tiro& a, const Tiro& b);
        /// O par que se cruza mais perto do 'aluno', pelos indices em 'tiros'. Sem nenhum, nada.
        std::optional<std::pair<std::size_t, std::size_t>> Par(Vector2 aluno, const std::vector<Tiro>& tiros);
    }

    // ---- O semaforo (INF 310): P(s) fecha a porta da secao critica ----
    namespace Semaforo {
        /// A cada 15 s, por 4 s, a porta fecha acima do aluno, de parede a parede.
        constexpr Ritmo kRitmo{7.5f, 15.0f, 4.0f};
        /// A porta fica tanto (px) acima do centro do aluno de quando ela fechou.
        constexpr float kAcima = 110.0f;
        /// Passa um da fila a cada tanto (s), o primeiro que chegou.
        constexpr float kVez = 0.7f;
        /// Se o tiro que estava na altura 'antes' e agora esta em 'agora' chegou na porta de altura
        /// 'porta': descendo, cruzou a linha.
        bool Chegou(float antes, float agora, float porta);
        /// Quantos ja puderam passar 'desde' s depois do P(s): um a cada kVez, o primeiro aos kVez s.
        int Passaram(float desde);
    }

    // ---- O produtor-consumidor (INF 310): o professor produz as estrelas, e o aluno as consome ----
    namespace Produtor {
        /// Com o bolso vazio, o produtor corre: cada acerto conta mais kAMais na conta da proxima estrela.
        constexpr float kAMais = 1.0f;
        /// Com ele cheio, a que ficaria pronta espera a vaga, em vez de cair e se perder: ate kEspera delas.
        constexpr int kEspera = 1;
        /// Gastar consome a producao: uma onda sai do professor, ate tantos px dele.
        constexpr float kAlcance = 260.0f;
        /// Quanto cada acerto conta a mais, com 'noBolso' estrelas.
        float AMais(int noBolso);
        /// Se a estrela que fechou agora espera, com 'noBolso' de 'cabem' e 'esperando' ja na fila.
        bool Segura(int noBolso, int cabem, int esperando);
    }

    // ---- O mutex (INF 310): um de cada vez na regiao critica, e no foco ela e o aluno ----
    namespace Mutex {
        /// lock() depois de kTranca s com o foco segurado: trancado, o proximo tiro que acertar o aluno nao
        /// conta, e o cadeado se abre. Soltar o foco tambem o abre, e a espera de trancar recomeca.
        constexpr float kTranca = 1.0f;
        /// Usado, ele leva kRecarga (s) ate poder trancar de novo, com o foco ou sem ele.
        constexpr float kRecarga = 10.0f;
        /// Logo depois do acerto que ele segurou, o aluno passa este tempo (s) sem levar tiro.
        constexpr float kGraca = 0.6f;
    }
}
