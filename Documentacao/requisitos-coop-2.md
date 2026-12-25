# Requisitos — Modo dois jogadores, parte 2: a ajuda que se vê

Escrito em 30/11/2026, depois da coleta no gabinete (18 a 26/11), antes de
escrever código. Continua o [`requisitos-coop.md`](requisitos-coop.md): a
numeração das decisões segue de onde ele parou (D16).

## 0. Por que uma parte 2

A coleta respondeu à pergunta que a medição com pilotos não alcançava (8.4 da
parte 1). As mecânicas **estruturais** funcionaram sem ninguém precisar
descobri-las: a nota única, a mira que prende em quem mais pergunta (o aluno
visado concentra 74% do tempo com a mira presa e pergunta mais, *r* = 0,80) e a
proximidade (as duplas aprovadas jogaram, em mediana, a 223 px uma da outra; as
reprovadas, a 286 px). As **explícitas**, que pedem uma ação, quase não
apareceram. Entre as 326 tentativas concluídas em dupla:

| Mecânica | Aconteceu em | Observação |
|---|---|---|
| Ponto Extra (o presente, D11) | 75% | |
| Sinal do Botão 3 (D15) | 19% | |
| Cobertura (D12) | 22% | 164 de 2.769 oportunidades (5,9%) |
| Sincronia (D14) | 13% | |
| Toca aqui (D16) | 2% das aprovadas | |

E três coisas explicam o número:

1. **Ninguém ensina.** O tutorial (INF 191) só tem etapas de solo; o que a dupla
   tem de diferente só aparece no manual e em sinais na tela que nada explica.
   O tutorial do solo mostrou o tamanho disso: na primeira tentativa da INF 110,
   a aprovação foi de 56% para 88% depois que ele entrou.
2. **Ajudar muda pouco.** Cobrir desfaz uma questão que talvez nem acertasse, e o
   prêmio some dentro da nota única: o número de coberturas não se relaciona com
   errar menos (ρ = 0,05).
3. **Nada pede ajuda.** Desviar resolve tudo — e deve continuar resolvendo. Sem
   um momento em que desviar sozinho não basta, o papel de proteger não aparece:
   o aluno livre não cobre mais que o visado (p = 0,67).

## 1. Princípios

| # | Princípio |
|---|---|
| P1 | **Desviar continua sendo o principal.** Nenhuma mecânica nova tira do aluno o que desviar já resolve. |
| P2 | **A ajuda é necessária em momentos marcados**, e não o tempo todo: o professor avisa, a dupla resolve, e resolver paga bem. |
| P3 | **Toda ajuda se vê**: antes (o que fazer), durante (está dando certo) e depois (contou). |
| P4 | **Sem palavras, e ensinado.** O que a dupla tem de diferente tem uma etapa no tutorial da dupla. |
| P5 | **O solo não muda.** Tudo aqui é da dupla; com um aluno só, o jogo é o de sempre, byte a byte (a linha de base solo não muda). |
| P6 | **Tudo se mede.** Cada mecânica nova tem colunas no `tentativas.csv` e uma `--condicao sem-...` (Experimento.h), para a próxima coleta comparar com e sem — a limitação que o texto do TCC apontou. |
| P7 | **A dupla continua levemente mais fácil** (D4), medido com um piloto que também ajuda (8.1 da parte 1 mostrou o que um piloto que não coopera esconde). |

## 2. Decisões

| # | Questão | Decisão |
|---|---|---|
| D17 | Por que a sincronia é rara | **Vira resposta**: quem gasta o Ponto Extra acende o do parceiro, com um anel que se fecha em 1,2 s; responder dentro dele é a sincronia (2.1) |
| D18 | Como ajudar passa a valer | **O medidor da dupla**: cada ajuda enche um lado de uma barra; cheia, o *estudo em grupo* (2.2) |
| D19 | Uma ajuda que salva | **O branco e o explicar**: quem erra três questões em seis segundos dá branco; o parceiro que encosta explica a matéria (2.3) |
| D20 | O que fazer quando os dois dão branco | **Um explica o outro, devagar**: juntos, se lembram em 2 s; sozinhos, cada branco passa no tempo dele (2.3) |
| D21 | Agir junto, de perto | **O fio da explicação** (2.4) e **a turma**: perto um do outro, as Dúvidas saem maiores e valem mais (2.5) |
| D22 | Um momento que pede os dois | **O trabalho em grupo**: o professor fecha um cadeado duplo, e cada metade só abre com as Dúvidas do dono (2.6) |
| D23 | Um momento em que cobrir é necessário | **A prova oral** — **retirada em 10/12/2026** (2.7): o professor cercava o aluno visado, e só o parceiro, de fora, quebrava o cerco |
| D24 | O prêmio de quem resolve | **O professor fica sem resposta**: depois do cadeado aberto, as Dúvidas valem o dobro por um tempo (2.6, 2.7) |
| D25 | Como a dupla aprende | **O tutorial da dupla**, sem palavras, na primeira partida de uma dupla em que nenhum dos dois o fez (2.8) |

