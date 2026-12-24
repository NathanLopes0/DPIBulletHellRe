//
// As conexoes (Conexoes.h).
//

#include "Conexoes.h"

#include <algorithm>

namespace Aprendizados {

    const std::vector<Conexoes::Descricao>& Conexoes::Lista() {
        static const std::vector<Descricao> lista = {
            {Conexao::Desvio, Id::Redirecionado, Id::Guardrails, "desvio 301",
             "Cada tiro que os guardrails barram volta como Dúvida contra o professor.",
             "Até 3 a cada 5 s: uma por tiro barrado.",
             {Quando::Propria, Id::Guardrails}},
            {Conexao::DadosDeTreino, Id::Rejeita, Id::Retropropagacao, "dados de treino",
             "Cada tiro que o autômato rejeita reforça a próxima retropropagação.",
             "Uma Dúvida a mais por tiro rejeitado, até 3 a mais; gastas na próxima volta.",
             {Quando::Propria, Id::Rejeita}},
            {Conexao::Await, Id::Hlt, Id::Promise, "await",
             "As Dúvidas atiradas com o clock parado esperam, e saem juntas quando ele volta.",
             "Até 6, duas vezes mais rápidas, todas no professor.",
             {Quando::Propria, Id::Hlt}},
            {Conexao::TesteDeTuring, Id::Turing, Id::Neuronio, "teste de Turing",
             "Cada disparo do neurônio adianta a cabeça da máquina de Turing.",
             "Quatro casas lidas na hora; um disparo a cada 2 s.",
             {Quando::Propria, Id::Neuronio}},
            {Conexao::TabelaParticionada, Id::Select, Id::Particao, "tabela particionada",
             "Com o corredor da partição aberto, a consulta lê também as duas bordas dele.",
             "Até 8 derrubáveis por corredor; cada um volta como Dúvida no professor.",
             {Quando::Propria, Id::Particao}},
            {Conexao::VetorOrdenado, Id::OrderBy, Id::Predicao, "vetor ordenado",
             "Depois de um ORDER BY, as próximas cinco Dúvidas miram onde o professor vai estar.",
             "Com tudo em ordem, a predição acerta. Uma vez a cada 2 s.",
             {Quando::Propria, Id::OrderBy}},
            {Conexao::PopGuloso, Id::Pilha, Id::Guloso, "pop guloso",
             "O que a pilha devolve vai primeiro no derrubável mais perto.",
             "Sem nenhum à vista, no professor.",
             {Quando::Propria, Id::Pilha}},
            {Conexao::Thrashing, Id::Malloc, Id::Swap, "thrashing",
             "Quando a memória do professor começa a vazar, o swap descarrega na hora, em leque.",
             "Tudo o que está no disco; uma vez a cada 3 s.",
             {Quando::Propria, Id::Malloc}},
            {Conexao::LimpezaDeDados, Id::Distinct, Id::Outlier, "limpeza de dados",
             "No fim do outlier, os tiros desviados que ficaram juntos são repetidos, e somem.",
             "A menos de 40 px um do outro; até 8.",
             {Quando::Propria, Id::Distinct}},
            {Conexao::PassoAPasso, Id::Divisao, Id::Breakpoint, "passo a passo",
             "O tiro parado no breakpoint pode ser derrubado, e a Dúvida que o derruba se divide.",
             "Só enquanto ele está parado.",
             {Quando::Propria, Id::Divisao}},
            {Conexao::Restauracao, Id::Retropropagacao, Id::Snapshot, "restauração",
             "O acerto que o snapshot desfaz também volta para o professor.",
             "Três Dúvidas, de onde ele pegou; uma vez a cada 8 s.",
             {Quando::Propria, Id::Snapshot}},
            {Conexao::AddEventListener, Id::Bolha, Id::Observer, "addEventListener",
             "A bolha que chega ao professor notifica os olhos do observer, e eles atiram.",
             "Uma bolha a cada 1 s.",
             {Quando::Propria, Id::Bolha}},
            // As que sao so dados: quando o gatilho age, a outra peca responde.
            {Conexao::PressaoDeMemoria, Id::ColetorDeLixo, Id::Malloc, "pressão de memória",
             "Cada vazamento do malloc adianta a próxima passada do coletor de lixo.",
             "35% da espera por vazamento, até três a cada 10 s.",
             {Quando::Agiu, Id::Malloc, Efeito::Encher, 0.35f, 3, 10.0f, "heap cheio"}},
            {Conexao::ProcessoZumbi, Id::Fork, Id::Kill9, "processo zumbi",
             "O tiro que recebe o kill -9 volta como processo filho: o fork() acontece na hora.",
             "Sem esperar a vez dele. Uma vez a cada 8 s.",
             {Quando::Agiu, Id::Kill9, Efeito::Agir, 1.0f, 1, 8.0f, "zumbi"}},
            {Conexao::BuildQuebrado, Id::ErroDeCompilacao, Id::Testes, "build quebrado",
             "O teste que quebra no seu lugar quebra também o build: o professor trava.",
             "A trava do erro de compilação, uma vez a cada 8 s.",
             {Quando::Agiu, Id::Testes, Efeito::Agir, 1.0f, 1, 8.0f, "build quebrado"}},
            {Conexao::DeployDesfeito, Id::Rollback, Id::EntregaContinua, "deploy desfeito",
             "Cada ROLLBACK que devolve a sua nota adianta a próxima estrela.",
             "Vale 20 acertos na conta da estrela.",
             {Quando::Serviu, Id::Rollback, Efeito::Estrela, 20.0f, 1, 10.0f, "redeploy"}},
            {Conexao::Webhook, Id::Trigger, Id::Kanban, "webhook",
             "Gastar o Ponto Extra conclui um cartão do Kanban, que cancela os tiros mais velhos.",
             "Até seis tiros, mesmo com poucos em campo.",
             {Quando::Gastou, Id::Trigger, Efeito::Agir, 1.0f, 1, 1.0f, "webhook"}},
            {Conexao::BibliotecaPadrao, Id::VetorDinamico, Id::Malloc, "stdlib.h",
             "Cada malloc que vaza também aumenta o vetor: a próxima estrela vem mais cedo.",
             "Vale 5 acertos na conta da estrela.",
             {Quando::Agiu, Id::Malloc, Efeito::Estrela, 5.0f, 1, 1.0f, "#include"}},
            {Conexao::EntradaESaida, Id::Dma, Id::RoundRobin, "E/S assíncrona",
             "Gastar o Ponto Extra bloqueia os tiros do professor: o rodízio começa na hora.",
             "Sem esperar a vez dele.",
             {Quando::Gastou, Id::Dma, Efeito::Agir, 1.0f, 1, 1.0f, "await E/S"}},
            {Conexao::ForkBomb, Id::Bombeamento, Id::Fork, "fork bomb",
             "Gastar o Ponto Extra duplica processos sem parar: um leque de Dúvidas sai de você.",
             "Um, dois, quatro: sete Dúvidas.",
             {Quando::Gastou, Id::Bombeamento, Efeito::Leque, 7.0f, 1, 1.0f, ":(){ :|:& };:"}},
            {Conexao::FilaDePrioridade, Id::Heap, Id::Mochila, "fila de prioridade",
             "Gastar o Ponto Extra recarrega a heap inteira.",
             "Ela já pode extrair os tiros mais perto de você.",
             {Quando::Gastou, Id::Mochila, Efeito::Encher, 1.0f, 1, 1.0f, "heapify()"}},
            {Conexao::GravacaoEmDisco, Id::LocalStorage, Id::Swap, "gravação em disco",
             "Gastar o Ponto Extra grava tudo: o que está no swap volta na hora, como Dúvida.",
             "Tudo o que está no disco.",
             {Quando::Gastou, Id::LocalStorage, Efeito::Agir, 1.0f, 1, 1.0f, "fsync()"}},
            {Conexao::OperadorSeta, Id::Sobrecarga, Id::Ponteiro, "operator->",
             "Gastar o Ponto Extra segue o ponteiro: uma rajada de Dúvidas vai direto no professor.",
             "Seis Dúvidas, uma atrás da outra.",
             {Quando::Gastou, Id::Sobrecarga, Efeito::Rajada, 6.0f, 1, 1.0f, "operator->"}},
            {Conexao::Concatenacao, Id::Kleene, Id::Acumulador, "concatenação",
             "Cada palavra que o fecho de Kleene solta soma na conta da próxima estrela.",
             "Vale 8 acertos, uma vez a cada 2 s.",
             {Quando::Agiu, Id::Kleene, Efeito::Estrela, 8.0f, 1, 2.0f, "soma += s"}},
            {Conexao::Contrapressao, Id::Limit, Id::Produtor, "contrapressão",
             "Gastar o Ponto Extra segura o produtor: o LIMIT começa na hora.",
             "Sem esperar a vez dele.",
             {Quando::Gastou, Id::Produtor, Efeito::Agir, 1.0f, 1, 1.0f, "LIMIT 16"}},
            {Conexao::Recompensa, Id::Reforco, Id::CasoDeBorda, "recompensa",
             "Cada defeito que o caso de borda acha é uma recompensa: a próxima estrela vem mais cedo.",
             "Vale 8 acertos, uma vez a cada 2 s.",
             {Quando::Agiu, Id::CasoDeBorda, Efeito::Estrela, 8.0f, 1, 2.0f, "r = +8"}},
            {Conexao::DozeColunas, Id::Css, Id::Bootstrap, "doze colunas",
             "Gastar o Ponto Extra monta a grade: uma Dúvida sobe em cada coluna do campo.",
             "Doze colunas, de lado a lado, como no Bootstrap.",
             {Quando::Gastou, Id::Bootstrap, Efeito::Grade, 12.0f, 1, 1.0f, "col-1 × 12"}},
            {Conexao::AlocacaoPreguicosa, Id::Preguicosa, Id::Overcommit, "alocação preguiçosa",
             "Gastar o Ponto Extra cobra a memória prometida: as Dúvidas paradas são avaliadas já.",
             "Todas de uma vez, três Dúvidas cada.",
             {Quando::Gastou, Id::Overcommit, Efeito::Agir, 1.0f, 1, 1.0f, "page fault"}},
            {Conexao::Backtracking, Id::ArvoreDeBusca, Id::NRainhas, "backtracking",
             "Quando as rainhas apagam tiros, a busca volta com a solução: Dúvidas no professor.",
             "Quatro Dúvidas, uma vez a cada 8 s.",
             {Quando::Serviu, Id::NRainhas, Efeito::Rajada, 4.0f, 1, 8.0f, "solução!"}},
            {Conexao::Superescalar, Id::Pipeline, Id::Semaforo, "superescalar",
             "Quando a porta do semáforo fecha, os cinco estágios do pipeline saem de uma vez.",
             "Cinco Dúvidas em leque, a cada vez do semáforo.",
             {Quando::Agiu, Id::Semaforo, Efeito::Leque, 5.0f, 1, 8.0f, "IPC = 5"}},
            {Conexao::Finally, Id::TryCatch, Id::Return, "finally",
             "O acerto que o try/catch captura traz o retorno de volta na hora, e ele chama de novo.",
             "Sem retorno no campo, sai uma chamada nova, sem esperar as seis Dúvidas.",
             {Quando::Serviu, Id::TryCatch, Efeito::Retornar, 1.0f, 1, 3.0f, "finally"}},
            {Conexao::NovaTentativa, Id::NaoEncontrado, Id::Rpc, "nova tentativa",
             "O tiro que passa por você no 404 vira uma chamada remota, que chega ao professor.",
             "Três acertos, uma vez a cada 404.",
             {Quando::Serviu, Id::NaoEncontrado, Efeito::Acertar, 3.0f, 1, 5.0f, "retry"}},
            {Conexao::Sudo, Id::Agentes, Id::Chmod, "sudo",
             "O chmod 777 também dá permissão aos agentes: eles entram na hora.",
             "Se já estão em campo, ficam mais uma vez. Uma vez a cada 8 s.",
             {Quando::Agiu, Id::Chmod, Efeito::Agir, 1.0f, 1, 8.0f, "sudo agentes"}},
            {Conexao::SobreajusteDoModelo, Id::Alucinacao, Id::Regressao, "sobreajuste",
             "Quando o professor alucina, o modelo decora onde ele está: uma rajada vai nele.",
             "Cinco Dúvidas, a cada alucinação.",
             {Quando::Agiu, Id::Alucinacao, Efeito::Rajada, 5.0f, 1, 6.0f, "R² = 1,0"}},
            {Conexao::TiroDeMisericordia, Id::EstadoMorto, Id::BalaDePrata, "tiro de misericórdia",
             "Quando o professor cai no estado morto, a bala de prata sai na hora.",
             "Sem gastar a carga dela.",
             {Quando::Agiu, Id::EstadoMorto, Efeito::Agir, 1.0f, 1, 8.0f, "misericórdia"}},
            {Conexao::BalanceamentoDeCarga, Id::Avl, Id::Histograma, "balanceamento de carga",
             "Quando a AVL gira, a coluna com mais tiros é cortada.",
             "A mais cheia do campo, uma vez a cada 5 s.",
             {Quando::Agiu, Id::Avl, Efeito::Agir, 1.0f, 1, 5.0f, "balanceado"}},
            {Conexao::HyperThreading, Id::Overclock, Id::Fork, "hyper-threading",
             "Em 8 GHz, um núcleo vira dois: o processo filho nasce na hora.",
             "Se ele já está em campo, fica mais uma vez. Uma vez a cada 8 s.",
             {Quando::Agiu, Id::Overclock, Efeito::Agir, 1.0f, 1, 8.0f, "2 threads"}},
            {Conexao::FronteiraDeDecisao, Id::FechoConvexo, Id::KMedias, "fronteira de decisão",
             "Quando o fecho convexo se fecha, os tiros que sobraram perto viram três grupos.",
             "O k-médias na hora, uma vez a cada 5 s.",
             {Quando::Agiu, Id::FechoConvexo, Efeito::Agir, 1.0f, 1, 5.0f, "fronteira"}},
            {Conexao::PatosEmFila, Id::Lista, Id::DuckTyping, "patos em fila",
             "Os patos entram na fila: cada revoada dá um nó novo à lista encadeada.",
             "Sem esperar o malloc() dela. Um a cada 2 s.",
             {Quando::Agiu, Id::DuckTyping, Efeito::Encher, 1.0f, 1, 2.0f, "pato->prox"}},
            {Conexao::DetectorDeDeadlock, Id::Deadlock, Id::Kill9, "detector de deadlock",
             "Cada deadlock acha o próximo culpado: o kill -9 fica armado na hora.",
             "Uma vez a cada 3 s.",
             {Quando::Agiu, Id::Deadlock, Efeito::Encher, 1.0f, 1, 3.0f, "vítima escolhida"}},
            {Conexao::CorrelacaoEspuria, Id::Alucinacao, Id::Correlacao, "correlação espúria",
             "Correlação não é causa, mas convence: o professor alucina na hora.",
             "Sem esperar a vez dela. Uma vez a cada 6 s.",
             {Quando::Agiu, Id::Correlacao, Efeito::Agir, 1.0f, 1, 6.0f, "p < 0,05"}},
            {Conexao::CodigoDeHamming, Id::Ecc, Id::Kleene, "código de Hamming",
             "Cada palavra do fecho de Kleene leva bits de paridade, que recarregam o ECC.",
             "30% da recarga por palavra.",
             {Quando::Agiu, Id::Kleene, Efeito::Encher, 0.3f, 1, 1.0f, "paridade ok"}},
            {Conexao::TesteInstavel, Id::NaoDeterminismo, Id::CasoDeBorda, "teste instável",
             "Cada defeito do caso de borda ora passa, ora falha: adianta o não-determinismo.",
             "Metade da espera, uma vez a cada 2 s.",
             {Quando::Agiu, Id::CasoDeBorda, Efeito::Encher, 0.5f, 1, 2.0f, "flaky"}},
            {Conexao::EventoConcorrente, Id::CondicaoDeCorrida, Id::Observer, "evento concorrente",
             "Dois tiros que se destroem são um evento: os olhos do observer atiram.",
             "Uma vez a cada 1,5 s.",
             {Quando::Agiu, Id::CondicaoDeCorrida, Efeito::Notificar, 1.0f, 1, 1.5f, "onRace()"}},
            {Conexao::PonteiroPendente, Id::Escopo, Id::Ponteiro, "ponteiro pendente",
             "Quando o escopo se abre, tiros do professor ficam pendentes: você pode derrubá-los.",
             "Os oito mais perto, a até 320 px; os ponteiros vão atrás.",
             {Quando::Agiu, Id::Escopo, Efeito::Abrir, 8.0f, 1, 8.0f, "dangling"}},
            {Conexao::RedeProfunda, Id::Neuronio, Id::Regressao, "rede profunda",
             "O disparo do neurônio passa para mais uma camada, e acerta o professor de novo.",
             "Três acertos, uma vez a cada 2 s.",
             {Quando::Agiu, Id::Neuronio, Efeito::Acertar, 3.0f, 1, 2.0f, "camada 2"}},
            {Conexao::MaquinaUniversal, Id::Overclock, Id::Turing, "máquina universal",
             "Em 8 GHz, a máquina de Turing lê a fita inteira de uma vez.",
             "Uma Dúvida por 1 na fita, uma vez a cada 6 s.",
             {Quando::Agiu, Id::Overclock, Efeito::Agir, 1.0f, 1, 6.0f, "máq. universal"}},
            {Conexao::ProxyReverso, Id::Redirecionado, Id::Rpc, "proxy reverso",
             "Cada 301 também é repassado, e chega direto ao professor.",
             "Três acertos, a cada 301.",
             {Quando::Agiu, Id::Redirecionado, Efeito::Acertar, 3.0f, 1, 8.0f, "proxy_pass"}},
            {Conexao::MapReduce, Id::Divisao, Id::KMedias, "MapReduce",
             "O k-médias agrupa, e a divisão espalha: um leque de Dúvidas sai de você.",
             "Seis Dúvidas, a cada k-médias.",
             {Quando::Agiu, Id::KMedias, Efeito::Leque, 6.0f, 1, 8.0f, "map().reduce()"}},
            {Conexao::EscalonadorGuloso, Id::Guloso, Id::RoundRobin, "escalonador guloso",
             "No começo do rodízio, os tiros que esperam podem ser derrubados.",
             "Os oito mais perto, a até 320 px; as gulosas vão atrás.",
             {Quando::Agiu, Id::RoundRobin, Efeito::Abrir, 8.0f, 1, 8.0f, "próximo!"}},
            {Conexao::InjecaoDeSql, Id::Select, Id::Bolha, "injeção de SQL",
             "O evento que borbulha leva um DROP TABLE junto, e acerta o professor de novo.",
             "Três acertos, uma vez a cada 2 s.",
             {Quando::Agiu, Id::Bolha, Efeito::Acertar, 3.0f, 1, 2.0f, "' OR 1=1 --"}},
            {Conexao::PromiseRace, Id::Promise, Id::CondicaoDeCorrida, "Promise.race",
             "Dois tiros que se destroem são uma corrida: a promessa que ganha vai no professor.",
             "Duas Dúvidas, uma vez a cada 1,5 s.",
             {Quando::Agiu, Id::CondicaoDeCorrida, Efeito::Rajada, 2.0f, 1, 1.5f, "Promise.race"}},
            {Conexao::CopiaDeSeguranca, Id::EntregaContinua, Id::Snapshot, "cópia de segurança",
             "Cada vez que a VM volta ao snapshot, a próxima estrela vem mais cedo.",
             "Vale 20 acertos na conta da estrela.",
             {Quando::Agiu, Id::Snapshot, Efeito::Estrela, 20.0f, 1, 8.0f, "backup ok"}},
            {Conexao::Watchpoint, Id::Breakpoint, Id::Observer, "watchpoint",
             "Cada tiro que o breakpoint para é um aviso: os olhos do observer atiram.",
             "Uma vez a cada 2 s.",
             {Quando::Agiu, Id::Breakpoint, Efeito::Notificar, 1.0f, 1, 2.0f, "watch *p"}},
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
