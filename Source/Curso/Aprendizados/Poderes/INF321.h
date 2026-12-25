//
// As regras puras dos poderes da INF 321: o CSS responsivo, a Promise, o event bubbling, o 404, o 301, o
// localStorage e o polling. O lado SDL de cada um esta em Scenes/Battle/PoderesDoAluno/, e a previa da carta
// em Previas/INF321.cpp.
//

#pragma once

#include "../../../Motor/Math.h"
#include "../Ritmo.h"

namespace Aprendizados {

    // ---- O CSS responsivo (INF 321): o estilo da Duvida muda com o jeito de jogar ----
    namespace Css {
        /// Uma Duvida em cada tanto leva o estilo do momento.
        constexpr int kCadaQuantas = 4;
        bool Estiliza(int n);
        enum class Media { Parado, Andando, Foco };
        /// O @media do momento: o foco vale sobre o resto, e andando sobre parado.
        Media DoMomento(bool andando, bool foco);
        /// A regra que vale, em letra de codigo.
        const char* Regra(Media m);
        /// display: grid - quatro Duvidas em bloco, a tanto (px) do meio para cada lado.
        constexpr float kGrade = 7.0f;
        /// width: 200% - duas Duvidas lado a lado, a tanto (px) do meio.
        constexpr float kLargura = 9.0f;
        /// transform: rotate - a volta em torno do aluno: o raio (px) e o tempo dela (s).
        constexpr float kGiro = 44.0f;
        constexpr float kVolta = 0.45f;
        /// Onde esta a Duvida na volta, 't' s depois de sair, a partir do centro do aluno: sai de cima e
        /// da a volta no sentido do relogio.
        Vector2 NaVolta(float t);
    }

    // ---- A Promise (INF 321): a Duvida para no ar, pendente, e depois resolve ----
    namespace Promise {
        /// Uma Duvida em cada tanto e uma promessa: pendente por kPendente (s), e resolvida sai kFator
        /// vezes mais rapida, no professor.
        constexpr int kCadaQuantas = 4;
        constexpr float kPendente = 0.6f;
        constexpr float kFator = 2.0f;
        /// Antes de parar, ela voa este tanto (s): fica pendente no ar, acima do aluno, e nao colada nele.
        constexpr float kVoo = 0.12f;
        bool Promete(int n);
        enum class Fase { Voando, Pendente, Resolvida };
        /// A fase da promessa 'idade' s (relogio do poder) depois de sair: voa kVoo, fica pendente
        /// kPendente, e resolve.
        Fase EmQue(float idade);
    }

    // ---- O event bubbling (INF 321): o evento nasce no aluno e sobe ate o professor ----
    namespace Bolha {
        constexpr int kRaspoes = 4;
        /// A bolha sobe a kRapidez (px/s) atras do professor, e cresce de kRaio a kRaioNoTopo (px) no caminho: o
        /// evento passa por cada ancestral. Ela estoura ate kEstoura tiros e, chegando nele, vale kVale Duvidas.
        constexpr float kRapidez = 280.0f;
        constexpr float kRaio = 24.0f;
        constexpr float kRaioNoTopo = 48.0f;
        constexpr int kEstoura = 8;
        constexpr int kVale = 3;
        /// O raio dela, e o elemento por onde passa ("div", "body", "html"), com 'u' (0 a 1) do caminho feito.
        float Raio(float u);
        const char* Elemento(float u);
        /// Quanto do caminho ja foi, de quem saiu a 'inteiro' (px) do professor e esta a 'falta' (px).
        float Caminho(float inteiro, float falta);
    }

    // ---- O 404 (INF 321): por um tempo, os tiros passam pelo aluno sem achar ninguem ----
    namespace NaoEncontrado {
        /// A cada 15 s, por 1,5 s.
        constexpr Ritmo kRitmo{7.5f, 15.0f, 1.5f};
    }

    // ---- O 301 (INF 321): os tiros perto do aluno dao meia-volta e sobem ----
    namespace Redirecionado {
        /// A cada 10 s; a vez e o 301 escrito nos tiros.
        constexpr Ritmo kRitmo{5.0f, 10.0f, 0.5f};
        /// O alcance (px), e a rapidez de quem estava parado e sobe (px/s).
        constexpr float kAlcance = 180.0f;
        constexpr float kParado = 200.0f;
        /// A velocidade depois do 301: a mesma rapidez, para o outro lado e para cima, pelo menos 30 graus
        /// acima do horizonte.
        Vector2 Volta(Vector2 v);
    }

    // ---- O localStorage (INF 321): as estrelas que sobram de uma prova ficam para a proxima ----
    namespace LocalStorage {
        /// getItem(): com quantas a prova comeca - as 'salvas' da anterior e as 'comeca' de todo bolso, ate os
        /// 'cabem' dele. Dever nao se salva.
        int Ler(int salvas, int comeca, int cabem);
        /// Gastar e um clear(): uma onda curta, ate tantos px do aluno.
        constexpr float kAlcance = 240.0f;
        /// Quanto tempo o "getItem()" fica em cima do aluno no comeco da prova (s).
        constexpr float kMostra = 2.5f;
    }

    // ---- O polling (INF 321): perguntar ao servidor, de tempos em tempos, se ha novidade ----
    namespace Polling {
        /// A cada kEntre s com o foco segurado, uma onda apaga os tiros a ate kAlcance (px) do aluno.
        constexpr float kEntre = 2.0f;
        constexpr float kAlcance = 140.0f;
        /// A resposta do servidor, com 'tiros' na area: "200 OK", ou "304" sem nenhum - nada mudou.
        const char* Resposta(int tiros);
    }
}
