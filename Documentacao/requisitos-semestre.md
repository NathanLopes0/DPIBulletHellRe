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
  de movimento, de tiro ou de defesa. Um deles pode ser o da matéria que ele
  acabou de passar — o tiro dele ganha o conceito dela, como se a tivesse
  aprendido. Ele chega às três últimas com três poderes e continua juntando.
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
| P3 | **Todo poder é do curso**: os de matéria trazem o conceito dela; os gerais têm nome e cara do curso. |
| P4 | **O desafio acompanha, e isso se mede**: a curva do semestre sai de pilotos que escolhem aprendizados (S10), como a do resto do jogo sai da linha de base. |
| P5 | **Reaproveitar antes de criar**: os poderes do aluno da INF 216, os poderes dos orientadores do TCC, o impulso do foco, a prévia animada da escolha do orientador (seção 3). |
| P6 | **O semestre se registra à parte**: ele não mexe no curso do aluno (recordes, reprovações, ajuste), e as tentativas dele vão marcadas para a análise. |
| P7 | **Aos poucos**: cada sistema numa branch, e cada passo testado ou jogável sozinho. |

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
| D8 | Quando se ganha poder | **Proposta**: um aprendizado por matéria aprovada, escolhido entre três; um dos três é o da matéria que acabou de ser aprovada. São cinco escolhas no semestre inteiro |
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

### S2. A entrada e o caminho entre as provas

- **A porta**: a seleção de fases ganha a entrada do semestre quando
  `Semestre::Liberado` vale — e, no dia em que ele abre, uma revelação, como a da
  secreta (`Curso/Revelacao.h`).
- **O caminho**: o `Game` guarda o `Andamento` (como guarda o orientador). A
  batalha, ao acabar, não volta à seleção: vai para a tela **entre as provas** (a
  escolha do aprendizado, S4), e dela para a próxima batalha.
- **O fim**: uma tela do semestre — as seis provas, as notas, o CR e os
  aprendizados juntados.
- **A simulação**: `--semestre` entra direto no semestre, como `--batalha` entra
  numa luta.

### S3. Os aprendizados: o motor dos poderes do aluno

O coração do modo. Hoje os poderes do aluno da INF 216 moram dentro do chefe
(`FerreiraPoderes.cpp`: tiro duplo, leque, escudo, teleguiado, ricochete,
gigante e drone), e só valem na prova 7 dele.

- Eles viram um colaborador da batalha, que vale em qualquer luta: o que o aluno
  tem fica em `Player` (o que ele aprendeu e em que nível), e os ganchos ficam
  onde as coisas acontecem — o tiro que sai (`Player::Atirar`, `DispararExtra`),
  o tiro que voa (`PlayerProjectile`), o andar e o foco
  (`Player::VelocidadeDeAndar`, o impulso), o acerto sofrido (`Colisoes`, as
  regras da batalha).
- O Ferreira passa a usar o mesmo motor na prova 7 dele, e ela não muda (P1).
- O que já existe e vira aprendizado quase de graça: o reforço (tiro duplo,
  `Player::Reforcar`), o tiro extra (`Player::DispararExtra`), o impulso de quem
  solta o foco (`Player::Impulsionar`, da prova do FPS) e os sete da prova 7.

### S4. A escolha: um de três

- A tela entre as provas: três cartas, cada uma com nome, efeito e uma **prévia
  animada** — a mesma ideia da escolha do orientador (`Poder::Previa`, o poder
  em miniatura, em pontos e traços).
- O sorteio das três (puro, testável): uma da matéria que acabou de ser
  aprovada, duas do catálogo geral, sem repetir o que o aluno já tem no nível
  máximo.
- No gabinete, a escolha tem tempo (D13).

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

### S6. O catálogo dos aprendizados

O conteúdo de S3: os gerais e um por matéria. A seção 5 tem a primeira lista.
Cada aprendizado novo entra com teste do que é puro e com a medição de S10.

### S7. Os agravantes

As mecânicas a mais das três últimas etapas, uma por matéria, com níveis (1, 2
e 3). Cada uma é uma camada por cima da prova de sempre: o chefe continua o
mesmo, e o agravante põe mais coisa em campo — tiros lentos que fecham o espaço,
regras que mudam o campo. Ganchos: o chefe (`Boss`, as fases em `fases.json`) e
a batalha. A seção 5 tem a primeira lista. Feito uma matéria por vez; enquanto
uma matéria não tem o dela, a etapa vale só pelo nível (o Difícil).

### S8. A tela da luta no semestre

- A grade das seis provas (onde o aluno está), num canto.
- Os aprendizados com o nível de cada um, e o especial carregando.

### S9. O registro e o placar

- A ficha (`Ficha.h`, versão 13): o melhor semestre do aluno — aprovadas, CR,
  quando, os aprendizados.
- O ranking de semestres (`TelaDeRanking`) e um cartaz na atração (`Atracao`).
- O `tentativas.csv` (`Pesquisa/Tentativas.h`, formato 7): uma coluna dizendo se
  a tentativa é do semestre, em que etapa e com que aprendizados — para a
  análise não misturar as provas do semestre com as do curso (D11).
- Menções do semestre (as de sempre, ou novas: terminar o semestre, terminar sem
  reprovar, terminar com um aprendizado só...).

### S10. Medir

- `Simulacao`: `--semestre` (o semestre inteiro numa linha de comando, com a
  semente presa) e `--aprendizados "teleguiado,leque"` (forçar o que o piloto
  tem). O piloto escolhe aprendizados com uma regra fixa.