Os números abaixo são o ponto de partida; os que mudarem com a medição são
corrigidos aqui, com o porquê, como na parte 1.

### 2.1 — A sincronia como resposta (D17)

Hoje a sincronia pede que os dois gastem o Ponto Extra com até meio segundo de
diferença — ou seja, que **combinem antes** ("Agora!"). Dois desconhecidos num
corredor não combinam. A resposta é mais fácil que a combinação: **quando um
aluno gasta o Ponto Extra, o do parceiro acende** — um anel dourado, que se
fecha em `PontoExtra::kJanelaDaResposta` (**1,2 s**, contra o meio segundo da
sincronia combinada), em volta do parceiro, com o Botão 2 desenhado em cima
dele. Dourado é a cor da estrela e da onda; a do aluno se confundiria com o azul
do escudo do presente, que está no mesmo lugar nesse instante. Apertar antes de o
anel fechar é a sincronia, com tudo o que ela já dava (os dois escudos e a onda
do meio dos dois). O convite só aparece para quem tem Ponto Extra e pode gastá-lo
agora: não promete o que o aluno não tem.

`--condicao sem-convite` volta ao jogo de antes: meio segundo e nenhum anel.

### 2.2 — O medidor da dupla e o estudo em grupo (D18)

**Cada ajuda enche um lado de uma barra**, logo acima da faixa da nota: a do
aluno 1 cresce da esquerda, na cor dele; a do aluno 2, da direita, na dele. **Quando
as duas se encontram**, a barra cheia acende em dourado e começa o **estudo em
grupo**:

- a onda dourada sai do meio dos dois e varre a tela;
- cada um ganha um Ponto Extra (até o máximo de sempre, três);
- por **6 s**, cada Dúvida respondida vale o **dobro**, e os dois ganham um anel
  dourado.

Depois, a barra esvazia e recomeça. O que enche, em pontos (capacidade 10):

| Ajuda | Pontos |
|---|---|
| Cobertura (D12) | 1 |
| Corte do fio (2.4) | 0,5 |
| Dúvida da turma que acerta o professor (2.5) | 0,05 |
| Sincronia (D17) | 3 |
| Explicar a matéria (D19) | 3 |
| Cadeado duplo aberto (2.6) | 3 |

Cada ajuda leva um "+" que voa do lugar dela até o lado de quem ajudou, como o
"+" do tutorial voa até a nota: ajudar vira progresso visível (a lente do
Progresso Visível), e as mecânicas se encadeiam — cobrir enche, cheio dá Ponto
Extra, Ponto Extra convida à sincronia. `--condicao sem-medidor` tira a barra e o
prêmio, e as ajudas continuam contadas.

### 2.3 — O branco e o explicar a matéria (D19, D20)

**Quem erra três questões em seis segundos dá branco** (`Branco::kErros`,
`kJanela`). De branco, o aluno:

- **não pergunta**: o Botão 1 não faz nada;
- **continua andando**, na velocidade de sempre — o branco tira a voz, não o
  controle do avatar (Emmerich e Masuch ligaram perder o controle do próprio
  personagem a menos competência e autonomia percebidas);
- **sai sozinho** em **6 s**.

O parceiro que **encosta nele** (até 90 px de centro a centro) por **0,8 s**
**explica a matéria**: o branco acaba, quem explicou solta o "valeu" (D15) ao
contrário — o coração sobe de quem foi ajudado, na cor de quem ajudou — e o
medidor ganha 3. Depois de sair do branco, explicado ou não, o aluno tem **6 s
de calma**, em que não dá branco de novo. Só na dupla: sozinho não há quem
explique, e o branco seria só castigo.

**Como o aluno sabe o que aconteceu e como voltar** — o que a revisão do autor
pediu, e sem palavras:

| Quem | O que vê |
|---|---|
| O de branco | Fica cinza; uma nuvem com um "?" rabiscado em cima dele; o Botão 1 desenhado e riscado; e um **anel que se esvazia** em volta dele — o tempo que falta para passar sozinho |
| O parceiro | Uma **linha tracejada** dele até o colega, na cor do colega, e um anel pulsando em volta do colega: "vem aqui" |
| Os dois, explicando | Um segundo anel, na cor de quem explica, que **se enche** enquanto os dois estão juntos |

E a primeira vez que se vê tudo isso é no tutorial da dupla (2.8), numa etapa em
que o branco é provocado de propósito.

**Os dois de branco (D20).** Ninguém de cabeça fresca para explicar — mas dois
colegas de branco, juntos, se lembram da matéria **devagar**: encostados um no
outro por **2 s**, os dois saem do branco. Separados, cada um espera o seu. A
dupla nunca fica sem saída (o branco sempre passa sozinho), e o momento mais
tenso do jogo vira um convite a se aproximar, em vez de um castigo duplo.

`--condicao sem-branco` tira o branco; os erros seguidos continuam contados.

### 2.4 — O fio da explicação (D21)

