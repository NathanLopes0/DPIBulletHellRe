//
// As conexoes (Conexoes.h).
//

#include "Conexoes.h"

#include <algorithm>

namespace Aprendizados {

    const std::vector<Conexoes::Descricao>& Conexoes::Lista() {
        static const std::vector<Descricao> lista = {
            {Conexao::Desvio, Id::Redirecionado, Id::Guardrails, "desvio 301",
             "Cada tiro que a grade dos guardrails barra volta como Dúvida no professor.",
             "Até 3 a cada 5 s: uma por tiro barrado.",
             {Quando::Propria, Id::Guardrails}},
            {Conexao::DadosDeTreino, Id::Rejeita, Id::Retropropagacao, "dados de treino",
             "Cada tiro rejeitado põe mais uma Dúvida na próxima retropropagação.",
             "Uma Dúvida a mais por tiro rejeitado, até 3 a mais; gastas na próxima volta.",
             {Quando::Propria, Id::Rejeita}},
            {Conexao::Await, Id::Hlt, Id::Promise, "await",
             "O que você atira com o HLT ligado espera e sai tudo junto quando ele acaba.",
             "Até 6, todas no professor, e cada uma vale por duas.",
             {Quando::Propria, Id::Hlt}},
            {Conexao::TesteDeTuring, Id::Turing, Id::Neuronio, "teste de Turing",
             "Cada disparo do neurônio faz a máquina de Turing soltar Dúvidas na hora.",
             "Quatro casas lidas na hora; um disparo a cada 2 s.",
             {Quando::Propria, Id::Neuronio}},
            {Conexao::TabelaParticionada, Id::Select, Id::Particao, "tabela particionada",
             "Com o corredor da partição aberto, o raio do SELECT pega as bordas dele também.",
             "Até 8 derrubáveis por corredor; cada um volta como Dúvida no professor.",
             {Quando::Propria, Id::Particao}},
            {Conexao::VetorOrdenado, Id::OrderBy, Id::Predicao, "vetor ordenado",
             "Depois do ORDER BY, cinco Dúvidas miram onde o professor vai estar.",
             "Com tudo em ordem, a predição acerta. Uma vez a cada 2 s.",
             {Quando::Propria, Id::OrderBy}},
            {Conexao::PopGuloso, Id::Pilha, Id::Guloso, "pop guloso",
             "O que a capivara devolve vai primeiro no que dá para derrubar.",
             "Sem nenhum à vista, no professor.",
             {Quando::Propria, Id::Pilha}},
            {Conexao::Thrashing, Id::Malloc, Id::Swap, "thrashing",
             "Quando o malloc começa a vazar, os tiros guardados no swap saem na hora.",
             "Tudo o que está no disco; uma vez a cada 3 s.",
             {Quando::Propria, Id::Malloc}},
            {Conexao::LimpezaDeDados, Id::Distinct, Id::Outlier, "limpeza de dados",
             "No fim do outlier, somem os tiros desviados que ficaram juntos.",
             "A menos de 40 px um do outro; até 8.",
             {Quando::Propria, Id::Distinct}},
            {Conexao::PassoAPasso, Id::Divisao, Id::Breakpoint, "passo a passo",
             "O tiro parado no breakpoint pode ser derrubado, e a Dúvida se divide ali.",
             "Só enquanto ele está parado.",
             {Quando::Propria, Id::Divisao}},
            {Conexao::Restauracao, Id::Retropropagacao, Id::Snapshot, "restauração",
             "O tiro que o snapshot desfaz também manda três Dúvidas no professor.",
             "Três Dúvidas, de onde ele pegou; uma vez a cada 8 s.",
             {Quando::Propria, Id::Snapshot}},
            {Conexao::AddEventListener, Id::Bolha, Id::Observer, "addEventListener",
             "Quando a bolha chega ao professor, os olhos do observer atiram.",
             "Uma bolha a cada 1 s.",
             {Quando::Propria, Id::Bolha}},
            // As que sao so dados: quando o gatilho age, a outra peca responde.
            {Conexao::PressaoDeMemoria, Id::ColetorDeLixo, Id::Malloc, "pressão de memória",
             "Cada vazamento do malloc faz o coletor de lixo passar mais cedo.",
             "35% da espera por vazamento, até três a cada 10 s.",
             {Quando::Agiu, Id::Malloc, Efeito::Encher, 0.35f, 3, 10.0f, "heap cheio"}},
            {Conexao::ProcessoZumbi, Id::Fork, Id::Kill9, "processo zumbi",
             "Quando o kill -9 apaga um tiro, a cópia do fork() aparece na hora.",
             "Sem esperar a vez dele. Uma vez a cada 8 s.",
             {Quando::Agiu, Id::Kill9, Efeito::Agir, 1.0f, 1, 8.0f, "zumbi"}},
            {Conexao::BuildQuebrado, Id::ErroDeCompilacao, Id::Testes, "build quebrado",
             "Quando um teste salva você, o professor trava.",
             "A trava do erro de compilação, uma vez a cada 8 s.",
             {Quando::Agiu, Id::Testes, Efeito::Agir, 1.0f, 1, 8.0f, "build quebrado"}},
            {Conexao::DeployDesfeito, Id::Rollback, Id::EntregaContinua, "deploy desfeito",
             "Quando o ROLLBACK devolve a sua nota, a próxima estrela vem mais cedo.",
             "Vale 20 acertos na conta da estrela.",
             {Quando::Serviu, Id::Rollback, Efeito::Estrela, 20.0f, 1, 10.0f, "redeploy"}},
            {Conexao::Webhook, Id::Trigger, Id::Kanban, "webhook",
             "Gastar uma estrela também apaga os tiros mais velhos.",
             "Até seis tiros, mesmo com poucos em campo.",
             {Quando::Gastou, Id::Trigger, Efeito::Agir, 1.0f, 1, 1.0f, "webhook"}},
            {Conexao::BibliotecaPadrao, Id::VetorDinamico, Id::Malloc, "stdlib.h",
             "Cada malloc que vaza faz a próxima estrela vir mais cedo.",
             "Vale 5 acertos na conta da estrela.",
             {Quando::Agiu, Id::Malloc, Efeito::Estrela, 5.0f, 1, 1.0f, "#include"}},
            {Conexao::EntradaESaida, Id::Dma, Id::RoundRobin, "E/S assíncrona",
             "Gastar uma estrela liga o Round Robin na hora.",
             "Sem esperar a vez dele.",
             {Quando::Gastou, Id::Dma, Efeito::Agir, 1.0f, 1, 1.0f, "await E/S"}},
            {Conexao::ForkBomb, Id::Bombeamento, Id::Fork, "fork bomb",
             "Gastar uma estrela solta sete Dúvidas em leque.",
             "Um, dois, quatro: sete Dúvidas.",
             {Quando::Gastou, Id::Bombeamento, Efeito::Leque, 7.0f, 1, 1.0f, ":(){ :|:& };:"}},
            {Conexao::FilaDePrioridade, Id::Heap, Id::Mochila, "fila de prioridade",
             "Gastar uma estrela recarrega a heap inteira.",
             "Ela já pode extrair os tiros mais perto de você.",
             {Quando::Gastou, Id::Mochila, Efeito::Encher, 1.0f, 1, 1.0f, "heapify()"}},
            {Conexao::GravacaoEmDisco, Id::LocalStorage, Id::Swap, "gravação em disco",
             "Gastar uma estrela solta na hora os tiros guardados no swap.",
             "Tudo o que está no disco.",
             {Quando::Gastou, Id::LocalStorage, Efeito::Agir, 1.0f, 1, 1.0f, "fsync()"}},
            {Conexao::OperadorSeta, Id::Sobrecarga, Id::Ponteiro, "operator->",
             "Gastar uma estrela solta seis Dúvidas seguidas no professor.",
             "Seis Dúvidas, uma atrás da outra.",
             {Quando::Gastou, Id::Sobrecarga, Efeito::Rajada, 6.0f, 1, 1.0f, "operator->"}},
            {Conexao::Concatenacao, Id::Kleene, Id::Acumulador, "concatenação",
             "Cada rajada do fecho de Kleene faz a próxima estrela vir mais cedo.",
             "Vale 8 acertos, uma vez a cada 2 s.",
             {Quando::Agiu, Id::Kleene, Efeito::Estrela, 8.0f, 1, 2.0f, "soma += s"}},
            {Conexao::Contrapressao, Id::Limit, Id::Produtor, "contrapressão",
             "Gastar uma estrela liga o LIMIT na hora.",
             "Sem esperar a vez dele.",
             {Quando::Gastou, Id::Produtor, Efeito::Agir, 1.0f, 1, 1.0f, "LIMIT 16"}},
            {Conexao::Recompensa, Id::Reforco, Id::CasoDeBorda, "recompensa",
             "Cada defeito que o caso de borda acha faz a próxima estrela vir mais cedo.",
             "Vale 8 acertos, uma vez a cada 2 s.",
             {Quando::Agiu, Id::CasoDeBorda, Efeito::Estrela, 8.0f, 1, 2.0f, "r = +8"}},
            {Conexao::DozeColunas, Id::Css, Id::Bootstrap, "doze colunas",
             "Gastar uma estrela solta doze Dúvidas, de lado a lado do campo.",
             "Doze colunas, de lado a lado, como no Bootstrap.",
             {Quando::Gastou, Id::Bootstrap, Efeito::Grade, 12.0f, 1, 1.0f, "col-1 × 12"}},
            {Conexao::AlocacaoPreguicosa, Id::Preguicosa, Id::Overcommit, "alocação preguiçosa",
             "Gastar uma estrela solta as Dúvidas paradas no que der para derrubar.",
             "Três por Dúvida parada; sem nada para derrubar, no professor.",
             {Quando::Gastou, Id::Overcommit, Efeito::Agir, 1.0f, 1, 1.0f, "page fault"}},
            {Conexao::Backtracking, Id::ArvoreDeBusca, Id::NRainhas, "backtracking",
             "Quando as rainhas apagam tiros, saem quatro Dúvidas no professor.",
             "Quatro Dúvidas, uma vez a cada 8 s.",
             {Quando::Serviu, Id::NRainhas, Efeito::Rajada, 4.0f, 1, 8.0f, "solução!"}},
            {Conexao::Superescalar, Id::Pipeline, Id::Semaforo, "superescalar",
             "Quando o semáforo fecha, saem cinco Dúvidas em leque.",
             "Cinco Dúvidas em leque, a cada vez do semáforo.",
             {Quando::Agiu, Id::Semaforo, Efeito::Leque, 5.0f, 1, 8.0f, "IPC = 5"}},
            {Conexao::Finally, Id::TryCatch, Id::Return, "finally",
             "Quando o try/catch salva você, a Dúvida do return é lançada na hora.",
             "Sem retorno no campo, sai uma chamada nova, sem esperar as seis Dúvidas.",
             {Quando::Serviu, Id::TryCatch, Efeito::Retornar, 1.0f, 1, 3.0f, "finally"}},
            {Conexao::NovaTentativa, Id::NaoEncontrado, Id::Rpc, "nova tentativa",
             "O tiro que passa por você no 404 acerta o professor três vezes.",
             "Três acertos, uma vez a cada 404.",
             {Quando::Serviu, Id::NaoEncontrado, Efeito::Acertar, 3.0f, 1, 5.0f, "retry"}},
            {Conexao::Sudo, Id::Agentes, Id::Chmod, "sudo",
             "O chmod 777 também chama os agentes na hora.",
             "Se já estão em campo, ficam mais uma vez. Uma vez a cada 8 s.",
             {Quando::Agiu, Id::Chmod, Efeito::Agir, 1.0f, 1, 8.0f, "sudo agentes"}},
            {Conexao::SobreajusteDoModelo, Id::Alucinacao, Id::Regressao, "sobreajuste",
             "Quando o professor alucina, saem cinco Dúvidas nele.",
             "Cinco Dúvidas, a cada alucinação.",
             {Quando::Agiu, Id::Alucinacao, Efeito::Rajada, 5.0f, 1, 6.0f, "R² = 1,0"}},
            {Conexao::TiroDeMisericordia, Id::EstadoMorto, Id::BalaDePrata, "tiro de misericórdia",
             "Quando o estado morto cala o professor, a bala de prata sai na hora.",
             "Sem gastar a carga dela.",
             {Quando::Agiu, Id::EstadoMorto, Efeito::Agir, 1.0f, 1, 8.0f, "misericórdia"}},
            {Conexao::BalanceamentoDeCarga, Id::Avl, Id::Histograma, "balanceamento de carga",
             "Quando a AVL gira, a coluna com mais tiros é apagada.",
             "A mais cheia do campo, uma vez a cada 5 s.",
             {Quando::Agiu, Id::Avl, Efeito::Agir, 1.0f, 1, 5.0f, "balanceado"}},
            {Conexao::HyperThreading, Id::Overclock, Id::Fork, "hyper-threading",
             "Quando o overclock chega ao máximo, a cópia do fork() aparece na hora.",
             "Se ele já está em campo, fica mais uma vez. Uma vez a cada 8 s.",
             {Quando::Agiu, Id::Overclock, Efeito::Agir, 1.0f, 1, 8.0f, "2 threads"}},
            {Conexao::FronteiraDeDecisao, Id::FechoConvexo, Id::KMedias, "fronteira de decisão",
             "Quando o fecho convexo se fecha, os tiros que sobram perto viram só três.",
             "O k-médias na hora, uma vez a cada 5 s.",
             {Quando::Agiu, Id::FechoConvexo, Efeito::Agir, 1.0f, 1, 5.0f, "fronteira"}},
            {Conexao::PatosEmFila, Id::Lista, Id::DuckTyping, "patos em fila",
             "Cada bando de patos põe uma bolinha nova na lista encadeada.",
             "Sem esperar o malloc() dela. Um a cada 2 s.",
             {Quando::Agiu, Id::DuckTyping, Efeito::Encher, 1.0f, 1, 2.0f, "pato->prox"}},
            {Conexao::DetectorDeDeadlock, Id::Deadlock, Id::Kill9, "detector de deadlock",
             "Cada deadlock recarrega o kill -9 na hora.",
             "Uma vez a cada 3 s.",
             {Quando::Agiu, Id::Deadlock, Efeito::Encher, 1.0f, 1, 3.0f, "vítima escolhida"}},
            {Conexao::CorrelacaoEspuria, Id::Alucinacao, Id::Correlacao, "correlação espúria",
             "Quando a correlação age, o professor alucina na hora.",
             "Sem esperar a vez dela. Uma vez a cada 6 s.",
             {Quando::Agiu, Id::Correlacao, Efeito::Agir, 1.0f, 1, 6.0f, "p < 0,05"}},
            {Conexao::CodigoDeHamming, Id::Ecc, Id::Kleene, "código de Hamming",
             "Cada rajada do fecho de Kleene recarrega um pouco do ECC.",
             "30% da recarga por palavra.",
             {Quando::Agiu, Id::Kleene, Efeito::Encher, 0.3f, 1, 1.0f, "paridade ok"}},
            {Conexao::TesteInstavel, Id::NaoDeterminismo, Id::CasoDeBorda, "teste instável",
             "Cada defeito do caso de borda faz o espelho do não-determinismo vir mais cedo.",
             "Metade da espera, uma vez a cada 2 s.",
             {Quando::Agiu, Id::CasoDeBorda, Efeito::Encher, 0.5f, 1, 2.0f, "flaky"}},
            {Conexao::EventoConcorrente, Id::CondicaoDeCorrida, Id::Observer, "evento concorrente",
             "Quando dois tiros se destroem, os olhos do observer atiram.",
             "Uma vez a cada 1,5 s.",
             {Quando::Agiu, Id::CondicaoDeCorrida, Efeito::Notificar, 1.0f, 1, 1.5f, "onRace()"}},
            {Conexao::PonteiroPendente, Id::Escopo, Id::Ponteiro, "ponteiro pendente",
             "Quando o escopo se abre, você pode derrubar os tiros mais perto.",
             "Os oito mais perto, a até 320 px; os ponteiros vão atrás.",
             {Quando::Agiu, Id::Escopo, Efeito::Abrir, 8.0f, 1, 8.0f, "dangling"}},
            {Conexao::RedeProfunda, Id::Neuronio, Id::Regressao, "rede profunda",
             "O disparo do neurônio acerta o professor mais três vezes.",
             "Três acertos, uma vez a cada 2 s.",
             {Quando::Agiu, Id::Neuronio, Efeito::Acertar, 3.0f, 1, 2.0f, "camada 2"}},
            {Conexao::MaquinaUniversal, Id::Overclock, Id::Turing, "máquina universal",
             "Quando o overclock chega ao máximo, a máquina de Turing solta a fita inteira.",
             "Uma Dúvida por 1 na fita, uma vez a cada 6 s.",
             {Quando::Agiu, Id::Overclock, Efeito::Agir, 1.0f, 1, 6.0f, "máq. universal"}},
            {Conexao::ProxyReverso, Id::Redirecionado, Id::Rpc, "proxy reverso",
             "Cada 301 também acerta o professor três vezes.",
             "Três acertos, a cada 301.",
             {Quando::Agiu, Id::Redirecionado, Efeito::Acertar, 3.0f, 1, 8.0f, "proxy_pass"}},
            {Conexao::MapReduce, Id::Divisao, Id::KMedias, "MapReduce",
             "Cada k-médias também solta seis Dúvidas em leque.",
             "Seis Dúvidas, a cada k-médias.",
             {Quando::Agiu, Id::KMedias, Efeito::Leque, 6.0f, 1, 8.0f, "map().reduce()"}},
            {Conexao::EscalonadorGuloso, Id::Guloso, Id::RoundRobin, "escalonador guloso",
             "Quando o rodízio começa, você pode derrubar os tiros mais perto.",
             "Os oito mais perto, a até 320 px; as gulosas vão atrás.",
             {Quando::Agiu, Id::RoundRobin, Efeito::Abrir, 8.0f, 1, 8.0f, "próximo!"}},
            {Conexao::InjecaoDeSql, Id::Select, Id::Bolha, "injeção de SQL",
             "A bolha acerta o professor mais três vezes.",
             "Três acertos, uma vez a cada 2 s.",
             {Quando::Agiu, Id::Bolha, Efeito::Acertar, 3.0f, 1, 2.0f, "' OR 1=1 --"}},
            {Conexao::PromiseRace, Id::Promise, Id::CondicaoDeCorrida, "Promise.race",
             "Quando dois tiros se destroem, saem duas Dúvidas no professor.",
             "Duas Dúvidas, uma vez a cada 1,5 s.",
             {Quando::Agiu, Id::CondicaoDeCorrida, Efeito::Rajada, 2.0f, 1, 1.5f, "Promise.race"}},
            {Conexao::CopiaDeSeguranca, Id::EntregaContinua, Id::Snapshot, "cópia de segurança",
             "Quando o snapshot salva você, a próxima estrela vem mais cedo.",
             "Vale 20 acertos na conta da estrela.",
             {Quando::Agiu, Id::Snapshot, Efeito::Estrela, 20.0f, 1, 8.0f, "backup ok"}},
            {Conexao::Watchpoint, Id::Breakpoint, Id::Observer, "watchpoint",
             "Cada tiro que o breakpoint para faz os olhos do observer atirarem.",
             "Uma vez a cada 2 s.",
             {Quando::Agiu, Id::Breakpoint, Efeito::Notificar, 1.0f, 1, 2.0f, "watch *p"}},
            {Conexao::Indice, Id::Join, Id::Avl, "índice",
             "Quando a AVL gira, o JOIN junta dois tiros na hora, mesmo com o foco solto.",
             "Sem esperar a vez dele. Uma vez a cada 3 s.",
             {Quando::Agiu, Id::Avl, Efeito::Agir, 1.0f, 1, 3.0f, "CREATE INDEX"}},
            {Conexao::MergeSort, Id::Recursao, Id::Divisao, "merge sort",
             "Cada Dúvida que se divide põe mais uma onda na pilha da recursão.",
             "Uma onda a cada 1,5 s, até as cinco da pilha.",
             {Quando::Agiu, Id::Divisao, Efeito::Encher, 0.2f, 1, 1.5f, "merge()"}},
            {Conexao::Gpu, Id::Simd, Id::Neuronio, "GPU",
             "Cada disparo do neurônio também solta quatro Dúvidas em leque.",
             "Quatro Dúvidas, uma vez a cada 2 s.",
             {Quando::Agiu, Id::Neuronio, Efeito::Leque, 4.0f, 1, 2.0f, "cuda:0"}},
            {Conexao::EntradaVazia, Id::PalavraVazia, Id::CasoDeBorda, "entrada vazia",
             "Quando a palavra vazia salva você, as próximas Dúvidas valem o dobro.",
             "Oito Dúvidas, uma vez a cada 4 s.",
             {Quando::Serviu, Id::PalavraVazia, Efeito::Agir, 1.0f, 1, 4.0f, "if (s == \"\")"}},
            {Conexao::GitBisect, Id::BuscaBinaria, Id::Testes, "git bisect",
             "Quando um teste salva você, somem os tiros da metade longe de você.",
             "O primeiro passo da busca, uma vez a cada 8 s.",
             {Quando::Agiu, Id::Testes, Efeito::Agir, 1.0f, 1, 8.0f, "bisect bad"}},
            {Conexao::IaGenerativa, Id::Gerador, Id::Agentes, "IA generativa",
             "Quando os agentes chegam, o gerador solta a sequência inteira.",
             "1, 1, 2, 3, 5 e 8: vinte Dúvidas. Uma vez a cada 8 s.",
             {Quando::Agiu, Id::Agentes, Efeito::Agir, 1.0f, 1, 8.0f, "generate()"}},
            {Conexao::LoopInfinito, Id::While, Id::Kill9, "loop infinito",
             "Quando o kill -9 apaga um tiro, as quatro Dúvidas do while voltam a girar.",
             "Mesmo com o foco solto. Uma vez a cada 8 s.",
             {Quando::Agiu, Id::Kill9, Efeito::Encher, 1.0f, 1, 8.0f, "while (true)"}},
            {Conexao::TesteAB, Id::Amostragem, Id::EntregaContinua, "teste A/B",
             "Gastar uma estrela transforma em Dúvidas até dez tiros em volta.",
             "Os dez mais perto, sem marcar antes.",
             {Quando::Gastou, Id::EntregaContinua, Efeito::Agir, 1.0f, 1, 1.0f, "B venceu"}},
            {Conexao::VersaoEstavel, Id::CodeFreeze, Id::Snapshot, "versão estável",
             "Quando o snapshot salva você, os tiros em volta congelam e quebram.",
             "Mesmo com o foco solto. Uma vez a cada 8 s.",
             {Quando::Agiu, Id::Snapshot, Efeito::Agir, 1.0f, 1, 8.0f, "v1.0 LTS"}},
            {Conexao::Barreira, Id::Mutex, Id::Lote, "barreira",
             "Quando o cadeado do mutex segura um tiro, o lote se completa na hora.",
             "A rajada inteira, sem esperar os 3 s. Uma vez a cada 3 s.",
             {Quando::Serviu, Id::Mutex, Efeito::Encher, 1.0f, 1, 3.0f, "barrier()"}},
            {Conexao::LongPolling, Id::Polling, Id::Sleep, "long polling",
             "Cada onda do polling deixa mais longa a corrida do sleep().",
             "Mais 1 s por onda, até 5 s de corrida.",
             {Quando::Agiu, Id::Polling, Efeito::Encher, 0.34f, 1, 1.0f, "keep-alive"}},
        };
        return lista;
    }

