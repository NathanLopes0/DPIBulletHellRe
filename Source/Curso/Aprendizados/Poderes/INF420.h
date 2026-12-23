//
// As regras puras dos poderes da INF 420 (o Julio): os agentes, a retropropagacao, o gradiente
// descendente, os guardrails, a alucinacao e o aprendizado por reforco. O lado SDL de cada um esta em
// Scenes/Battle/PoderesDoAluno/, e a previa da carta em Previas/INF420.cpp.
//

#pragma once

#include <vector>

#include "../../../Motor/Math.h"
#include "../Ritmo.h"

namespace Aprendizados {

    // ---- Os agentes (INF 420, o Julio): dois agentes voam com o aluno e atiram sozinhos ----
    namespace Agentes {
        /// A cada 12 s, por 6 s; a primeira vez cedo, para o aluno ver o que escolheu.
        constexpr Ritmo kRitmo{3.0f, 12.0f, 6.0f};
        constexpr int kQuantos = 2;
        /// Cada um tem um objetivo: o da esquerda ataca o professor; o da direita defende, e derruba o que da para
        /// derrubar, o mais perto do aluno, a ate kVigia (px). Sem nada para derrubar, ataca tambem.
        constexpr int kDefensor = 1;
        constexpr float kVigia = 460.0f;
        /// Cada um lanca uma Duvida a cada 0,4 s.
        constexpr float kEntreTiros = 0.4f;
        /// Dos lados do aluno (px).
        constexpr float kAoLado = 56.0f;
        /// Onde o agente 'k' (0 a esquerda, 1 a direita) voa, do centro do aluno, 't' s depois de
        /// nascer: do lado dele, um pouco acima, balancando - cada um no seu tempo.
        Vector2 Lugar(int k, float t);
        /// O tamanho do agente 't' s depois de nascer, numa vez de 'duracao' s: cresce ao nascer e
        /// encolhe ao sair (0 a 1).
        float Tamanho(float t, float duracao);
        constexpr float kNascer = 0.2f;
        /// O '…' de quem esta pensando: quantos pontos (0 a 3), 'desde' s depois do ultimo tiro.
        int Pensando(float desde);
    }

    // ---- A retropropagacao (INF 420): o acerto sofrido volta para o professor ----
    namespace Retropropagacao {
        /// Quantas Duvidas voltam a cada acerto, e o tempo entre duas (s).
        constexpr int kDuvidas = 3;
        constexpr float kEntreDuvidas = 0.1f;
        /// No maximo uma vez a cada tanto (s), contado de um acerto que voltou.
        constexpr float kRecarga = 1.5f;
        /// O fio tracejado do aluno ate o professor some neste tempo (s): a vez, na grade do canto.
        constexpr float kVidaDoFio = 0.6f;
        /// O fio: o traco e o vao (px), andando para o professor a esta rapidez (px/s).
        constexpr float kTraco = 10.0f;
        constexpr float kVao = 7.0f;
        constexpr float kCorrer = 140.0f;
        /// Se o acerto aos 't' s volta, com o ultimo que voltou aos 'ultimo' s (negativo: nenhum).
        bool Volta(float t, float ultimo);
        /// A barra aos 't' s: cheia esperando o acerto; acesa, esvaziando com o fio; e enchendo ate a
        /// recarga acabar.
        Recarga EmT(float t, float ultimo);
    }