Com **os dois segurando o foco** (Botão 4) **e a até 300 px um do outro**, uma
linha liga os dois, com uma cor de cada lado. **Uma questão que pode ser desfeita
(o contorno vermelho) e cruza a linha é desfeita** — a mesma regra de sempre do
contorno, que agora vale também para o fio. Cada corte enche 0,5 do medidor. O
preço é o do foco: os dois andam devagar. É o foco, que no solo é só precisão,
ganhando um sentido de dupla; e é a posição dos dois virando defesa.

**O contorno vermelho quer dizer uma coisa só, em toda fase: o tiro desfaz, e o
fio também.** Os dois usam a mesma regra (`Destrutivel::Pode`), e o fio vale
como um golpe: no que tem resistência (os blocos da pilha do Salles, que pedem
dois ou três tiros), ele é um deles, uma vez por projétil. Isso vale também para
o que está num posto — a pilha, as chaves e a árvore do Salles, os alvos do TCC,
os agentes do Júlio, as instruções e as placas do Ricardo: o tiro sempre os
desfez, e o fio, na primeira versão, os pulava. E o contrário também vale: nada
sem contorno vermelho é desfeito pelo fio. A única coisa que o fio faz fora do
vermelho é o que o tiro também faz ali — acender as letras dos créditos do Lucas
Ferreira, que são de enfeite e não têm contorno.

**O fio vai de borda a borda**, e não de centro a centro: começa
`Juntos::kPontaDoFio` (24 px) para dentro de cada aluno, e os dois encostados
(a até 48 px) não têm fio — estão de turma. Na primeira versão, de centro a
centro, a ponta do fio ficava dentro do corpo do aluno, e a questão mirada nele,
rápida, entrava no fio no mesmo quadro em que chegava ao aluno: as colisões olham
o fio antes, e o fio virava um escudo em cima de cada um. Na Sabrina, com os dois
parados e em foco, foram 21 cortes em 45 s, todos na ponta, em cima do aluno
mirado. De borda a borda, a questão mirada num aluno chega nele antes, e o fio
fica sendo o que se quer: uma rede **entre** os dois (3 cortes no mesmo teste,
no meio do fio).

**Em toda fase o fio tem o que desfazer** — sem aviso, sem texto: a dupla
descobre sozinha. Na dupla, parte do que o professor lança ganha o contorno
vermelho (o campo `"fio"` de um ataque em `fases.json`: todo projétil dele, ou
um em cada N), e é sempre algo que, no assunto da aula, é sobra, ruído, erro ou
ligação: o confete do `if`, os balões que sobem do vetor, a varredura do
`SELECT`, os cacos do `DELETE`, o produto cartesiano que a junção filtra, o
`TypeError`, as lascas da pilha, os registradores em 1 do clock, a corrente do
semáforo, o rascunho do TCC, o cerco do deadlock, o ruído do MaVIlab. E vem por onde o
tiro não resolve e o fio resolve: em fileira, em cortina, em anel, em chuva, de
lado ou de baixo — a Dúvida sobe reta, o fio é deitado e pega muitos de uma vez.
O incentivo é indireto: cada corte enche o medidor (e o estudo em grupo vem
antes), o vermelho também come a Dúvida que ia no professor (o fio limpa o
caminho de graça), e o que o fio desfaz não machuca ninguém. Sozinho, nada
muda: a marca só vale com os dois (`Battle::FioNaDupla`), e a linha de base
solo fica idêntica. Três fases têm o alvo no código, porque o que se desfaz
ali não é um projétil comum:

- **o Hanói do Arroyo**: parte das contas do disco **no ar** fica vermelha; a
  conta lascada (pelo fio ou pelo tiro) fica de fora até o disco pousar — ele
  atravessa o campo com o buraco, e pousa inteiro;
- **a câmera escura do Michel**: o fio tapa a luz — a imagem desfeita leva o
  objeto da cena junto, e a imagem não volta;
- **os créditos do Lucas Ferreira**: as letras sobem pelo campo inteiro, e o fio
  acende as que cruza, como o tiro — cada letra paga uma vez, e enche o medidor
  sem contar como questão desfeita.

Um teste (`test_arquivos_de_dados.cpp`) confere que toda fase de todo chefe tem,
na dupla, o que o fio desfazer.

**A medida** (`--jogadores 2 --em-foco --imortal --estado F`, cada fase
sozinha, 20 s): com os dados de antes, o fio cortava em 7 das 72 fases — as que
já tinham contorno vermelho (Salles, Maria Lúcia, Arroyo, Goulart, Sabrina).
Agora corta em 70, de 1 ou 2 a uns 20 cortes por fase. As duas que não marcam
corte são do Lucas Ferreira, e por motivo do piloto, e não da fase: na de
plataforma o piloto não segura os dois lado a lado, e nos créditos ele corre
atrás da letra mais perto, e os dois se afastam além do alcance (as letras
acesas pelo fio aparecem na nota, e não em `FIO cortes`). Atirando sem parar, a
dupla derruba boa parte do vermelho antes de ele chegar ao fio; sem atirar, o
fio pega mais. As frações (`"fio": N`) foram ajustadas por essa medida: nenhuma
fase passa de uns 25 cortes, para o medidor não encher sozinho.