    const Conexoes::Descricao& Conexoes::Da(const Conexao id) {
        return Lista()[static_cast<size_t>(id)];
    }

    std::vector<Conexao> Conexoes::Ativas(const Caderno& caderno) {
        std::vector<Conexao> ativas;
        for (const Descricao& d : Lista()) {
            if (caderno.Tem(d.a) && caderno.Tem(d.b)) ativas.push_back(d.id);
        }
        return ativas;
    }

    std::vector<Conexao> Conexoes::Fecha(const Caderno& caderno, const Id carta) {
        std::vector<Conexao> fecha;
        if (caderno.Tem(carta)) return fecha;
        for (const Descricao& d : Lista()) {
            if ((d.a == carta && caderno.Tem(d.b)) || (d.b == carta && caderno.Tem(d.a))) fecha.push_back(d.id);
        }
        return fecha;
    }

    std::vector<Conexao> Conexoes::Prepara(const Caderno& caderno, const Id carta, const std::vector<std::string>& aFrente) {
        std::vector<Conexao> prepara;
        if (caderno.Tem(carta)) return prepara;
        for (const Descricao& d : Lista()) {
            if (d.a != carta && d.b != carta) continue;
            const Id par = d.a == carta ? d.b : d.a;
            if (caderno.Tem(par)) continue;
            if (std::find(aFrente.begin(), aFrente.end(), Aprendizados::Da(par).materia) != aFrente.end()) prepara.push_back(d.id);
        }
        return prepara;
    }

