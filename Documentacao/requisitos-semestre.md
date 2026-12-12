# Requisitos — Modo Semestre

Escrito em 12/12/2026, antes do código do modo. A branch base é
`feat/modo-semestre`; cada sistema da seção 3 sai dela numa branch própria e
volta para ela, e só a base vai para a master, quando o modo estiver de pé.

## 0. A ideia

Um modo quase *roguelike*: **seis matérias seguidas**, e o aluno sai de cada uma
mais forte.

- As **três primeiras** são a prova de sempre, sorteadas entre as mais fáceis da
  linha de base.
- As **três últimas** sobem rápido: matérias mais difíceis e, por cima da prova
  de sempre, **agravantes** — mecânicas a mais, ligadas ao tema da matéria, que
  enchem a tela de tiros (muitos, e lentos, como num *touhou*) e apertam o
  espaço do aluno.
- Depois de cada matéria aprovada o aluno **escolhe um aprendizado**: um poder
  de movimento, de tiro ou de defesa. Um dos três da escolha é sempre o da
  matéria que ele acabou de passar: o jogo dele ganha um conceito dela, como se a
  tivesse aprendido. Ele chega às três últimas com três poderes e continua
  juntando.
- O aluno tem de se sentir cada vez mais poderoso, e o desafio tem de
  acompanhar.
- O modo só abre para quem passou na matéria secreta (INF 216) pelo menos uma
  vez.

O fio da história já existe: na prova 7 da INF 216 (`TresPoderes`), o professor
de Jogos Digitais enfia um sistema de poderes no jogo — três cápsulas, o aluno
escolhe uma. Quem passa nele ganha o semestre, em que esse sistema vale de
verdade.

## 1. Princípios

| # | Princípio |
|---|---|
| P1 | **O jogo de sempre não muda.** Fora do semestre tudo é byte a byte o de antes: a linha de base não muda com nada deste modo. |
| P2 | **Todo poder muda o jeito de jogar**, e não só uma conta: ele se vê, e pede uma decisão (quando focar, onde ficar, quando soltar). Até os de defesa. |
| P3 | **Todo poder é do curso**: os de matéria trazem um conceito dela; os do campus, a vida no curso. Nenhum é genérico (tiro duplo, leque, escudo). |
| P4 | **O desafio acompanha, e isso se mede**: a curva do semestre sai de pilotos que escolhem aprendizados (S10), como a do resto do jogo sai da linha de base. |
| P5 | **Reaproveitar antes de criar**: o motor dos poderes do aluno da INF 216, os poderes dos orientadores do TCC, o impulso do foco, a prévia animada da escolha do orientador (seção 3). |
| P6 | **O semestre se registra à parte**: ele não mexe no curso do aluno (recordes, reprovações, ajuste), e as tentativas dele vão marcadas para a análise. |
| P7 | **Aos poucos**: cada sistema numa branch, e cada passo testado ou jogável sozinho. |
| P8 | **Cada poder tem a sua cara**: a forma do efeito é o conceito, e ela se lê no meio dos tiros sem esconder nenhum (seção 5.1). |

## 2. Decisões

As marcadas como **proposta** são o ponto de partida do código, e mudam fácil:
quase todas moram em `Assets/semestre.json` ou numa constante.

| # | Questão | Decisão |
|---|---|---|
| D1 | Quem abre o modo | **Aprovado numa matéria secreta** (a INF 216), sozinho ou em dupla, em qualquer nível, pelo menos uma vez (`Semestre::Liberado`). "Concluir" aqui é passar, com 60 |
| D2 | Quantas matérias | **Seis**: três de aquecimento e três que sobem rápido |
| D3 | As três primeiras | **Proposta**: sorteadas entre as seis mais fáceis da linha de base (seção 6), sem repetir, da mais fácil para a mais difícil, no Normal e sem agravante. Para serem sempre as mesmas, basta deixar três no grupo |
| D4 | As três últimas | **Proposta**: uma de cada grupo — médias, difíceis e as optativas —, no Difícil, com agravante 1, 2 e 3. O nível e o agravante de cada etapa estão no arquivo |
| D5 | Reprovar | **Proposta**: reprovar uma matéria encerra o semestre. A repescagem de cada prova (a fase final, entre 40 e 60) continua sendo a segunda chance |
| D6 | A nota de cada matéria | **Proposta**: começa em 40, como sempre. A alternativa — a nota passar de uma prova para a outra, como vida — fica para depois da medição |
| D7 | O resultado do semestre | **Proposta**: quantas foram aprovadas e o CR (a média das notas tiradas, a reprovada inclusive) |
| D8 | Quando se ganha poder | **Proposta**: um aprendizado por matéria aprovada, escolhido entre três cartas. Uma é o da matéria que acabou de ser aprovada; as outras duas vêm do resto do catálogo (seção 5), de tipos diferentes quando der. São cinco escolhas no semestre inteiro |
| D9 | Repetir um aprendizado | **Proposta**: melhora o que já tem (nível 2, nível 3), em vez de ocupar outro lugar |
| D10 | O Botão 3 | **Proposta**: no solo, fora do TCC, ele não faz nada hoje. No semestre ele solta o **especial**: um poder de orientador (`Poder.h`), que carrega com acertos e com o tempo, como no TCC |
| D11 | O semestre e o curso | **Proposta**: as provas do semestre não mudam recorde, reprovação, ajuste, menções das matérias nem a prova da semana. O semestre tem o recorde e o ranking dele |
| D12 | Dupla | **Proposta**: primeiro só o solo. Os dados já nascem por aluno, para a dupla entrar depois (cada um com os seus aprendizados) |
| D13 | No gabinete | **Proposta**: a escolha entre as provas tem tempo (parado, escolhe sozinho), e o semestre largado pela ociosidade conta como abandonado |

## 3. Os sistemas

Cada sistema diz o que já existe e onde ele entra.

### S1. As regras do semestre — *feito na base*

O que é puro e decide o resto: quem abre o modo (D1), o plano das seis provas e
o andamento (D5, D7).

- `Source/Curso/Semestre.h`: `Liberado`, `LerRegras`, `Plano` e `Andamento`.
  Não conhece Game nem SDL.
- `Assets/semestre.json`: os grupos de matérias (da mais fácil para a mais
  difícil) e as seis etapas (grupo, nível, agravante).
- O plano sai de uma semente (`Variacao::Sorteio`), como cada luta: a mesma
  semente, o mesmo semestre — para a simulação e para um ranking de "semestre da
  semana", se um dia ele existir.

### S2. A entrada e o caminho entre as provas — *feito no esqueleto*