**Quem joga para quebrar o vermelho não fica protegido demais?** Como o
vermelho da dupla também para o tiro, a pergunta é se a dupla que atira — e,
mais ainda, a que caça o vermelho — passa a apanhar pouco. A medida: as 72
fases, a dupla sem foco e atirando, `--imortal`, 20 s, sementes 11 a 13, com os
dados de antes e os de agora, em três pilotos — o `segue` (embaixo do professor,
sem desviar, como na linha de base), o `esquiva` (desvia) e o `caca` (desvia e
vai para baixo do vermelho mais perto, `--piloto caca`). Somando as 72 fases:

| Piloto | Acertos sofridos (antes → agora) | Nota média | Acertos no professor, por fase |
|---|---|---|---|
| `segue` | 639 → 547 (−14%) | 60,4 → 60,5 | 166 → 152 |
| `esquiva` | 147 → 108 (−26%) | 65,5 → 65,3 | 118 → 107 |
| `caca` | 144 → 119 (−17%) | 64,2 → 62,4 | 108 → 84 |

Caçar não compensa: o `caca` apanha quase o mesmo que o `esquiva` e tira nota
menor, porque o vermelho come as Dúvidas que iriam no professor. A dupla que
atira apanha menos, e acerta menos na mesma medida, e a nota fica onde estava.
A primeira versão tinha fases que ficavam de graça para quem atira embaixo do
professor — um ataque mirado inteiro de vermelho (`"fio": 1`) morria todo no
tiro: no `segue`, o Vladimir 3 ia de 9 acertos a 0, o Júlio 2 de 5 a 0, o Lucas
3 de 10 a 2, o Vitor 3 de 7 a 2; e o Thiago 1 e o Júlio 1 ficavam mais fáceis
nos três pilotos. Doze frações de onze fases foram reduzidas (em geral de 1
para 3), e essas fases voltaram para perto do que eram (Vladimir 3: 5; Júlio 2:
5; Lucas 3: 9; Vitor 3: 6), com o fio ainda cortando nelas. O que sobra são
diferenças de um ou dois acertos em fases quase deterministas para o piloto:
no clock do Ricardo, o `esquiva` vai de 7 a 0–4 com um registrador em quatro
marcado, de volta a 7 com um em oito e a 1–3 com um em dois — depende de qual
registrador está vermelho no momento exato em que ele seria pego.

`--condicao sem-fio` tira a linha; o tempo com os dois em foco e perto continua
medido.

### 2.5 — A turma (D21)

**A até 70 px um do outro, os dois perguntam como turma**: cada Dúvida sai
maior, com as duas cores, e vale **1,5 vez**. É o que os dados já diziam (as
duplas que jogam perto passam mais) virando regra visível — com o preço
natural de dois alvos juntos, que uma rajada mirada pega de uma vez. Cada Dúvida
da turma que acerta o professor enche **0,05** do medidor. A primeira conta, 0,5,
era a de uma ajuda rara, mas a turma é de toda hora: com os dois pilotos juntos
foram uns 6 acertos da turma por segundo, e a 0,5 o medidor enchia a cada 3 s —
o estudo em grupo não acabava nunca. A 0,05, juntos o tempo todo e acertando sem
parar, ele enche em uns 30 s: a turma ajuda, e o medidor continua sendo o das
ajudas.

Na primeira ideia, duas Dúvidas que se encostassem no ar virariam uma só, mas a
Dúvida sobe a 1.600 px/s e sai a cada 0,12 s: duas do mesmo instante quase nunca
se encontram. A regra pela distância entre os alunos acontece sempre que eles
estão juntos, e se vê.

`--condicao sem-turma` tira a Dúvida da turma; o tempo perto continua medido.

### 2.6 — O trabalho em grupo: o cadeado duplo (D22, D24)

**Em dupla, o professor às vezes fecha um cadeado duplo** em volta de si: a
metade esquerda na cor do aluno 1, a direita na do aluno 2, cada uma com oito
marcas (doze no Difícil). Enquanto ele está fechado, o professor não ouve
ninguém — **cada metade só abre com as Dúvidas do dono**, e cada Dúvida acende
uma marca. Quem está livre também precisa perguntar.

- **Aberto a tempo** (8 s), o cadeado estoura, e o professor **fica sem resposta**
  por **5 s**: cada Dúvida respondida vale o dobro (D24). O medidor ganha 3.
- **Não abriu**: o cadeado se desfaz sozinho, sem prêmio — a dupla só perdeu o
  tempo em que não pontuou.

A Dúvida que bate na metade do outro murcha, como a que bate num professor
blindado: o sinal que o jogo já usa para "esta não conta". A que bate na própria
metade já toda acesa também murcha: não há mais o que acender ali.

Na implementação (`Regras/Cadeado.h`, `MomentosDaDupla`):