- Uma linha de base do semestre (`Ferramentas/linha-de-base/semestre_*.txt`): a
  nota e os acertos sofridos de cada etapa.
- A conta de P4: em cada etapa, a nota com os aprendizados que o piloto teria
  naquela altura contra a nota sem nenhum — os aprendizados têm de fazer
  diferença, e os agravantes têm de comer parte dela.
- Entra cedo (logo depois de S3), para medir cada coisa que entra.

### S11. A dupla — *depois*

Cada aluno com os seus aprendizados e a sua escolha; a tela entre as provas com
os dois; o fio e o resto da dupla valendo dentro do semestre.

## 4. A ordem

| Passo | Branch | O que entra | Jogável? |
|---|---|---|---|
| 1 | `feat/modo-semestre` (a base) | este documento e S1 | não: regras e testes |
| 2 | `feat/semestre-esqueleto` | S2: a entrada, as seis provas seguidas e a tela do fim, sem poder nenhum | sim |
| 3 | `feat/semestre-aprendizados` | S3 e S4, com os poderes que já existem (os sete da INF 216 e o impulso) | sim |
| 4 | `feat/semestre-medir` | S10 | — |
| 5 | `feat/semestre-tela` | S8 | sim |
| 6 | `feat/semestre-especial` | S5 | sim |
| 7 | `feat/semestre-agravantes` | S7, uma matéria por vez | sim |
| 8 | `feat/semestre-catalogo` | S6: os aprendizados de matéria | sim |
| 9 | `feat/semestre-placar` | S9 | sim |
| 10 | — | S11, a dupla | sim |

## 5. O primeiro catálogo

Ideias para começar, e não uma lista fechada. "Existe" quer dizer que o
comportamento já está no jogo, em outro lugar.

### Gerais

| Aprendizado | O que faz | Existe |
|---|---|---|
| Tiro duplo | duas dúvidas lado a lado | `Player::Reforcar` |
| Leque | cada tiro sai com vizinhos abertos em leque | prova 7 da INF 216 |
| Teleguiado | o tiro vira para o professor | prova 7 |
| Ricochete | o tiro quica nas bordas | prova 7 |
| Gigante | o tiro fica maior | prova 7 |
| Drone | um drone orbita o aluno e atira | prova 7 |
| Escudo em ciclos | invencível um pedaço de cada ciclo | prova 7 |
| Arranque | soltar o foco depois de segurá-lo dá um disparo de velocidade | `Player::Impulsionar` (prova do FPS) |
| Bolha de foco | focado, os tiros perto do aluno andam devagar | — |
| Raspão carregado | cada raspão enche um escudo; cheio, o próximo acerto não vale | `Raspao.h` |

### De matéria

Um por matéria; o nome é o conceito. Muitos aproveitam o golpe do orientador
(`Golpe.h`) ou o poder dele (`Poder.h`).

| Matéria | Aprendizado | O que faz |
|---|---|---|
| INF 110 (André) | `for` | a cada tantos tiros, uma rajada de três |
| INF 213 (Salles) | pilha | os tiros do professor que encostam num tiro seu são empilhados e voltam nele (LIFO) |
| INF 250 (Ricardo) | *pipeline* | os tiros saem em rajadas de quatro estágios, cada um mais rápido |
| INF 220 (Thiago) | `ROLLBACK` | um acerto por fase é desfeito: a nota volta e o aluno volta para onde estava um segundo antes |
| INF 340 (Luizinho) | `try / catch` | de tempos em tempos, o próximo acerto é capturado e vira um leque no professor |
| INF 331 (Vladimir) | autômato | o tiro muda de estado no caminho: depois de uma distância, se divide |
| INF 420 (Júlio) | agentes | parte dos tiros caça o professor |
| INF 221 (Maria Lúcia) | *observer* | a cada quatro tiros seus, sai um a mais, de outro ângulo |
| INF 321 (Lucas) | `Promise` | de tempos em tempos, uma promessa vai até o professor e volta, desfazendo tiros pelo caminho |
| INF 310 (Vitor) | semáforo | focado, uma porta acima do aluno faz os tiros passarem um por vez |
| INF 332 (Arroyo) | divisão e conquista | o tiro que desfaz um tiro do professor vira dois |
| INF 451 (Goulart) | *Round Robin* | o tiro troca de tipo a cada quantum |
| INF 425 (Daniel) | k-médias | o Ponto Extra junta os tiros em volta em poucos, em vez de limpar a tela |
| INF 429 (Michel) | câmera escura | uma parede acima do aluno devolve para cima o tiro que a cruza |
| INF 491 (Sabrina) | hélice | os tiros sobem em dupla hélice e varrem o que encostam |

### Defesa que muda o jogo (P2)

`ROLLBACK`, `try / catch`, semáforo, câmera escura, bolha de foco e raspão
carregado: nenhum deles é "perde menos nota". Cada um protege numa hora, num
lugar ou num gesto, e o aluno tem de jogar em volta dele.

### Agravantes

Para as matérias dos grupos de cima (seção 6). Cada um tem três níveis: mais
coisa, mais rápido, mais tempo.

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

Até S10 existir, cada passo mede o que der com as ferramentas de sempre (a
suíte, e a linha de base, que não pode mudar — P1). Com S10, cada aprendizado e
cada agravante novo entra com a curva do semestre antes e depois, como as
mudanças de balanceamento do resto do jogo.