    std::vector<Conexao> Conexoes::EntreOsDois(const Caderno& um, const Caderno& outro) {
        std::vector<Conexao> juntos;
        for (const Descricao& d : Lista()) {
            // Uma peca em cada caderno, e nenhum dos dois com as duas.
            const bool umTemSoA = um.Tem(d.a) && !um.Tem(d.b);
            const bool umTemSoB = um.Tem(d.b) && !um.Tem(d.a);
            const bool outroTemSoA = outro.Tem(d.a) && !outro.Tem(d.b);
            const bool outroTemSoB = outro.Tem(d.b) && !outro.Tem(d.a);
            if ((umTemSoA && outroTemSoB) || (umTemSoB && outroTemSoA)) juntos.push_back(d.id);
        }
        return juntos;
    }

    std::vector<Conexao> Conexoes::FechaComOParceiro(const Caderno& caderno, const Caderno& parceiro, const Id carta) {
        std::vector<Conexao> fecha;
        if (caderno.Tem(carta) || parceiro.Tem(carta)) return fecha;
        for (const Descricao& d : Lista()) {
            if (d.a != carta && d.b != carta) continue;
            const Id par = d.a == carta ? d.b : d.a;
            if (parceiro.Tem(par) && !caderno.Tem(par)) fecha.push_back(d.id);
        }
        return fecha;
    }

    bool Conexoes::Peca(const Id id) {
        const std::vector<Descricao>& lista = Lista();
        return std::any_of(lista.begin(), lista.end(), [id](const Descricao& d) { return d.a == id || d.b == id; });
    }

    bool Conexoes::Cota::Gastar(const float t) {
        // As que ja sairam da janela nao contam mais: saem da fila, que fica com no maximo 'maximo'.
        while (!mVezes.empty() && t - mVezes.front() >= mJanela) mVezes.pop_front();
        if (Restam(t) <= 0) return false;
        mVezes.push_back(t);
        return true;
    }

    int Conexoes::Cota::Restam(const float t) const {
        // As vezes que ja sairam da janela nao contam.
        const auto dentro = std::count_if(mVezes.begin(), mVezes.end(), [this, t](const float v) { return t - v < mJanela; });
        return std::max(0, mMaximo - static_cast<int>(dentro));
    }

    int Conexoes::DadosDeTreino::Guardar(const int tem, const int novos) {
        return std::clamp(tem + std::max(0, novos), 0, kTeto);
    }
}