- o cadeado é um círculo de `Cadeado::kFolga` (36 px) além do corpo do
  professor, e fica entre as Dúvidas e ele: nas colisões, depois das Dúvidas que
  desfazem questões e antes do acerto no professor. A metade é a do lado em que a
  Dúvida chega, à esquerda ou à direita do centro dele;
- as marcas acendem de baixo para cima, por fora do anel; por dentro, um arco
  fino mostra o tempo que falta; em cima, o desenho de um cadeado;
- o cadeado não fecha com o clone do professor em campo (dois corpos, um
  cadeado só não faria sentido);
- **com o cadeado fechado, o professor para no lugar** — e continua atacando.
  A medida com o piloto parceiro mostrou por quê: na Sabrina (INF 491), no
  Difícil, a dupla fechava a prova com 26 e, sem o cadeado, com 62. Das 123
  Dúvidas que bateram nele, 74 foram na metade do outro, com os dois cada um do
  seu lado. A Dúvida leva uns 0,3 s até o cadeado, e a professora, andando a
  230 px/s, levava as metades uns 70 px nesse tempo: quem estava 50 px à direita
  do centro acertava a metade da esquerda. Parado, o cadeado é o que se vê — as
  metades ficam embaixo de quem é dono delas.

### 2.7 — A prova oral (D23), retirada; o professor sem resposta (D24)

**A prova oral saiu do jogo em 10/12/2026.** Era um cerco de dezesseis peças
que fechava em volta do aluno visado: as Dúvidas dele passavam sem quebrá-lo, e
só as do parceiro, de fora, abriam a brecha por onde ele saía; preso quando o
cerco fechava, ele perdia duas questões. Saiu por decisão de design, e com ela
o que só existia para ela: `Regras/Cerco.h`, a etapa da oral no tutorial da
dupla (2.8), a ajuda "cerco quebrado" do medidor (2.2), a causa "prova oral" na
devolutiva, os sons `cerco.wav` e `oral.wav`, as setas da prova no desenho sobre
os alunos, a parte dela no piloto parceiro (3) e a condição `sem-cerco`, que,
como qualquer nome que o jogo não conhece, agora é ignorada e dita no log. As
colunas dela no `tentativas.csv` ficaram, sempre vazias, para os arquivos já
coletados continuarem no formato 6 (3). A segunda fase regular, que era a dela,
ficou sem momento; a terceira, que sorteava entre os dois, tem o cadeado em
metade das provas.

**O professor sem resposta** é um anel dourado em volta dele, que se esvazia em
5 s, e um "×2" ao lado — ao lado, e não em cima: o professor vive no alto da tela,
e em cima o "×2" saía dela. Ele não se soma ao estudo em grupo: com os dois
valendo, cada Dúvida vale o dobro, e não o quádruplo.

**Quando o cadeado acontece.** Sempre na primeira fase regular e, em metade das
provas, na terceira (nunca na segunda nem no exame), sorteado da semente da
prova (Variacao.h), a partir dos 6 s da fase. As fases extras do Modo Semestre
(a quarta e a quinta) seguem a regra da terceira, cada uma com o sorteio dela.
Não acontece no TCC (o Hugo tem o escudo dele), na INF 216 (o Lucas Ferreira
mexe no próprio jogo) nem no tutorial. O aviso é o de sempre: o contorno do
cadeado pisca meio segundo antes de valer.

O instante é `Momentos::kComeco` (6 s) mais até `Momentos::kFolga` (3 s)
sorteados, e cada volta da luta (ela volta à primeira fase depois da final)
sorteia de novo. Quem decide quais matérias têm os momentos são as marcas que a
matéria já tem em `materias.json` — `orientacao` (o TCC), `secreta` (a INF 216)
e `tutorial` —, e não uma lista de códigos. O momento só começa com a luta
correndo, os dois em campo e de cabeça fresca (ninguém de branco), o professor
sozinho e descongelado, e nada valendo; senão, espera, quadro a quadro, até a
fase acabar. O relógio da fase para com o professor congelado, como o da própria
fase.

`--condicao sem-cadeado` o tira; o resto da prova não muda.

### 2.8 — O tutorial da dupla (D25)

A primeira partida de uma dupla em que **nenhum dos dois** fez o tutorial da
dupla passa por ele, sem palavras, com o professor genérico da INF 191. Quem é
novo faz o tutorial de sempre e, em dupla, o da dupla logo em seguida, na mesma
prova; quem já jogou sozinho faz só o da dupla. Fica na ficha dos dois como uma
atividade (`dupla@tutorial`), como a revelação da secreta, e o visitante não
grava. Se um dos dois já o fez, a dupla vai direto às matérias: quem sabe
ensina o colega jogando, e ninguém repete o tutorial. (Antes bastava um dos
dois não o ter feito; quem já sabia passava por ele de novo a cada colega
novo.) A regra é `Sessao::PrecisaDoTutorialDaDupla`, com testes. O visitante
não pede o tutorial nem conta como quem o fez: dois visitantes não o veem, e
uma matrícula nova com um visitante o vê.