    // ---- O gradiente descendente (INF 420): os tiros viram relevo, e o aluno escorrega morro abaixo ----
    namespace Gradiente {
        /// A cada 10 s, por 3,5 s.
        constexpr Ritmo kRitmo{4.0f, 10.0f, 3.5f};
        /// O alcance do relevo (px): os tiros mais longe do aluno nao contam.
        constexpr float kAlcance = 150.0f;
        /// A maior rapidez do escorregao (px/s): a metade da do aluno andando, para ele ainda mandar.
        constexpr float kEscorregao = 150.0f;
        /// O relevo em 'onde' com os tiros em 'tiros': cada tiro perto soma (1 - d / kAlcance)^2 - um
        /// morro em cada um, mais alto quanto mais perto.
        float Relevo(Vector2 onde, const std::vector<Vector2>& tiros);
        /// O contrario do gradiente do Relevo em 'onde', vezes kAlcance / 2: aponta para onde ele cai
        /// mais rapido, e cada tiro perto soma 1 - d / kAlcance ao tamanho (1 com o tiro em cima).
        /// Zero sem tiro perto.
        Vector2 Declive(Vector2 onde, const std::vector<Vector2>& tiros);
        /// A descida em 'onde': o Declive unitario, ou zero sem tiro perto (ou com eles equilibrados
        /// em volta).
        Vector2 Descida(Vector2 onde, const std::vector<Vector2>& tiros);
        /// Quao ingreme (0 a 1): o tamanho do Declive, ate 1 - com um tiro so a 'd' px, 1 - d / kAlcance.
        float Inclinacao(Vector2 onde, const std::vector<Vector2>& tiros);
        /// O escorregao do aluno em 'onde' (px/s): na descida, kEscorregao vezes a Inclinacao.
        Vector2 Escorregao(Vector2 onde, const std::vector<Vector2>& tiros);
        /// O que a descida faz com quem anda no 'rumo' (unitario) a 'rapidez' px/s: o quanto (px/s) o passo dele
        /// muda, sem sair do rumo. Morro abaixo, acelera, so no embalo; morro acima, para os tiros, freia ja -
        /// ate kPreciso da rapidez -, e ele passa entre eles com precisao. Parado, nada.
        constexpr float kPreciso = 0.6f;
        float NoRumo(Vector2 escorregao, Vector2 rumo, float rapidez, bool embalado);
        /// O rastro do escorregao: uma seta pequena a cada tanto (s), que dura isto (s), enquanto ele
        /// escorrega mais rapido que kRastroDesde (px/s).
        constexpr float kPassoDoRastro = 0.08f;
        constexpr float kVidaDoRastro = 0.4f;
        constexpr float kRastroDesde = 25.0f;
    }

    // ---- Os guardrails (INF 420): a grade em volta do aluno barra tres tiros ----
    namespace Guardrails {
        /// A cada 15 s, por 5 s.
        constexpr Ritmo kRitmo{5.0f, 15.0f, 5.0f};
        /// Quantos tiros barram por vez: barrados todos, caem antes da hora.
        constexpr int kBarreiras = 3;
        /// O raio da grade, do centro do aluno (px), e os trechos dela (um poste entre dois).
        constexpr float kRaio = 46.0f;
        constexpr int kTrechos = 10;
        /// A grade sobe neste tempo (s), e o trecho que barra fica aceso este (s).
        constexpr float kSubida = 0.2f;
        constexpr float kAceso = 0.3f;
        /// Se o tiro em 'onde', de raio 'raio', encosta na grade em volta de 'centro' - de fora ou de
        /// dentro: o que esta dentro quando ela sobe tambem e barrado.
        bool Encosta(Vector2 centro, Vector2 onde, float raio);
        /// O trecho (0 a kTrechos - 1) da grade em volta de 'centro' do lado de 'onde'.
        int Trecho(Vector2 centro, Vector2 onde);
    }

    // ---- A alucinacao (INF 420): o professor alucina, e um em cada tres tiros e falso ----
    namespace Alucinacao {
        /// A cada 12 s, por 2,5 s.
        constexpr Ritmo kRitmo{6.0f, 12.0f, 2.5f};
        /// Se o tiro de numero 'n' (0, 1, 2... dos que a alucinacao viu) e falso: um em cada tres.
        bool Falso(int n);
        /// O falso treme e se desdobra em duas copias, a esta distancia dele (px)...
        constexpr float kDesdobra = 9.0f;
        /// ...depois de 't' s de falso: o desdobrar (0 a 1).
        float Desdobrado(float t);
        constexpr float kDesdobrar = 0.25f;
    }

    // ---- O aprendizado por reforco (INF 420): gastar o Ponto Extra na hora certa traz a proxima estrela ----
    namespace Reforco {
        /// A recompensa da acao: um acerto a mais na conta da estrela a cada kTiros tiros do professor em campo,
        /// ate kTeto.
        constexpr int kTiros = 2;
        constexpr int kTeto = 20;
        int Recompensa(int tiros);
        /// E a onda do gasto vai mais longe com ela: kOnda px, e mais kPorAcerto por acerto da recompensa.
        constexpr float kOnda = 120.0f;
        constexpr float kPorAcerto = 10.0f;
        float Onda(int recompensa);
        /// O "+r" sobe do aluno por tanto tempo (s).
        constexpr float kMostra = 0.9f;
    }
}
