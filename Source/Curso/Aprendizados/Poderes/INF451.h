//
// As regras puras dos poderes da INF 451 (o Goulart): o swap, a troca de contexto, o snapshot, o kill -9,
// o Round Robin e o overcommit. O lado SDL de cada um esta em Scenes/Battle/PoderesDoAluno/, e a previa da
// carta em Previas/INF451.cpp.
//

#pragma once

#include <cstddef>
#include <deque>
#include <optional>
#include <vector>

#include "../../../Motor/Math.h"
#include "../Ritmo.h"

namespace Aprendizados {

    // ---- O snapshot (INF 451, o Goulart): a VM guarda um ponto; o acerto restaura ----
    namespace Snapshot {
        /// A VM tira um snapshot depois de 5 s sem o aluno levar tiro.
        constexpr float kIntervalo = 5.0f;
        /// Depois de restaurar, a VM leva 8 s para tirar outro.
        constexpr float kEspera = 8.0f;
        /// A volta pelo rastro ate o snapshot (s).
        constexpr float kRestaurar = 0.35f;
        /// Depois de chegar, um pouco sem levar tiro (s): o snapshot era seguro, o campo agora talvez nao.
        constexpr float kGraca = 0.5f;
        /// Ao chegar, o reboot apaga os tiros a esta distancia do snapshot (px).
        constexpr float kRaioDoReboot = 90.0f;
        /// De quanto em quanto tempo o rastro guarda um ponto (s), e quantos no maximo.
        constexpr float kPassoDoRastro = 0.05f;
        constexpr int kPontosDoRastro = 240;
    }
    // ---- O swap (INF 451, o Goulart): o tiro que raspa vai para o disco e volta como Duvida ----
    namespace Swap {
        /// O tiro que raspou so vai para o disco quando sai da faixa do raspao (Raspao.h) sem ter acertado:
        /// ate la ele ainda pode acertar. No instante do raspao, o swap seria um escudo em volta do aluno.
        /// 'distancia' e entre os centros, e 'raio' o do tiro.
        bool Saiu(float distancia, float raio);
        /// O tiro raspado volta do disco tanto (s) depois; cabem kCabem no swap.
        constexpr float kVolta = 2.0f;
        constexpr int kCabem = 8;
        /// O disco: quando cada um entrou (o relogio do poder), do mais velho ao mais novo.
        class Disco {
        public:
            /// Guarda o que entrou aos 't' s, se cabe. Devolve se coube.
            bool Guardar(float t);
            /// Quantos voltam aos 't' s: os que estao ha kVolta ou mais - e saem do disco.
            int Voltam(float t);
            /// Todos voltam agora (a compilacao, S12): quantos eram.
            int Esvaziar();
            [[nodiscard]] int Quantos() const { return static_cast<int>(mEntradas.size()); }

        private:
            std::deque<float> mEntradas;
        };
    }

    // ---- A troca de contexto (INF 451): o escalonador tira o aluno da CPU e o poe ao lado ----
    namespace TrocaDeContexto {
        /// Armada a cada 9 s; armada, troca quando um tiro chega a kGatilho (px) do aluno.
        constexpr float kEspera = 9.0f;
        constexpr float kGatilho = 50.0f;
        /// O aluno volta kSalto (px) ao lado, e fica kFora (s) sem levar tiro.
        constexpr float kSalto = 90.0f;
        constexpr float kFora = 0.3f;
        /// Os tiros que contam para escolher o lado: a ate tanto (px) do aluno.
        constexpr float kVizinhos = 200.0f;
        /// O lado com menos tiros perto de 'aluno' (-1 a esquerda, 1 a direita). No empate, o lado
        /// contrario ao tiro mais perto; sem tiro nenhum, a direita.
        int Lado(Vector2 aluno, const std::vector<Vector2>& tiros);
        /// Se esta armada aos 't' s do relogio do poder, com a ultima troca aos 'ultimo' (negativo:
        /// nenhuma).
        bool Armado(float t, float ultimo);
        /// A barra: cheia e acesa armada; depois da troca, enchendo ate armar de novo.
        Recarga EmT(float t, float ultimo);
    }

    // ---- O kill -9 (INF 451): o tiro que vai acertar primeiro recebe SIGKILL ----
    namespace Kill9 {
        /// Armado kEspera (s) depois do ultimo; armado, mata o tiro que vai acertar o aluno, se ele seguir como
        /// vai, em ate kHorizonte (s) - o que chega antes. Passar a menos de kFolga (px) dele tambem conta.
        constexpr float kEspera = 8.0f;
        constexpr float kHorizonte = 0.25f;
        constexpr float kFolga = 4.0f;
        struct Tiro {
            Vector2 onde;
            Vector2 velocidade;
            float raio = 0.0f;
        };
        /// Em quanto tempo (s) o que esta a 'ate' do aluno, com a 'velocidade' vista por ele, chega a 'perto'
        /// (px) dele: zero se ja esta. Sem nada, ele nao chega.
        std::optional<float> Chega(Vector2 ate, Vector2 velocidade, float perto);
        /// O alvo entre os 'tiros', para o aluno em 'aluno', de raio 'raio', andando a 'andando'. Sem nenhum em
        /// kHorizonte, nada.
        std::optional<std::size_t> Alvo(Vector2 aluno, Vector2 andando, float raio, const std::vector<Tiro>& tiros);
    }

    // ---- O Round Robin (INF 451): os tiros andam em rodizio ----
    namespace RoundRobin {
        /// A cada 15 s, por 4 s; so um dos kGrupos anda de cada vez, por kQuantum (s).
        constexpr Ritmo kRitmo{7.5f, 15.0f, 4.0f};
        constexpr int kGrupos = 4;
        constexpr float kQuantum = 0.35f;
        /// O grupo da vez (0 a kGrupos - 1), 'desde' s depois do comeco do rodizio.
        int DaVez(float desde);
    }

    // ---- O overcommit (INF 451): gastar um Ponto Extra que ainda nao se tem ----
    namespace Overcommit {
        /// Quantos o aluno pode ficar devendo: o sistema promete mais memoria do que tem. A proxima estrela
        /// paga a divida.
        constexpr int kDivida = 1;
        /// E, quando a memoria falta, o OOM killer: cada gasto mata ate tantos tiros, os mais perto do aluno
        /// (Mochila::Encher).
        constexpr int kMata = 16;
    }
}