| Etapa | O que ensina | Passa quando |
|---|---|---|
| O presente | O Ponto Extra é do parceiro: com a estrela na mão, o Botão 2 em cima, e um tracejado até o colega | um presente dado |
| A resposta | O anel do convite (D17) acende no parceiro, com o Botão 2 | uma sincronia |
| O branco | O professor provoca o branco num aluno; no outro, a linha até o colega | uma explicação |
| Juntos | Os dois Botões 4 e a linha entre os dois; a chuva de questões desfeitas que cruzam o fio | três cortes |
| O trabalho | O cadeado duplo, com o Botão 1 e uma seta de cada aluno até a sua metade | o cadeado aberto |
| A festa | O medidor, que encheu ao longo das etapas, solta o estudo em grupo; os dois Botões 3 e os avatares de mão erguida | o toca aqui, ou 6 s |

Cada etapa acaba antes do tempo quando a dupla já mostrou o que ela ensina, como
no tutorial do solo.

Na implementação (`Attacks/TutorialDaDupla.h`, no `Generico`):

- as etapas têm, no máximo, 3, 14, 14, 16, 16, 16, 6 e 6 s (a chegada, as seis
  e o fim), e nenhuma passa antes de 3 s, para o desenho dela ser visto. O
  professor puxa o momento de cada uma (o branco, o cadeado) 1 s depois
  de ela começar, e de novo a cada vez que a dupla não consegue, até a etapa
  acabar; o momento de uma etapa não invade a seguinte;
- o presente e a resposta dão um Ponto Extra a quem não tem, e de novo 1,5 s
  depois de cada gasto: a dupla pode tentar quantas vezes quiser;
- a etapa juntos tem a chuva vermelha dela (`fio`, a `BolaDoFio` de
  `generico/projeteis.json`, com o contorno de sempre); as outras, uma garoa
  rala (`garoa`), para haver o que desviar;
- a festa solta o estudo em grupo cheio ou não, e o toca aqui é o de sempre:
  os dois Botões 3 juntos (`Comunicacao::Juntos`), que agora valem na batalha
  também;
- o que a dupla fez vem da batalha (`Battle::Feitos`), e o professor pede o que
  precisa por ela (`ProvocarBranco`, `FecharOCadeadoAgora`,
  `SoltarOEstudoEmGrupo`). No tutorial os momentos nunca
  saem do sorteio: só os que ele pede;
- a entrada: `Game::IrParaASelecao` leva ao tutorial quem é novo (a parte de
  sempre) e a dupla em que alguém com matrícula ainda não tem `dupla@tutorial`
  (a parte da dupla) — as duas, uma depois da outra, na mesma prova. O
  visitante não pede o tutorial, como não pede o de sempre: no gabinete, cada
  partida de dois visitantes seria um tutorial inteiro; ele o faz junto com o
  colega que pede. No fim (ou abandonado
  pela pausa), a atividade vai para a ficha dos dois, e o manual abre nas páginas
  **Em dupla** (`"mostrar": "dupla"` em `como-jogar.json`), com o Ponto Extra, o branco,
  o medidor, a turma, o fio e o cadeado, cada um com a sua imagem.

Com os pilotos da simulação (`--batalha 17 --jogadores 2 --tutorial dupla`), o
branco e o cadeado passam antes do tempo — o piloto parceiro sabe
fazê-los —, e o presente, a resposta, o fio e a festa passam pelo tempo, porque
o piloto não gasta Ponto Extra, não segura o foco nem dá sinal.

## 3. A medição

O `tentativas.csv` passa ao **formato 6**, com as colunas no fim (dados-das-tentativas.md):

| Coluna | Nível | O que conta |
|---|---|---|
| `convites` | tentativa | quantas vezes o anel da resposta acendeu (D17) |
| `estudos_em_grupo` | tentativa | quantas vezes o medidor encheu (D18) |
| `cadeados`, `cadeados_abertos` | tentativa | os cadeados duplos que o professor fechou, e os abertos a tempo (D22) |
| `cercos`, `cercos_quebrados` | tentativa | as provas orais, e as que o aluno passou (D23); vazias desde que ela saiu (2.7) |
| `brancos` | aluno | as vezes que ele deu branco (D19) |
| `explicacoes` | aluno | as vezes que ele explicou a matéria ao colega (D19, D20) |
| `cortes_do_fio` | aluno | as questões que o fio desfez enquanto ele segurava o foco (D21) |
| `duvidas_da_turma` | aluno | as Dúvidas da turma dele que acertaram o professor (D21) |
| `pecas_do_cerco` | aluno | as peças do cerco do colega que ele quebrou (D23); vazia desde que a prova oral saiu (2.7) |

E as condições: `sem-convite`, `sem-medidor`, `sem-branco`, `sem-fio`,
`sem-turma` e `sem-cadeado` (e `sem-cerco`, até a prova oral sair).

