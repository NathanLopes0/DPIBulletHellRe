//
// O catalogo dos aprendizados (Catalogo.h).
//

#include "Catalogo.h"

#include "Combos.h"

namespace Aprendizados {

    const std::vector<Descricao>& Catalogo() {
        static const std::vector<Descricao> catalogo = {
            {Id::Select, "select", "INF220", "SELECT", "SELECT", Tipo::Tiro,
             "A cada oito Dúvidas, a próxima é uma consulta: a sua coluna inteira, de uma vez.",
             "Sem tempo de voo: acerta o professor se ele estiver na sua coluna, e derruba os derrubáveis "
             "do caminho."},
            {Id::Indice, "indice", "INF220", "índice", "índice", Tipo::Movimento,
             "CREATE INDEX: de tempos em tempos, você anda bem mais rápido.",
             "A cada 10 s, por 3 s, 1,5 vez mais rápido."},
            {Id::Rollback, "rollback", "INF220", "ROLLBACK", "ROLLBACK", Tipo::Defesa,
             "BEGIN: uma transação se abre em volta de você; se a nota cair, ela volta.",
             "A cada 20 s, por 5 s. No fim, se a nota caiu, ROLLBACK: ela volta ao que era no BEGIN; se "
             "não, COMMIT."},
            {Id::Distinct, "distinct", "INF220", "DISTINCT", "DISTINCT", Tipo::Campo,
             "SELECT DISTINCT no campo: de cada par de tiros colados, um some.",
             "A cada 8 s. Os tiros do professor a menos de 28 px de outro somem; fica um de cada grupo."},
            {Id::Limit, "limit", "INF220", "LIMIT", "LIMIT", Tipo::Campo,
             "LIMIT 16: por um tempo, o professor não passa de 16 tiros no campo.",
             "A cada 12 s, por 3 s. O tiro que nasceria a mais some ao nascer."},
            {Id::ArvoreDeBusca, "arvore", "INF213", "árvore de busca", "árvore", Tipo::Tiro,
             "Uma Dúvida em cada duas busca o professor como a chave desce na árvore.",
             "Em cada comparação, < ou >, ela vira para o lado dele, cada vez menos."},
            {Id::FilaCircular, "fila", "INF213", "fila circular", "fila", Tipo::Movimento,
             "As bordas do campo se ligam: saindo por um lado, você entra pelo outro.",
             "A cada 12 s, por 4 s. Só pelos lados, como o índice que volta ao começo: (i + 1) % n."},
            {Id::Lista, "lista", "INF213", "lista encadeada", "lista", Tipo::Defesa,
             "Quatro nós em arco em cima de você barram tiros, como um guarda-chuva.",
             "O tiro que encosta num nó some, e o nó também: free(). Um nó novo a cada 4 s: malloc()."},
            {Id::Heap, "heap", "INF213", "heap", "heap", Tipo::Defesa,
             "Os tiros mais perto de você viram uma heap, e o mais perto sai primeiro.",
             "A cada 9 s, quando há tiros a menos de 160 px: extractMin() três vezes, um a cada 0,25 s."},
            {Id::Pilha, "pilha", "INF213", "pilha", "pilha", Tipo::Campo,
             "A capivara anda embaixo de você e empilha os tiros que encostam nela.",
             "push() até oito. A cada 10 s, ou cheia, pop(): ela devolve todos no professor, o último "
             "primeiro."},
            {Id::Pipeline, "pipeline", "INF250", "pipeline", "pipeline", Tipo::Tiro,
             "Atirando sem parar, os cinco estágios enchem, e as Dúvidas saem mais rápido.",
             "IF, ID, EX, MEM e WB, um por Dúvida. Cheio, 1,5 vez mais Dúvidas. Levar tiro é um hazard: "
             "flush."},
            {Id::Predicao, "predicao", "INF250", "predição de desvio", "predição", Tipo::Tiro,
             "Uma Dúvida em cada quatro mira onde o professor vai estar.",
             "Ela vê para onde ele anda e sai no rumo do encontro, e não de onde ele está."},
            {Id::Overclock, "overclock", "INF250", "overclock", "overclock", Tipo::Movimento,
             "O clock sobe sozinho, e mais depressa perto do professor; em 8 GHz, a sua corrida arranca.",
             "De 1 a 8 GHz em 8 s, ou em 4 s perto dele. O arranque dura 1,5 s, com mais Dúvidas. Levar tiro "
             "corta o clock."},
            {Id::Ecc, "ecc", "INF250", "ECC", "ECC", Tipo::Defesa,
             "O código de correção de erro desfaz um acerto.",
             "A cada 15 s ele arma, e o próximo acerto não tira nota: é um bit corrigido."},
            {Id::Hlt, "hlt", "INF250", "HLT", "HLT", Tipo::Campo,
             "HLT: o clock para, e o professor e os tiros dele congelam.",
             "A cada 18 s, por 1,5 s. Tudo dele para onde está; você continua."},
            {Id::Turing, "turing", "INF331", "máquina de Turing", "Turing", Tipo::Tiro,
             "Uma fita em cima de você: cada 1 que a cabeça lê solta uma Dúvida.",
             "A cabeça anda uma casa a cada 0,2 s, de ponta a ponta. A cada volta, mais um 1; cheia, a fita "
             "é apagada."},
            {Id::Kleene, "kleene", "INF331", "fecho de Kleene", "Kleene", Tipo::Movimento,
             "Andando para o mesmo lado, a palavra cresce: a, aa, aaa... e você arranca.",
             "Uma letra a cada 0,4 s. Com quatro, 1,4 vez mais rápido até virar ou parar."},
            {Id::NaoDeterminismo, "naodeterminismo", "INF331", "não-determinismo", "não-det.", Tipo::Defesa,
             "O ramo: por um tempo você está em dois estados, você e o espelho, que atira junto.",
             "A cada 12 s, por 2 s. Levar tiro rejeita o seu ramo: o acerto não conta, e você segue no "
             "espelho."},
            {Id::Rejeita, "rejeita", "INF331", "o autômato rejeita", "rejeita", Tipo::Campo,
             "O autômato lê os tiros perto de você e rejeita cada um: eles voltam como Dúvida.",
             "A cada 10 s, até oito tiros a menos de 160 px."},
            {Id::EstadoMorto, "estadomorto", "INF331", "estado morto", "morto", Tipo::Campo,
             "Cada virada sua é uma letra; com três seguidas, o professor cai no estado morto.",
             "Três viradas em 2 s, e por 1,5 s nenhum tiro dele nasce. O autômato lê outra palavra 12 s "
             "depois."},
            {Id::Divisao, "divisao", "INF332", "divisão e conquista", "divisão", Tipo::Tiro,
             "Uma Dúvida em cada quatro se divide no voo: vira duas, que viram quatro.",
             "A que derruba um tiro também se divide, ali, em duas."},
            {Id::Guloso, "guloso", "INF332", "algoritmo guloso", "guloso", Tipo::Tiro,
             "Uma Dúvida em cada três é gulosa: vai sempre no derrubável mais perto dela.",
             "O melhor agora, até 260 px, trocado a cada instante; sem nenhum à vista, vai no professor."},
            {Id::Amortizada, "amortizada", "INF332", "análise amortizada", "amortizada", Tipo::Movimento,
             "Parado, você junta crédito; andando, gasta e corre.",
             "Uma moeda a cada 0,5 s parado, até quatro. Cada uma paga 0,5 s de corrida 1,5 vez mais "
             "rápida."},
            {Id::NRainhas, "nrainhas", "INF332", "n-rainhas", "rainhas", Tipo::Defesa,
             "Quatro rainhas num tabuleiro em volta de você apagam os tiros nas linhas delas.",
             "A cada 10 s. A linha, a coluna e as diagonais de cada uma, dentro do tabuleiro de 4 × 4."},
            {Id::Particao, "particao", "INF332", "partição", "partição", Tipo::Campo,
             "Você vira o pivô do quicksort: os tiros acima de você deslizam para os lados.",
             "A cada 12 s, por 1,5 s: um corredor de 240 px se abre para cima."},
            {Id::Css, "css", "INF321", "CSS responsivo", "CSS", Tipo::Tiro,
             "O estilo da Dúvida muda com o seu jeito de jogar, como uma página responsiva.",
             "Uma em cada quatro: parado, quatro em grade; andando, uma volta em você; no foco, larga."},
            {Id::Promise, "promise", "INF321", "Promise", "Promise", Tipo::Tiro,
             "Uma Dúvida em cada quatro é uma promessa: para no ar, pendente, e depois resolve.",
             "Pendente por 0,6 s, ela já derruba o que encostar; resolvida, sai duas vezes mais rápida "
             "no professor."},
            {Id::Transition, "transition", "INF321", "transition", "transition", Tipo::Movimento,
             "Virar não freia: cada meia-volta vira um impulso.",
             "Por 0,3 s, 1,6 vez mais rápido; no máximo um a cada 1 s."},
            {Id::NaoEncontrado, "404", "INF321", "404", "404", Tipo::Defesa,
             "Por um tempo você é 404 Not Found: os tiros passam sem achar ninguém.",
             "A cada 15 s, por 1,5 s."},
            {Id::Redirecionado, "301", "INF321", "301", "301", Tipo::Campo,
             "Os tiros perto de você recebem um 301 Moved Permanently.",
             "A cada 10 s, os tiros a menos de 180 px dão meia-volta e sobem."},
            {Id::Preguicosa, "preguicosa", "INF340", "avaliação preguiçosa", "preguiçosa", Tipo::Tiro,
             "Uma Dúvida em cada quatro não é avaliada: fica parada onde saiu, como um thunk.",
             "Quando o professor passa em cima, ela é forçada e solta três Dúvidas para o alto. Cabem "
             "quatro no campo; a quinta força a mais velha."},
            {Id::Despacho, "despacho", "INF340", "despacho dinâmico", "despacho", Tipo::Movimento,
             "Com um tiro chegando perto, você vira um AlunoComPressa, e o andar() dele é mais rápido.",
             "Um tiro a menos de 90 px: por 1,5 s, 1,35 vez mais rápido. Depois, 3 s de Aluno até poder "
             "de novo."},
            {Id::TryCatch, "trycatch", "INF340", "try/catch", "try/catch", Tipo::Defesa,
             "Um bloco try se abre em volta de você: o acerto que vier nele é capturado.",
             "A cada 15 s, por 3 s. O acerto capturado não tira nota, e o finally responde com cinco "
             "Dúvidas em leque."},
            {Id::ColetorDeLixo, "coletor", "INF340", "coletor de lixo", "coletor", Tipo::Campo,
             "O coletor de lixo passa: marca os tiros mais velhos do professor e os varre do campo.",
             "A cada 10 s. O terço mais velho é marcado, e a varredura os leva, da esquerda para a "
             "direita."},
            {Id::Escopo, "escopo", "INF340", "escopo", "escopo", Tipo::Campo,
             "Um bloco { } se abre em volta do professor: o tiro que nasce nele morre ao sair.",
             "A cada 12 s, por 3 s, um bloco de 240 por 170 px. No }, morrem também os que ainda estão "
             "dentro."},
            {Id::Return, "return", "INF110", "return", "return", Tipo::Tiro,
             "A cada seis Dúvidas sai uma chamada, f(x), que acerta o professor e volta como retorno.",
             "O retorno cai no meio do campo, derrubando o que encontra, e espera 5 s: pegá-lo chama de "
             "novo, mais rápido."},
            {Id::Ponteiro, "ponteiro", "INF110", "ponteiro", "ponteiro", Tipo::Tiro,
             "Uma Dúvida em cada cinco é um ponteiro: sabe onde o professor está, e vai atrás dele.",
             "Vira até 240° por segundo, sem perder a rapidez. Sem professor, segue reta."},
            {Id::Goto, "goto", "INF110", "goto", "goto", Tipo::Movimento,
             "Armado, o goto salta você para o rótulo à frente, no rumo em que anda.",
             "A cada 8 s. Até 110 px, para o lugar mais longe sem tiro perto; parado, ele espera."},
            {Id::Breakpoint, "breakpoint", "INF110", "breakpoint", "breakpoint", Tipo::Defesa,
             "O primeiro tiro que chega perto de você para ali, como num depurador.",
             "Um tiro a menos de 60 px para por 1,5 s; um a cada 2 s."},
            {Id::ErroDeCompilacao, "erro", "INF110", "erro de compilação", "erro", Tipo::Campo,
             "O professor esquece um ponto e vírgula e trava: não anda nem atira.",
             "A cada 14 s, por 1,5 s. Os tiros que já saíram seguem."},
            {Id::Fork, "fork", "INF310", "fork()", "fork()", Tipo::Tiro,
             "fork(): um processo filho repete o seu caminho, meio segundo atrás, atirando junto.",
             "A cada 10 s, por 6 s. Ele não leva tiro: é só processo."},
            {Id::Rpc, "rpc", "INF310", "RPC", "RPC", Tipo::Tiro,
             "Uma Dúvida em cada seis é remota: some de você e aparece perto do professor.",
             "Aparece a 120 px dele, entre ele e você, já voando para ele."},
            {Id::Balanceamento, "balanceamento", "INF310", "balanceamento de carga", "carga", Tipo::Movimento,
             "Com o seu lado do campo carregado de tiros, o balanceador migra você para o outro.",
             "A cada 10 s. Migra com 4 tiros ou mais e o dobro dos do outro lado, para o espelho, se livre."},
            {Id::CondicaoDeCorrida, "corrida", "INF310", "condição de corrida", "corrida", Tipo::Defesa,
             "Os tiros perto de você correm, em pares, para o mesmo lugar, e se destroem.",
             "A cada 6 s, os 4 mais perto, a até 120 px."},
            {Id::Semaforo, "semaforo", "INF310", "semáforo", "semáforo", Tipo::Campo,
             "P(s): uma porta fecha acima de você. Os tiros fazem fila e passam um de cada vez.",
             "A cada 15 s, por 4 s. No V(s), quem ainda esperava morre de inanição."},
            {Id::Agentes, "agentes", "INF420", "agentes", "agentes", Tipo::Tiro,
             "Dois agentes voam com você e atiram sozinhos.",
             "A cada 12 s, por 6 s. Cada um mira no professor e lança uma Dúvida a cada 0,4 s."},
            {Id::Retropropagacao, "retropropagacao", "INF420", "retropropagação", "backprop", Tipo::Tiro,
             "Cada acerto que você sofre volta para o professor.",
             "Três Dúvidas saem de você, uma a cada 0,1 s, no professor mais perto. No máximo uma vez a "
             "cada 1,5 s."},
            {Id::Gradiente, "gradiente", "INF420", "gradiente descendente", "gradiente", Tipo::Movimento,
             "Os tiros perto de você viram um relevo, e você escorrega morro abaixo.",
             "A cada 10 s, por 3,5 s. Você desliza sozinho para onde há menos tiros; quanto mais perto "
             "eles estão, mais rápido."},
            {Id::Guardrails, "guardrails", "INF420", "guardrails", "guardrails", Tipo::Defesa,
             "Os guardrails sobem em volta de você e barram tiros.",
             "A cada 15 s, por 5 s. Barram até três tiros; barrados os três, caem antes da hora."},
            {Id::Alucinacao, "alucinacao", "INF420", "alucinação", "alucinação", Tipo::Campo,
             "O professor alucina: um em cada três tiros dele é falso.",
             "A cada 12 s, por 2,5 s. O tiro falso passa por você sem acertar."},
            {Id::Regressao, "regressao", "INF425", "regressão", "regressão", Tipo::Tiro,
             "Uma Dúvida em cada três mira onde o professor vai estar, pela reta dos lugares dele.",
             "A reta dos mínimos quadrados do último segundo; a mira é uma só, quando ela sai."},
            {Id::Pca, "pca", "INF425", "PCA", "PCA", Tipo::Movimento,
             "No eixo em que você mais anda, você anda mais rápido.",
             "A cada 10 s, por 3 s, 1,6 vez mais rápido na componente principal; no outro eixo, como sempre."},
            {Id::Outlier, "outlier", "INF425", "outlier", "outlier", Tipo::Defesa,
             "Você fica fora da curva, e os tiros perto de você desviam.",
             "A cada 15 s, por 2,5 s. A até 90 px, eles viram para longe de você."},
            {Id::KMedias, "kmedias", "INF425", "k-médias", "k-médias", Tipo::Campo,
             "Os tiros perto de você viram três grupos, e cada grupo vira um tiro só.",
             "A cada 12 s, os tiros a até 220 px. O que fica vai para o centróide, se longe de você."},
            {Id::Histograma, "histograma", "INF425", "histograma", "histograma", Tipo::Campo,
             "A coluna do campo com mais tiros fica marcada: fique nela, e ela é cortada.",
             "São oito colunas. Com 0,8 s dentro da marcada, os tiros dela somem; outra é marcada 8 s "
             "depois."},
            {Id::Observer, "observer", "INF221", "observer", "observer", Tipo::Tiro,
             "A cada 15 acertos, um olho se inscreve no professor; quando ele muda de direção, cada olho atira.",
             "Até três olhos, onde você estava. Virar mais de 60 graus é mudar; no máximo um notify() a cada 0,4 s."},
            {Id::BalaDePrata, "prata", "INF221", "bala de prata", "prata", Tipo::Tiro,
             "De tempos em tempos, sai a bala de prata: um tiro grande que vale por quatro.",
             "A cada 10 s, mirada no professor: quatro Dúvidas juntas, que acertam como quatro."},
            {Id::Sprint, "sprint", "INF221", "sprint", "sprint", Tipo::Movimento,
             "Na sprint, você anda e atira mais rápido.",
             "A cada 12 s, por 3 s, 1,3 vez mais rápido, e cada Dúvida do gatilho sai com outra ao lado."},
            {Id::Testes, "testes", "INF221", "testes", "testes", Tipo::Defesa,
             "Sem levar tiro, os testes passam; o acerto que viria quebra um teste.",
             "Um a cada 8 s sem levar tiro, até três. O teste quebrado não tira nota."},
            {Id::Kanban, "kanban", "INF221", "Kanban", "Kanban", Tipo::Campo,
             "Acertar e derrubar concluem cartões; cada cartão cancela os tiros mais velhos dele.",
             "Um cartão a cada dez acertos ou por projétil derrubado. Com mais de 40 tiros em campo, cada "
             "um cancela até seis."},
            {Id::Swap, "swap", "INF451", "swap", "swap", Tipo::Tiro,
             "O tiro que raspa você e vai embora sai para o swap, e volta do disco como Dúvida.",
             "Enquanto está perto, ele ainda acerta. Volta 2 s depois, do pé do campo, no professor. Cabem "
             "oito."},
            {Id::TrocaDeContexto, "contexto", "INF451", "troca de contexto", "contexto", Tipo::Movimento,
             "Com um tiro chegando, o escalonador tira você da CPU e põe ao lado.",
             "Armada a cada 9 s. Um tiro a 50 px: 0,3 s sem levar tiro, e 90 px para o lado mais vazio, se livre."},
            {Id::Snapshot, "snapshot", "INF451", "snapshot", "snapshot", Tipo::Defesa,
             "A cada 5 s sem levar tiro, a VM guarda onde você está.",
             "O acerto é desfeito: você volta ao snapshot sem perder nota, e o reboot apaga os tiros em "
             "volta. Outro em 8 s."},
            {Id::Kill9, "kill9", "INF451", "kill -9", "kill -9", Tipo::Defesa,
             "De tempos em tempos, o tiro mais perto de você recebe SIGKILL e some.",
             "Armado a cada 5 s; o mais perto, a até 160 px."},
            {Id::RoundRobin, "roundrobin", "INF451", "Round Robin", "rodízio", Tipo::Campo,
             "Os tiros do professor entram no rodízio: só um quarto anda de cada vez.",
             "A cada 15 s, por 4 s. Cada grupo anda por 0,35 s; os outros esperam parados."},
            // Os combos (S12): sem materia e sem carta - vem junto com a terceira da classe.
            {Id::Compilacao, "compilacao", "", "compilação", "compilação", Tipo::Tiro,
             "Três de tiro: a cada 10 s eles agem juntos, e sai a Dúvida compilada.",
             "Grande e lenta, ela mira onde o professor vai estar e vale uma Dúvida por poder de tiro do "
             "caderno; no caminho, o -O2 apaga os tiros soltos que ela toca."},
            {Id::Cache, "cache", "", "cache", "cache", Tipo::Movimento,
             "Três de movimento: o ritmo deles fica 30% mais rápido, e você guarda por onde passou.",
             "Um lugar a cada 0,5 s, até oito. Armado (aos 6 s, e 10 s depois de cada hit), o acerto vira "
             "cache hit: não conta, e você volta ao lugar guardado mais livre. Levar tiro sem hit apaga os "
             "lugares."},
            {Id::Redundancia, "redundancia", "", "redundância", "RAID 1", Tipo::Defesa,
             "Três de defesa: quando um serve, o mais vazio dos outros enche metade da recarga.",
             "No máximo um a cada 4 s. RAID 1, o disco espelhado: o primeiro acerto de cada prova é "
             "desfeito."},
            {Id::Interrupcao, "interrupcao", "", "interrupção", "IRQ", Tipo::Campo,
             "Três de campo: a cada 12 s, o professor para por 1 s, e eles agem juntos.",
             "A vez de cada poder de campo fica 50% mais longa."},
        };
        return catalogo;
    }

    const Descricao& Da(const Id id) {
        for (const Descricao& d : Catalogo()) {
            if (d.id == id) return d;
        }
        return Catalogo().front();
    }

    std::vector<Id> DaMateria(const std::string& codigo) {
        std::vector<Id> daMateria;
        for (const Descricao& d : Catalogo()) {
            // O combo nao e de materia nenhuma, e nao sai em carta (S12).
            if (d.materia == codigo && !Combos::E(d.id)) daMateria.push_back(d.id);
        }
        return daMateria;
    }

    std::optional<Id> DaChave(const std::string& chave) {
        for (const Descricao& d : Catalogo()) {
            if (d.chave == chave) return d.id;
        }
        return std::nullopt;
    }

    std::string NomeDoTipo(const Tipo tipo) {
        switch (tipo) {
            case Tipo::Tiro:      return "TIRO";
            case Tipo::Movimento: return "MOVIMENTO";
            case Tipo::Defesa:    return "DEFESA";
            case Tipo::Campo:     return "CAMPO";
        }
        return "";
    }
}
