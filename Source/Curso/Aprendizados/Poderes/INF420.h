//
// As regras puras dos poderes da INF 420 (o Julio): os agentes, a retropropagacao, o neuronio, os
// guardrails, a alucinacao, o aprendizado por reforco e o lote. O lado SDL de cada um esta em
// Scenes/Battle/PoderesDoAluno/, e a previa da carta em Previas/INF420.cpp.
//

#pragma once

#include <vector>

#include "../../../Motor/Math.h"
#include "../Raspoes.h"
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

    // ---- O neuronio (INF 420): cada raspao e uma sinapse, que pesa mais quanto mais rente ----
    namespace Neuronio {
        /// Os pesos somam no corpo do neuronio; em kLimiar ele dispara, e volta ao repouso: um pulso corre o
        /// axonio ate o professor em kPulso (s), e vale kVale Duvidas.
        constexpr int kLimiar = 8;
        constexpr int kVale = 5;
        constexpr float kPulso = 0.2f;
        /// O peso de um raspao, pelo ponto em que o tiro passou mais perto: a 'folga' (px) entre as bordas, numa
        /// faixa de 'faixa' (px). kMaior no terco de dentro, um a menos por terco para fora.
        constexpr int kMaior = 3;
        int Peso(float folga, float faixa);
        class Corpo {
        public:
            /// O combo da classe (o off-by-one): o repouso dele e 1, e nao zero.
            void ComecarDeUm();
            /// Devolve se ele disparou.
            bool Somar(int peso);
            void Andar(const float dt) { mDescanso.Andar(dt); }
            /// O periodo refratario: ele acabou de disparar, e sinapse nenhuma soma (Raspoes::kDescanso).
            [[nodiscard]] bool Refratario() const { return mDescanso.Valendo(); }
            [[nodiscard]] int Quanto() const { return mSoma; }
            [[nodiscard]] float Fracao() const { return static_cast<float>(mSoma) / static_cast<float>(kLimiar); }
            /// A barra: enche ate o limiar; no periodo refratario, a do descanso.
            [[nodiscard]] Recarga NaGrade() const { return Refratario() ? mDescanso.NaGrade() : Recarga{false, Fracao()}; }

        private:
            int mRepouso = 0;
            int mSoma = 0;
            Raspoes::Descanso mDescanso;
        };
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

    // ---- A alucinacao (INF 420): o professor alucina, e um em cada cinco tiros e falso ----
    namespace Alucinacao {
        /// A cada 12 s, por 2,5 s.
        constexpr Ritmo kRitmo{6.0f, 12.0f, 2.5f};
        /// Se o tiro de numero 'n' (0, 1, 2... dos que a alucinacao viu) e falso: um em cada kUmEmCada.
        constexpr int kUmEmCada = 5;
        bool Falso(int n);
        /// O falso desbota, com um contorno fino que pulsa: 't' s depois de virar falso, quanto dele se ve (1 a
        /// kDesbotado).
        float Opacidade(float t);
        constexpr float kDesbotar = 0.25f;
        constexpr float kDesbotado = 0.3f;
        /// A luz do contorno 't' s depois de virar falso: vai e volta entre kPulsoFraco e 1, uma vez a cada
        /// kPulso (s). Nunca apaga: o falso se reconhece em qualquer momento.
        float LuzDoContorno(float t);
        constexpr float kPulso = 0.7f;
        constexpr float kPulsoFraco = 0.25f;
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

    // ---- O lote (INF 420): a rede nao aprende um exemplo por vez, e sim um lote deles ----
    namespace Lote {
        /// Com o foco segurado o aluno nao atira, e as Duvidas vao para o lote: ele enche em kSegundos, com
        /// kMaximo delas - no mesmo tempo, o botao atiraria umas 25. Ao soltar, o lote inteiro sai para cima
        /// de uma vez, sem mirar: quem o faz seguir o professor sao os poderes de tiro.
        constexpr float kSegundos = 3.0f;
        constexpr int kMaximo = 32;
        /// Quantas ha no lote com 'fracao' (0 a 1) dele cheia.
        int Quantas(float fracao);
        /// A matriz do lote: kColunas por linha, com kCelula (px) de uma celula a outra. Onde fica a Duvida
        /// 'k', do centro dela: a primeira no canto de cima, a esquerda.
        constexpr int kColunas = 8;
        constexpr float kCelula = 9.0f;
        Vector2 Lugar(int k);
    }
}
