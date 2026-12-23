//
// A previa de cada poder, uma funcao por carta, e cada materia no seu arquivo (Previas/INF213.cpp...).
// Interno a Previas/: so o despacho (Previa.cpp) chama. Quem mostra a carta usa Previa.h.
//

#pragma once

#include "Previa.h"

namespace Aprendizados {
    namespace Previas {
        // INF 213, o Salles (INF213.cpp)
        Quadro PreviaDaArvore(float t);
        Quadro PreviaDaFila(float t);
        Quadro PreviaDaLista(float t);
        Quadro PreviaDaHeap(float t);
        Quadro PreviaDaPilha(float t);
        Quadro PreviaDoVetorDinamico(float t);

        // INF 220, o Thiago (INF220.cpp)
        Quadro PreviaDoSelect(float t);
        Quadro PreviaDoIndice(float t);
        Quadro PreviaDoRollback(float t);
        Quadro PreviaDoDistinct(float t);
        Quadro PreviaDoLimit(float t);
        Quadro PreviaDoTrigger(float t);

        // INF 250, o Ricardo (INF250.cpp)
        Quadro PreviaDoPipeline(float t);
        Quadro PreviaDaPredicao(float t);
        Quadro PreviaDoOverclock(float t);
        Quadro PreviaDoEcc(float t);
        Quadro PreviaDoHlt(float t);
        Quadro PreviaDoDma(float t);

        // INF 331, o Vladimir (INF331.cpp)
        Quadro PreviaDaTuring(float t);
        Quadro PreviaDoKleene(float t);
        Quadro PreviaDoNaoDeterminismo(float t);
        Quadro PreviaDoRejeita(float t);
        Quadro PreviaDoEstadoMorto(float t);
        Quadro PreviaDoBombeamento(float t);

        // INF 332 (INF332.cpp)
        Quadro PreviaDaDivisao(float t);
        Quadro PreviaDoGuloso(float t);
        Quadro PreviaDaAmortizada(float t);
        Quadro PreviaDasRainhas(float t);
        Quadro PreviaDaParticao(float t);
        Quadro PreviaDaMochila(float t);

        // INF 321 (INF321.cpp)
        Quadro PreviaDoCss(float t);
        Quadro PreviaDaPromise(float t);
        Quadro PreviaDaTransition(float t);
        Quadro PreviaDo404(float t);
        Quadro PreviaDo301(float t);
        Quadro PreviaDoLocalStorage(float t);

        // INF 340, o Luizinho (INF340.cpp)
        Quadro PreviaDaPreguicosa(float t);
        Quadro PreviaDoDespacho(float t);
        Quadro PreviaDoTryCatch(float t);
        Quadro PreviaDoColetor(float t);
        Quadro PreviaDoEscopo(float t);
        Quadro PreviaDaSobrecarga(float t);
        // INF 110, o Andre (INF110.cpp)
        Quadro PreviaDoReturn(float t);
        Quadro PreviaDoPonteiro(float t);
        Quadro PreviaDoGoto(float t);
        Quadro PreviaDoBreakpoint(float t);
        Quadro PreviaDoErro(float t);
        Quadro PreviaDoAcumulador(float t);

        // INF 310, o Vitor (INF310.cpp)
        Quadro PreviaDoFork(float t);
        Quadro PreviaDoRpc(float t);
        Quadro PreviaDoBalanceamento(float t);
        Quadro PreviaDaCorrida(float t);
        Quadro PreviaDoSemaforo(float t);
        Quadro PreviaDoProdutor(float t);

        // INF 420, o Julio (INF420.cpp)
        Quadro PreviaDosAgentes(float t);
        Quadro PreviaDaRetropropagacao(float t);
        Quadro PreviaDoGradiente(float t);
        Quadro PreviaDosGuardrails(float t);
        Quadro PreviaDaAlucinacao(float t);
        Quadro PreviaDoReforco(float t);

        // INF 425, o Daniel (INF425.cpp)
        Quadro PreviaDaRegressao(float t);
        Quadro PreviaDaPca(float t);
        Quadro PreviaDoOutlier(float t);
        Quadro PreviaDoKMedias(float t);
        Quadro PreviaDoHistograma(float t);
        Quadro PreviaDoBootstrap(float t);

        // INF 221, a Maria Lucia (INF221.cpp)
        Quadro PreviaDoObserver(float t);
        Quadro PreviaDaBalaDePrata(float t);
        Quadro PreviaDaSprint(float t);
        Quadro PreviaDosTestes(float t);
        Quadro PreviaDoKanban(float t);
        Quadro PreviaDaEntregaContinua(float t);

        // INF 451, o Goulart (INF451.cpp)
        Quadro PreviaDoSnapshot(float t);
        Quadro PreviaDoSwap(float t);
        Quadro PreviaDaTrocaDeContexto(float t);
        Quadro PreviaDoKill9(float t);
        Quadro PreviaDoRoundRobin(float t);
        Quadro PreviaDoOvercommit(float t);
    }
}