**O piloto parceiro.** O piloto que segue o professor não coopera, e por isso a
medição da dupla com pilotos media a dupla errada (8.1 da parte 1). Ele ganha um
modo de dupla: quando o colega está de branco, vai até ele. Com isso, a linha de
base da dupla volta a dizer se a
dupla está "levemente" mais fácil (P7).

Na implementação (`Simulacao::AlvoNaDupla`), o piloto parceiro decide, nesta
ordem:

1. de branco: vai até o parceiro (que explica, ou os dois se lembram juntos);
2. com o parceiro de branco: vai até ele;
3. senão, cada um para o seu lado do professor, a `Simulacao::kLadoNaDupla`
   (50 px) do x dele — o aluno 1 à esquerda, o 2 à direita. É o que mais muda a
   medida: antes os dois seguiam o mesmo x e andavam colados, sempre de turma, e
   a linha de base media a dupla empilhada. A 100 px um do outro, os dois ainda
   acertam o professor (as Dúvidas sobem retas), cada um na sua metade do
   cadeado, mas não são turma (70 px) nem estão ao alcance da explicação (90 px)
   sem ir até lá.

O objetivo do TCC e o lugar da etapa são lugares exatos: lá o piloto não se
desvia. O piloto continua sem segurar o foco e sem gastar Ponto Extra, então o
fio, o presente e a sincronia ficam fora da medida — eles só aparecem com gente.

### 3.1 — A medida (P7)

Esta medida é de antes de a prova oral sair (2.7): ela estava entre as
mecânicas ligadas e desligadas. A linha de base da dupla foi regravada sem ela.

As 34 batalhas da dupla da linha de base (as mesmas sementes), com o piloto
parceiro, de dois jeitos: com tudo, e com as sete mecânicas da parte 2
desligadas (`--condicao sem-convite,sem-medidor,sem-branco,sem-fio,sem-turma,sem-cadeado,sem-cerco`).
Cada uma contra a batalha do solo da mesma matéria, que a parte 2 não muda.
A coluna "antes da parte 2" é a linha de base da dupla de antes do incremento 3,
com os dois pilotos colados.

**Normal** (nota final; a semente de cada matéria é a da linha de base)

| Matéria | Solo | Dupla antes da parte 2 (colada) | Parceira, sem a parte 2 | Parceira, com a parte 2 |
|---|---|---|---|---|
| INF 110 | 74,5 | 77,9 | 74,9 | 84,0 |
| INF 213 | 85,1 | 89,7 | 78,4 | 84,7 |
| INF 250 | 81,1 | 88,8 | 81,2 | 89,3 |
| INF 220 | 88,2 | 91,8 | 90,5 | 99,3 |
| INF 340 | 77,1 | 83,1 | 74,1 | 77,8 |
| INF 331 | 82,5 | 89,5 | 76,5 | 84,5 |
| INF 420 | 67,1 | 85,9 | 78,4 | 83,1 |
| INF 221 | 63,3 | 88,0 | 83,4 | 89,7 |
| INF 321 | 82,2 | 89,9 | 78,6 | 84,0 |
| INF 310 | 68,9 | 79,3 | 81,7 | 86,9 |
| TCC | 94,2 | 97,8 | 88,4 | 85,6 |
| INF 332 | 79,8 | 87,8 | 76,1 | 84,0 |
| INF 451 | 63,2 | 69,1 | 65,6 | 68,5 |
| INF 425 | 75,5 | 85,7 | 74,4 | 78,0 |
| INF 429 | 35,0 | 64,9 | 81,4 | 81,9 |
| INF 491 | 4,0 | 65,6 | 74,9 | 82,0 |
| INF 216 | 0,0 | 0,0 | 0,0 | 0,0 |
| **Dupla − solo**, média nas 16 com batalha | | +13,1 (mediana +7,7) | +8,9 (mediana +0,2) | +14,4 (mediana +6,8) |

O efeito das mecânicas da parte 2, com o mesmo piloto parceiro (com − sem): +5,5 (mediana +5,8); de +0,0 a +9,1.

**Difícil** (nota final; a semente de cada matéria é a da linha de base)

| Matéria | Solo | Dupla antes da parte 2 (colada) | Parceira, sem a parte 2 | Parceira, com a parte 2 |
|---|---|---|---|---|
| INF 110 | 0,0 | 62,6 | 63,1 | 66,2 |
| INF 213 | 70,2 | 79,7 | 64,3 | 72,3 |
| INF 250 | 77,1 | 82,6 | 71,4 | 85,9 |
| INF 220 | 73,4 | 78,5 | 76,5 | 83,5 |
| INF 340 | 65,2 | 83,9 | 73,3 | 76,4 |
| INF 331 | 0,0 | 70,3 | 31,3 | 62,8 |
| INF 420 | 31,3 | 70,8 | 73,0 | 74,1 |
| INF 221 | 67,0 | 81,1 | 73,5 | 81,0 |
| INF 321 | 33,4 | 74,5 | 64,6 | 85,6 |
| INF 310 | 33,9 | 70,8 | 67,5 | 70,6 |
| TCC | 0,0 | 94,4 | 0,0 | 83,8 |
| INF 332 | 64,4 | 83,3 | 73,0 | 72,6 |
| INF 451 | 36,0 | 71,0 | 69,3 | 68,0 |
| INF 425 | 30,9 | 79,2 | 71,1 | 66,1 |
| INF 429 | 0,0 | 0,0 | 48,8 | 75,3 |
| INF 491 | 0,0 | 5,8 | 55,9 | 65,2 |
| INF 216 | 0,0 | 0,0 | 0,0 | 0,0 |
| **Dupla − solo**, média nas 16 com batalha | | +25,7 (mediana +18,8) | +24,6 (mediana +31,3) | +32,7 (mediana +33,5) |