- **A porta**: a escolha da dificuldade (`EscolhaDaDificuldade`) ganha uma
  terceira resposta, a faixa **MODO SEMESTRE** embaixo dos dois cartões, quando
  `Game::SemestreLiberado` vale: um aluno só (D12) que já passou numa secreta
  (D1). Ela ficou ali, e não na seleção de fases, porque aquela tela já pergunta
  "Como você vai encarar o semestre?", e o semestre é uma terceira resposta, com
  a curva dele (D3, D4); a seleção de fases é uma grade de matérias, com os
  quatro botões ocupados. A revelação do dia em que o modo abre (como a da
  secreta, `Curso/Revelacao.h`) fica para depois.
- **O caminho**: o `Game` guarda o `Andamento` e o nível de antes
  (`ComecarSemestre`, `IrParaAProvaDoSemestre`, `RegistrarNotaDoSemestre`,
  `SairDoSemestre`). A tela do semestre (`TelaDoSemestre`, com os textos em
  `Interface/QuadroDoSemestre.h`) mostra as seis provas em cartões — a da vez em
  dourado, as aprovadas em verde com a nota, a reprovada em vermelho, e a palavra
  embaixo, para quem não separa as cores — e o Botão 1 leva à próxima. A batalha
  da prova usa o nível da etapa, sem orientador e sem o ajuste das reprovações,
  com uma semente por prova (`Semestre::SementeDaProva`); o painel do fim dela só
  tem **Continuar**, que volta à tela do semestre — depois de uma aprovada,
  passando antes pela escolha do aprendizado (S4, `Game::SeguirNoSemestre`).
- **Trancar**: na pausa da prova, as opções são **Continuar** e **Trancar o
  semestre** (recomeçar a fase seria a segunda chance que D5 não dá); na tela do
  semestre, o Botão 2 apertado duas vezes em 3 segundos. O semestre trancado
  acaba com as notas que tinha, e a prova do meio não conta.
- **O fim**: a mesma tela, com o título do fim (concluído, trancado ou "fim do
  semestre"), as notas, o CR e a linha dos aprendizados juntados (a mesma das
  telas entre as provas).
- **O curso intacto (D11)**: a prova do semestre não grava nada na ficha (nota,
  recorde, horas, menções, rival, capelo), nunca é a prova da semana e não entra
  no `tentativas.csv` — este, até ganhar a coluna que separa as provas do
  semestre (S9). No gabinete, a ociosidade que devolve o jogo ao visitante também
  encerra o semestre.
- **A simulação**: `--semestre` entra direto na tela do semestre, com as provas
  da `--semente`; com piloto, as telas seguem sozinhas, e com `--sair-no-fim` o
  jogo fecha no fim do semestre com a linha `SEMESTRE provas=… aprovadas=… cr=…
  concluido=… trancado=…` (`build-e-testes.md`).

### S3. Os aprendizados: o motor dos poderes do aluno — *feito no passo 3, com três do catálogo*

O coração do modo. O molde vem da INF 216: os poderes do aluno moram dentro do
chefe (`FerreiraPoderes.cpp`) e só valem na prova 7 dele.

- **O que é regra** (`Source/Curso/Aprendizados.h`, puro e testado): o catálogo,
  o caderno do aluno (o que ele aprendeu e em que nível, D9), o sorteio das
  cartas de S4 e as contas de cada poder — o clock do *overclock*, os passos da
  busca, as esperas da VM. O caderno mora no `Semestre::Andamento`, e não no
  `Player`: ele é do semestre, e a batalha o recebe pronto.
- **Quem joga** (`Source/Scenes/Battle/AprendizadosEmCampo.h`): um colaborador
  da batalha (um `OuvinteDaBatalha`), criado só no semestre e só com o caderno
  cheio. Ele usa os ganchos que já existiam — o foco (`Player::Focado`), o
  impulso (`Player::Impulsionar`), a proteção (`Player::Proteger`), o tiro a mais
  (`Player::DispararExtra`) e as Dúvidas no ar, que ele vira a cada quadro, no
  molde do Ferreira — e um novo: `Battle::AlunoAcertado` pergunta a ele antes de
  tirar a nota, e o *snapshot* desfaz o acerto ali. Fora do semestre nada muda:
  as batalhas da linha de base ficam idênticas.
- Os efeitos são de traço, ponto e texto (V9), numa camada de linhas embaixo dos
  tiros e do aluno.
- **Ficou para depois**: o Ferreira passar para o mesmo motor. O semestre não
  precisa disso, e a mudança mexeria na prova 7 dele (P1); os sete poderes de lá
  (tiro duplo, leque, escudo, teleguiado, ricochete, gigante e drone) continuam
  só nela.
- Os ganchos de que o catálogo (seção 5) precisa: o tiro que sai e o que voa; o
  foco (segurar, soltar, dois toques); o raspão; o acerto que viria (para
  desfazê-lo, ou para segurar o tiro antes); o tiro derrubado; o professor
  mudando de direção; e o Ponto Extra.
- O que já existe e ajuda: o impulso (`Player::Impulsionar`, no *overclock*), o
  rastro (`Player::LigarRastro`), o guiar dos agentes (`Poder::Guiar`, na árvore
  de busca) e o raspão (`Raspao.h`, no plantão de dúvidas).

### S4. A escolha: um de três — *feito no passo 3*

- A tela (`EscolhaDoAprendizado`), depois do resultado de cada prova aprovada,
  menos a última: três cartas no molde das do orientador, cada uma com o tipo, o
  nível que o aluno terá (`NOVO`, `NÍVEL 2`, `NÍVEL 3`), o nome, a matéria e o
  professor de onde ele vem, uma **prévia animada** (`Aprendizados::Previa`, o
  poder em miniatura, em pontos, traços e rótulos curtos), a legenda de cada
  passo, o que ele faz e o que o nível traz. O manche escolhe e o Botão 1 aprende.
