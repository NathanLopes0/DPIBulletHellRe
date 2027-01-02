# DPI Bullet Hell — versão Super Nintendo (em desenvolvimento)

> **Status: em desenvolvimento.** Esta é uma versão experimental do DPI Bullet Hell para o Super
> Nintendo. A grade do curso está completa: as 12 obrigatórias, as 5 optativas (com a secreta) e o
> tutorial, todas jogáveis do começo ao resultado. Falta calibrar a dificuldade com gente jogando e
> testar a ROM num console de verdade (ver [O que falta](#o-que-falta)). Regras, balanceamento e
> organização do código ainda podem mudar.

O [DPI Bullet Hell](../README.md) rodando num Super Nintendo, em modo solo ou em dupla. A ROM pronta
fica em [`rom/DPI-Bullet-Hell-SNES.sfc`](rom/DPI-Bullet-Hell-SNES.sfc) e roda em emulador (snes9x,
bsnes, Mesen) ou em flash card (Super EverDrive, FXPAK Pro/SD2SNES): basta copiar o `.sfc` para o
cartão SD.

Não é uma conversão do código C++: o jogo foi reescrito para o hardware do SNES. As regras vêm da
versão de PC (`Source/Regras/`, `Source/Attacks/`, `Assets/materias.json`), e a arte e os sons são
convertidos dos PNGs e WAVs de `Assets/`.

## Capturas

Tiradas do emulador (snes9x) por `tools/prints.py`, com o bot jogando. As das provas estão em
[As provas](#as-provas).

| | |
|:---:|:---:|
| ![Tela de título](docs/prints/titulo.png) | ![A grade do curso](docs/prints/grade.png) |
| Título | A grade no meio do curso: verde é aprovada, azul é aberta, cinza é trancada |
| ![Boletim](docs/prints/boletim.png) | ![A personagem](docs/prints/personagem.png) |
| O boletim, com as menções | A personagem montável |
| ![Modo Semestre](docs/prints/semestre.png) | ![O fim do semestre](docs/prints/semestre-fim.png) |
| Modo Semestre: um aprendizado entre três | As oito provas e o CR |
| ![A prova final](docs/prints/final-entrada.png) | ![O laço do jogo](docs/prints/final-laco.png) |
| A prova final: `processarEntrada()` | A prova final: `while (jogando)` |
| ![Modo dupla](docs/prints/dupla.png) | ![Resultado](docs/prints/resultado.png) |
| Dupla: os Pontos Extras gastos juntos (sincronia) | O resultado, com a nota cheia |

## Como jogar

| Botão (SNES) | Ação |
|---|---|
| Direcional | mover o aluno; andar pela grade |
| **B** | lançar Dúvidas (segurar); confirmar |
| **L** ou **R** | foco: metade da velocidade, mostra a hitbox; na grade, troca Normal e Difícil |
| **A** | Ponto Extra |
| **X** | na grade, o boletim; no TCC, o poder do orientador |
| **Y** | sinal para o parceiro (dupla; fora do TCC, o X também serve); na grade, volta ao título |
| **Start** | pausa (Select na pausa sai da prova) |

No Snes9x do Windows, com as teclas de fábrica: setas no direcional, **C** é o B, **V** o A, **X** o Y,
**D** o X, **A** e **S** o L e o R, **Espaço** o Start e **Enter** o Select.

O modo dupla usa os dois controles. Quem nunca jogou pode começar pelo **Tutorial**, no menu.

## A grade do curso

Os losangos do original (`Icons/DPIBHLosango.png`) nas cinco colunas obrigatórias, com as ligações
entre elas, e as optativas numa segunda página (à direita do TCC). O losango em foco faz o reflexo
de luz. O cartão embaixo mostra o nome, o professor e a melhor nota da matéria no solo e na dupla, ou,
se ela está trancada, o que falta para abrir.

- **Desbloqueio**: valem as regras de `Assets/materias.json`, lidas na montagem da ROM. O jogo novo
  começa só com a INF 110 aberta, e dá para chegar ao TCC só passando. As optativas pedem menções, e a
  secreta (INF 216) só aparece quando abre. O código secreto do título (↑ ↑ ↓ ↓ ← → ← → B A) também abre
  a secreta para quem já passou na INF 213, como no PC. Ao voltar à grade, ela diz o que abriu.
- **Normal e Difícil**: no Difícil, os tiros correm 1/4 mais, saem mais tiros em quase todo ataque e a
  invencibilidade depois de um acerto cai de 2 s para 0,75 s. Cada nível guarda as suas notas.
- **Menções**: as onze do PC (aprovação, 80, 90, nota cheia, no Difícil, em dupla, orientou um TCC,
  quietinhe da turma, intocável, prestando atenção e sentar na frente). O **boletim** mostra as de cada
  matéria e o CR.
- **Personagem**: corte, tom de pele, cor do cabelo, camisa e calça de cada jogador, com os cortes do PC.

Tudo fica gravado na SRAM do cartucho (`.srm` nos emuladores). O save das ROMs anteriores é convertido:
as notas ficam, e as aprovações saem delas.

## O Modo Semestre

Abre no menu do título depois de passar no TCC. São **oito provas seguidas**, sorteadas pelos grupos de
`Assets/semestre.json` (três fáceis, duas médias, duas difíceis e uma optativa), a primeira no Normal e as
outras no Difícil. Reprovar encerra o semestre. As notas não mexem no curso: ficam gravados só o recorde (as
aprovadas e o CR) do solo e o da dupla.

A cada aprovação, um **aprendizado** entre três, dos doze que há. Todos agem sozinhos, e em dupla valem para os
dois:

| Aprendizado | O que faz |
|---|---|
| Ponto Extra | sem ele, o semestre não tem a estrela: ela volta a cair, e a prova começa com uma |
| Threads | perguntando, saem mais duas Dúvidas, uma de cada lado |
| Agente | pergunta sozinho, embaixo do professor |
| Rollback | o primeiro acerto sofrido da fase não tira nota |
| Teste unitário | um escudo de 3 s a cada 15 |
| Coleta de lixo | a cada 8 s somem os tiros da metade de baixo |
| Interrupção | um acerto sofrido apaga os outros tiros |
| Árvore AVL | andar 1/4 mais depressa |
| Guloso | a pergunta de perto vale o dobro |
| Regressão | acertar vale mais enquanto ninguém apanha na fase |
| Try / except | o dobro do tempo invencível depois de um acerto |
| Dropout | some o tiro mais perto, um por segundo |

Da terceira prova em diante chovem tiros a mais, lentos (o agravante), e da segunda em diante um acerto sofrido
tira mais nota, até 60% na oitava (o aperto).

Quem aprova nas oito e já passou na INF 216 pode enfrentar a **prova final**, com mais um aprendizado, escolhido
entre todos os que faltam. São as sete provas do Lucas Ferreira, de 15 s cada, no Difícil, e uma Fase Final
reduzida (`src/fasefinal.c`): o jogo dá *crash*, e quem ataca é o motor, em quatro atos.

1. **`processarEntrada()`**: o mouse seleciona pedaços do campo, as setas mandam paredes de pixels e uma cópia
   refaz o caminho de quem joga.
2. **`atualizar(dt)`**: blocos descem um passo por vez, às vezes três de uma vez, e professores do semestre voltam.
3. **`desenhar()`**: a luz oscila, com fótons e raios em colunas e linhas.
4. **`while (jogando)`**: tudo junto; a condição do laço é um alvo, e derrubá-la dá o `break`.

Reprovar nela não desfaz o semestre. A vitória fica gravada e aparece na abertura.

## As provas

| | |
|:---:|:---:|
| ![INF 110](docs/prints/andre.png) | ![INF 110, maratona](docs/prints/andre-maratona.png) |
| INF 110, André: `dobro(2)` volta ao cartão de `baloes` | INF 110, André: a maratona no BOCA |
| ![INF 213](docs/prints/salles.png) | ![INF 250](docs/prints/ricardo.png) |
| INF 213, Salles: a tabela hash e a capivara | INF 250, Ricardo: o pipeline, com o `lw` no EX |
| ![INF 220](docs/prints/thiago.png) | ![INF 340](docs/prints/luizinho.png) |
| INF 220, Thiago: as colunas que o `SELECT` busca | INF 340, Luizinho: os conjuntos do Pascal |
| ![INF 331](docs/prints/vladimir.png) | ![INF 332](docs/prints/arroyo.png) |
| INF 331, Vladimir: a árvore vira instruções | INF 332, Arroyo: as Torres de Hanói |
| ![INF 420](docs/prints/julio.png) | ![INF 221](docs/prints/marialucia.png) |
| INF 420, Júlio: os três agentes | INF 221, Maria Lúcia: a cascata |
| ![INF 321](docs/prints/lucas.png) | ![INF 321, Phoenix](docs/prints/lucas-phoenix.png) |
| INF 321, Lucas: a `<div>` no JavaScript | INF 321, Lucas: a fênix e os sockets |
| ![INF 310](docs/prints/vitor.png) | ![INF 451](docs/prints/goulart.png) |
| INF 310, Vitor: os filósofos em *deadlock* | INF 451, Goulart: a falta de página |
| ![TCC](docs/prints/hugo.png) | ![INF 425](docs/prints/daniel.png) |
| TCC, Hugo: a defesa, com o poder do orientador | INF 425, Daniel: a matriz de confusão |
| ![INF 429](docs/prints/michel.png) | ![INF 491](docs/prints/sabrina.png) |
| INF 429, Michel: a rede neural e o *dropout* | INF 491, Sabrina: a dupla hélice |
| ![INF 281](docs/prints/mauro.png) | ![INF 216](docs/prints/ferreira.png) |
| INF 281, Mauro: o Simplex e as balas de caramelo | INF 216, Lucas Ferreira: a física |
| ![Tutorial](docs/prints/tutorial.png) | |
| O tutorial da INF 191 | |

### INF 110 · Programação 1 (André)

O placar mostra o código que ele está rodando, e o campo é a execução desse código.

1. **Condicionais: `if / else`.** Balões do BOCA, cada um com um número `n`, descem até o losango
   da decisão e seguem para o ramo que a condição escolhe; o confete cai na faixa desse ramo. Os seis
   comandos vêm na ordem: `n > a`, o intervalo com `&&`, par/ímpar, o `else if` (três faixas), o
   `switch` sem `break` (o confete cai em cascata nos `case` de baixo) e o `if (n = a)`, em que a
   atribuição troca o número do balão.
2. **Laços: `for / while`.** O chão vira o vetor `v[0]` a `v[11]`. O `i` acende as casas e de cada
   uma sobe um cacho de balões: o crescente, o decrescente, o `i *= 2`, o `continue`, o aninhado, o
   `i <= 12` que capota (*Segmentation fault (core dumped)*, e a memória despejada em bytes) e o
   `while (1)`, morto pelo juiz (*Time limit exceeded*, e os balões dele somem).
3. **Funções.** Cada função tem um cartão no placar, e os valores voam do código até ele. `baloes(a, b)`,
   `leque(n)`, as funções de dentro (`dobro(3) = 6`, e o 6 voa até o cartão de `baloes`; `meio`), e a
   passagem por valor (`segue(aluno)`: a cópia sai do aluno, e o ataque fica na casa dela) e por
   referência (`segue(&aluno)`: o cartão vê o aluno andar, e o ataque vai atrás dele).
4. **Maratona: o BOCA.** Cinco problemas, um de cada fase. O aceito ganha o balão com a letra; o
   último dá *NO - Runtime error*.

### INF 213 · Estruturas de Dados (Salles)

1. **Pilha.** Ela fica pendurada ao lado dele: o `push` põe um nó no topo, o `pop` o arremessa no aluno,
   e a pilha cheia estoura (*stack overflow*). O tiro do aluno tira o topo.
2. **Tabela hash.** Oito baldes: a chave cai no `k % 8`, a colisão encadeia, a busca percorre a lista
   atirando, e o fator de carga alto faz o *rehash*.
3. **Árvore binária.** A chave desce comparando; o tiro derruba o nó e a subárvore dele.
4. **Bubble sort** (exame): os pares trocam, e o vetor ordenado cai em rampa.

Em qualquer fase pode passar uma capivara. Embaixo dela nenhum tiro chega.

### INF 250 · Organização de Computadores (Ricardo)

1. **Portas lógicas.** Duas palavras de 8 bits entram na porta, e o resultado cai: só o bit 1 machuca.
2. **Clock.** O professor é a ponta da onda: ela corre pelo campo, passa por ele, e ele sobe e desce com o
   nível. Os bits só andam na borda de subida, a verde, de 1 a 8 Hz.
3. **Pipeline.** As instruções passam por IF, ID, EX, MEM e WB, e a que está no EX ataca do jeito dela.
   O desvio tomado esvazia o pipeline.
4. **Arduino** (exame): quatro placas rodando o Blink, cada uma com o seu `delay`.

### INF 220 · Banco de Dados (Thiago)

A tabela `alunos` fica escrita no campo, e o aluno lê a consulta para sair do que ela vai buscar.

1. **Consultas.** O `WHERE` pega linhas, a projeção pega colunas e o `ORDER BY` reordena a tabela antes.
2. **DML.** O `INSERT` arremessa o registro, o `DELETE` derruba a linha e o `UPDATE` chuta o valor velho.
3. **Transações.** O `BEGIN` abre um selo e prepara rascunhos, e no `COMMIT` tudo acontece. Derrubar o
   selo antes é o `ROLLBACK`.
4. **Produto cartesiano** (exame): o `CROSS JOIN`, casa por casa.

### INF 340 · Linguagens de Programação (Luizinho)

Todo código do campo é Pascal.

1. **Amarrações.** Três blocos, um dentro do outro: a busca do `x` anda até o bloco que o declara, e ele
   responde com um leque de `x` tiros. No fim, o escopo estático e o dinâmico respondem de lugares
   diferentes.
2. **Conjuntos.** O campo é um vetor de nove colunas, que começa em `1`, em `'a'` ou em `60`, e acendem as
   que cumprem a condição: `x in [1..3, 6]`, a união, a diferença, a interseção, o `not` e o subintervalo,
   em que cai o que ficou de fora (*Runtime error 201*).
3. **A parada.** O `Termina` diz se o laço para, e o laço roda numa espiral. No fim, o paradoxo.
4. **Exceção** (exame): ela sobe pela pilha de chamadas, e a faixa sem o `except` certo cai.

### INF 331 · Linguagens Formais e Autômatos (Vladimir)

1. **Autômato.** Ele lê a palavra e atira cada letra: o `a` vai reto e o `b` persegue, até o Programa de
   Intercâmbio trocar os dois. O próximo estado acende antes do passo: verde se o tiro vai reto, vermelho se
   persegue.
2. **Compilador.** A linha vira tokens, depois a árvore sintática e depois as instruções, que miram. O próximo nó a
   atirar acende.
3. **Máquina de Turing.** O castor ocupado de quatro estados: 107 passos e 13 marcas.
4. **3x + 1** (exame): será que para?

### INF 332 · Projeto e Análise de Algoritmos (Arroyo)

1. **Torres de Hanói.** O perigo é o disco no ar, no caminho pontilhado antes. As pilhas não machucam, mas
   tapam as Dúvidas. Às vezes ele se distrai, ou tenta um lance ilegal, que volta.
2. **Uma técnica sorteada**: o guloso (o troco em moedas, que erra no sistema {5, 4, 1}), a divisão e
   conquista (o quicksort, em que se passa pelo pivô) ou a programação dinâmica (a tabela da LCS, em
   que a casa das letras iguais é segura).
3. **N rainhas.** O *backtracking* no campo inteiro: cada rainha ataca nas oito direções, e no beco sem saída
   ele tira a última.
4. **Caixeiro viajante** (exame): a rota do vizinho mais próximo, melhorada pelo 2-opt, com dois caixeiros
   correndo por ela.

### INF 420 · Inteligência Artificial (Júlio)

1. **Tokens.** O modelo gera "o modelo te prediz" um token por vez, com o leque das chances do próximo. A
   temperatura sobe de 0,2 a 1,8, o leque se abre e ele começa a alucinar.
2. **Agentes.** Três agentes no ciclo pensa, age (manda uma ferramenta, que dá para derrubar) e observa.
3. **Guardrails.** Quatro escudos comem as Dúvidas e devolvem o conteúdo bloqueado, e o modelo atira onde o
   aluno vai estar.
4. **Em loop** (exame): só sai "e e e e", em três espirais.

### INF 221 · Engenharia de Software (Maria Lúcia)

1. **Cascata.** Cinco caixas em escada: da etapa da vez cai o que ela produz. A mudança de escopo desce de
   caixa em caixa e fica mais cara (1, 2, 3, 5 e 8 tiros); melhor derrubá-la cedo.
2. **Scrum.** As histórias andam pelo quadro a cada *daily*. Em FAZENDO elas atiram, e o que está FEITO é
   entregue no campo. O *burndown* fica no canto.
3. **Padrões.** O Observer atira quando o aluno muda de rumo, e o Decorator embrulha a bala em camadas, que o
   tiro tira uma a uma.
4. **Lobisomem** (exame): ele persegue o aluno e come as Dúvidas, e a bala de prata só o faz crescer.

### INF 321 · Programação Web (Lucas)

1. **CSS: a `<div>`.** Uma `<div>` quica no alto do campo: o corpo dela machuca, e o conteúdo
   transborda em gotas (a borda de baixo acende antes). O professor joga regras nela. O tiro do aluno
   derruba a regra; se ela acertar a `<div>`, a `<div>` muda, e as mudanças se somam, sempre para pior:
   `width`, `height`, `padding`, `border-radius` (o transbordo sai em leque), `transition`,
   `display: grid` (quatro caixas), `animation`, `margin: 0 auto` (fica em cima do aluno),
   `overflow: scroll` e `z-index` (desce até o aluno). A regra que acerta o aluno também pesa: ele
   anda devagar por um tempo.
2. **JavaScript: a mesma `<div>`** (`document.querySelector`), agora com as regras de comportamento:
   `setInterval` (um anel), `forEach` (um leque mirado), `onclick` (o tiro nela volta como leque),
   `mousemove` (vai atrás do aluno), `onmouseover` (despeja em quem está embaixo), `Math.random()`
   (salta, piscando antes), `setTimeout` (estoura em 3 s), `requestAnimationFrame` (acelera) e
   `cloneNode` (uma cópia dela, ao lado). A regra de JavaScript que acerta o aluno o trava por um instante (o `alert()`). O professor ainda
   solta o anel de promessas, que para e depois parte no aluno (`then`).
3. **Elixir: a sala de masmorra.** A cada rodada aparecem um baú trancado, três gosmas e duas
   tochas apagadas. Derrotadas as gosmas, cai a chave pequena; com ela, o aluno abre o baú e ergue o
   Elixir: fica invencível, mais rápido, as Dúvidas saem em duas e cada acerto vale mais. Mas o
   professor também quer o Elixir: ele acende as duas tochas e vai ao baú. O tiro do aluno apaga a
   tocha acesa, e ele tem de voltar. Se ele chegar antes, bebe, e a sala vira uma espiral de pipes
   `|>`. Uma fadinha voa até o inimigo mais perto e mostra a mira em volta dele.
4. **Phoenix: a fênix** (o exame final). Ela voa um oito deitado, e o meio do oito anda atrás do
   aluno com atraso (o LiveView). Solta penas de fogo e, de tempos em tempos, faz o broadcast: o
   PubSub manda a mensagem aos quatro sockets, e cada um responde com um anel. Derrubada, vira cinzas
   e renasce mais rápida, com um anel de fogo, a menos que o aluno apague as cinzas a tempo.

### INF 310 · Programação Concorrente e Distribuída (Vitor)

1. **Semáforos.** Só atira a thread que passou pelo `P(s)`: o mutex, o `s = 2`, a espera ocupada e a condição
   de corrida. As correntes que saem dos cantos algemam o aluno: ele fica lento e sem atirar.
2. **Threads.** A que perde o núcleo congela, com os tiros dela. O número de núcleos muda durante a fase.
3. **Mensagens.** Cliente e servidor trocam envelopes na altura do aluno: a caixa postal, o encontro
   síncrono, o rpc e o impasse com *timeout*.
4. **Filósofos** (exame): cinco disputam os garfos. Vêm o *deadlock*, o `kill -9`, a ordem dos garfos e o
   garçom.

### INF 451 · Sistemas Operacionais (Goulart)

1. **Processos.** O Round Robin em cinco faixas: chovem instruções na de quem está na CPU, e a do próximo fica
   marcada. Dá para matar um processo a tiros.
2. **Memória.** Cada coluna é uma página, e o aluno é a referência. Na falta de página, o relógio escolhe a
   vítima, e a coluna dela desaba. A memória encolhe até o *thrashing*.
3. **Disco.** O professor é o braço, e lê os pedidos em FCFS, SSTF e SCAN. O pedido que passou fome desce
   largo.
4. **Nuvem** (exame): os tiros do kernel ficam presos nas caixas das VMs. Só o *trap* sai, e o hipervisor o
   devolve em leque.

### TCC · Trabalho de Conclusão de Curso (Hugo)

Antes da prova o aluno escolhe o **orientador**, entre os professores em que já passou, e ganha o poder dele
no **X** (o `ROLLBACK` do Thiago, a capivara do Salles, o modo deus do Lucas Ferreira...). A barra embaixo
mostra a recarga. São quatro etapas de 30 s, sem exame. O Hugo é blindado: cada objetivo cumprido o abre por
alguns segundos, e quem demora perde o prazo.

1. **Proposta**: colher as três assinaturas ou ficar na sala da reunião.
2. **Desenvolvimento**: caçar os quatro bugs ou colher as referências, entre ataques com o nome da área do
   orientador.
3. **Defesa**: passar os slides 1, 2 e 3 a tiro, na ordem (os outros o tiro atravessa), ou chegar perto dele
   na arguição.
4. **Correções**: apagar as marcas em vermelho ou levar a versão final até a sala, sem deixar cair.

### INF 425 · Ciência de Dados (Daniel)

1. **Coleta.** O aluno para em cima de um monstrinho e vira fogo, água ou planta até o fim da prova. O tiro do
   tipo dele passa, o do tipo que ele vence vale nota, e o do que o vence machuca.
2. **K-médias.** Três centróides puxam os pontos e atacam com o tipo da maioria. O *outlier* arrasta um deles
   até ser derrubado.
3. **Overfitting.** A mira do modelo segue para onde o aluno vai estar, trava, e as esferas atiram nela. Quem
   muda o caminho faz o modelo errar, e elas abrem.
4. **Confusão** (exame): na matriz 3 × 3, o que está fora da diagonal ataca. Três Dúvidas o corrigem.

Das k-médias em diante, três **esferas** do tipo que vence o do aluno giram em volta do professor e atiram. O
dano nelas se guarda de uma fase para a outra, e a quebrada não volta.

### INF 429 · Visão Computacional (Michel)

1. **Imagem.** A câmera escura: os objetos caem em cima e são inofensivos; a imagem deles, invertida, sobe por
   baixo e machuca.
2. **Descritores.** Os tiros seguem as setas do gradiente. Depois um filtro 3 × 3 varre as células que as
   Dúvidas acendem, e dispara onde responde.
3. **Rede neural.** Os pulsos correm pelas ligações. Um tiro ou um encosto num neurônio faz o *dropout*.
4. **MaVILab** (exame): o detector procura o aluno entre quatro colegas, e andar e atirar aumentam a confiança
   dele.

### INF 491 · Bioinformática (Sabrina)

1. **Dupla hélice.** Ela gira pelo campo, e só a fita da frente machuca. Os pares se soltam e voam no aluno.
2. **O código.** O aluno carrega uma base: a que pareia com ela vale nota. Vêm a transcrição e a tradução.
3. **Proteína.** Uma cadeia persegue o aluno, e a Dúvida é a protease que a corta. Depois ela se dobra e abre o
   sítio ativo.
4. **Sequenciar** (exame): a PCR, o *shotgun* e o CRISPR.

### INF 281 · Pesquisa Operacional 2 (Mauro)

Só as **balas de caramelo** dão nota. A cada 12 Dúvidas que ele ouve (24 em dupla), joga uma em algum lugar do
campo; quem a pega também limpa os tiros em volta.

1. **Simplex.** O pivô anda de vértice em vértice até o ótimo, que a seta `c` aponta, e lá está a bala. As
   restrições caem de cima, e a região viável protege delas. No meio da fase uma restrição aperta.
2. **Redes.** Os pacotes vão da fonte ao destino, que atira quando os recebe. Romper a tiro os arcos finos é o
   corte mínimo, e ele vale duas balas.
3. **Inteira.** O *branch and bound* divide o campo em dois, com o `z` de cada ramo, e poda o pior. Às vezes é
   de máximo, às vezes de mínimo. Na solução inteira está a bala.
4. **Não linear** (exame): as bolinhas rolam para o vale mais perto e transbordam. A bala de verdade está no
   mínimo global; nos outros vales só há o papel.

### INF 216 · Projeto e Implementação de Jogos (Lucas Ferreira), a optativa secreta

Oito fases de 20 s, sem exame.

1. **A barra**: a barra da nota varre o campo, cheia até a nota do aluno, e só o vazio passa.
2. **A câmera**: o aluno fica parado e o mundo anda, até ele pausar e ligar o "Inverter eixos".
3. **A física**: a gravidade muda de lado, com caixas para pular.
4. **Fogo amigo**: a Dúvida que erra dá a volta e machuca, e duas cobrinhas caçam o aluno.
5. **O FPS**: sem `deltaTime`, o tiro corre com os quadros por segundo.
6. **O save**: o disquete guarda a nota de antes, e encostar nele é o *quick load*.
7. **Os poderes**: descem três; o aluno pega um, e o professor usa os outros.
8. **Créditos**: sem perigo; cada letra acertada acende.

### INF 191 · Introdução à Computação (Silva), o tutorial

Fica no menu do título e não conta para a grade: quatro lições de 15 s, para desviar, perguntar, usar o foco
e usar o Ponto Extra.

## As regras que valem em todas as provas

- **A Nota no lugar das vidas**: cada Dúvida que acerta o professor sobe a nota, com ganho menor
  acima de 60 (a curva `((110 − n)/50)^1,5`). Cada acerto sofrido tira 6 pontos. Com 3 acertos
  sofridos, a nota cheia (100) deixa de ser possível, e o jogo avisa. Quem chega ao 100 vê a nota piscar em
  dourado.
- **Pergunta de perto vale mais**: até 1,5× o ganho. Perto o bastante, o "!" vira "!!".
- **Bônus de fase limpa** (+12) e o **desfecho da terceira fase**: abaixo de 40 reprova, 60 ou mais
  aprova, entre 40 e 60 (ou com nota cheia) vai para o **exame final**.
- **Ponto Extra**: cai uma estrela a cada 80 acertos (máximo 3). Sozinho, solta a onda dourada que
  desfaz os tiros e deixa o aluno 1,5 s sem atirar, em troca da nota desses tiros. Em dupla, o Ponto
  Extra vira um escudo para o parceiro, e gastos juntos (até 0,5 s) dão a **sincronia**.
- **Dupla**: a nota é uma só. Ganhos e perdas são repartidos, e a perda é aliviada em 0,8. O professor
  mira em quem mais acerta (um "v" vermelho mostra quem). Derrubar um projétil que ia no parceiro é
  uma **cobertura**, que vale inteira e faz subir uma joinha.

## Por dentro

- **Cartucho**: LoROM, FastROM, 1 MB, 2 KB de SRAM com bateria.
- **Código em bancos**: o cc65 só gera código para uma janela de 32 KB. O começo de cada banco de código
  (`$8000-$A7FF`) é o mesmo: o código compartilhado (o runtime do cc65, `crt0.s` e `core.c`), ligado no
  banco 0 e copiado nos outros depois do link (`tools/bancos.py`). O resto (`$A800-$FFFF`) é de cada um: o
  banco 0 com as telas e o laço da batalha (`main.c`), e **um banco para cada professor**, com o código, os
  textos e as tabelas dele. `main.c` entra num chefe por `jsl` (`far.s`), e dentro do chefe o DB é o banco
  dele. As variáveis dos chefes dividem o mesmo pedaço da RAM (`$1880-$1DFF`), porque só um joga por vez.
- **Quanto cada prova ocupa**: de 5 a 16 KB de código e textos, dos 22 KB do banco dela (a INF 281 divide o banco com o tutorial), e uns 14 KB de
  gráficos (sprites, paletas e a folha de código do fundo).
- **CPU**: a lógica do jogo em C. O que precisa ser rápido está em assembly 65816 de 16 bits
  (`src/crt0.s`): movimento e colisão de até 72 projéteis e 12 Dúvidas, montagem da OAM com rodízio
  de prioridade (para piscar em vez de sumir no limite de 32 sprites por linha), projéteis 16×16,
  sólidos (que a onda não desfaz) e inofensivos (as tochas), a onda do Ponto Extra e os escudos (a
  conferência e os brilhos, para a onda caber no quadro com o campo cheio), um segundo alvo para as Dúvidas (a
  fênix e as cinzas), disparo com o multiplicador do hardware, mira com o divisor, DMA, vblank e
  SRAM. A multiplicação e a divisão do C também usam o hardware, no lugar das rotinas do cc65.
- **Vídeo**: modo 1. BG1 é a foto do corredor do DPI (830 tiles, 5 paletas) ou o "editor de código"
  de cada prova, com código da matéria (Elixir no Lucas, SQL no Thiago, LaTeX no TCC). BG2 é o logo,
  as ligações da grade, a `<div>` (redesenhada no vblank quando muda, e posta no lugar pela rolagem),
  o vetor do chão ou as caixas, tabelas e faixas dos outros professores, escritas por uma fila que o
  vblank esvazia. BG3 é o texto (fonte 5×7 com minúsculas e os acentos do português). Cada tela
  tem a sua folha de sprites: os projéteis e o que é dela (a fênix, as peças da web, os balões, os
  losangos).
- **Professores**: 32×48, na resolução do desenho original (a grade dele é de 2 px), para os olhos e os
  óculos saírem inteiros. O que sobra na altura sai em linhas da testa, do tronco e das pernas
  (`tools/profs.py`). São seis quadros (parado, piscando, respirando, dois passos e o ataque), no
  fim do banco de cada chefe; o vblank copia o da vez para a VRAM.
- **Som**: um driver próprio para o SPC700 (`tools/spc.py` traz um mini-assembler) que toca os efeitos
  originais convertidos para BRR e sete músicas do PC: a da seleção, a das provas, a das provas
  difíceis do semestre, a da oitava, a da prova final (três trechos), a da fase secreta e a do TCC. Os .ogg (de 2 a 4 MB cada) não caberiam nos
  64 KB de RAM de áudio, então `tools/musica.py` lê as partituras de `Ferramentas/musicas/` e as reduz a
  quatro vozes (bateria, solo, baixo e arpejo). As sete ocupam 17 KB, porque cada compasso
  repetido só é guardado uma vez, e o eco é o do próprio chip.

## Como compilar

Precisa de `cc65` (2.19+) e de Python 3 com Pillow e NumPy. Os gráficos e sons são gerados a
partir de `Assets/`, na raiz do repositório:

```sh
cd snes
./build.sh          # gera build/dpibh.sfc
```

Para atualizar a ROM pronta, copie `build/dpibh.sfc` para `rom/DPI-Bullet-Hell-SNES.sfc`.

## Organização

```
snes/
  build.sh         monta a ROM (Python -> cc65 -> ca65 -> ld65 -> bancos)
  rom/             a ROM pronta
  docs/prints/     as capturas deste README
  src/
    semestre.c     o Modo Semestre: os aprendizados e as telas dele (no banco do Júlio)
    fasefinal.c    a prova final do semestre: o crash e os quatro atos do motor (no banco do Júlio)
    main.c         banco 0: título, grade, boletim, personagem, resultado e o laço da batalha
    <professor>.c  um banco cada (mauro e generico dividem um): andre, salles, ricardo, thiago, luizinho, vladimir, arroyo, julio,
                   marialucia, lucas, vitor, goulart, hugo, daniel, michel, sabrina, ferreira e
                   generico (o tutorial)
    core.c         compartilhado: o estado da batalha, a nota, os disparos, o placar, o BG2
    game.h         o que todos os bancos dividem
    prof.h         o que os professores têm em comum (andar, mirar, faixas de perigo), copiado em cada um
    crt0.s         assembly 65816: partida, vblank, DMA, OAM, SRAM, som, contas e o motor de projéteis
    far.s          a passagem de um banco para o outro
    snes.h         o que o assembly oferece ao C
  tools/
    chefes.py      a lista dos professores: banco, fases, sprites, cor e código do fundo
    curso.py       a grade: as matérias, onde fica cada losango e as regras de materias.json
    liga.py        gera o mapa de memória do link e as entradas de cada banco
    texto.py       converte os acentos dos textos em C para a fonte da ROM
    gfx.py         converte os PNGs de Assets/ para tiles, mapas e paletas do SNES
    profs.py       os quadros dos professores, em 32x48
    font.py        a fonte 5x7 com minúsculas e os acentos do português
    spc.py         o driver do SPC700, os efeitos e os instrumentos em BRR
    musica.py      reduz as partituras do PC (Ferramentas/musicas/) às quatro vozes da música
    data.py        tabelas (seno, arco-tangente, curva da nota), os textos e a tabela das matérias
    assets.py      põe cada gráfico num banco da ROM
    bancos.py      copia o código compartilhado para os bancos de código
    checksum.py    corrige a soma de verificação do cabeçalho
    retro.py       frontend libretro sem janela, para os testes
    bot.py         um jogador automático que desvia lendo a RAM
    provas.py      joga as provas com o bot e mede os quadros atrasados
    ouve.py        grava as músicas em build/musicas/ e confere as notas no som
    semestre.py    joga o Modo Semestre inteiro
    desbloqueio.py confere a grade, do cartucho vazio até o TCC
    prints.py      tira as capturas deste README
```

**Um professor novo**: uma linha em `CHEFES` (e os sprites em `ARTE`) no `tools/chefes.py`, a matéria em
`tools/curso.py` e um `src/<chave>.c` com as seis entradas (`*_begin`, `*_phase`, `*_update`, `*_draw`,
`*_event`, `*_end`). O `arroyo.c` é um bom molde.

## Testes

```sh
cd snes
python3 tools/provas.py --exame              # todas as provas, solo, no Normal
python3 tools/provas.py --exame --dupla --dificil
python3 tools/provas.py hugo --fotos 240     # uma só, com uma folha de capturas em build/provas/
python3 tools/semestre.py                    # o Modo Semestre, da abertura ao recorde (--final: com a prova final)
python3 tools/provas.py --final              # só a prova final
python3 tools/desbloqueio.py                 # a grade, a SRAM e o save antigo
python3 tools/ouve.py                        # as músicas, também em .wav, em build/musicas/
```

O bot (`tools/bot.py`) lê os projéteis e as faixas de perigo na RAM e desvia. Com `--exame`, a nota é posta
em 43 no fim da terceira fase, para o exame final entrar. Medido com ele:

- as 19 provas vão do começo ao resultado no **snes9x** e no **bsnes-mercury (accuracy)**, solo no Normal,
  com no máximo **1,3%** de quadros atrasados;
- em dupla no Difícil, no snes9x, elas também chegam ao resultado; as mais pesadas são a do Júlio (6%), a do
  Arroyo (3,6%) e a da Sabrina (3,5%), uma lentidão de leve, como nos jogos da época;
- o Modo Semestre vai da primeira à oitava prova, sozinho e em dupla. As últimas, com os agravantes e os
  aprendizados juntos, são as que mais pesam (até 8% de quadros atrasados com as provas encurtadas; na oitava inteira, em dupla, chegou a 16%);
- a prova final vai do começo ao fim, sozinho (0,8%) e em dupla (8%), nos dois emuladores;
- do cartucho vazio, passando sempre com 60, a grade abre na ordem das regras até o TCC, e a SRAM guarda o
  andamento.

## O que falta

- **Calibrar com gente jogando**: o bot vê todos os projéteis e passa em quase tudo. Falta saber se as provas
  estão fáceis ou difíceis demais para uma pessoa.
- **Hardware real**: ainda não foi testada num console. É uma LoROM simples, sem chips extras, o tipo de ROM
  que o Super EverDrive e o FXPAK Pro rodam.

### Fora de propósito

- **Matrícula e ranking**: servem para o gabinete, onde muita gente divide a mesma máquina. O cartucho é de
  uma casa só, e o save já guarda as notas.
- **O resto do Modo Semestre**: os sete poderes de cada matéria, os combos, as conexões, as horas complementares, as fases extras
  e os agravantes de cada matéria. No cartucho ficam as oito provas, doze aprendizados e a prova final reduzida,
  sem a perspectiva em 3D, as mãos nem os créditos da Fase Final.
- **Raspão, nota extra e ajuste automático da dificuldade**: ficam no PC.
- **A música acompanhando cada fase**: no PC, a do TCC e a da fase secreta mudam junto com a prova. Aqui elas
  tocam inteiras, no tempo delas.
- **Cosméticos**: a vitrine se paga com as horas complementares, que não há aqui.