O efeito das mecânicas da parte 2, com o mesmo piloto parceiro (com − sem): +8,1 (mediana +5,1); de -5,0 a +31,4.

**O que a parte 2 faz, sozinha: uns poucos pontos.** Com o mesmo piloto, ligar
as mecânicas novas sobe a dupla **5,5 pontos no Normal** (mediana 5,8, de 0 a
9,1 nas dezesseis matérias com batalha) e **8,1 no Difícil** (mediana 5,1). No
TCC, que não tem o cadeado nem a prova oral, a dupla fica 2,8 abaixo no Normal. É o "levemente"
de D4: a parte 2 deixa a dupla mais diferente sem deixá-la muito mais fácil.
Os casos de muito mais (a INF 331 e a INF 429 no Difícil, +31 e +27) são de
duplas que, sem ela, reprovavam ou passavam raspando: o cadeado aberto e a
prova oral passada deixam o professor sem resposta, e isso decide a prova.

**O que não é da parte 2: o tamanho da diferença para o solo.** A dupla já
terminava 13 pontos acima do solo no Normal e 26 no Difícil antes da parte 2.
Quase tudo isso é do piloto: o do solo não desvia, e no Difícil reprova em
cinco das dezesseis matérias com zero. A conta da dupla contra o solo mede o
piloto, e não gente; quem diz se, com gente, a dupla ficou só "levemente" mais
fácil são os dados do gabinete, agora com as colunas da parte 2 (formato 6,
`dados-das-tentativas.md`).

**O piloto colado media a dupla errada**, como a parte 1 já tinha visto (8.1):
com a parte 2, ele fechava 26 pontos acima do solo no Normal (e 48 no Difícil),
porque andava sempre de turma; o parceiro, cada um do seu lado, fecha 14 (e 33).
E sem a parte 2 o parceiro fica perto do solo no Normal (mediana +0,2): a dupla
que se espalha não ganha nada de graça.

**A medida achou um defeito**, e ele foi corrigido antes de fechá-la: na
Sabrina, no Difícil, o cadeado tirava 30 pontos da dupla, porque andava com a
professora e as metades escorregavam para baixo do aluno errado (2.6). Com o
professor parado enquanto o cadeado vale, a mesma dupla passa.

O que fica de fora: o piloto não segura o foco, não gasta Ponto Extra e não dá
sinal, então o fio, o presente, a sincronia e o toca aqui não entram na conta.

## 4. Riscos

| Risco | O que se faz |
|---|---|
| A dupla ficar fácil demais (o dobro do cadeado e do estudo em grupo) | Medir com o piloto parceiro; o alvo é o de D4: uns poucos pontos acima do solo |
| O branco virar espiral (errou, não pergunta, erra mais) | Ele não aumenta a perda; passa sozinho em 6 s; 6 s de calma depois |
| Poluir a tela | Nada novo fica na tela o tempo todo: o medidor é uma linha fina sobre a faixa; o resto aparece só no momento dele |
| Um professor em que o cadeado não combina | Ficam de fora o TCC, a INF 216 e o tutorial; os outros cabem, porque o cadeado é do campo, e não do chefe |

## 5. Plano de incrementos

Cada incremento com os testes da camada pura, a linha de base (a solo intacta;
a dupla regravada quando a mecânica muda o que o piloto faz, conferindo quanto)
e um commit próprio.

1. **A sincronia como resposta** (D17) — `PontoExtra`, o anel em `DesenhoSobreOsAlunos`.
2. **O medidor e o estudo em grupo** (D18) — `Regras/Ajuda.h`, alimentado pelo que já existe (cobertura, sincronia).
3. **O branco e o explicar** (D19, D20) — `Regras/Branco.h`.
4. **O fio e a turma** (D21) — `Regras/Juntos.h`.
5. **O cadeado e o cerco** (D22, D23, D24) — `Regras/Cadeado.h`, `Regras/Cerco.h`, e o plano dos momentos (`Regras/Momentos.h`). O cerco saiu depois (2.7).
6. **O piloto parceiro** (P7) — e a medição da dupla de novo.
7. **O tutorial da dupla** (D25) e o manual.
8. **A pesquisa** — o formato 6, as condições e `dados-das-tentativas.md`.
