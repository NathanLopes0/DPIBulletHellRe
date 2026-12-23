//
// As regras puras dos poderes da INF 310 (o Vitor): o fork(), o RPC, o balanceamento de carga, a condicao
// de corrida, o semaforo e o produtor-consumidor. O lado SDL de cada um esta em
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

    // ---- O balanceamento de carga (INF 310): o aluno migra para o no mais leve ----
    namespace Balanceamento {
        /// A cada 10 s o balanceador fica armado; armado, migra o aluno quando o no dele pesa.
        constexpr float kEspera = 10.0f;
        /// O no do aluno pesa com pelo menos kMinimo tiros e o dobro dos do outro.
        constexpr int kMinimo = 4;
        /// O lugar do espelho so serve sem perigo a menos de tanto (px) da borda dele.
        constexpr float kLivre = 40.0f;
        /// O que machuca no lugar novo (um tiro ou o corpo do professor): o centro e o raio (px).
        struct Perigo {
            Vector2 centro;
            float raio = 0.0f;
        };
        /// O no de 'x' no campo de 'esquerda' a 'direita': 0 a metade da esquerda, 1 a da direita.
        int No(float x, float esquerda, float direita);
        /// Quantos tiros em cada no, entre os 'tiros', contando so os da metade de baixo do campo (de
        /// 'meio' para baixo).
        std::pair<int, int> Cargas(const std::vector<Vector2>& tiros, float esquerda, float direita, float meio);
        /// Se o aluno, com 'meus' tiros no no dele e 'outros' no outro, migra.
        bool Migra(int meus, int outros);
        /// Se quem esta no no 'no' e anda no 'rumo' (unitario) vai para o outro: o balanceador so leva quem ja ia.
        constexpr float kDeLado = 0.5f;
        bool ParaOOutro(int no, Vector2 rumo);
        /// Se 'onde' esta sem perigo a menos de kLivre da borda dele.
        bool Livre(Vector2 onde, const std::vector<Perigo>& perigos);
        /// Se esta armado aos 't' s do relogio do poder, com a ultima migracao aos 'ultimo' (negativo:
        /// nenhuma).
        bool Armado(float t, float ultimo);
        /// A barra: cheia e acesa armado; depois da migracao, enchendo ate armar de novo.
        Recarga EmT(float t, float ultimo);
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
}