- O sorteio das três (`Aprendizados::Sortear`, puro e testado): primeiro a da
  matéria que acabou de ser aprovada, quando ela tem um aprendizado fora do
  máximo (a carta vem com a moldura azul clara e "da matéria em que você
  passou"); depois as do resto do catálogo, de tipos que ainda não saíram quando
  der, nunca as do nível máximo. A semente sai da do semestre e da prova
  (`Semestre::SementeDaEscolha`): o mesmo semestre, as mesmas cartas. Sem carta
  nenhuma (tudo no máximo), a escolha é pulada.
- Escolher é um momento: a carta escolhida pisca, as outras apagam, o carimbo
  `APRENDIDO!` (ou `NÍVEL 2!`) cai no campo dela, e a tela do semestre vem depois.
- **Ficou para depois**: a carta voando até o aluno e o símbolo da matéria
  girando em volta dele (V5 e V6, seção 5.1); e o tempo da escolha no gabinete
  (D13) — por enquanto, a ociosidade de sempre encerra o semestre largado ali.

### S5. O especial do Botão 3

- Os dezesseis poderes de orientador (`Poder.h`, `PoderEmCampo`) já são
  conceitos de matéria, jogáveis e com prévia. Hoje eles dependem do
  `Orientador` (a figura que voa do lado do aluno no TCC): o trabalho é soltá-los
  do aluno.
- Os que só fazem sentido contra o Hugo mudam no semestre: a bala de prata
  (quebra o escudo dele) e os que "só pagam nota com o escudo aberto"
  (`Poder::Ataca`).
- Proposta: o especial do aluno é o da última matéria aprovada que tem um, ou
  ele escolhe trocar na tela entre as provas.
- O aprendizado de cada matéria usa outro conceito dela, e não o do poder do
  orientador (seção 5): o especial e o aprendizado nunca se repetem.

### S6. O catálogo dos aprendizados

O conteúdo de S3: um aprendizado por matéria, três do campus e as regras de
como eles se veem (seção 5). Cada um entra com teste do que é puro, a prévia da
carta e a medição de S10.

### S7. Os agravantes

As mecânicas a mais das três últimas etapas, uma por matéria, com níveis (1, 2
e 3). Cada uma é uma camada por cima da prova de sempre: o chefe continua o
mesmo, e o agravante põe mais coisa em campo — tiros lentos que fecham o espaço,
regras que mudam o campo. Ganchos: o chefe (`Boss`, as fases em `fases.json`) e
a batalha. A seção 5.5 tem a primeira lista. Feito uma matéria por vez; enquanto
uma matéria não tem o dela, a etapa vale só pelo nível (o Difícil).

### S8. A tela da luta no semestre — *feito no passo 5, menos o especial*

- A grade das seis provas (onde o aluno está), num canto.
- Os aprendizados com o nível de cada um, e o especial carregando.

Como ficou (`GradeDoSemestre`, o desenho em `DrawGradeDoSemestreComponent`, o
que cada célula diz em `QuadroDoSemestre::Grade` e `Anotacoes`, puros e
testados):

- **No canto de cima à direita**, espelhando o placar da fase do outro lado, e
  na mesma camada dele: atrás dos tiros, do professor e do aluno (V4). Onde uma
  fase desenha no alto (a tabela das consultas, o professor passando), ela fica
  por cima, como fica por cima do placar.
- **A linha das provas**: seis células nas cores dos cartões da tela do
  semestre — a nota das feitas em verde, a da vez com a moldura dourada e o
  código da matéria, as que vêm apagadas. As do Difícil têm uma orelha vermelha
  no canto, na cor do selo da barra: a forma diz também, e não só a cor (V8).
- **Embaixo, os aprendizados**, na ordem em que foram aprendidos: os pontos do
  nível (cheios até o nível, vazios até o 3) na cor do aluno (V2, V6) e o nome
  curto de cada um (`Descricao::curto`: "árvore", "overclock", "snapshot"). Sem
  nenhum, o que a prova vale: "Cada prova aprovada vale um aprendizado."
- Nada nele muda durante a prova: é montado uma vez, no começo da luta. Só
  desenha: a linha de base do semestre fica idêntica.
- **Ficou para depois**: o especial carregando, que entra com ele (S5, passo 6);
  e a linha de baixo com cinco aprendizados diferentes (S6, passo 8), em que o
  nome curto tem de caber em menos de 30 px — um símbolo de cada um, no lugar do
  nome, resolve.

### S9. O registro e o placar

- A ficha (`Ficha.h`, versão 13): o melhor semestre do aluno — aprovadas, CR,
  quando, os aprendizados.
- O ranking de semestres (`TelaDeRanking`) e um cartaz na atração (`Atracao`).
- O `tentativas.csv` (`Pesquisa/Tentativas.h`, formato 7): uma coluna dizendo se
  a tentativa é do semestre, em que etapa e com que aprendizados — para a
  análise não misturar as provas do semestre com as do curso (D11).
- Menções do semestre (as de sempre, ou novas: terminar o semestre, terminar sem
  reprovar, terminar com um aprendizado só...).

### S10. Medir — *feito no passo 4*

- `Simulacao`: `--semestre` (o semestre inteiro numa linha de comando, com a
  semente presa), `--aprendizados "overclock,arvore,arvore"` (o caderno com que
  o aluno começa) e `--etapa K` (direto na prova K, com as de antes aprovadas,
  raspando, e a escolha de cada uma já feita). `--aprendizados piloto` é o
  caderno que o piloto teria juntado até ali (`Semestre::CadernoDoPiloto`).
- **A regra fixa do piloto**: em cada escolha, a primeira carta — a da matéria
  em que ele acabou de passar, quando ela tem uma. Com o *overclock*, ele segura
  o foco até o clock encher (`Overclock::kCargaCheia`) e solta por 0,6 s
  (`Semestre::kFocoSoltoDoPiloto`), de novo e de novo (`Game::FocoDoPiloto`); no
  resto é o piloto de sempre (`segue`, atirando). Ele não escolhe bem: escolhe
  sempre do mesmo jeito, e é isso que deixa a medida comparável de um passo para
  o outro.
- **A linha de base do semestre** (`Ferramentas/linha-de-base-semestre.sh`): as
  seis etapas das sementes 1 e 7, cada uma sem aprendizado nenhum e com os do
  piloto — 22 lutas —, comparadas quadro a quadro com as gravadas em
  `Ferramentas/linha-de-base-semestre/`. Ela fica numa pasta à parte, e não em
  `Ferramentas/linha-de-base/`, porque o script de lá compara tudo o que está na
  pasta dele, e as duas mudam por razões diferentes: um aprendizado ou um
  agravante novo muda esta de propósito, e as 84 não podem mudar (P1).
- **A conta de P4** sai no fim de cada rodada do script (com `--tabela`, da
  gravada): em cada etapa, a nota sem e com os aprendizados, os acertos
  sofridos e o caderno. A primeira está na seção 7.
- Cada etapa é medida sozinha, e não o semestre de ponta a ponta: uma
  reprovação na etapa 4 não apaga a medida da 5 e da 6, e uma mudança na prova
  de uma etapa não mexe na das outras. O caderno de cada etapa só depende do
  plano e da semente, e não das notas de antes.
- Entra cedo (logo depois de S3), para medir cada coisa que entra.

### S11. A dupla — *depois*

Cada aluno com os seus aprendizados e a sua escolha; a tela entre as provas com
os dois; o fio e o resto da dupla valendo dentro do semestre.

## 4. A ordem

| Passo | Branch | O que entra | Jogável? |
|---|---|---|---|
| 1 | `feat/modo-semestre` (a base) | este documento e S1 | não: regras e testes |
| 2 | `feat/semestre-esqueleto` | S2: a entrada, as seis provas seguidas e a tela do fim, sem poder nenhum | sim |
| 3 | `feat/semestre-aprendizados` | S3 e S4, com os três primeiros do catálogo: o *overclock* (movimento), a árvore de busca (tiro) e o *snapshot* (defesa) | sim |
| 4 | `feat/semestre-medir` | S10 | — |
| 5 | `feat/semestre-tela` | S8 | sim |
| 6 | `feat/semestre-especial` | S5 | sim |
| 7 | `feat/semestre-agravantes` | S7, uma matéria por vez | sim |
| 8 | `feat/semestre-catalogo` | S6: o resto do catálogo, uma matéria por vez | sim |
| 9 | `feat/semestre-placar` | S9 | sim |
| 10 | — | S11, a dupla | sim |

## 5. O catálogo

O molde é o da prova 7 da INF 216: o aluno escolhe entre cartas, e o poder fica
com ele. O conteúdo é novo. Os sete poderes de lá (tiro duplo, leque, escudo,
teleguiado, ricochete, gigante e drone) são genéricos de propósito, porque a
prova é sobre o sistema de poderes, e ficam só nela. Aqui cada aprendizado é um
conceito do curso, com uma regra que muda o jeito de jogar e uma cara que não se
confunde com nenhuma outra.

O conceito de cada matéria é **outro** que o do poder do orientador dela
(`Poder.h`). Por exemplo, o Thiago orientador dá o `ROLLBACK`, e o aprendizado do
Thiago é o `SELECT`. Assim o especial (S5) e o aprendizado nunca se repetem.

Tudo aqui é proposta: os números são o ponto de partida da medição (S10).

### 5.1 Como os poderes se veem

| # | Regra |
|---|---|
| V1 | **A forma é o conceito.** O efeito desenha a ideia da matéria (o galho da árvore, a onda do clock, o `λ`, o olho do *observer*, a caixa do detector), e não um brilho genérico ou um tiro de outra cor. |
| V2 | **O que é do aluno tem a cor do aluno.** O miolo e o contorno de tudo o que um poder põe em campo são da cor do aluno (`Hud::CorDoAluno`: azul o primeiro, laranja o segundo), com branco e um acento próprio do poder. O vermelho fica com o perigo (o contorno do derrubável, o anel do dano) e o dourado com o Ponto Extra. |
| V3 | **O contorno vermelho não muda de sentido.** Ele continua dizendo só o que o tiro do aluno derruba. O poder que apaga outros tiros apaga com o efeito dele, à vista, como a onda do Ponto Extra, e nunca pondo contorno. |
| V4 | **Nada esconde o perigo.** Os efeitos ficam embaixo dos tiros do professor, transparentes nas áreas e finos nos traços; o aluno e o ponto de acerto dele ficam sempre por cima. |
| V5 | **O momento tem carimbo.** Quando um poder dispara (o retorno pego, o *snapshot* restaurado, o ramo rejeitado), sai um carimbo curto na língua do conceito (`return 3`, `restaurado`, `× rejeitado`), que pula e some em menos de um segundo. Um por poder de cada vez. |
| V6 | **O nível se vê.** Cada nível muda o desenho, e não só um número: mais galhos, a fila de cópias, o terceiro estado. A carta da escolha mostra o nível que o aluno vai ter. |
| V7 | **A Dúvida continua reconhecível.** O poder a muda (larga, em grade, com uma sílaba ao lado), mas o `?` fica, e tudo o que o poder solta tem a cor do aluno: ele sempre sabe o que é dele. |
| V8 | **Sem depender só da cor.** Tudo passa por `Pincel::Cor` (o modo daltônico) e, quando a cor diz alguma coisa (as classes do Daniel), um símbolo diz também. |
| V9 | **Feito de traço, ponto e texto**, como os golpes dos chefes e a prévia dos poderes (`Poder::Previa`). Quase nenhum aprendizado pede folha de sprite nova, e cada um tem uma prévia animada para a carta (S4). Os símbolos saem da fonte Carlito, que tem `λ`, `ε`, `÷`, `×` e `°`; o resto é desenhado em traço. |

### 5.2 Os aprendizados de matéria

| Matéria | Aprendizado | Tipo | Em uma linha |
|---|---|---|---|
| INF 110 (André) | `return` | tiro | uma chamada de função vai ao professor e volta; quem pega o retorno chama de novo |
| INF 213 (Salles) | árvore de busca | tiro | a Dúvida desce até o professor comparando, em zigue-zague, e desenha o galho |
| INF 250 (Ricardo) | *overclock* | movimento | segurar o foco carrega o clock; soltar dá um arranque |
| INF 220 (Thiago) | `SELECT` | tiro | de tempos em tempos, a coluna inteira do aluno é consultada de uma vez |
| INF 340 (Luizinho) | avaliação preguiçosa | campo | Dúvidas focadas ficam paradas e disparam quando o professor passa por cima |
| INF 331 (Vladimir) | não-determinismo | defesa | o aluno está em dois lugares; o ramo que leva o tiro é rejeitado |
| INF 420 (Júlio) | temperatura | tiro | focado, frio: uma fila certeira; solto, quente: um leque que alucina |
| INF 221 (Maria Lúcia) | *observer* | campo | olhos inscritos no professor atiram toda vez que ele muda de direção |
| INF 321 (Lucas) | CSS responsivo | tiro | o estilo da Dúvida muda com o jeito de jogar: parado, andando, focado |
| INF 310 (Vitor) | `fork()` | tiro | processos filhos repetem o caminho do aluno, com atraso, e atiram junto |
| INF 332 (Arroyo) | divisão e conquista | tiro | a Dúvida que derruba um tiro se divide em duas |
| INF 451 (Goulart) | *snapshot* | defesa | a VM do aluno guarda um ponto; o acerto restaura, e ele volta para lá |
| INF 425 (Daniel) | classificador | defesa | os tiros ganham classe pela cor; o aluno absorve a classe que ele vence |
| INF 429 (Michel) | detector | defesa | o tiro que vai acertar ganha uma caixa (`bala 0.97`) e para por um instante |
| INF 491 (Sabrina) | PCR | tiro | acertos seguidos amplificam a Dúvida: 2, 4, 8 cópias; errar desnatura |

#### INF 110 · André: `return`

- **Joga**: a cada seis Dúvidas sai uma chamada, um cartão `f(x)` que sobe até o
  professor, acerta e volta como retorno, derrubando o que for derrubável no
  caminho. Quem encosta no retorno chama a função de novo na hora, e o cartão
  sobe mais rápido. O retorno cai no meio do campo, embaixo do professor:
  buscá-lo é uma escolha.
- **Se vê**: um cartão branco com `f(x)` em letra de código, num arco tracejado.
  Na volta ele diz `return 3` (as chamadas seguidas). Pegá-lo fecha um `{ }` em
  volta do aluno por um instante.
- **Níveis**: 2: a chamada leva dois argumentos, e saem dois cartões, um de cada
  lado. 3: recursão. O cartão que acerta chama `f(x-1)` duas vezes: dois cartões
  menores fazem a mesma viagem, ligados ao primeiro por traços, e a árvore da
  recursão aparece no campo.

#### INF 213 · Salles: árvore de busca

- **Joga**: a Dúvida busca o professor como a chave desce na árvore binária da
  fase dele. A cada trecho do voo ela compara a posição dela com a dele (`<` ou
  `>`) e vira para aquele lado, com uma curva menor a cada vez. Chega em poucos
  passos, em zigue-zague. O professor que troca de lado no meio do caminho faz a
  busca errar.
- **Se vê**: cada comparação deixa um nó (um círculo pequeno com `<` ou `>`)
  ligado ao anterior por um traço. O caminho do tiro é um galho, que some em
  meio segundo. Com várias Dúvidas no ar, aparece a árvore inteira crescendo do
  aluno até o professor.
- **Níveis**: 1: uma Dúvida em cada três busca. 2: todas buscam. 3: em cada
  comparação nasce também o outro filho, uma Dúvida menor que sai para o outro
  lado e derruba o que achar.

#### INF 250 · Ricardo: *overclock*

- **Joga**: segurar o foco carrega o clock, de 1 a 8 GHz (o clock da fase dele
  vai de 1 a 8 Hz). Soltar dá um arranque, mais forte e mais longo quanto mais
  carregou. É o impulso da prova do FPS da INF 216 (`Player::Impulsionar`), agora
  com carga: o aluno escolhe a hora de sair do foco.
- **Se vê**: enquanto ele foca, uma onda quadrada embaixo dele acelera, com o
  mostrador `4 GHz`. No arranque, o aluno fica branco de quente, o ar em volta
  treme (linhas onduladas subindo), e o rastro é a própria onda quadrada.
- **Níveis**: 2: no arranque, sai uma Dúvida a mais em cada borda do clock. 3: no
  primeiro ciclo do arranque o aluno atravessa os tiros, e o rastro vira cópias
  dele em fila, como as instruções no pipeline.

#### INF 220 · Thiago: `SELECT`

- **Joga**: a cada oito Dúvidas, a próxima é uma consulta. A coluna inteira do
  aluno, do pé ao alto do campo, é selecionada de uma vez: sem tempo de voo, ela
  acerta o professor se ele estiver na coluna e derruba o que for derrubável no
  caminho. Para a consulta pegar, o aluno tem de estar na coluna do professor na
  hora: ele vê o contador e se posiciona.
- **Se vê**: a coluna acende como uma coluna da tabela `alunos` da fase dele, uma
  faixa com o cabeçalho `SELECT` no alto e as linhas da tabela cruzando-a, e se
  apaga de cima para baixo. O contador são as oito casas de uma linha da tabela,
  enchendo embaixo do aluno.
- **Níveis**: 2: a faixa tem o dobro da largura. 3: `JOIN`. Se o professor não
  está na coluna, a consulta dobra no alto e vai até ele num traço em L, a junção
  das duas tabelas.

#### INF 340 · Luizinho: avaliação preguiçosa

- **Joga**: uma em cada três Dúvidas atiradas com o foco apertado não é avaliada.
  Ela fica parada onde saiu, como uma promessa de valor (um *thunk*, do Haskell da
  fase dele). Quando o professor passa por cima dela, ela é forçada e dispara para
  o alto. O aluno semeia o campo e vai desviar em outro canto enquanto as sementes
  trabalham.
- **Se vê**: cada *thunk* é um `λ` numa caixinha que pulsa devagar, com um
  pontilhado subindo até o alto (por onde vai disparar). Forçada, o `λ` vira um
  `!` (a avaliação estrita do Haskell) e a caixa solta a rajada.
- **Níveis**: 1: até três *thunks*. 2: até seis, e cada uma solta três Dúvidas.
  3: memoização. A *thunk* forçada guarda o valor e dispara de novo toda vez que o
  professor passa, até o fim da fase.

#### INF 331 · Vladimir: não-determinismo

- **Joga**: dois toques no foco abrem um ramo. Por dois segundos o aluno está em
  dois estados: ele e o espelho dele, do outro lado do campo, que anda espelhado.
  Os dois atiram. O ramo que leva um tiro é rejeitado, e o aluno segue no outro: o
  acerto não conta. A decisão é onde deixar o espelho, sabendo que o aluno pode
  acabar lá.
- **Se vê**: o espelho é o aluno em contorno, ligado a ele por uma seta
  pontilhada com `ε`, e cada um tem o rótulo do estado (`q1`, `q2`). O ramo
  rejeitado se quebra num `×`, e o aluno reaparece no outro dentro de um círculo
  duplo, o estado de aceitação.
- **Níveis**: 1: dois segundos, a cada doze. 2: três segundos, a cada nove.
  3: três estados. Além do espelho, um ramo fica parado onde o aluno abriu os
  ramos.

#### INF 420 · Júlio: temperatura

- **Joga**: o foco é o termostato do modelo. Focado, a temperatura cai: as
  Dúvidas saem numa fila reta e mais rápida, todas no mesmo lugar (sempre o
  *token* mais provável). Solto, ela sobe: as Dúvidas saem em leque, sorteadas, e
  algumas alucinam, em ziguezague. É a escolha entre precisão e cobertura, a cada
  momento.
- **Se vê**: cada Dúvida sai com uma sílaba ao lado ("o", "mo", "de", "lo", "te",
  "pre", "diz") e com o leque das chances da fase dele (raios finos, o mais
  provável mais forte). Fria, a frase sobe como uma curva lisa; quente, ela se
  espalha e ziguezagueia. Um termômetro fino ao lado do aluno sobe e desce.
- **Níveis**: 2: fria, a fila atravessa o que é derrubável; quente, o leque abre
  mais. 3: fria, a fila corrige a mira para o professor (*greedy*); quente, a
  Dúvida que alucina se divide em duas.

#### INF 221 · Maria Lúcia: *observer*

- **Joga**: a cada quinze Dúvidas que acertam, um olho se inscreve no professor e
  fica no campo, onde o aluno estava. Toda vez que o professor muda de direção,
  ele notifica os inscritos, e cada olho atira nele. É o padrão da fase dela ao
  contrário: lá, os olhos se inscreviam no aluno.
- **Se vê**: o olho da fase dela, na cor do aluno, ligado ao professor por um fio
  pontilhado (a inscrição). No `notify()`, um pulso corre do professor até cada
  olho, que pisca e atira.
- **Níveis**: 1: até três olhos. 2: até cinco. 3: o olho barra. O tiro do
  professor que encosta nele some, e o olho fica fechado por três segundos.

#### INF 321 · Lucas: CSS responsivo

- **Joga**: o estilo da Dúvida depende de como o aluno joga, como uma página
  responsiva. Em `@media (parado)` vale `display: grid`: quatro Dúvidas pequenas,
  em bloco. Em `@media (andando)` vale `transform: rotate`: as Dúvidas dão uma
  volta em torno do aluno antes de subir e varrem o que é derrubável perto dele.
  Em `@media (foco)` vale `width: 200%`: Dúvidas largas, que derrubam numa faixa
  maior.
- **Se vê**: a regra do momento fica escrita acima do aluno em letra de código,
  como as regras da fase dele (`{ width: 200% }`), e troca com um piscar. A Dúvida
  muda de forma de verdade: esticada, em grade, girando com rastro.
- **Níveis**: 1: duas regras (parado e andando). 2: as três. 3: `!important`. A
  regra do momento dobra: a grade é 3×3, o giro dá duas voltas, a largura vai a
  300%.

#### INF 310 · Vitor: `fork()`

- **Joga**: o aluno tem processos filhos que rodam o mesmo código um pouco
  depois. Eles repetem o caminho dele com atraso e atiram junto, e não levam tiro
  (são só processo). Com o foco apertado vem o `join()`: os filhos se juntam ao
  aluno, e o fogo se concentra. Solto, eles voltam a seguir o rastro e espalham o
  fogo.
- **Se vê**: os filhos são o aluno em contorno, com o `pid` em cima (`pid 2`,
  `pid 3`), ligados ao pai por traços finos que pulsam. No `join()`, os traços se
  recolhem e os filhos se encaixam no aluno.
- **Níveis**: 1: um filho. 2: dois. 3: os filhos atiram a Dúvida dos outros
  aprendizados do aluno (a árvore, a temperatura, o CSS...), e não a de sempre.

#### INF 332 · Arroyo: divisão e conquista

- **Joga**: a Dúvida que derruba um tiro (o de contorno vermelho) se divide em
  duas, que seguem em diagonal e podem se dividir de novo. Num campo cheio de
  derrubáveis, uma Dúvida limpa um corredor em cadeia. A decisão é mirar nos
  aglomerados.
- **Se vê**: cada divisão deixa um `÷` pequeno e o traço da recursão até os
  filhos, que são menores e levam `n/2`, `n/4`. Os traços se apagam de cima para
  baixo, como os níveis do quicksort da fase dele.
- **Níveis**: 1: divide uma vez. 2: duas vezes. 3: três, e os filhos viram de leve
  para o derrubável mais perto (o subproblema da vez).

#### INF 451 · Goulart: *snapshot*

- **Joga**: a VM do aluno tira um *snapshot* a cada cinco segundos, mas só com
  ele são: sem levar tiro nesse tempo e sem tiro colado nele. O acerto que viria é
  desfeito: a VM restaura, e o aluno volta para onde estava no *snapshot*, pelo
  caminho que fez, com a nota de antes. Depois disso, a VM leva doze segundos para
  tirar outro. O lugar do *snapshot* pode ter ficado perigoso, e o aluno tem de
  lembrar onde ele está.
- **Se vê**: o *snapshot* é o aluno em contorno dentro de uma janela de VM (a
  moldura com a barra de título `aluno · snapshot 3`), parada no campo. A
  restauração puxa o aluno de volta pelo rastro, em verde; a barra de título vira
  a de progresso e o título diz `restaurando... 100%`. A nota nem chega a cair, e
  o aluno chega com meio segundo sem levar tiro.
- **Níveis**: 2: os doze segundos viram oito. 3: a restauração dá um *reboot*:
  uma onda pequena em volta do *snapshot* apaga os tiros que estiverem lá quando o
  aluno chega.

#### INF 425 · Daniel: classificador

- **Joga**: os tiros do professor perto do aluno ganham classe pela cor: quente é
  fogo, frio é água, verde é planta, os tipos dos monstrinhos da fase dele. O aluno
  tem uma classe, que troca ao soltar o foco, e absorve os tiros da classe que ele
  vence (fogo vence planta, planta vence água, água vence fogo). Cabem cinco de
  cada vez (a amostra de treino), e cada vaga reabre dois segundos depois. Os
  absorvidos enchem o especial. O aluno troca de classe conforme a cor do ataque da
  vez.
- **Se vê**: os tiros perto do aluno ganham o símbolo da classe e a confiança
  (`0.91`), como a saída de um classificador. O absorvido gira para dentro do aluno
  num redemoinho da cor dele. A classe do aluno é um anel em volta dele, com o
  símbolo, e as cinco vagas são cinco pontos no anel.
- **Níveis**: 2: o alcance cresce, e o tiro absorvido puxa os vizinhos da mesma
  classe. 3: a cada vinte absorvidos, um retreino: por três segundos o aluno
  absorve duas classes.
- **Precisa de**: uma cor por quadro de projétil (a média do quadro, tirada ao
  carregar a folha).

#### INF 429 · Michel: detector

- **Joga**: o detector olha o campo o tempo todo, e o tiro que vai acertar o aluno
  no próximo meio segundo ganha uma caixa. Ele fica preso nela por meio segundo,
  enquanto o aluno sai do caminho. O detector pega um tiro por vez e descansa um
  pouco entre um e outro: o aluno ainda tem de desviar, só que com tempo.
- **Se vê**: a caixa delimitadora do detector, com os quatro cantos e um rótulo em
  cima (`bala 0.97`), num verde de tela de detecção, piscando como a saída de um
  modelo em tempo real. O tiro preso nela treme.
- **Níveis**: 1: uma caixa a cada um segundo e meio. 2: duas ao mesmo tempo.
  3: a caixa vira segmentação. Quando ela se fecha, o tiro preso some, recortado
  pela máscara.

#### INF 491 · Sabrina: PCR

- **Joga**: as Dúvidas que acertam o professor em sequência contam ciclos de PCR,
  e a cada ciclo a Dúvida sai amplificada: duas cópias, depois quatro, depois oito.
  A Dúvida que erra (sai do campo sem acertar) desnatura a amostra e derruba um
  ciclo. O aluno se sente cada vez mais forte enquanto acerta, e é puxado a ficar
  embaixo do professor, onde é mais perigoso.
- **Se vê**: as cópias saem em pares de fitas, dois traços paralelos que se
  separam e se completam no voo. Um mostrador de termociclador ao lado do aluno
  conta os ciclos e a temperatura (`ciclo 3 · 72 °C`). Errar faz o mostrador
  piscar `95 °C`, e uma das cópias se desfaz.
- **Níveis**: 1: até quatro cópias. 2: até oito. 3: o *primer*. Só dois erros
  seguidos derrubam um ciclo.

### 5.3 Do campus

Três que não são de uma matéria, mas da vida no curso, com as mesmas regras:
mudam o jogo e têm cara própria.

#### Plantão de dúvidas (raspão)

- **Joga**: cada raspão (`Raspao.h`) vira uma Dúvida de graça, que sai do lugar do
  raspão direto no professor. Quanto mais cheia a tela, mais raspões e mais
  Dúvidas: é o aprendizado das telas de *touhou* das últimas etapas.
- **Se vê**: o risco azul do raspão se enrola num `?` e voa até o professor, com
  um traço fino.
- **Níveis**: 2: a Dúvida do raspão vem em dobro. 3: três raspões seguidos, sem
  levar tiro no meio, soltam uma rajada.

#### Xerox (Ponto Extra)

- **Joga**: o Ponto Extra sai com cópia. Um segundo depois da onda, uma segunda
  onda abre de onde o aluno estiver, e ele escolhe onde a cópia vai abrir.
- **Se vê**: a cópia é cinza de toner, com os riscos da fotocópia correndo por ela
  e um carimbo `CÓPIA` no meio.
- **Níveis**: 2: duas cópias. 3: a cópia sai ampliada (A3), numa onda maior.

#### Biblioteca (foco)

- **Joga**: com o foco apertado, um círculo de silêncio vai com o aluno, e o tiro
  do professor que entra nele anda à metade da rapidez. É a passagem pelas
  cortinas apertadas: devagar, com o foco.
- **Se vê**: o círculo é o tapete da biblioteca (um pontilhado, um tom acima do
  fundo), com a placa `Silêncio` no alto. O tiro que entra ganha um rastro borrado,
  de câmera lenta.
- **Níveis**: 2: o círculo cresce. 3: o tiro que passa mais de um segundo no
  silêncio é emprestado: some, a caminho da estante.

### 5.4 Na reserva

Outro conceito para cada matéria, se o de cima não der certo na medição.

| Matéria | Outra ideia |
|---|---|
| INF 110 (André) | ponteiro (`&`): a Dúvida sabe onde o professor está, e não onde estava, e voa com a seta do ponteiro até ele |
| INF 213 (Salles) | fila: os tiros derrubados entram na fila e saem dela, na ordem, como Dúvidas |
| INF 250 (Ricardo) | *pipeline*: as Dúvidas saem em rajadas de quatro estágios, cada uma mais rápida |
| INF 220 (Thiago) | `ORDER BY`: os tiros perto do aluno se reordenam por tamanho e abrem uma passagem |
| INF 340 (Luizinho) | coerção de tipos: a Dúvida troca de tipo no voo, e cada tipo ataca de um jeito |
| INF 331 (Vladimir) | compilador: três Dúvidas viram *tokens*, a árvore sintática as junta, e sai uma instrução maior |
| INF 420 (Júlio) | rede neural: as Dúvidas no ar se ligam por sinapses, e o tiro derrubável que cruza uma sinapse cai |
| INF 221 (Maria Lúcia) | *decorator*: a Dúvida ganha uma camada a cada trecho de voo, e chega maior quanto mais de longe saiu |
| INF 321 (Lucas) | Phoenix: a Dúvida barrada no caminho (pelos *guardrails*, pela pilha de Hanói) renasce das cinzas, mais rápida |
| INF 310 (Vitor) | caixa postal: as Dúvidas são cartas, e a caixa do professor enche e estoura |
| INF 332 (Arroyo) | guloso: a Dúvida vai sempre no derrubável mais perto |
| INF 451 (Goulart) | *swap*: com o foco apertado, o tiro que encosta no aluno vai para o disco e volta mais tarde como Dúvida |
| INF 425 (Daniel) | regressão: a reta dos últimos lugares do professor diz onde ele vai estar, e a Dúvida mira lá |
| INF 429 (Michel) | *data augmentation*: cada Dúvida sai também espelhada, do outro lado do campo |
| INF 491 (Sabrina) | CRISPR: a Dúvida que derruba um tiro corta também os iguais a ele, onde estiverem |

### 5.5 Agravantes

Para as matérias dos grupos de cima (seção 6). Cada um tem três níveis: mais
coisa, mais rápido, mais tempo. Parte dos tiros lentos de cada agravante é
derrubável (contorno vermelho): é nela que os aprendizados de tiro (a divisão e
conquista, o `SELECT`, o CSS) mostram o que valem.

| Matéria | Agravante | O que faz |
|---|---|---|
| INF 340 (Luizinho) | vazamento de memória | os tiros não somem: ficam boiando devagar, e a tela enche se ninguém os desfizer |
| INF 110 (André) | laço infinito | os tiros dão a volta nas bordas, em vez de sair |
| INF 310 (Vitor) | *deadlock* | duas cortinas lentas fecham pelos lados e deixam corredores que abrem e fecham |
| INF 420 (Júlio) | mapa de calor | o professor aprende onde o aluno fica e enche esses lugares de tiros lentos: é preciso usar a tela inteira |
| INF 221 (Maria Lúcia) | *scope creep* | cada fase traz os ataques das anteriores junto |
| INF 451 (Goulart) | paginação | o campo vira páginas (colunas), e as que saem da memória se enchem de tiros lentos, em rodízio |
| INF 425 (Daniel) | *overfitting* | os tiros se juntam em cima do caminho que o aluno acabou de fazer |
| INF 429 (Michel) | convolução | uma grade de tiros lentos varre o campo como um *kernel* |
| INF 491 (Sabrina) | mutação | os tiros mudam de tipo enquanto voam: maiores, mais rápidos, divididos |

## 6. Os grupos, pela linha de base

A linha de base de 12/12/2026 (`Ferramentas/linha-de-base/`, o piloto `segue`,
a semente de cada batalha), sozinho. É um piloto simples, que fica embaixo do
professor; serve para ordenar, e não diz quanto um aluno tira.

| Matéria | Normal | Difícil | Grupo |
|---|---|---|---|
| INF 220 (Thiago) | 88,2 | 73,4 | fáceis |
| INF 213 (Salles) | 85,1 | 70,2 | fáceis |
| INF 332 (Arroyo) | 82,7 | 60,1 | fáceis |
| INF 331 (Vladimir) | 82,5 | 0,0 | fáceis |
| INF 321 (Lucas) | 82,2 | 33,4 | fáceis |
| INF 250 (Ricardo) | 81,1 | 77,1 | fáceis |
| INF 340 (Luizinho) | 77,1 | 65,2 | médias |
| INF 110 (André) | 74,5 | 0,0 | médias |
| INF 310 (Vitor) | 72,4 | 22,9 | médias |
| INF 420 (Júlio) | 67,1 | 31,3 | médias |
| INF 425 (Daniel) | 75,5 | 30,9 | difíceis |
| INF 221 (Maria Lúcia) | 63,3 | 67,0 | difíceis |
| INF 451 (Goulart) | 63,2 | 36,0 | difíceis |
| INF 429 (Michel) | 35,0 | 0,0 | optativas |
| INF 491 (Sabrina) | 4,0 | 0,0 | optativas |

Ficam de fora o TCC (pede orientador), a INF 216 (a secreta, que mexe nos
sistemas do jogo e tem os poderes dela) e a INF 191 (o tutorial). A INF 425 vai
com as difíceis apesar do Normal alto: é optativa, e o Difícil dela é dos mais
baixos.

## 7. Como medir

Cada passo roda a suíte, a linha de base de sempre — que não pode mudar com nada
do semestre (P1) — e a do semestre (`bash Ferramentas/linha-de-base-semestre.sh`,
S10). Cada aprendizado e cada agravante novo entra com a conta de P4 de antes e
de depois, como as mudanças de balanceamento do resto do jogo, e a linha de base
do semestre nova vai no mesmo commit.

### 7.1 A primeira conta de P4 (passo 4)

Gravada em 12/12/2026, com os três aprendizados do passo 3 e **sem agravante
nenhum**: o "+1", o "+2" e o "+3" das três últimas etapas ainda não fazem nada
(S7 entra no passo 7), e elas são só a prova no Difícil. Em cada etapa, a nota
sem aprendizado nenhum e com os que o piloto teria naquela altura; "!" é
reprovado. Na primeira etapa o caderno ainda está vazio, e as duas são a mesma.

| Semente | Etapa | Matéria | Nível | Sem | Com | Diferença | Acertos sofridos (sem/com) | O caderno |
|---|---|---|---|---|---|---|---|---|
| 1 | 1 | INF 213 | Normal | 74,3 | 74,3 | 0 | 12/12 | — |
| 1 | 2 | INF 332 | Normal | 74,8 | 75,8 | +1,0 | 15/15 | árvore |
| 1 | 3 | INF 321 | Normal | 82,0 | 84,4 | +2,4 | 10/11 | árvore 2 |
| 1 | 4 | INF 110 | Difícil +1 | 29,0! | 37,7! | +8,7 | 33/34 | árvore 2, overclock |
| 1 | 5 | INF 425 | Difícil +2 | 70,1 | 87,8 | +17,7 | 26/28 | árvore 2, overclock, snapshot |
| 1 | 6 | INF 491 | Difícil +3 | 0,0! | 79,9 | +79,9 | 11/18 | árvore 2, overclock, snapshot 2 |
| 7 | 1 | INF 220 | Normal | 87,0 | 87,0 | 0 | 9/9 | — |
| 7 | 2 | INF 332 | Normal | 83,0 | 84,2 | +1,2 | 15/15 | árvore |
| 7 | 3 | INF 250 | Normal | 78,2 | 77,7 | −0,6 | 16/16 | árvore, overclock |
| 7 | 4 | INF 420 | Difícil +1 | 37,3! | 84,0 | +46,7 | 31/32 | árvore, overclock 2 |
| 7 | 5 | INF 425 | Difícil +2 | 0,0! | 71,6 | +71,6 | 19/30 | árvore, overclock 2, snapshot |
| 7 | 6 | INF 429 | Difícil +3 | 0,0! | 78,7 | +78,7 | 14/36 | árvore 2, overclock 2, snapshot |

O que ela diz:

- **Nas três primeiras, quase nada** (de −0,6 a +2,4): com um ou dois
  aprendizados, numa prova que o piloto já passa, a nota mal se mexe.
- **Nas três últimas, tudo**: sem aprendizado, o piloto reprova em cinco das
  seis; com eles, passa em cinco, entre 71,6 e 87,8. A nota com eles sobe
  porque o aluno acerta muito mais (na etapa 6 da semente 7, 610 acertos dados
  contra 64) e aguenta a luta inteira; os acertos sofridos sobem junto, porque a
  luta dura mais.
- **Nenhum sozinho resolve**: na etapa 6 da semente 7, cada um sozinho zera, como
  sem nenhum — a árvore 2 chega ao quadro 2340 de luta, o *overclock* 2 ao 2400
  (sem nenhum, 2160) —, e os três juntos passam com 78,7. O *snapshot* sozinho
  não disparou nenhuma vez, e a luta saiu igual à sem nada: ele só guarda o ponto
  depois de 5 s sem tiro a menos de 60 px (`Snapshot::kIntervalo` e `kColado`), e
  o piloto que segue o professor não fica assim no Difícil. É o primeiro a
  conferir quando ele for ajustado.
- Para P4, os aprendizados fazem diferença; a outra metade — os agravantes
  comerem parte dela — é o trabalho de S7. **Proposta**: com os agravantes, o
  piloto com aprendizados ainda passa nas três últimas, mais perto de 60 do que
  de 80, e o sem continua reprovando.
- Ela mede um piloto que escolhe sempre do mesmo jeito, em duas sementes: é a
  régua para comparar um passo com o outro, e não a nota de um aluno de verdade.
