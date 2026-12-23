//
// A previa das cartas (Previa.h): o despacho, de cada aprendizado para a previa dele. Um poder
// novo ganha a previa no arquivo da materia, a declaracao em PreviasDosPoderes.h e o caso aqui.
//

#include "Previa.h"

#include <algorithm>
#include <cmath>

#include "PreviasDosPoderes.h"

namespace Aprendizados {

    Quadro Previa(const Id id, const float tempo) {
        const float t = std::fmod(std::max(0.0f, tempo), kCicloDaPrevia);
        using namespace Previas;
        switch (id) {
            case Id::ArvoreDeBusca: return PreviaDaArvore(t);
            case Id::Overclock:     return PreviaDoOverclock(t);
            case Id::Agentes:       return PreviaDosAgentes(t);
            case Id::Retropropagacao: return PreviaDaRetropropagacao(t);
            case Id::Gradiente:     return PreviaDoGradiente(t);
            case Id::Guardrails:    return PreviaDosGuardrails(t);
            case Id::Alucinacao:    return PreviaDaAlucinacao(t);
            case Id::Snapshot:      return PreviaDoSnapshot(t);
            case Id::Swap:          return PreviaDoSwap(t);
            case Id::TrocaDeContexto: return PreviaDaTrocaDeContexto(t);
            case Id::Kill9:         return PreviaDoKill9(t);
            case Id::RoundRobin:    return PreviaDoRoundRobin(t);
            case Id::Select:        return PreviaDoSelect(t);
            case Id::Indice:        return PreviaDoIndice(t);
            case Id::Rollback:      return PreviaDoRollback(t);
            case Id::Distinct:      return PreviaDoDistinct(t);
            case Id::Limit:         return PreviaDoLimit(t);
            case Id::FilaCircular:  return PreviaDaFila(t);
            case Id::Lista:         return PreviaDaLista(t);
            case Id::Heap:          return PreviaDaHeap(t);
            case Id::Pilha:         return PreviaDaPilha(t);
            case Id::Pipeline:      return PreviaDoPipeline(t);
            case Id::Predicao:      return PreviaDaPredicao(t);
            case Id::Ecc:           return PreviaDoEcc(t);
            case Id::Hlt:           return PreviaDoHlt(t);
            case Id::Turing:        return PreviaDaTuring(t);
            case Id::Kleene:        return PreviaDoKleene(t);
            case Id::NaoDeterminismo: return PreviaDoNaoDeterminismo(t);
            case Id::Rejeita:       return PreviaDoRejeita(t);
            case Id::EstadoMorto:   return PreviaDoEstadoMorto(t);
            case Id::Divisao:       return PreviaDaDivisao(t);
            case Id::Guloso:        return PreviaDoGuloso(t);
            case Id::Amortizada:    return PreviaDaAmortizada(t);
            case Id::NRainhas:      return PreviaDasRainhas(t);
            case Id::Particao:      return PreviaDaParticao(t);
            case Id::Css:           return PreviaDoCss(t);
            case Id::Promise:       return PreviaDaPromise(t);
            case Id::Transition:    return PreviaDaTransition(t);
            case Id::NaoEncontrado: return PreviaDo404(t);
            case Id::Redirecionado: return PreviaDo301(t);
            case Id::Preguicosa:    return PreviaDaPreguicosa(t);
            case Id::Despacho:      return PreviaDoDespacho(t);
            case Id::TryCatch:      return PreviaDoTryCatch(t);
            case Id::ColetorDeLixo: return PreviaDoColetor(t);
            case Id::Escopo:        return PreviaDoEscopo(t);
            case Id::Return:        return PreviaDoReturn(t);
            case Id::Ponteiro:      return PreviaDoPonteiro(t);
            case Id::Goto:          return PreviaDoGoto(t);
            case Id::Breakpoint:    return PreviaDoBreakpoint(t);
            case Id::ErroDeCompilacao: return PreviaDoErro(t);
            case Id::Fork:          return PreviaDoFork(t);
            case Id::Rpc:           return PreviaDoRpc(t);
            case Id::Balanceamento: return PreviaDoBalanceamento(t);
            case Id::CondicaoDeCorrida: return PreviaDaCorrida(t);
            case Id::Semaforo:      return PreviaDoSemaforo(t);
            case Id::Regressao:     return PreviaDaRegressao(t);
            case Id::Pca:           return PreviaDaPca(t);
            case Id::Outlier:       return PreviaDoOutlier(t);
            case Id::KMedias:       return PreviaDoKMedias(t);
            case Id::Histograma:    return PreviaDoHistograma(t);
            case Id::Observer:      return PreviaDoObserver(t);
            case Id::BalaDePrata:   return PreviaDaBalaDePrata(t);
            case Id::Sprint:        return PreviaDaSprint(t);
            case Id::Testes:        return PreviaDosTestes(t);
            case Id::Kanban:        return PreviaDoKanban(t);
            case Id::Trigger:       return PreviaDoTrigger(t);
            case Id::VetorDinamico: return PreviaDoVetorDinamico(t);
            case Id::Dma:           return PreviaDoDma(t);
            case Id::Bombeamento:   return PreviaDoBombeamento(t);
            case Id::Mochila:       return PreviaDaMochila(t);
            case Id::LocalStorage:  return PreviaDoLocalStorage(t);
            case Id::Sobrecarga:    return PreviaDaSobrecarga(t);
            case Id::Acumulador:    return PreviaDoAcumulador(t);
            case Id::Produtor:      return PreviaDoProdutor(t);
            case Id::Reforco:       return PreviaDoReforco(t);
            case Id::Bootstrap:     return PreviaDoBootstrap(t);
            case Id::EntregaContinua: return PreviaDaEntregaContinua(t);
            case Id::Overcommit:    return PreviaDoOvercommit(t);
            // O combo nao tem carta: vem junto com a terceira da classe (S12).
            case Id::Compilacao:
            case Id::Cache:
            case Id::Redundancia:
            case Id::Interrupcao:
            case Id::Overflow:      return {};
        }
        return {};
    }
}
