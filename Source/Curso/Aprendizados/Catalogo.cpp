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
            {Id::OrderBy, "orderby", "INF220", "ORDER BY", "ORDER BY", Tipo::Raspao,
             "Cinco raspões, e os tiros em volta se arrumam em colunas, com você no corredor entre duas.",
             "ORDER BY x: os tiros a até 300 px caem retos, em colunas a 64 px uma da outra."},
            {Id::Rollback, "rollback", "INF220", "ROLLBACK", "ROLLBACK", Tipo::Defesa,
             "BEGIN: uma transação se abre em volta de você; se a nota cair, ela volta.",
             "A cada 20 s, por 5 s. No fim, se a nota caiu, ROLLBACK: ela volta ao que era no BEGIN; se "
             "não, COMMIT."},
            {Id::Distinct, "distinct", "INF220", "DISTINCT", "DISTINCT", Tipo::Campo,
             "SELECT DISTINCT no campo: de cada par de tiros colados, um some.",
             "A cada 8 s. Os tiros do professor a menos de 28 px de outro somem; fica um de cada grupo."},
            {Id::Limit, "limit", "INF220", "LIMIT", "LIMIT", Tipo::Campo,
             "LIMIT 16: por um tempo, só 16 tiros do professor andam no campo.",
             "A cada 12 s, por 3 s. O que nasce a mais espera parado, e sai quando abre vaga; no fim, a fila "
             "sai aos poucos."},
            {Id::Trigger, "trigger", "INF220", "TRIGGER", "TRIGGER", Tipo::PontoExtra,
             "A estrela dispara um trigger ao entrar no bolso e ao ser gasta: os tiros em volta somem.",
             "AFTER INSERT OR DELETE ON bolso: uma onda de 200 px em cada um."},
            {Id::ArvoreDeBusca, "arvore", "INF213", "árvore de busca", "árvore", Tipo::Tiro,
             "Uma Dúvida em cada duas busca o professor como a chave desce na árvore.",
             "Em cada comparação, < ou >, ela vira para o lado dele, cada vez menos."},
            {Id::Avl, "avl", "INF213", "árvore AVL", "AVL", Tipo::Raspao,
             "Raspar mais de um lado desequilibra a árvore, e ela gira os tiros em volta de você.",
             "Dois raspões a mais de um lado que do outro. Os tiros a até 170 px dão meia-volta e saem para longe."},
            {Id::Lista, "lista", "INF213", "lista encadeada", "lista", Tipo::Defesa,
             "Quatro nós em arco em cima de você barram tiros, como um guarda-chuva.",
             "O tiro que encosta num nó some, e o nó também: free(). Um nó novo a cada 4 s: malloc()."},
            {Id::Heap, "heap", "INF213", "heap", "heap", Tipo::Defesa,
             "Os tiros mais perto de você viram uma heap, e o mais perto sai primeiro.",
             "A cada 9 s, quando há tiros a menos de 160 px: extractMin() três vezes, um a cada 0,25 s."},
            {Id::Pilha, "pilha", "INF213", "pilha", "pilha", Tipo::Campo,
             "A capivara anda embaixo de você e empilha os tiros que encostam nela.",
             "push() até oito. A cada 10 s, ou cheia, pop(): um a cada 0,5 s no professor, o último primeiro; "
             "até acabar, ela não come."},
            {Id::VetorDinamico, "realloc", "INF213", "vetor dinâmico", "realloc", Tipo::PontoExtra,
             "O bolso vira um vetor em que cabem seis estrelas. Quanto mais cheio, mais longe o gasto limpa.",
             "A prova começa com duas; na quarta, realloc(). O gasto limpa 100 px, e mais 50 por estrela."},
            {Id::Pipeline, "pipeline", "INF250", "pipeline", "pipeline", Tipo::Tiro,
             "Atirando sem parar, os cinco estágios enchem, e as Dúvidas saem mais rápido.",
             "IF, ID, EX, MEM e WB, um por Dúvida. Cheio, 1,5 vez mais Dúvidas. Levar tiro é um hazard: "
             "flush."},
            {Id::Predicao, "predicao", "INF250", "predição de desvio", "predição", Tipo::Tiro,
             "Uma Dúvida em cada quatro mira onde o professor vai estar.",
             "Ela vê para onde ele anda e sai no rumo do encontro, e não de onde ele está."},
            {Id::Overclock, "overclock", "INF250", "overclock", "overclock", Tipo::Raspao,
             "Cada raspão sobe o seu clock; em 8 GHz, o professor e os tiros dele ficam em câmera lenta.",
             "De 3 a 8 GHz, 1 por raspão. No máximo, tudo dele anda a 25% por 2,5 s. Levar tiro esquenta, e o clock "
             "cai."},
            {Id::Ecc, "ecc", "INF250", "ECC", "ECC", Tipo::Defesa,
             "O código de correção de erro desfaz um acerto.",
             "A cada 15 s ele arma, e o próximo acerto não tira nota: é um bit corrigido."},
            {Id::Hlt, "hlt", "INF250", "HLT", "HLT", Tipo::Campo,
             "HLT: o clock para, e o professor e os tiros dele congelam.",
             "A cada 18 s, por 1,5 s. Tudo dele para onde está; você continua."},
            {Id::Dma, "dma", "INF250", "DMA", "DMA", Tipo::PontoExtra,
             "A estrela vem sozinha até você. Gastar limpa o barramento: os tiros entre você e o professor.",
             "As estrelas vêm a 600 px por segundo. O barramento tem 140 px de largura."},
            {Id::Turing, "turing", "INF331", "máquina de Turing", "Turing", Tipo::Tiro,
             "Uma fita em cima de você: cada 1 que a cabeça lê solta uma Dúvida.",
             "A cabeça anda uma casa a cada 0,2 s, de ponta a ponta. A cada volta, mais um 1; cheia, a fita "
             "é apagada."},
            {Id::Kleene, "kleene", "INF331", "fecho de Kleene", "Kleene", Tipo::Raspao,
             "Cada raspão escreve uma letra; quando você para de raspar, a palavra vira uma rajada de Dúvidas.",
             "Uma Dúvida por letra, e duas com cinco letras ou mais. Ela acaba com 1,5 s sem raspão; levar tiro a "
             "rejeita."},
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
            {Id::Bombeamento, "bombeamento", "INF331", "lema do bombeamento", "bombear", Tipo::PontoExtra,
             "O meio da palavra se repete: cada Ponto Extra gasto solta três ondas em volta de você.",
             "Uma na hora e mais duas, a cada 1 s, de 300 px: uvwxy, uvvwxxy, uvvvwxxxy."},
            {Id::Divisao, "divisao", "INF332", "divisão e conquista", "divisão", Tipo::Tiro,
             "Uma Dúvida em cada quatro se divide no voo: vira duas, que viram quatro.",
             "A que derruba um tiro também se divide, ali, em duas."},
            {Id::Guloso, "guloso", "INF332", "algoritmo guloso", "guloso", Tipo::Tiro,
             "Uma Dúvida em cada três é gulosa: vai sempre no derrubável mais perto dela.",
             "O melhor agora, até 260 px, trocado a cada instante; sem nenhum à vista, vai no professor."},
            {Id::FechoConvexo, "fecho", "INF332", "fecho convexo", "fecho", Tipo::Raspao,
             "Cada raspão marca um ponto; com cinco, o contorno se fecha, e os tiros dentro dele somem.",
             "Somem também os que estão a até 48 px dele. Raspar em lugares diferentes cerca mais."},
            {Id::NRainhas, "nrainhas", "INF332", "n-rainhas", "rainhas", Tipo::Defesa,
             "Quatro rainhas num tabuleiro em volta de você apagam os tiros nas linhas delas.",
             "A cada 10 s. A linha, a coluna e as diagonais de cada uma, dentro do tabuleiro de 4 × 4."},
            {Id::Particao, "particao", "INF332", "partição", "partição", Tipo::Campo,
             "Você vira o pivô do quicksort: os tiros acima de você deslizam para os lados.",
             "A cada 12 s, por 1,5 s: um corredor de 240 px se abre para cima."},
            {Id::Mochila, "mochila", "INF332", "problema da mochila", "mochila", Tipo::PontoExtra,
             "Gastar o Ponto Extra enche a mochila com os tiros perto de você, que voltam como Dúvidas.",
             "Cabem os 12 mais perto, e todos vão no professor."},
            {Id::Css, "css", "INF321", "CSS responsivo", "CSS", Tipo::Tiro,
             "O estilo da Dúvida muda com o seu jeito de jogar, como uma página responsiva.",
             "Uma em cada quatro: parado, quatro em grade; andando, uma volta em você; no foco, larga."},
            {Id::Promise, "promise", "INF321", "Promise", "Promise", Tipo::Tiro,
             "Uma Dúvida em cada quatro é uma promessa: para no ar, pendente, e depois resolve.",
             "Pendente por 0,6 s, ela já derruba o que encostar; resolvida, sai duas vezes mais rápida "
             "no professor."},
            {Id::Bolha, "bolha", "INF321", "event bubbling", "bubbling", Tipo::Raspao,
             "Quatro raspões, e um evento borbulha de você até o professor, estourando os tiros no caminho.",
             "Passa pela div, pelo body e pelo html, e cresce. Estoura até oito tiros e vale três Dúvidas."},
            {Id::NaoEncontrado, "404", "INF321", "404", "404", Tipo::Defesa,
             "Por um tempo você é 404 Not Found: os tiros passam sem achar ninguém.",
             "A cada 15 s, por 1,5 s."},
            {Id::Redirecionado, "301", "INF321", "301", "301", Tipo::Campo,
             "Os tiros perto de você recebem um 301 Moved Permanently.",
             "A cada 10 s, os tiros a menos de 180 px dão meia-volta e sobem."},
            {Id::LocalStorage, "localstorage", "INF321", "localStorage", "storage", Tipo::PontoExtra,
             "As estrelas que sobram ficam salvas para a próxima prova. Gastar é um clear() em volta de você.",
             "setItem() no fim, getItem() no começo: as salvas e mais uma. O clear() limpa 240 px."},
            {Id::Preguicosa, "preguicosa", "INF340", "avaliação preguiçosa", "preguiçosa", Tipo::Tiro,
             "Uma Dúvida em cada quatro não é avaliada: fica parada onde saiu, como um thunk.",
             "Quando o professor passa em cima, ela é forçada e solta três Dúvidas para o alto. Cabem "
             "quatro no campo; a quinta força a mais velha."},
            {Id::DuckTyping, "pato", "INF340", "duck typing", "pato", Tipo::Raspao,
             "Três raspões, e os tiros mais perto passam no teste: anda(), nada() e grasna(), então são patos.",
             "Até quatro patos, a até 150 px de você. Cada um voa para o professor e vale uma Dúvida."},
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
            {Id::Sobrecarga, "sobrecarga", "INF340", "sobrecarga de operador", "sobrecarga", Tipo::PontoExtra,
             "Gastar o Ponto Extra não trava mais o tiro: ele sai em leque.",
             "Por 3 s, cada Dúvida vira três: o mesmo operador, com outro significado."},
            {Id::Return, "return", "INF110", "return", "return", Tipo::Tiro,
             "A cada seis Dúvidas sai uma chamada, f(x), que acerta o professor e volta como retorno.",
             "O retorno cai no meio do campo, derrubando o que encontra, e espera 5 s: pegá-lo chama de "
             "novo, mais rápido."},
            {Id::Ponteiro, "ponteiro", "INF110", "ponteiro", "ponteiro", Tipo::Tiro,
             "Uma Dúvida em cada cinco é um ponteiro: vai atrás do último alvo que você acertou.",
             "Se foi o professor, *p persegue ele. Se foi um projétil derrubável, *p++: ela vai no mais perto "
             "de onde aquele caiu."},
            {Id::Malloc, "malloc", "INF110", "malloc sem free", "malloc", Tipo::Raspao,
             "Quatro raspões, e a memória do professor começa a vazar: ele perde um acerto por segundo.",
             "Cada malloc() sem free() vaza por 8 s, e cabem quatro ao mesmo tempo."},
            {Id::Breakpoint, "breakpoint", "INF110", "breakpoint", "breakpoint", Tipo::Defesa,
             "O primeiro tiro que chega perto de você para ali, como num depurador.",
             "Um tiro a menos de 60 px para por 1,5 s; um a cada 2 s."},
            {Id::ErroDeCompilacao, "erro", "INF110", "erro de compilação", "erro", Tipo::Campo,
             "Com três erros, o professor trava: não anda nem atira.",
             "Cada projétil derrubado é um erro, e cada 15 acertos nele, outro. A trava dura 1,5 s, e a próxima "
             "só vem 8 s depois."},
            {Id::Acumulador, "acumulador", "INF110", "acumulador", "acumulador", Tipo::PontoExtra,
             "Cada Ponto Extra gasto na prova vale mais nota e limpa mais longe do que o anterior.",
             "O primeiro vale 12 acertos e limpa 140 px; cada um soma 2 acertos e 40 px, até 24 e 380 px."},
            {Id::Fork, "fork", "INF310", "fork()", "fork()", Tipo::Tiro,
             "fork(): um processo filho repete o seu caminho, meio segundo atrás, atirando junto.",
             "A cada 10 s, por 6 s. Ele não leva tiro: é só processo."},
            {Id::Rpc, "rpc", "INF310", "RPC", "RPC", Tipo::Tiro,
             "Uma Dúvida em cada seis é remota: some de você e aparece perto do professor.",
             "Aparece a 120 px dele, entre ele e você, já voando para ele."},
            {Id::Deadlock, "deadlock", "INF310", "deadlock", "deadlock", Tipo::Raspao,
             "Cinco raspões, e os tiros em volta entram em espera circular: ninguém anda, e todos morrem.",
             "Os seis mais perto, a até 200 px, travam por 1,5 s, cada um esperando o seguinte."},
            {Id::CondicaoDeCorrida, "corrida", "INF310", "condição de corrida", "corrida", Tipo::Defesa,
             "Dois tiros que chegam ao mesmo lugar, na mesma hora, se destroem.",
             "A até 200 px de você, vindos de rumos diferentes. Um par a cada 0,4 s."},
            {Id::Semaforo, "semaforo", "INF310", "semáforo", "semáforo", Tipo::Campo,
             "P(s): uma porta fecha acima de você. Os tiros fazem fila e passam um de cada vez.",
             "A cada 15 s, por 4 s. No V(s), quem ainda esperava morre de inanição."},
            {Id::Produtor, "produtor", "INF310", "produtor-consumidor", "produtor", Tipo::PontoExtra,
             "Bolso vazio, estrelas em dobro; cheio, a próxima espera. Gastar consome os tiros junto do professor.",
             "Vazio, cada acerto conta por dois. A onda do gasto sai do professor, com 260 px."},
            {Id::Agentes, "agentes", "INF420", "agentes", "agentes", Tipo::Tiro,
             "Dois agentes voam com você e atiram sozinhos: um ataca, o outro defende.",
             "A cada 12 s, por 6 s, uma Dúvida a cada 0,4 s cada um. O defensor derruba o que dá para derrubar; "
             "sem nada disso, ataca também."},
            {Id::Retropropagacao, "retropropagacao", "INF420", "retropropagação", "backprop", Tipo::Tiro,
             "Cada acerto que você sofre volta para o professor.",
             "Três Dúvidas saem de você, uma a cada 0,1 s, no professor mais perto. No máximo uma vez a "
             "cada 1,5 s."},
            {Id::Neuronio, "neuronio", "INF420", "neurônio", "neurônio", Tipo::Raspao,
             "Cada raspão é uma sinapse, e pesa mais quanto mais rente; no limiar, o neurônio dispara no professor.",
             "Cada um pesa de 1 a 3, e o limiar é 8. O disparo vale cinco Dúvidas."},
            {Id::Guardrails, "guardrails", "INF420", "guardrails", "guardrails", Tipo::Defesa,
             "Os guardrails sobem em volta de você e barram tiros.",
             "A cada 15 s, por 5 s. Barram até três tiros; barrados os três, caem antes da hora."},
            {Id::Alucinacao, "alucinacao", "INF420", "alucinação", "alucinação", Tipo::Campo,
             "O professor alucina: um em cada três tiros dele é falso.",
             "A cada 12 s, por 2,5 s. O tiro falso passa por você sem acertar."},
            {Id::Reforco, "reforco", "INF420", "aprendizado por reforço", "reforço", Tipo::PontoExtra,
             "Gaste com o campo cheio: quanto mais tiros, mais longe você limpa e mais cedo vem a próxima estrela.",
             "Limpa 120 px. Cada dois tiros em campo valem mais 10 px e um acerto na conta da estrela, até 20."},
            {Id::Regressao, "regressao", "INF425", "regressão", "regressão", Tipo::Tiro,
             "Suas Dúvidas treinam o modelo: quanto mais acertam, mais delas miram onde o professor vai estar.",
             "Começa com uma em cada quatro; a cada 5 acertos melhora, até todas. Três erros seguidos, e ele "
             "recomeça."},
            {Id::Correlacao, "correlacao", "INF425", "correlação", "correlação", Tipo::Raspao,
             "Quatro raspões, e somem os tiros que andam no mesmo rumo do último que raspou você.",
             "No campo todo, com correlação de 0,97 ou mais; até dez tiros."},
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
            {Id::Bootstrap, "bootstrap", "INF425", "bootstrap", "bootstrap", Tipo::PontoExtra,
             "Gastar sorteia uma amostra: metade dos tiros some. E o Ponto Extra gasto pode voltar para o bolso.",
             "Com reposição: volta o primeiro de cada prova, e depois um a cada quatro."},
            {Id::Observer, "observer", "INF221", "observer", "observer", Tipo::Tiro,
             "A cada 15 acertos, um olho se inscreve no professor; quando ele muda de direção, cada olho atira.",
             "Até três olhos, onde você estava. Virar mais de 60 graus é mudar; no máximo um notify() a cada 0,4 s."},
            {Id::BalaDePrata, "prata", "INF221", "bala de prata", "prata", Tipo::Tiro,
             "Os acertos carregam a bala de prata: um tiro grande que vale por cinco.",
             "Dezesseis acertos no professor, e ela sai mirada nele. Levar um tiro tira metade da carga."},
            {Id::CasoDeBorda, "borda", "INF221", "caso de borda", "borda", Tipo::Raspao,
             "Três raspões testam a borda e acham um defeito no professor: as próximas Dúvidas valem o dobro.",
             "Os testes são n - 1, n e n + 1. Valem o dobro as oito Dúvidas seguintes."},
            {Id::Testes, "testes", "INF221", "testes", "testes", Tipo::Defesa,
             "Sem levar tiro, os testes passam; o acerto que viria quebra um teste.",
             "Um a cada 8 s sem levar tiro, até três. O teste quebrado não tira nota."},
            {Id::Kanban, "kanban", "INF221", "Kanban", "Kanban", Tipo::Campo,
             "Acertar e derrubar concluem cartões; cada cartão cancela os tiros mais velhos dele.",
             "Um cartão a cada dez acertos ou por projétil derrubado. Com mais de 40 tiros em campo, cada "
             "um cancela até seis."},
            {Id::EntregaContinua, "entrega", "INF221", "entrega contínua", "entrega", Tipo::PontoExtra,
             "Sem levar tiro, uma estrela nova é entregue ao seu lado. Gastar é um hotfix: limpa em volta.",
             "Um deploy a cada 20 s; levar tiro recomeça a conta. O hotfix limpa 240 px."},
            {Id::Swap, "swap", "INF451", "swap", "swap", Tipo::Tiro,
             "O tiro que raspa você e vai embora sai para o swap, e volta do disco como Dúvida.",
             "Enquanto está perto, ele ainda acerta. Volta 2 s depois, do pé do campo, no professor. Cabem "
             "oito."},
            {Id::Chmod, "chmod", "INF451", "chmod 777", "chmod 777", Tipo::Raspao,
             "Quatro raspões, e os tiros em volta ganham permissão para todos: você pode derrubá-los.",
             "rwxrwxrwx nos dez mais perto, a até 240 px de você."},
            {Id::Snapshot, "snapshot", "INF451", "snapshot", "snapshot", Tipo::Defesa,
             "A cada 5 s sem levar tiro, a VM guarda onde você está.",
             "O acerto é desfeito: você volta ao snapshot sem perder nota, e o reboot apaga os tiros em "
             "volta. Outro em 8 s."},
            {Id::Kill9, "kill9", "INF451", "kill -9", "kill -9", Tipo::Defesa,
             "O tiro que vai acertar você primeiro recebe SIGKILL e some.",
             "Armado, ele espera o tiro que chegaria em um quarto de segundo. O próximo, em 8 s."},
            {Id::RoundRobin, "roundrobin", "INF451", "Round Robin", "rodízio", Tipo::Campo,
             "Os tiros do professor entram no rodízio: só um quarto anda de cada vez.",
             "A cada 15 s, por 4 s. Cada grupo anda por 0,35 s; os outros esperam parados."},
            {Id::Overcommit, "overcommit", "INF451", "overcommit", "overcommit", Tipo::PontoExtra,
             "Gastar chama o OOM killer, que mata os tiros mais perto. Com o bolso vazio, você gasta fiado.",
             "Até 16 tiros por gasto. Uma dívida por vez: a próxima estrela que você pegar paga."},
            // Os combos (S12): sem materia e sem carta - vem junto com a terceira da classe.
            {Id::Compilacao, "compilacao", "", "compilação", "compilação", Tipo::Tiro,
             "Três de tiro: a cada 10 s eles agem juntos, e sai a Dúvida compilada.",
             "Grande e lenta, ela mira onde o professor vai estar e vale uma Dúvida por poder de tiro do "
             "caderno; no caminho, o -O2 apaga os tiros soltos que ela toca."},
            {Id::OffByOne, "offbyone", "", "off-by-one", "off-by-one", Tipo::Raspao,
             "Três de raspão: a conta deles começa em 1, e não em 0, e a faixa do raspão fica mais larga.",
             "25% mais larga. E cada raspão solta uma Dúvida a mais no professor, até três por segundo."},
            {Id::Redundancia, "redundancia", "", "redundância", "RAID 1", Tipo::Defesa,
             "Três de defesa: quando um serve, o mais vazio dos outros enche metade da recarga.",
             "No máximo um a cada 4 s. RAID 1, o disco espelhado: o primeiro acerto de cada prova é "
             "desfeito."},
            {Id::Interrupcao, "interrupcao", "", "interrupção", "IRQ", Tipo::Campo,
             "Três de campo: a cada 12 s, o professor para por 1 s, e eles agem juntos.",
             "A vez de cada poder de campo fica 50% mais longa."},
            {Id::Overflow, "overflow", "", "overflow", "overflow", Tipo::PontoExtra,
             "Três de Ponto Extra: gastar limpa a tela toda, e o professor solta o triplo de estrelas.",
             "A que não cabe no bolso transborda: em vez de se perder, apaga os tiros a até 260 px de você."},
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
            case Tipo::Raspao:    return "RASPÃO";
            case Tipo::Defesa:    return "DEFESA";
            case Tipo::Campo:     return "CAMPO";
            case Tipo::PontoExtra: return "PONTO EXTRA";
        }
        return "";
    }
}
