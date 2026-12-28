# Requisitos — Modo Semestre

Escrito em 12/12/2026, antes do código do modo. A branch base é
`feat/modo-semestre`; cada sistema da seção 3 sai dela numa branch própria e
volta para ela, e só a base vai para a master, quando o modo estiver de pé.

**Revisto depois do passo 5**: os poderes do semestre são **passivos** e vêm
**sete por matéria** (eram três até o passo 6, cinco até a classe Ponto Extra, 4.8, e
seis até a classe Foco, 4.10). Cada matéria aprovada oferece três poderes dela,
sorteados entre os sete, que agem sozinhos, de tempos em tempos ou quando algo
acontece; três da mesma classe fecham um combo (S12). Não há mais especial no
Botão 3 (S5). O Ponto Extra, no Botão 2, só vale depois do primeiro poder da classe
dele (D16), e o Modo Foco, no Botão 4, também (D20). O catálogo é o da seção 5, e a
ordem dos passos é a da seção 4.

## 0. A ideia

Um modo quase *roguelike*: **oito matérias seguidas**, e o aluno sai de cada uma
mais forte.

- As **três primeiras** são a prova de sempre, sorteadas entre as mais fáceis da
  linha de base: a primeira no Normal, a segunda e a terceira já no Difícil.
- As **cinco últimas** sobem aos poucos: duas médias, duas difíceis e uma optativa,
  todas no Difícil.
- Da terceira em diante, por cima da prova de sempre, vêm os extras:
  **agravantes** — mecânicas a mais, ligadas ao tema da matéria, que enchem a
  tela de tiros (muitos, e lentos, como num *touhou*) e apertam o espaço do
  aluno — e **fases extras** do professor.
- Depois de cada matéria aprovada o aluno **escolhe um aprendizado** entre três
  dela, sorteados. Todos são **passivos**: agem sozinhos, de X em X segundos, a cada
  tantas Dúvidas ou quando algo acontece, sem botão nenhum. O jogo dele ganha um
  conceito da matéria, como se a tivesse aprendido. Ele chega às cinco últimas com
  três poderes e continua juntando.
- Ele **começa sem o Ponto Extra**: nem a estrela no bolso, nem as que o professor
  solta. O primeiro poder da classe Ponto Extra, de qualquer matéria, o libera (D16).
- O aluno tem de se sentir cada vez mais poderoso, e o desafio tem de
  acompanhar.
- Todo semestre, até o reprovado, rende **horas complementares**, que compram
  melhorias pequenas para os próximos (S14).
- O modo só abre para quem passou no TCC pelo menos uma vez.

O fio da história já existe: na prova 7 da INF 216 (`TresPoderes`), o professor
de Jogos Digitais enfia um sistema de poderes no jogo — três cápsulas, o aluno
escolhe uma. No semestre, que abre depois do TCC, esse sistema vale de verdade.

## 1. Princípios

| # | Princípio |
|---|---|
| P1 | **O jogo de sempre não muda.** Fora do semestre tudo é byte a byte o de antes: a linha de base não muda com nada deste modo. |
| P2 | **Todo poder é passivo e muda o jeito de jogar.** Ele age sozinho: de X em X segundos, a cada tantas Dúvidas, ou quando algo acontece (um acerto, um raspão). O aluno não aperta nada para usá-lo, e o Botão 3 continua livre. As exceções são as duas classes que abrem um botão do jogo de sempre: a Ponto Extra (D16), o Botão 2, e a Foco (D20), o Botão 4. Gastar e segurar são do aluno, e o que cada poder delas faz com isso é sozinho. Ele se vê, e muda onde vale a pena ficar: embaixo do professor, longe dos tiros, no caminho do retorno. |
| P3 | **Todo poder é do curso**: traz um conceito da matéria de onde vem, no nome, na regra e no desenho. O efeito pode ser um dos de sempre (Dúvidas a mais, um escudo), desde que o conceito diga como: os agentes atiram sozinhos, os *guardrails* barram. |
| P4 | **O desafio acompanha, e isso se mede**: a curva do semestre sai de pilotos que escolhem aprendizados (S10), como a do resto do jogo sai da linha de base. |
| P5 | **Reaproveitar antes de criar**: o motor dos poderes do aluno da INF 216, os poderes dos orientadores do TCC como base de ideia (a pilha, o `HLT`, o rodízio, os agentes viram passivos), o impulso, a prévia animada da escolha do orientador (seção 3). |
| P6 | **O semestre se registra à parte**: ele não mexe no curso do aluno (recordes, reprovações, ajuste), e as tentativas dele vão marcadas para a análise. |
| P7 | **Aos poucos**: cada sistema numa branch, e cada passo testado ou jogável sozinho. |
| P8 | **Cada poder tem a sua cara**: a forma do efeito é o conceito, e ela se lê no meio dos tiros sem esconder nenhum (seção 5.1). |

## 2. Decisões

As marcadas como **proposta** são o ponto de partida do código, e mudam fácil:
quase todas moram em `Assets/semestre.json` ou numa constante.

| # | Questão | Decisão |
|---|---|---|
| D1 | Quem abre o modo | **Decidido** (24/12/2026): **aprovado no TCC**, sozinho ou em dupla, em qualquer nível, pelo menos uma vez (`Semestre::Liberado`); antes era a INF 216, a secreta. "Concluir" aqui é passar, com 60. Quem tinha aberto o modo pela INF 216 e ainda não passou no TCC o vê fechar até passar, sem perder as horas, as melhorias nem o recorde. **Proposta**: para a dupla abrir, basta um dos dois |
| D2 | Quantas matérias | **Oito** (eram seis; D17): três de aquecimento e cinco que sobem aos poucos |
| D3 | As três primeiras | **Decidido** (22/12/2026): a primeira no Normal; a segunda e a terceira no Difícil (eram as três no Normal). Sorteadas entre as seis mais fáceis da linha de base (seção 6), sem repetir, da mais fácil para a mais difícil; só a terceira tem extras (D4). Para serem sempre as mesmas, basta deixar três no grupo |
| D4 | As cinco últimas, e os extras | **Decidido** (22/12/2026, e repartido em oito provas pela D17): duas médias, duas difíceis e uma optativa, no Difícil. Da terceira prova em diante, projéteis extras (agravante 1, 1, 2, 2, 3 e 3) e fases extras (1, 1, 1, 2, 2 e 2). O nível e os extras de cada etapa estão no arquivo |
| D5 | Reprovar | **Proposta**: reprovar uma matéria encerra o semestre. A repescagem de cada prova (a fase final, entre 40 e 60) continua sendo a segunda chance. Quem comprou a Prova Substitutiva (D19) refaz uma |
| D6 | A nota de cada matéria | **Proposta**: começa em 40, como sempre. A alternativa — a nota passar de uma prova para a outra, como vida — fica para depois da medição |
| D7 | O resultado do semestre | **Proposta**: quantas foram aprovadas e o CR (a média das notas tiradas, a reprovada inclusive) |
| D8 | Quando se ganha poder | **Decidido**: um aprendizado por matéria aprovada, escolhido entre **três cartas da matéria** que acabou de ser aprovada, sorteadas entre os sete poderes dela (D14, seção 5.2). São sete escolhas no semestre inteiro, e a última prova não dá escolha |
| D9 | Repetir um aprendizado | **Não acontece**: cada matéria cai uma vez no semestre, e as cartas são só dela. Por isso **não há níveis**: cada poder vem inteiro na primeira vez |
| D10 | O Botão 3 | **Decidido**: no semestre, como no resto do solo fora do TCC, ele não faz nada. Os poderes do semestre são passivos (P2): não há especial |
| D11 | O semestre e o curso | **Proposta**: as provas do semestre não mudam recorde, reprovação, ajuste, menções das matérias nem a prova da semana. O semestre tem o recorde e o ranking dele |
| D12 | Dupla | **Feita** no passo 15 (S11): as provas e as notas são dos dois, e cada aluno tem o caderno e a escolha dele. **Proposta**: cada um tem o sorteio de cartas dele, e os dois podem ficar com o mesmo poder |
| D13 | No gabinete | A escolha entre as provas tem tempo (acabou, escolhe sozinho; S4, feito), e o semestre largado pela ociosidade vai para a ficha como trancado (S9, feito) — menos na tela entre as provas, em que ele fica guardado para continuar (#70). As horas das provas que ele já fez ficam (S14) |
| D14 | Quantos poderes por matéria | **Decidido**: **sete** por matéria (cinco até a D16, e seis até a D20), e a escolha mostra **três, sorteados** entre eles, para cada semestre montar uma *build* diferente. O sorteio sai da semente do semestre e tem pesos (S13): o mesmo semestre, com as mesmas escolhas, dá as mesmas cartas. **Proposta**: os sete são um de cada classe — tiro, defesa, campo, raspão, Ponto Extra e Foco — e mais um de qualquer das quatro primeiras |
| D15 | Combos | **Decidido**: cada poder é de uma **classe** (a etiqueta da carta), e juntar **três da mesma classe** dá o **combo** dela: um poder a mais, que vem sozinho e mexe nos poderes daquela classe (S12). Os quatro primeiros combos e os números fecharam no passo 9 (S12), o quinto, o do Ponto Extra, veio com a D16, e o sexto, o do Foco, com a D20 |
| D16 | O Ponto Extra no semestre | **Decidido** (23/12/2026): o aluno começa o semestre **sem** o Ponto Extra, e ele é uma **classe de poderes**. O primeiro dela, de qualquer matéria, o libera, e cada um muda alguma coisa nele; três fecham um combo em que o professor solta muito mais estrelas (4.8). **Gastar não limpa mais a tela toda no começo**: faz o que os poderes da classe que o aluno pegou mandam, e a limpeza de tela toda vem com o combo |
| D17 | Oito provas | **Decidido** (23/12/2026): oito matérias, e não seis, para caber mais de uma *build*. **Proposta**: três fáceis, duas médias, duas difíceis e uma optativa, com os extras da D4 subindo aos poucos e um **aperto** nas quatro últimas (1, 2, 2 e 3): cada grau põe 5% na rapidez dos tiros do professor e 15% no que um acerto tira da nota, porque quem chega lá tem até sete aprendizados (4.8, 7.9) |
| D18 | A classe Raspão | **Decidido** (23/12/2026): os efeitos que acontecem quando o aluno passa de raspão em tantos tiros viram uma classe, com uma *build* só deles, **no lugar da de movimento** (4.9). Se a primeira carta de cada classe libera algo, como a do Ponto Extra libera, fica para depois (a da classe Foco libera; D20) |
| D19 | O que fica de um semestre para o outro | **Decidido** (24/12/2026): as **horas complementares** saem do Normal e do Difícil e passam a ser só deste modo. As provas rendem horas, e elas compram cinco melhorias de três níveis, guardadas na ficha de cada aluno, no gabinete também (S14). As optativas, que se compravam com elas, abrem só com as menções. O **ritmo**, depois de o Nathan jogar: um semestre inteiro com notas de 70 a 89 paga três melhorias, e não quatro (até 28/12/2026, nem três), passar nas três primeiras provas já paga uma, e perder de propósito não rende nada. O ranking **não** marca quem jogou com melhorias: no fim das contas, todos vão comprá-las. **Proposta**: os números que cumprem isso, e os efeitos |
| D20 | O Modo Foco no semestre | **Decidido** (25/12/2026): o aluno começa o semestre **sem** o Modo Foco, e ele é uma **classe de poderes**, com um em cada matéria que dá carta, como a do Ponto Extra (D16). O primeiro dela o libera, e a carta diz isso. Cada um faz alguma coisa enquanto o aluno segura o foco, ou quando ele solta, e três fecham um combo (4.10). Como o foco deixa o aluno mais lento, a recompensa tem de valer a lentidão, e a classe tem de ter como se defender dentro dele. **Depois de o Nathan jogar**, no mesmo dia: os poderes continuam fortes, mas os da classe juntos não podem proteger mais que uma *build* de defesa, e a hitbox nunca fica com menos de 3 px (4.10, 7.14). **Proposta**: os treze poderes, as onze conexões, o combo e os números |
| D21 | A prova final | **Decidido** (26/12/2026): depois da oitava prova, uma nona, que se pode recusar: a INF 216 refeita para ser a luta mais difícil do jogo. Abre para quem já passou na INF 216 do curso e concluiu o semestre com **todas** as melhorias no último nível, rende muitas horas, e termina numa **Fase Final** com outra arte, outro cenário e outros ataques (S15). **Decidido** (27/12/2026): recusá-la não muda nada, mas reprovar nela, ou desistir no meio, encerra o semestre em derrota e tira metade das horas que ele rendeu; antes dela, quem joga escolhe um aprendizado qualquer de todos os que faltam. **Proposta**: ela não entra no CR; na dupla, basta um dos dois cumprir as duas condições; as 120 h; e cada peça das provas |

## 3. Os sistemas

Cada sistema diz o que já existe e onde ele entra.

### S1. As regras do semestre — *feito na base*

O que é puro e decide o resto: quem abre o modo (D1), o plano das oito provas e
o andamento (D5, D7).

- `Source/Curso/Semestre.h`: `Liberado`, `LerRegras`, `Plano` e `Andamento`.
  Não conhece Game nem SDL.
- `Assets/semestre.json`: os grupos de matérias (da mais fácil para a mais
  difícil) e as oito etapas (grupo, nível, agravante, fases extras e aperto).
- O plano sai de uma semente (`Variacao::Sorteio`), como cada luta: a mesma
  semente, o mesmo semestre — para a simulação e para um ranking de "semestre da
  semana", se um dia ele existir.

### S2. A entrada e o caminho entre as provas — *feito no esqueleto*

- **A porta**: a escolha da dificuldade (`EscolhaDaDificuldade`) ganha uma
  terceira resposta, a faixa **MODO SEMESTRE** embaixo dos dois cartões, quando
  `Game::SemestreLiberado` vale: quem joga já passou no TCC (D1), e na
  dupla basta um dos dois (S11). Os lados trocam entre Normal e Difícil; para baixo o cursor vai à faixa
  e, dela, ao botão das horas complementares (S14), e para cima volta ao nível em que estava
  (`Semestre::Mover`). Ela ficou ali, e não na seleção de fases, porque aquela tela já pergunta
  "Como você vai encarar o semestre?", e o semestre é uma terceira resposta, com
  a curva dele (D3, D4); a seleção de fases é uma grade de matérias, com os
  quatro botões ocupados.
- **Os efeitos da entrada** (22/12/2026, issue #14): a faixa mostra as oito
  provas em miniatura, que acendem uma a uma até o capelo de quem conclui, cada
  uma maior e mais vermelha que a anterior, com um reflexo que a atravessa
  (`DrawTrilhaDoSemestreComponent`). A escolha em foco — os cartões Normal e
  Difícil também — cresce, brilha e pulsa (`DrawCartaoComponent`), e com a faixa
  em foco o resto da tela escurece. Enquanto o aluno não termina um semestre, ela
  traz o selo **NOVO!** e faíscas (`Game::SemestreENovidade`). Na tela do semestre as provas entram em fila; entre
  duas, o brilho passa da aprovada para a próxima, e no semestre concluído corre
  por todas. Os tempos são puros (`Interface/Destaque.h`), e nenhum segura o
  botão: confirmar vale desde o primeiro quadro.
- **O traço de pixels** (23/12/2026): as telas de escolha desenham como o título
  do jogo, em pixels de 4 px, com canto em degraus, cor chapada, xadrez entre dois
  tons e contorno azul-marinho (`Pixels.h`), e o movimento passa por poucos
  quadros em vez de deslizar (`Destaque::EmPassos`). Em foco, no lugar do brilho,
  a mira abre e fecha nos cantos do cartão. Vale para o jogo todo: o Normal tem um
  livro que vira a página, o Difícil uma chama, e o menu principal e o losango da
  seleção de fases, um cursor (`DrawCursorDeMenuComponent`). Quem confirma vê a
  escolha piscar por 0,26 s antes de a tela trocar (`Interface/Confirmacao.h`), e
  o botão de novo pula; na seleção de fases, a espera é a do carimbo de
  MATRICULADO (`Interface/Carimbo.h`). Mudar de opção e confirmar têm um som cada
  (`Scenes/SonsDeMenu.h`, gerados por `Ferramentas/gerar_sons.py`). Os traços e as
  luzes dos poderes, na luta e na prévia das cartas, saem em pixels também
  (`DrawLinhasComponent::DefinirPixels`).
- **O dia em que ele abre** (23/12/2026): a luta que abre o modo volta para a
  escolha da dificuldade, e não para a seleção de fases — com qualquer botão, ou
  sozinha depois de 6 s com a nota na tela (`Resultado::kEsperaDaRevelacao`) —, e
  a tela mostra o modo aparecendo: escurece, as oito provas caem uma a uma, cada
  uma com uma nota mais alta, o capelo cai por último e abre a faixa como uma
  janela, com o título **NOVO MODO LIBERADO!**, e ela desce para o lugar já com o
  cursor. Os tempos são puros (`Interface/SemestreAparece.h`), e quem põe em cena é
  a `RevelacaoDoSemestre`. É uma vez por aluno: a ficha guarda `revelado@semestre`
  (`Semestre::FaltaRevelar`), e quem já tinha o modo aberto a vê na próxima vez que
  passar pela tela. Na dupla, só conta quem abriu por conta própria; o amigo tem a
  dele no dia em que passar. O F9 da seleção de fases a faz acontecer de novo.
- **O caminho**: o `Game` guarda o `Andamento` e o nível de antes
  (`ComecarSemestre`, `IrParaAProvaDoSemestre`, `RegistrarNotaDoSemestre`,
  `SairDoSemestre`). A tela do semestre (`TelaDoSemestre`, com os textos em
  `Interface/QuadroDoSemestre.h`) mostra as oito provas em cartões — a da vez em
  dourado, as aprovadas em verde com a nota, a reprovada em vermelho, e a palavra
  embaixo, para quem não separa as cores — e o Botão 1 leva à próxima. Que o
  Ponto Extra começa fechado (D16), a tela não diz: o jogador descobre jogando. A batalha
  da prova usa o nível da etapa, sem orientador e sem o ajuste das reprovações,
  com uma semente por prova (`Semestre::SementeDaProva`); o painel do fim dela só
  tem **Continuar**, que volta à tela do semestre — depois de uma aprovada,
  passando antes pela escolha do aprendizado (S4, `Game::SeguirNoSemestre`).
- **Ver os poderes** (#57): com algum poder no caderno, a tela do semestre tem, embaixo dos
  cartões, a opção **Ver aprendizados**, ao lado de **Próxima prova** (onde o cursor começa), e o
  Botão 3 também a abre; antes do primeiro poder não há o que ver, e ela não aparece. A
  `TelaDosPoderes` (um `PainelDosPoderes` por aluno, com os textos em
  `Interface/QuadroDosPoderes.h`) lista os poderes, os combos, fechados ou pela metade, e as
  conexões, inclusive as da dupla; do que está no cursor, mostra a prévia, o que faz, os
  números e com o que se conecta. A conexão que o poder ainda pode fechar só aparece com uma
  matéria que falta neste semestre e ainda dá carta (`Semestre::MateriasAFrente`), e do combo
  quem fala é a linha dele na lista, e não cada poder da classe (#102). O Botão 2 ou o 3 volta.
- **Trancar**: na pausa da prova, as linhas são **Continuar**, **Opções** e **Trancar o
  semestre** (recomeçar a fase seria a segunda chance que D5 não dá); na tela do
  semestre, a opção **Trancar o semestre**, confirmada duas vezes em 3 segundos (o
  Botão 2, para quem joga sem matrícula). O semestre trancado acaba com as notas que
  tinha, e a prova do meio não conta.
- **Sair e continuar depois** (#70, pedido do Nathan em 25/12/2026): a tela do semestre o
  guarda ao abrir (`Game::GuardarSemestre`), em `Saves/semestre-<matrícula>.json` (na
  dupla, com as duas, em qualquer ordem). Dali se sai pelo Botão 2, fechando o jogo ou
  pela ociosidade, e a faixa do modo passa a dizer **Continuar o semestre: prova 4 de 8**.
  Voltam as provas, as notas, os poderes, as trocas, a Prova Substitutiva já gasta, as
  estrelas, as melhorias com que ele foi para a primeira prova e a semente: sair e voltar não sorteia nada
  de novo. **Começar a prova apaga o arquivo**, e trancar também: sair no meio de uma prova,
  ou antes de chegar à tela seguinte, perde o semestre, para não dar outra chance.
  Quem quer outro semestre tranca o que está no meio. Visitante não guarda. O formato é
  puro, em `Curso/SemestreGuardado.h`.
- **O fim**: a mesma tela, com o título do fim (concluído, trancado ou "fim do
  semestre"), as notas e o CR. Entre as provas, a linha de cima é só a matéria da vez (#92).
- **O curso intacto (D11)**: a prova do semestre não grava nada do curso na ficha (nota,
  recorde, menções, rival, capelo) e nunca é a prova da semana. O que ela deixa são as
  horas complementares (S14), que só valem neste modo. Ela entra
  no `tentativas.csv` com as colunas que a separam das do curso (S9), e fica fora da `vez` e do resumo. No gabinete, a ociosidade que devolve o jogo ao visitante também
  encerra o semestre.
- **A simulação**: `--semestre` entra direto na tela do semestre, com as provas
  da `--semente`; com piloto, as telas seguem sozinhas, e com `--sair-no-fim` o
  jogo fecha no fim do semestre com a linha `SEMESTRE provas=… aprovadas=… cr=…
  concluido=… trancado=…` (`build-e-testes.md`).

### S3. Os aprendizados: o motor dos poderes do aluno — *feito no passo 3; passivo e sem níveis no passo 6*

O coração do modo. O molde vem da INF 216: os poderes do aluno moram dentro do
chefe (`FerreiraPoderes.cpp`) e só valem na prova 7 dele.

- **O que é regra** (`Source/Curso/Aprendizados/`, puro e testado): o catálogo,
  o caderno do aluno (o que ele aprendeu: cada um uma vez, inteiro — D9, sem
  níveis desde o passo 6), as cartas de S4 e as contas de cada poder: o ritmo de
  quem age de tempos em tempos (`Ritmo`: quando age a primeira vez, de quanto em
  quanto e por quanto tempo), a recarga que a grade desenha (`Recarga`), o clock
  do *overclock*, os passos da busca, as esperas da VM, onde voam os agentes,
  quais tiros a alucinação faz falsos. O caderno mora no `Semestre::Andamento`, e
  não no `Player`: ele é do semestre, e a batalha o recebe pronto.

  Cada assunto mora no seu arquivo (era um `Aprendizados.cpp` só até o passo 10):
  `Catalogo`, `Caderno`, `Cartas`, `Combos`, `Ritmo`, `Raspoes` (a conta e o descanso
  da classe Raspão, 4.9), `Rumo` (para que lado se anda, e a virada), `Sinais` (V10),
  `Estrelas` (o Ponto Extra, 4.8), `Foco` (quem tem o Modo Foco, e o que enche com ele
  segurado; 4.10) e `Andares` (o lugar dos desenhos em cima do aluno) na raiz; em
  `Poderes/`, as regras de cada matéria (`INF213.h`…) e as dos combos em campo;
  em `Previas/`, a prévia da carta (`Previa.h`, a única parte que a escolha vê),
  os traços que as matérias dividem (`Desenho.h`) e a prévia de cada poder, no
  arquivo da matéria dele. `Aprendizados.h` junta tudo, para os testes; quem usa
  uma parte inclui só ela. Uma matéria nova ganha `Poderes/INFxxx.h/.cpp` e
  `Previas/INFxxx.cpp`, e só toca nos pontos de registro: o `Id` e a tabela do
  catálogo, a declaração da prévia (`PreviasDosPoderes.h`) e o caso dela no
  `switch` de `Previa.cpp`, e o `Criar` do lado SDL (`Campo.cpp`) — como o
  `Criar*` dos poderes, o despacho fica num lugar só.
- **Quem joga** (`Source/Scenes/Battle/AprendizadosEmCampo.h`): um colaborador
  da batalha (um `OuvinteDaBatalha`), criado só no semestre e só com o caderno
  cheio, que passa cada quadro a um objeto por poder, na ordem do caderno. Os
  poderes moram em `Source/Scenes/Battle/PoderesDoAluno/`, um arquivo cada,
  criados por `PoderesDoAluno::Criar`; o que eles dividem está em `Campo.h` — a
  batalha, o aluno, o relógio da luta (que só anda com a luta valendo), a camada
  de linhas, o carimbo (V5) e os tiros soltos do professor. Os ganchos são os que
  já existiam — a proteção (`Player::Proteger`), o tiro a mais (`Player::DispararExtra`), as Dúvidas no
  ar, que ele vira a cada quadro, no molde do Ferreira, e `Battle::AlunoAcertado`,
  que pergunta antes de tirar a nota (o *snapshot* desfaz o acerto ali) — e
  dois novos: o tiro falso (`BossProjectile::DefinirFalso`), que não acerta nem raspa
  o aluno, e que o piloto não desvia (o da alucinação), e o freio
  (`ProjectileManager::Frear`), que vale um quadro e faz os tiros do professor andarem
  só uma parte do passo (a câmera lenta do *overclock*). O pedaço de uma coisa
  que o chefe repõe a cada quadro (`BossProjectile::DefinirCenario`: a `<div>`
  do Lucas, a barra e a cobrinha do Ferreira, o sítio, a hélice e o glóbulo da
  Sabrina, o disco e o caixeiro do Arroyo) machuca, mas não é tiro solto: os
  poderes e os agravantes não o contam nem o apagam, e só os que fogem do perigo o
  veem (`Campo::Perigos`, `Aprendizados/Alvos.h`). Fora do semestre nada muda: as
  batalhas da linha de base ficam idênticas.
- Os efeitos são de traço, ponto e texto (V9), numa camada de linhas embaixo dos
  tiros e do aluno; os agentes são a figura dos agentes do Júlio (a folha dos
  *tokens*, a mesma do poder dele de orientador).
- **Ficou para depois**: o Ferreira passar para o mesmo motor. O semestre não
  precisa disso, e a mudança mexeria na prova 7 dele (P1); os sete poderes de lá
  (tiro duplo, leque, escudo, teleguiado, ricochete, gigante e drone) continuam
  só nela.
- Os ganchos de que o catálogo (seção 5) precisa: o tiro que sai e o que voa; o
  foco (segurar, soltar, dois toques); o raspão, com o tiro que passou
  (`Poder::AoRaspar`); o acerto que viria (para
  desfazê-lo, ou para segurar o tiro antes); o tiro derrubado; o professor
  mudando de direção; e o Ponto Extra — a estrela pega (`Poder::AoPegarPontoExtra`),
  a gasta (`AoGastarPontoExtra`), quanto vale cada acerto na conta da próxima
  (`AMaisPorAcerto`) e a que fica guardada em vez de cair (`GuardarEstrela`).
- O que já existe e ajuda: o rastro (`Player::LigarRastro`), o guiar dos agentes
  (`Poder::Guiar`, na árvore de busca) e o raspão (`Raspao.h`, do plantão de dúvidas), de
  que vive uma classe inteira (4.9).

### S4. A escolha: um de três — *feito no passo 3; as cartas da matéria no passo 6; o sorteio no passo 7*

- A tela (`EscolhaDoAprendizado`), depois do resultado de cada prova aprovada,
  menos a última: três cartas no molde das do orientador, cada uma com o tipo
  (tiro, raspão, defesa, campo, Ponto Extra ou Foco), o nome, a matéria e o
  professor de onde ele vem, uma **prévia animada** (`Aprendizados::Previa`, o
  poder em miniatura, em pontos, traços e rótulos curtos), o que ele faz numa frase e os
  números dele. Embaixo, só o que a carta do cursor ativa ou libera; se nada, nenhum
  texto (#124). O manche escolhe e o Botão 1 aprende.
- **O texto da carta** (24/12/2026, pedido do usuário: havia texto demais) é para quem não
  cursa Computação: o tema fica no nome e na prévia, e a frase (`Descricao::linha`, até 80
  letras) só diz o que acontece. Os números (`Descricao::numeros`, até três) são um ícone com
  um texto curto embaixo (`DrawIconeDoPoderComponent`): o relógio (a cada quanto), a ampulheta
  (por quanto tempo), os raspões, a Dúvida, a mira (acertos no professor), o tiro do
  professor, o escudo e a estrela, nas cores da prévia. Distâncias em px e detalhes finos não
  vão na carta: estão nas constantes de `Poderes/`. A legenda de cada passo da prévia saiu. As
  frases dos combos e das conexões seguem a mesma regra, na linha embaixo das cartas.
- **A troca** (23/12/2026): embaixo de cada carta há um botão com duas setas em roda. O manche
  para baixo leva o cursor até ele, e o Botão 1 ali troca a carta por outra da mesma matéria,
  sorteada por peso entre as que o aluno não tem e que não estão na mesa
  (`Aprendizados::CartaDaTroca`). Uma vez por escolha, e cada aluno da dupla tem a dele. O
  número e se ela volta a cada escolha são duas constantes (`Semestre::kTrocas` e
  `kTrocasVoltamACadaEscolha`). A carta nova chega de costas e vira, e o botão
  apaga quando não há mais troca. (Até 24/12/2026 a troca era no Botão 2, sem nada na
  tela além do rodapé, e o jogador não a percebia.) O piloto não troca, então as contas do
  sorteio (S13) são de quem não troca. As trocas da Monitoria (S14) são gastas depois da de
  cada escolha, e não voltam.
- **Antes da primeira prova** a mesma tela abre para quem tem o Veterano (S14), com cartas de
  uma matéria que não cai no semestre.
- As cartas (`Aprendizados::Cartas`, puro e testado; D8, D9, D14): três
  sorteadas entre os poderes da matéria que acabou de ser aprovada que o aluno
  ainda não tem, e na ordem do catálogo — os de tiro, o de raspão, os de
  defesa, os de campo, o do Ponto Extra e o do Foco. Duas saem por peso (S13) e a terceira é a
  vaga livre. O
  sorteio é o do jogo (`Variacao::Sorteio`, o mesmo em qualquer máquina), com a
  semente do semestre e a prova (`Semestre::SementeDaEscolha`): o mesmo
  semestre, com as mesmas escolhas, dá as mesmas cartas. Com três ou menos,
  saem todos, e a semente não muda nada; sem nenhum, a escolha é pulada.
- A tela tem movimento, e os tempos dele são contas puras e testadas
  (`Destaque`). As cartas chegam de costas, uma atrás da outra, e viram: o verso
  mostra o símbolo da classe (`SimboloDaClasse`: a seta do tiro, os dois tiros que passam
  rente do raspão, o escudo da defesa, o alvo do campo, a estrela do Ponto Extra e os quatro
  cantos do visor do Foco), que fica depois ao lado da etiqueta. A do cursor sobe e ganha a mira na cor da classe, e as outras escurecem.
  A que fecha um combo ou uma conexão tem faíscas em volta antes de ser
  escolhida.
- Escolher é um momento: a carta escolhida clareia e ganha o carimbo
  `APRENDIDO!`, a etiqueta dela conta mais um, as outras se desfazem em blocos, e
  a carta voa para a linha `Aprendizados: …` no alto, que passa a mostrar o que
  entrou. Com combo ou conexão o momento é maior: a tela escurece em volta, saem
  três ondas da carta e o anúncio dura 2,2 s, em vez de 1,4 s. Nada disso segura
  o jogador: o Botão 1 vale desde o primeiro quadro da tela, e de novo pula o
  anúncio.
- A carta inteira virando ou voando é uma textura (`DrawFolhaComponent`): o que a
  cena desenha entre as duas ordens da carta sai nela, e ela vai para a tela na
  pose pedida. Parada, a carta é desenhada direto na tela, nítida; e sem textura
  de destino no renderizador ela aparece no lugar, sem o movimento. Cada efeito é
  da carta, e não do lugar dela na tela, para a escolha em dupla poder usá-los.
- **Ficou para depois**: o símbolo da matéria girando em volta do aluno
  (seção 5.1).
- **O tempo da escolha, no gabinete** (D13, 24/12/2026, issue 30): 90 s
  (`QuadroDoSemestre::kTempoDaEscolha`), com a contagem no canto de cima, dourada nos
  últimos 15. É um relógio só para a tela, folgado para a dupla conversar, e mexer no
  manche não o renova. Quando acaba, cada aluno que ainda não confirmou fica com a carta
  do cursor dele, e o semestre segue para a tela entre as provas, onde a ociosidade de
  sempre assume. Nesta tela ela não vale no gabinete. Fora dele, nada muda.
- **Desde o passo 9** (S12): a etiqueta da classe diz quantos o aluno já tem
  dela (`TIRO 2/3`), e a carta que fecha um combo diz qual vem junto
  (`+ COMBO: linkagem`, em dourado). Escolhida, ela ganha o carimbo `COMBO!`,
  e a linha de baixo diz os dois: "Você aprendeu *pipeline* e fechou o combo:
  linkagem."
- **Desde a classe Ponto Extra** (4.8): a carta que o libera leva a etiqueta amarela
  `LIBERA O PONTO EXTRA`. A linha de baixo não explica o que ele é (pedido do Nathan,
  27/12/2026): só chega ao semestre quem já fez o TCC, e o conhece. Escolhida, o carimbo é
  `PONTO EXTRA!`, com o momento maior do combo.
- **Desde a classe Foco** (4.10): o mesmo com o Modo Foco, mas explicado. A etiqueta é
  `LIBERA O MODO FOCO`, com o cursor nela a linha de baixo diz o que ele é ("segure o Botão 4
  na prova para andar devagar, ver onde pode ser acertado e usar este poder"), e o carimbo é
  `MODO FOCO!`. No teclado, os textos dizem o nome da tecla.

### S5. O especial do Botão 3 — *descartado*

Era soltar do aluno os dezesseis poderes de orientador (`Poder.h`,
`PoderEmCampo`), como um especial que carrega e sai no Botão 3. Saiu do plano
na revisão depois do passo 5: os poderes do semestre são passivos (P2, D10), e
os de orientador ficam no TCC. Eles servem de base de ideia: vários dos poderes
da seção 5.2 são a versão passiva de um deles (a pilha, o `HLT`, o `ROLLBACK`,
o `try`/`catch`, o rodízio, o semáforo, as k-médias, os agentes, o autômato que
rejeita).

### S6. O catálogo dos aprendizados

O conteúdo de S3: **sete poderes passivos por matéria** (D14) — um de cada
classe, tiro, defesa, campo, raspão, Ponto Extra e Foco, e mais um de qualquer das
quatro primeiras — para as treze matérias que podem dar escolha (seção 5.2).
Cada um entra com o teste do que é puro, a prévia da carta, a recarga na grade
do canto (S8) e a medição de S10. Entram em levas, matéria por matéria
(seção 4).

### S7. Os agravantes — *feito no passo 13; os das fáceis na nova sequência (4.5)*

As mecânicas a mais da terceira etapa em diante, uma por matéria, com níveis (1,
2 e 3). Cada uma é uma camada por cima da prova de sempre: o chefe continua o
mesmo, e o agravante põe mais coisa em campo — tiros lentos que fecham o espaço,
regras que mudam o campo. Ganchos: o chefe (`Boss`, as fases em `fases.json`) e
a batalha. A seção 5.4 tem a primeira lista. Feito uma matéria por vez; enquanto
uma matéria não tem o dela, a etapa vale só pelo nível (o Difícil).

- **A estrutura** (passo 13): o `AgravanteEmCampo` é um ouvinte da batalha,
  como o dos aprendizados, que a `Battle` só cria no semestre, na etapa com
  agravante e na matéria que já tem o dela (`Agravantes::DaMateria`). Ele solta
  os tiros lentos pela fábrica do próprio chefe (`Agravantes::Lancar`), e um em
  cada três é derrubável. O tipo de projétil é o que cada agravante pede em
  `Agravantes::Projetil`: antes da #9 saía o primeiro do chefe pelo nome, e o
  *deadlock* soltava cópias do Vitor inteiro. O agravante recebe todos os alunos
  da luta: na dupla (S11), o que mira num aluno (o pop-up, o mapa de calor, o
  *overfitting*) alterna entre os dois.
  As regras puras ficam em `Curso/Agravantes/`, e o lado SDL em
  `Scenes/Battle/Agravantes/`; o seletor do CI conta as duas pastas como do
  semestre.
- **Os níveis**: 1 nas etapas 3 e 4, 2 nas etapas 5 e 6, e 3 nas etapas 7 e 8 (D4). Cada
  agravante diz o que cresce de um nível para o outro: mais tiros, mais rápidos e
  mais vezes.
- **Feitos**: o mapa de calor (INF 420), o *overfitting* (INF 425), o *deadlock* (INF 310), a paginação (INF 451), a convolução (INF 429), o laço infinito (INF 110), o vazamento de memória (INF 340), a mutação (INF 491) e o *scope creep* (INF 221), no passo 13; a recursão (INF 332), a fita (INF 331), o *pop-up* (INF 321) e o barramento (INF 250), na nova sequência: os treze da 5.4; e o plano de corte (INF 281), que veio com ela em 25/12/2026.
- **As duas sem agravante**: a INF 220 e a INF 213 são as mais fáceis do grupo
  delas, e as três fáceis sorteadas se jogam na ordem do grupo; então nenhuma das
  duas é a terceira prova. Um teste confere, em cem sementes, que toda prova com
  agravante cai numa matéria que tem o dela.
- **Sem mexer no compartilhado**: o laço infinito, o vazamento, a mutação e o
  *scope creep* mudam os tiros do próprio chefe, mas de fora, pelos tiros soltos
  do `Campo`: o `Boss`, os projéteis e o `ProjectileManager` não mudaram. Cada
  tiro é mexido uma vez só; o reuso do *pool* no mesmo endereço é separado pela
  idade do tiro (`TempoDeVida`). O *scope creep* não chama os ataques das fases
  anteriores (o `ExecuteAttack` é do chefe): guarda as rajadas que viu nascer
  em cada fase e as repete pela fábrica, como os outros.

- **As zonas da arena** (revisão do equilíbrio, 7.8): nas nove matérias da quarta prova
  em diante, o agravante também fecha pedaços do campo, cada um do jeito dele (5.4). A
  zona avisa — o contorno inteiro já no lugar, e a hachura subindo até o alto — e depois
  machuca quem estiver dentro. Não é projétil: nenhum poder a apaga, e a pressão dela é
  a mesma para qualquer *build*.
  - **O que toda zona cumpre** (`Curso/Agravantes/Zonas.h`, conferido em
    `test_zonas.cpp` para toda matéria, nível e vez): avisa por pelo menos 1,2 s;
    as que valem juntas deixam livre pelo menos 35% do campo; e de qualquer lugar
    dele, quem reage em 0,4 s e anda a dois terços da velocidade do aluno escapa de
    todas as da vez. A conta é feita de trás para a frente, lugar por lugar.
  - **O acerto** é o de sempre (`Battle::AcertarOAluno`), um por zona e por aluno,
    e só conta o centro do colisor: a imunidade (o 404, o `try`) passa por ela, e o
    que desfaz acerto a desfaz. No resultado ela aparece pelo nome.
  - **Com os poderes**: o professor parado (o `HLT` e a interrupção) para o relógio
    das zonas. Quem muda de lugar de uma vez (o não determinismo) não escolhe um lugar
    numa zona que vale (`Campo::EmZona`), e quem salta tem 0,8 s de graça para sair de uma. A mesma
    graça vale para quem está preso na corrente do Vitor, contada de quando ela solta:
    ninguém leva a zona de que não teve como sair.
  - **O descanso**: nas fases em que o próprio professor já fecha o campo de parede a
    parede, ou pede que o aluno fique num lugar dele (o monstrinho do Daniel, o sítio
    ativo da Sabrina), as zonas param. Quem diz isso é o `fases.json`, com `"zonas":
    false` na fase ou na etapa (`arquivos-de-dados.md`); na repescagem, elas param em
    toda matéria. Um teste confere que, com os descansos, elas ainda entram em pelo menos
    dois quintos da prova.
  - **Na luta**, o `ZonasEmCampo` tem o relógio, o acerto e o desenho; o agravante o
    cria e a `Battle` só o mostra (`Battle::Zonas`) ao piloto e aos poderes. Na
    troca de fase, a vez em curso se desfaz. O nome da zona fica na caixa mais perto do
    aluno, por cima do que o professor desenha no campo.
  - **O piloto** `esquiva` (e o `caca`) as vê 0,35 s depois de o aviso começar, joga
    onde está até sobrar meio segundo, sai, e não atravessa a que vale. Quando a que
    fecha onde ele está só vale depois de a vizinha abrir, ele espera na divisa. Fora do
    semestre não há zona, e a conta dele é a de antes.

### S8. A tela da luta no semestre — *feito no passo 5; a recarga no passo 6*

- A grade das oito provas (onde o aluno está), num canto.
- Os aprendizados, e quando cada um vai agir de novo (a recarga, V6).

Como ficou (`GradeDoSemestre`, o desenho em `DrawGradeDoSemestreComponent`, o
que cada célula diz em `QuadroDoSemestre::Grade` e `Anotacoes`, puros e
testados):

- **No canto de cima à direita**, espelhando o placar da fase do outro lado, e
  na mesma camada dele: atrás dos tiros, do professor e do aluno (V4). Onde uma
  fase desenha no alto (a tabela das consultas, o professor passando), ela fica
  por cima, como fica por cima do placar.
- **A linha das provas**: oito células nas cores dos cartões da tela do
  semestre — a nota das feitas em verde, a da vez com a moldura dourada e o
  número da matéria ("420"), as que vêm apagadas. As do Difícil têm uma orelha vermelha
  no canto, na cor do selo da barra: a forma diz também, e não só a cor (V8).
- **Embaixo, os aprendizados**, na ordem em que foram aprendidos, de três em
  três por linha (o painel cresce uma linha a cada três; na última prova são sete, e
  até dois combos): a **recarga** de cada um, na cor do aluno (V2, V6), e o
  nome curto (`Descricao::curto`: "árvore", "overclock", "agentes"). Esperando,
  a barra enche até ele agir de novo; agindo, ela fica cheia da cor do aluno, e
  o branco por cima esvazia até o fim da vez (`Aprendizados::Recarga`, que cada
  poder dá a cada quadro). A árvore, que age sempre, fica acesa; os *guardrails*
  que caem antes da hora voltam a encher dali. Nos da classe Ponto Extra, a barra
  cheia diz que há o que gastar; senão, quanto falta da próxima estrela. É o que
  sobrou do "especial carregando", que saiu com S5. Sem nenhum aprendizado, o que a
  prova vale:
  "Cada prova aprovada vale um aprendizado."
- **Em dupla** (S11), os dois cadernos, um embaixo do outro, cada um na cor do
  aluno dele, com um risco entre eles.
- As células e os nomes são montados uma vez, no começo da luta; a recarga
  anda a cada quadro. Só desenha: a medida de cada luta não muda por ela.

### S9. O registro e o placar — *feito no passo 14*

- **A ficha** (`Ficha.h`, versão 13): o melhor semestre do aluno em `"semestre"`
  (provas feitas, aprovadas, CR, concluído, quando e os aprendizados, escritos
  como o `--aprendizados`) e as menções dele em `"mencoesDoSemestre"`. Só quando
  há; a ficha de antes lê sem eles, e o que não fecha (mais aprovadas que provas,
  concluído com reprovada, CR fora de 0 a 100) é descartado com o motivo. As horas
  complementares e as melhorias (S14) ficam em `"horasDoSemestre"`. A regra é pura, em
  `Aluno/RecordeDoSemestre.h`: o melhor é o de **mais provas aprovadas** e, no empate, o de
  **CR maior**; o empate inteiro deixa o de antes.
- **Em dupla** (S11), outro recorde, à parte do de quem joga sozinho: o melhor
  semestre em dupla fica em `"semestreDupla"`, com a matrícula do `"parceiro"`, na
  ficha dos dois. As provas e o CR são da dupla; o caderno e as menções, de cada
  um.
- **Quando grava** (`Game::RegistrarFimDoSemestre`): uma vez, quando o semestre
  acaba (reprovou, trancou ou concluiu), só com ficha (o visitante não grava) e
  nunca na simulação; o trancado antes da primeira prova não conta. O largado
  pela ociosidade do gabinete conta como trancado, e grava igual (D13), a não ser que
  esteja guardado entre as provas (#70).
- **As menções do semestre**: catorze, e uma dourada (issue #48). Pedem o semestre concluído, menos a Turma
  Fechada e a Indecise:
  - *Semestre Concluído*, *Com Distinção* (CR de 90 para cima) e *Um Aprendizado Só* (um ou nenhum);
  - pela build: *Turma Fechada* (o combo de uma classe, mesmo reprovando; as seis classes, somando os
    semestres em `"classesFechadas"`, dão a versão dourada), *Tudo se Conecta* (três conexões ativas, com as da
    dupla), *Passou Raspando* (com o combo de Raspão) e *Caçador de Décimos* (com o de Ponto Extra);
  - pelo desafio: *Autodidata* (sem carta nenhuma), *Semestre dos Sonhos* (90 ou mais em todas as provas) e
    *Na Prova Final Eu Recupero* (menos de 70 na primeira prova, ou a Substitutiva gasta nela);
  - pela graça: *Trabalho em Grupo* (em dupla), *Indecise* (a troca de cada escolha e as da Monitoria), *Estilo
    Acima de Tudo* (usando um cosmético) e *Look Completo* (usando um de cada lugar da
    personagem ao mesmo tempo; a moldura e a barra não contam, porque em dupla são dos dois).

  O que a marca não guarda sai de `Semestre::JeitoDe`, e a regra, de `RecordeDoSemestre::Ganhas`.
  As das matérias (`Mencoes.h`) não mudam: estas são do semestre inteiro. A tela
  do fim mostra, em dourado, o recorde novo e as menções novas.
- **Os broches** (`Scenes/FileiraDeBroches`): no boletim, embaixo do nome, um por menção, com os que faltam em
  silhueta. Só para quem já abriu o modo. O Botão 1 leva o cursor a eles, com um quadro que diz como se ganha
  cada um, e ali ele põe um ganho ao lado do nome (`"broche"` na ficha), que aparece no boletim e na seleção
  de fases.
- **Ver os poderes na escolha** (#125): na tela da carta, o Botão 3 abre, por cima das cartas, os poderes que a
  pessoa já tem (o mesmo `PainelDosPoderes`), e o Botão 2 ou o 3 volta para as mesmas cartas, com o cursor no
  lugar. Antes do primeiro poder ele não aparece. Em dupla, cada um abre os dele na própria metade. No gabinete a
  contagem segue, e quando ela acaba vale a carta do cursor.
- **Recusar a carta**: na escolha, o Botão 2 apertado duas vezes segue sem levar nenhuma. No gabinete, o tempo
  que acaba ainda leva a do cursor.
- **A sequência de provas** (22/12/2026, issue #13): quando a dificuldade das
  provas muda, o recorde de antes não se compara com o de agora. O
  `semestre.json` diz qual é a sequência (`"sequencia"`), a marca guarda a dela
  (sem número, a primeira), e a primeira marca da mais nova toma o lugar da de
  antes, com qualquer nota. O ranking só mostra a mais nova que alguém já jogou.
  As menções já ganhas ficam. A dupla tem a dela (`"sequenciaDaDupla"`), que sobe também quando só a
  dupla muda: está na 5, desde o aperto da dupla (7.12). A outra está na 4 desde as oito provas (D17): um semestre de seis
  não se compara com um de oito.
- **O ranking de semestres**: o Botão 3 na tela do fim abre a `TelaDeRanking`
  em duas listas, *Sozinho* e *Em dupla* (`PedidoDeRanking::semestre`;
  `Ranking::DeSemestres` e `DuplasNosSemestres`), começando pela de quem jogou:
  aprovadas de feitas e o CR, em dourado o concluído. A dupla aparece uma vez, com
  o melhor semestre dela nas duas fichas. Quem jogou com melhorias (S14) não tem marca. No
  ranking do curso (o do menu e o do boletim sem matéria em foco), as mesmas duas vêm depois
  das quatro das notas (`Ranking::Abas`), se alguém da turma já liberou o modo: até lá ele é
  segredo. E um cartaz de cada lista na atração (`Atracao::CriarSemestres`), entre as listas
  do curso e o mural.
- **O `tentativas.csv`** (`Pesquisa/Tentativas.h`, formato 8): as colunas
  `semestre` (a semente), `etapa` (1 a 8), `aprendizados` (o caderno ao começar
  a prova; em dupla, cada linha traz o do aluno dela), `melhorias` (as das horas
  complementares, S14) e `substitutiva`, vazias nas provas do curso. A prova do semestre tem `vez` 0 e fica
  fora do resumo, para a análise não misturar as provas do semestre com as do
  curso (D11; `dados-das-tentativas.md`).

### S10. Medir — *feito no passo 4; o piloto em rodízio no passo 6; com o sorteio no passo 7*

- `Simulacao`: `--semestre` (o semestre inteiro numa linha de comando, com a
  semente presa), `--aprendizados "overclock,arvore"` (o caderno com que o aluno
  começa; uma chave repetida vale uma vez) e `--etapa K` (direto na prova K, com
  as de antes aprovadas, raspando, e a escolha de cada uma já feita).
  `--aprendizados piloto` é o caderno que o piloto teria juntado até ali
  (`Semestre::CadernoDoPiloto`). Com `--jogadores 2`, o semestre é em dupla, e o
  `--aprendizados` separa o caderno de cada aluno com ponto e vírgula
  (`"overclock;hlt,ecc"`); um só vale para os dois.
- **A regra fixa do piloto**: em cada escolha, a carta do rodízio
  (`Semestre::CartaDoPiloto`), pela etapa, entre as três sorteadas — a primeira
  na 1ª, a segunda na 2ª, a terceira na 3ª, a primeira de novo na 4ª e a segunda
  na 5ª; com menos cartas, a última que houver. O caderno do piloto
  (`Semestre::CadernoDoPiloto`) refaz o sorteio de cada escolha com a semente do
  semestre: são as cartas que a tela mostraria. Com o sorteio e o rodízio, a
  linha de base exercita classes diferentes de semente para semente. Como os
  poderes são passivos, ele não faz nada de diferente por causa deles: é o
  piloto de sempre (`segue`, atirando). A exceção é o Ponto Extra, que ele gasta
  desde a classe nova (`Simulacao::GastarPontoExtra`, só no semestre): com quatro
  tiros a 140 px ou menos, ou com o bolso cheio e seis à vista; em dupla, quando o
  aperto é do parceiro. E, com algum poder da classe Foco, ele segura o foco em ciclos, 3,2 s
  segurando e 0,8 s solto (`PilotoDoAluno::SeguraOFoco`): age o que acontece enquanto se segura, e
  o que sai ao soltar. Ele não escolhe a hora de soltar, como quem joga escolhe. Ele não
  escolhe bem: escolhe sempre do mesmo jeito, e é isso que deixa a medida
  comparável de um passo para o outro.
- **A linha de base do semestre** (`Ferramentas/linha-de-base-semestre.sh`): as
  oito etapas das sementes 1 e 7, cada uma sem aprendizado nenhum e com os do
  piloto, uma luta por combo e uma com dois (S12, desde o passo 9), cinco em dupla
  (S11, desde o passo 15; uma delas com conexões entre os dois alunos), três com
  conexões (S13), e uma da INF 491 e uma da INF 331, que o sorteio das outras não dá
  (desde 25/12/2026) — 47 lutas —, comparadas quadro a quadro com as gravadas em
  `Ferramentas/linha-de-base-semestre/`. Ela fica numa pasta à parte, e não em
  `Ferramentas/linha-de-base/`, porque o script de lá compara tudo o que está na
  pasta dele, e as duas mudam por razões diferentes: um aprendizado ou um
  agravante novo muda esta de propósito, e as 89 não podem mudar (P1).
- **A conta de P4** sai no fim de cada rodada do script (com `--tabela`, da
  gravada): em cada etapa, a nota sem e com os aprendizados, os acertos
  sofridos e o caderno. A primeira está na seção 7.
- Cada etapa é medida sozinha, e não o semestre de ponta a ponta: uma
  reprovação na etapa 4 não apaga a medida da 5 e da 6, e uma mudança na prova
  de uma etapa não mexe na das outras. O caderno de cada etapa só depende do
  plano e da semente, e não das notas de antes.
- Entra cedo (logo depois de S3), para medir cada coisa que entra.
- **Desde o passo 9**: um segundo piloto, o que monta *build*
  (`Semestre::CartaDoMontador`; `--aprendizados montador` dá o caderno dele e
  escolhe assim nas telas): fica com a carta da classe que o caderno mais tem
  — no empate, a primeira —, para medir os combos (S12). O que cada um fecha está na
  S13. Ele nunca abre o Ponto Extra nem o Modo Foco: as cartas das duas classes vêm por
  último na mão, e no empate ele fica com a primeira.

### S11. A dupla — *feito no passo 15*

Dois alunos jogam o semestre inteiro, cada um com os seus poderes. **As provas,
as notas e o CR são da dupla; o caderno e os combos, de cada um**
(`Semestre::Andamento`, com um caderno e uma escolha por aluno). As conexões valem no
caderno de cada um e também entre os dois (S13, "Entre os dois alunos").

- **Quem entra**: a faixa MODO SEMESTRE aparece também para a dupla quando um dos
  dois já passou no TCC (`Semestre::Liberado`): quem já abriu o modo o
  mostra a um amigo.
- **O sorteio** de cada um é outro (`Semestre::SementeDaEscolha`, com o aluno): o
  do primeiro é o de quem joga sozinho com a mesma semente. As cartas podem
  coincidir, e os dois podem levar o mesmo poder.
- **A escolha**: a tela se divide, J1 na metade da esquerda e J2 na da direita,
  cada um com o próprio controle. Em meia tela só a carta do cursor fica inteira,
  e as outras encolhem ao lado dela (`Destaque::Fila`). Quem escolhe primeiro vê
  *PRONTO*, e a tela só segue quando os dois confirmarem. As cartas, o cursor e o
  anúncio de um aluno são uma `MesaDeCartas`; sozinho, a mesa é a tela inteira.
- **A tela do semestre** mostra no fim o que cada um ganhou, na cor dele; os dois cadernos
  ficam em **Ver aprendizados** (#92). Qualquer um dos dois segue.
- **Na luta**, os poderes dos dois valem ao mesmo tempo, cada um na cor do dono
  (V2): um `AprendizadosEmCampo` por aluno. **O poder que os dois têm se reveza**:
  o relógio do segundo aluno começa meio período atrás
  (`Ritmo::ComecoDoSegundo`), para dois `HLT`, dois `LIMIT` ou dois Round Robin
  não caírem juntos. Quando dois poderes seguram os mesmos tiros, o segundo não
  guarda o zero do primeiro, que os prenderia para sempre.
- **Os projéteis extras** (S7) olham os dois alunos: o que mira num deles alterna,
  e o que nasce no campo nasce longe dos dois.
- **O aperto da dupla** (7.12): da quarta prova em diante, o que sobe a nota vale 60%, e um acerto sofrido
  tira 4 pontos, e não 2,4 (`"apertoDaDupla"`, `Ajuste::ComADupla`).
- **O que a dupla já tem** — o fio, o cadeado duplo, o intercâmbio, o toca aqui —
  vale dentro do semestre. Nas fases extras, o cadeado fecha em metade das lutas,
  como na terceira (`requisitos-coop-2.md`, 2.7).
- **O recorde, o ranking e o registro** estão na S9; a simulação e as lutas em
  dupla da linha de base, na S10. Sozinho, nada mudou: as 26 lutas saíram
  idênticas, quadro a quadro.

### S12. Os combos — *feito no passo 9*

Pedido depois do passo 6: o poder continua sendo da matéria, mas montar a
*build* tem de valer a pena. Cada poder é de uma **classe** — tiro, defesa,
campo, raspão, Ponto Extra ou Foco, a etiqueta da carta —, e juntar **três da mesma
classe** dá o **combo** dela (D15).

- **Como se ganha**: na escolha que completa a terceira da classe, o combo vem
  junto, sem carta (`Aprendizados::Combos::Aprender`): o carimbo `COMBO!` cai no
  campo da carta, e o combo entra no caderno logo depois dela, com a recarga na
  grade do canto (S8) e "(combo)" na lista do caderno. Ele não conta como
  escolha, cada classe fecha um só, e ele não é de matéria nenhuma: nunca sai em
  carta. Com sete escolhas no semestre, cabem dois combos (três de uma classe,
  três de outra e uma de sobra), e o mais cedo que um chega é depois da terceira
  prova — a tempo das cinco últimas.
- **Na escolha**, a etiqueta da classe diz quantos o aluno já tem (`TIRO 2/3`), e
  a carta que fecha um combo diz qual vem junto (`+ COMBO: linkagem`), como
  na seção S4.
- **As alavancas do motor** — a mudança de arquitetura do passo: cada poder tem
  o **seu relógio** (`Aprendizados::RelogioDoPoder`), que o
  `AprendizadosEmCampo` anda a cada quadro, e lê o tempo nele
  (`Poder::Agora`). Sem combo, ele é o relógio da luta, bit a bit: um teste diz
  isso em 5000 passos, e as 22 lutas da linha de base do semestre saíram iguais
  às do passo 8, quadro a quadro. O combo mexe no relógio dos poderes da classe
  dele — **mais devagar na vez** (`naVez`: a vez dura mais) —, e cada poder sabe **agir
  agora** (`Poder::AgirAgora`: o relógio pula para o começo da próxima vez,
  `Ritmo::Pular`; o que age por contagem ou por evento age já), **encher** uma
  fração da espera (`Poder::Encher`, `Ritmo::Adiantar`) e dizer quantas vezes
  agiu (`Poder::Vezes`). O combo só fala com os da classe dele
  (`Poder::Reger`), e eles não sabem de combo. O que ele puxa do relógio vale no
  quadro seguinte (`RelogioDoPoder::Puxar`): o combo age no meio do quadro, e o
  poder que já passou pelo `Atualizar` veria a vez começar primeiro nas colisões —
  era o que fazia o `HLT` esquecer a velocidade dos tiros (7.8). O que fica no
  relógio da luta é o que é do mundo, e não do ritmo do poder: o `HLT` conta o
  tempo dos tiros do professor nele. Por que assim, e não um ganho escrito em cada
  poder: as alavancas do plano — agir junto, vez mais longa — valem para os poderes de
  hoje e para os que vierem, sem um caso para cada um. Os de raspão não têm relógio,
  e sim uma conta; a alavanca deles é `Poder::ComecarDeUm`.
- **Os combos**:
  - **tiro → linkagem** (`gcc -O2`; no código, `Compilacao`, o nome de antes): aos 5 s, e depois a cada 10 s, os poderes
    de tiro agem juntos, e sai a Dúvida compilada: tantas Dúvidas juntas quantos
    poderes de tiro o caderno tem, no mínimo três, uma em cima da outra, num anel
    com o nome `a.out`. Ela é **grande** (2,2 vezes uma Dúvida, no desenho e no
    acerto), **lenta** (520 px/s) e mira onde o professor vai estar (a conta da
    predição, `Predicao::Encontro`). No caminho, o `-O2` **elimina o código
    morto**: o tiro solto do professor que ela toca cai. Os poderes que contam
    Dúvidas veem cada uma das dela — a consulta do `SELECT`, a busca da árvore, a
    mira da predição —, e é assim que ela leva o efeito de cada um.
  - **raspão → *off-by-one*** (`i <= n`; 4.9): a conta de cada poder de raspão começa em 1,
    e não em 0 — já, e toda vez que recomeça (`Poder::ComecarDeUm`) —; a faixa do raspão fica
    40% mais larga (`Player::DefinirAlcanceDoRaspao`), e o anel em volta do aluno cresce com
    ela; e cada raspão solta uma Dúvida a mais no professor, até cinco por segundo (7.15).
  - **defesa → redundância** (o RAID 1): quando um poder de defesa serve — barra,
    apaga ou desfaz (`Poder::Uteis`) —, o mais vazio dos outros enche metade da
    espera (`Encher` 0,5), no máximo um a cada 3 s — o que um disco escreve, o
    espelho também tem —; e o primeiro acerto da prova é desfeito, e depois mais um a cada 20 s (7.15). Antes
    (7.8), toda vez enchia todos os outros, e três defesas se pagavam sozinhas. Os dois discos ao lado do aluno aparecem enquanto há cópia, e
    acendem quando espelham.
  - **campo → interrupção** (`IRQ`): aos 5 s, e depois a cada 10 s, o professor
    para por 1,5 s (`Boss::Congelar`; com o `HLT`, vale o mais longo dos dois), e
    os poderes de campo agem juntos, com a vez 50% mais longa (`naVez` 1,5). O
    professor parado fica entre colchetes. Com o `HLT` e a partição, o pivô empurra os
    tiros congelados, e a vez dele só começa a contar quando o clock volta
    (`Poder::EsperaOClock`): antes, o `HLT` devolvia cada tiro ao lugar, e ele não fazia nada.
  - **Ponto Extra → *overflow*** (4.8): cada acerto conta por dois na próxima estrela —
    o professor solta o dobro —, **gastar limpa 220 px mais longe**, e a que não cabe no bolso transborda: em vez de se
    perder, estoura numa onda curta (260 px) em volta do aluno. O registrador de oito
    *bits* embaixo do professor conta até estourar.
  - **Foco → modo kernel** (o anel 0; 4.10): é o foco sem o preço dele. Segurando, o aluno anda
    a 80% da velocidade de sempre, e não pela metade, e o tempo dos poderes da classe corre um
    quarto mais depressa (`Poder::AcelerarNoFoco`): a onda do *polling* vem a cada 3,2 s, e o lote
    enche em 2,4 s.
- **O que mudou depois da primeira medida** (seção 7.5): a linkagem era do tamanho de
  uma Dúvida e mirava onde o professor estava: lenta assim, errava, e mal mexeu na nota.
  Ficou grande, mira no encontro e elimina o código morto. O combo da classe de movimento,
  o *cache*, saiu com ela (4.9).
- **O piloto que monta *build*** (S10), antes da nova sequência, do sorteio com
  pesos e das oito provas (S13 tem os números de hoje): em 1000 semestres, ele fecha combo em
  107 (64 compilações, 22 redundâncias e 21 *caches*), e o do rodízio em 10. A
  interrupção ele nunca fecha: começa pela primeira carta, e ela quase nunca é a
  de campo. Os planos deixam fechar cada classe — três matérias com um poder
  dela entre as cinco primeiras provas (`Combos::Possiveis`) — em 173 dos 1000
  (tiro, campo e movimento) e 316 (defesa).
- **Medir** (S10): a linha de base do semestre tem uma luta por combo — a `c8_e4`
  (linkagem), a `c17_e4` (*off-by-one*), a `c46_e4` (redundância) e a `c41_e4`
  (interrupção), do piloto que monta *build*, e a `c7_e4`, o *overflow*, e a `c9_e4`, o modo
  kernel, com o caderno montado à mão — e a `c20_e8`, em que ele chega à última prova com dois
  (linkagem e *off-by-one*). As sementes mudam quando o sorteio muda.

### S13. As conexões — *primeira entrega do Buildcraft; 65 desde 25/12/2026*

Pedido em 13/12/2026, pelo documento de design do *Buildcraft* (fora do
repositório): além do combo de classe, uma segunda forma de combinar, a
**conexão** — dois aprendizados certos, de classes diferentes, que juntos mudam
o jeito de um agir. Os combos (S12) não mudam. Desde 24/12/2026, **todo
aprendizado é peça de ao menos uma**, os da classe Ponto Extra também: quem
jogava quase não encontrava conexão nenhuma. A classe Foco (4.10) trouxe onze, e
duas delas, a barreira e o *long polling*, juntam dois poderes da mesma classe: são
as da proposta que o Nathan aprovou.

- **As regras**: a conexão vem sozinha quando o caderno tem as duas peças, sem
  carta e sem gastar escolha, e não entra no caderno: sai dele
  (`Aprendizados::Conexoes::Ativas`). A lista é curada e explícita
  (`Conexoes::Lista`, em `Curso/Aprendizados/Conexoes.h`): nada de uma por par.
  Cada efeito tem limite (`Conexoes::Cota`, um teto de vezes por janela, e o teto
  dos dados de treino), e nenhuma conexão dispara outra.
- **As duas primeiras**:
  - **desvio 301** (*guardrails* + 301, defesa + campo): cada tiro que a grade
    barra volta como Dúvida no professor, do lugar onde foi barrado, com a seta e
    o carimbo `301` em dourado. Até 3 a cada 5 s; a grade já barra três por
    subida, a cada 15 s. O tiro que a grade não barrou não muda.
  - **dados de treino** (o autômato rejeita + retropropagação, campo + tiro):
    cada tiro rejeitado guarda um dado (os quadradinhos dourados à esquerda do
    aluno), até 3; o próximo `backward()` solta uma Dúvida a mais por dado,
    depois das três dele, e os gasta (o carimbo `+N treino`). A recarga da
    retropropagação continua a mesma.
- **As outras dez** (22/12/2026, na revisão do equilíbrio), escolhidas pelo que
  mudam no jeito de jogar, e não pela força. As quatro com uma peça de movimento
  trocaram de par com a classe Raspão (4.9):

  | Conexão | Peças | O que muda | Limite |
  |---|---|---|---|
  | *await* | `HLT` + *Promise* | as Dúvidas atiradas com o *clock* parado esperam no ar e saem juntas, no professor, quando ele volta, cada uma valendo por duas | 6 por vez |
  | teste de Turing | Turing + neurônio | cada disparo do neurônio faz a cabeça ler quatro casas na hora | uma vez a cada 2 s |
  | tabela particionada | `SELECT` + partição | com o corredor aberto, a consulta lê também as duas bordas: o derrubável vira Dúvida, e o professor numa delas leva | 8 linhas por corredor |
  | vetor ordenado | `ORDER BY` + predição | com os tiros em ordem, as cinco próximas Dúvidas preveem: num vetor ordenado, a predição de desvio acerta quase sempre | uma vez a cada 2 s |
  | pop guloso | pilha + guloso | o que a pilha devolve vai primeiro no derrubável mais perto | só as devolvidas |
  | *thrashing* | `malloc` sem `free` + *swap* | quando a memória do professor começa a vazar, o disco descarrega na hora, em leque | uma vez a cada 3 s |
  | limpeza de dados | `DISTINCT` + *outlier* | no fim do *outlier*, os desviados a menos de 40 px um do outro são repetidos, e somem | 8 por vez |
  | passo a passo | divisão + *breakpoint* | o tiro parado vira derrubável, e a Dúvida que o derruba se divide | só enquanto parado |
  | restauração | retropropagação + *snapshot* | o acerto desfeito solta três Dúvidas de onde pegou | uma a cada 8 s |
  | `addEventListener` | *event bubbling* + *observer* | a bolha que chega ao professor notifica os olhos, e eles atiram | uma a cada 1 s |

- **As 53 que são só dados** (42 em 24/12/2026, e as onze da classe Foco): cada uma é uma `Conexoes::Regra` na lista —
  quando o **gatilho** age (ou serve, ou o aluno gasta o Ponto Extra), a outra peça
  responde: age na hora, enche a recarga, solta Dúvidas, acerta, abre tiros ou conta para
  a estrela. Uma nova é uma linha em `Conexoes.cpp`; na luta, todas são a `Ligacao`. A
  cota só se gasta se a outra peça teve o que fazer, e a vez que uma conexão puxou não
  dispara outra (`Campo::Puxar`). Se a outra peça ainda está na vez dela, a puxada começa
  quando essa acaba, uma na fila; e a chamada que o *finally* pede espera a que está no ar.

  | Conexão | Peças | O que muda | Limite |
  |---|---|---|---|
  | pressão de memória | coletor de lixo + malloc sem free | Cada vazamento do malloc adianta a próxima passada do coletor de lixo. | 35% da espera por vazamento, até três a cada 10 s. |
  | processo zumbi | fork() + kill -9 | O tiro que recebe o kill -9 volta como processo filho: o fork() acontece na hora. | Sem esperar a vez dele. Uma vez a cada 8 s. |
  | build quebrado | erro de compilação + testes | O teste que quebra no seu lugar quebra também o build: o professor trava. | A trava do erro de compilação, uma vez a cada 8 s. |
  | deploy desfeito | ROLLBACK + entrega contínua | Cada ROLLBACK que devolve a sua nota adianta a próxima estrela. | Vale 20 acertos na conta da estrela. |
  | webhook | TRIGGER + Kanban | Gastar o Ponto Extra conclui um cartão do Kanban, que cancela os tiros mais velhos. | Até seis tiros, mesmo com poucos em campo. |
  | stdlib.h | vetor dinâmico + malloc sem free | Cada malloc que vaza também aumenta o vetor: a próxima estrela vem mais cedo. | Vale 5 acertos na conta da estrela. |
  | E/S assíncrona | DMA + Round Robin | Gastar o Ponto Extra bloqueia os tiros do professor: o rodízio começa na hora. | Sem esperar a vez dele. |
  | fork bomb | lema do bombeamento + fork() | Gastar o Ponto Extra duplica processos sem parar: um leque de Dúvidas sai de você. | Um, dois, quatro: sete Dúvidas. |
  | fila de prioridade | heap + problema da mochila | Gastar o Ponto Extra recarrega a heap inteira. | Ela já pode extrair os tiros mais perto de você. |
  | gravação em disco | localStorage + swap | Gastar o Ponto Extra grava tudo: o que está no swap volta na hora, como Dúvida. | Tudo o que está no disco. |
  | operator-> | sobrecarga de operador + ponteiro | Gastar o Ponto Extra segue o ponteiro: uma rajada de Dúvidas vai direto no professor. | Seis Dúvidas, uma atrás da outra. |
  | concatenação | fecho de Kleene + acumulador | Cada palavra que o fecho de Kleene solta soma na conta da próxima estrela. | Vale 8 acertos, uma vez a cada 2 s. |
  | contrapressão | LIMIT + produtor-consumidor | Gastar o Ponto Extra segura o produtor: o LIMIT começa na hora. | Sem esperar a vez dele. |
  | recompensa | aprendizado por reforço + caso de borda | Cada defeito que o caso de borda acha é uma recompensa: a próxima estrela vem mais cedo. | Vale 8 acertos, uma vez a cada 2 s. |
  | doze colunas | CSS responsivo + bootstrap | Gastar o Ponto Extra monta a grade: uma Dúvida sobe em cada coluna do campo. | Doze colunas, de lado a lado, como no Bootstrap. |
  | alocação preguiçosa | avaliação preguiçosa + overcommit | Gastar o Ponto Extra cobra a memória prometida: as Dúvidas paradas são avaliadas já, e cada uma persegue o destrutível mais perto (uma por alvo). | Todas de uma vez, três Dúvidas cada; as que ficam sem alvo vão no professor. |
  | backtracking | árvore de busca + n-rainhas | Quando as rainhas apagam tiros, a busca volta com a solução: Dúvidas no professor. | Quatro Dúvidas, uma vez a cada 8 s. |
  | superescalar | pipeline + semáforo | Quando a porta do semáforo fecha, os cinco estágios do pipeline saem de uma vez. | Cinco Dúvidas em leque, a cada vez do semáforo. |
  | finally | try/catch + return | O acerto que o try/catch captura traz o retorno de volta na hora, e ele chama de novo. | Sem retorno no campo, sai uma chamada nova, sem esperar as seis Dúvidas. |
  | nova tentativa | 404 + RPC | O tiro que passa por você no 404 vira uma chamada remota, que chega ao professor. | Três acertos, uma vez a cada 404. |
  | sudo | agentes + chmod 777 | O chmod 777 também dá permissão aos agentes: eles entram na hora. | Se já estão em campo, ficam mais uma vez. Uma vez a cada 8 s. |
  | sobreajuste | alucinação + regressão | Quando o professor alucina, o modelo decora onde ele está: uma rajada vai nele. | Cinco Dúvidas, a cada alucinação. |
  | tiro certeiro | estado morto + bala de prata | Quando o professor cai no estado morto, a bala de prata sai na hora. | Sem gastar a carga dela. |
  | balanceamento de carga | árvore AVL + histograma | Quando a AVL gira, a coluna com mais tiros é cortada. | A mais cheia do campo, uma vez a cada 5 s. |
  | hyper-threading | overclock + fork() | Em 8 GHz, um núcleo vira dois: o processo filho nasce na hora. | Se ele já está em campo, fica mais uma vez. Uma vez a cada 8 s. |
  | fronteira de decisão | fecho convexo + k-médias | Quando o fecho convexo se fecha, os tiros que sobraram perto viram três grupos. | O k-médias na hora, uma vez a cada 5 s. |
  | patos em fila | lista encadeada + duck typing | Os patos entram na fila: cada revoada dá um nó novo à lista encadeada. | Sem esperar o malloc() dela. Um a cada 2 s. |
  | detector de deadlock | deadlock + kill -9 | Cada deadlock acha o próximo culpado: o kill -9 fica armado na hora. | Uma vez a cada 3 s. |
  | correlação espúria | alucinação + correlação | Correlação não é causa, mas convence: o professor alucina na hora. | Sem esperar a vez dela. Uma vez a cada 6 s. |
  | código de Hamming | ECC + fecho de Kleene | Cada palavra do fecho de Kleene leva bits de paridade, que recarregam o ECC. | 30% da recarga por palavra. |
  | teste instável | não determinismo + caso de borda | Cada defeito do caso de borda ora passa, ora falha: adianta o não determinismo. | Metade da espera, uma vez a cada 2 s. |
  | evento concorrente | condição de corrida + observer | Dois tiros que se destroem são um evento: os olhos do observer atiram. | Uma vez a cada 1,5 s. |
  | ponteiro pendente | escopo + ponteiro | Quando o escopo se abre, tiros do professor ficam pendentes: você pode derrubá-los. | Os oito mais perto, a até 320 px; os ponteiros vão atrás. |
  | rede profunda | neurônio + regressão | O disparo do neurônio passa para mais uma camada, e acerta o professor de novo. | Três acertos, uma vez a cada 2 s. |
  | máquina universal | overclock + máquina de Turing | Em 8 GHz, a máquina de Turing lê a fita inteira de uma vez. | Uma Dúvida por 1 na fita, uma vez a cada 6 s. |
  | proxy reverso | 301 + RPC | Cada 301 também é repassado, e chega direto ao professor. | Três acertos, a cada 301. |
  | MapReduce | divisão e conquista + k-médias | O k-médias agrupa, e a divisão espalha: um leque de Dúvidas sai de você. | Seis Dúvidas, a cada k-médias. |
  | escalonador guloso | algoritmo guloso + Round Robin | No começo do rodízio, os tiros que esperam podem ser derrubados. | Os oito mais perto, a até 320 px; as gulosas vão atrás. |
  | injeção de SQL | SELECT + event bubbling | O evento que borbulha leva um DROP TABLE junto, e acerta o professor de novo. | Três acertos, uma vez a cada 2 s. |
  | Promise.race | Promise + condição de corrida | Dois tiros que se destroem são uma corrida: a promessa que ganha vai no professor. | Duas Dúvidas, uma vez a cada 1,5 s. |
  | cópia de segurança | entrega contínua + snapshot | Cada vez que a VM volta ao snapshot, a próxima estrela vem mais cedo. | Vale 20 acertos na conta da estrela. |
  | watchpoint | breakpoint + observer | Cada tiro que o breakpoint para é um aviso: os olhos do observer atiram. | Uma vez a cada 2 s. |
  | índice | JOIN + árvore AVL | Quando a AVL gira, o JOIN junta dois tiros na hora, mesmo com o foco solto. | Uma vez a cada 3 s. |
  | merge sort | recursão + divisão e conquista | Cada Dúvida que se divide põe mais uma onda na pilha da recursão. | Uma onda a cada 1,5 s, até as cinco da pilha. |
  | GPU | SIMD + neurônio | Cada disparo do neurônio também solta quatro Dúvidas em leque. | Uma vez a cada 2 s. |
  | entrada vazia | palavra vazia + caso de borda | Quando a palavra vazia salva você, as próximas Dúvidas valem o dobro. | Oito Dúvidas, uma vez a cada 4 s. |
  | git bisect | busca binária + testes | Quando um teste salva você, somem os tiros da metade longe de você. | O primeiro passo da busca, uma vez a cada 8 s. |
  | IA generativa | gerador + agentes | Quando os agentes chegam, o gerador solta a sequência inteira. | Vinte Dúvidas, uma vez a cada 8 s. |
  | loop infinito | while + kill -9 | Quando o kill -9 apaga um tiro, as quatro Dúvidas do while voltam a girar. | Mesmo com o foco solto. Uma vez a cada 8 s. |
  | teste A/B | amostragem + entrega contínua | Gastar uma estrela transforma em Dúvidas até dez tiros em volta. | Os dez mais perto, sem marcar antes. |
  | versão estável | code freeze + snapshot | Quando o snapshot salva você, os tiros em volta congelam e quebram. | Mesmo com o foco solto. Uma vez a cada 8 s. |
  | barreira | mutex + lote | Quando o cadeado do mutex segura um tiro, o lote se completa na hora. | A rajada inteira, uma vez a cada 3 s. |
  | long polling | polling + sleep() | Cada onda do polling deixa mais longa a corrida do sleep(). | Mais 2 s por onda, até 5 s de corrida. |

- **Na luta**, as doze de código próprio: cada peça avisa o que fez (`Campo::Avisar`), e a conexão, um
  `Poder` sem barra na grade, lê os avisos do quadro depois dos poderes
  (`AprendizadosEmCampo`, `PoderesDoAluno/Conexoes.cpp`). A que muda um poder
  por dentro não mexe nele: pede (`Campo::Pedir`: ler casas, prever, descarregar,
  notificar), e o poder atende no quadro seguinte sem saber de quem veio. O que
  ele faz por um pedido não vira aviso: é assim que uma conexão não dispara
  outra. No começo da luta, o nome de cada uma aparece em cima do aluno. Quando ela age, o
  carimbo dourado bate acima dos carimbos dos poderes (`Campo::LugarDoNomeDaConexao`): as
  duas peças escrevem na mesma hora, e ele sairia por cima delas.
- **O sorteio** (`Aprendizados::Cartas`, `Pesos`): duas das três cartas saem por
  peso, sem reposição. Toda carta vale 2; mais 1 se o aluno já tem poder da
  classe dela; mais 6 se ela fecha uma conexão agora; mais 2 se o par dela, numa
  conexão, é de uma matéria que ainda vai dar carta neste semestre
  (`Semestre::MateriasAFrente`). A terceira é a **vaga livre**: qualquer das que
  sobraram, com a mesma chance. A carta que fecha sai em três de cada quatro mãos (com
  cinco poderes por matéria, eram quase nove de cada dez), e nunca é garantida.
- **As contas do sorteio**, em 1000 semestres de oito provas (o caderno depois das sete
  escolhas), refeitas em 25/12/2026, com os sete poderes por matéria e as 65 conexões; os
  pesos são os mesmos:

  | Quem escolhe | Fecha combo | Fecha dois | Fecha conexão | Fecha duas | Fecha três | Abre o Ponto Extra | Abre o Modo Foco |
  |---|---|---|---|---|---|---|---|
  | ao acaso | 60% | 5% | 50% | 12% | 2% | 65% | 65% |
  | o rodízio do piloto | 55% | 3% | 49% | 12% | 1% | 57% | 69% |
  | a classe que mais tem (o montador) | 100% | 21% | 45% | 10% | 1% | 0% | 0% |
  | sempre a mesma: tiro, defesa, campo ou raspão | 99% a 100% | 24% a 41% | 46% a 57% | 8% a 16% | até 2% | 0% | 0% |
  | sempre o Ponto Extra | 99% | 33% | 44% | 7% | 0% | 97%, em média na 2ª escolha | 0% |
  | sempre o Foco | 98% | 36% | 43% | 8% | 0% | 0% | 97%, em média na 2ª escolha |
  | quem procura conexão | 86% | 11% | 100% | 86% | 39% | 44% | 31% |

  Com um poder a mais por matéria, cada classe aparece menos vezes na mão. Ao acaso, o combo
  caiu de 71% para 60% dos semestres; quem vai atrás de uma classe fecha o combo dela em 67%
  a 90% deles, e antes eram 78% a 97%. A de Ponto Extra junta 3,1 das sete cartas e fecha o
  *overflow* em 67% (eram 3,6 e 78%); a de Foco junta 3,2, e fecha o modo kernel em 70%. Quem
  nunca pega nenhuma das duas joga as oito provas sem o Ponto Extra e sem o foco: é uma
  escolha.
- **Na tela**: a carta que fecha conexão tem a etiqueta ciano
  `ATIVA CONEXÃO: nome` no pé; com o cursor nela, a linha de baixo explica o
  efeito (e, na que fecha combo, `FECHA O COMBO nome:` e o que ele faz) **antes**
  da confirmação, e outra, embaixo, lembra o que faz o outro poder
  (`Você já tem return: ...`; em dupla, `J2 tem return: ...`). A que fecha mais de uma diz
  quantas (`ATIVA 2 CONEXÕES`), e a linha mostra uma por vez, 7 s cada (`1/2`, `2/2`). A que
  ainda não fecha nada não diz o que pode virar, para não encher a escolha (#122): isso fica
  na tela dos poderes, com o que o aluno já tem. Escolhida, o carimbo é `CONEXÃO!`, com um som a mais. As
  conexões ativas ficam numa linha própria na tela do semestre e no alto da
  escolha, com as duas peças, para consulta.
- **Entre os dois alunos** (24/12/2026, pedido do Nathan: que a escolha vire conversa, sem
  complicar o jogo). Uma regra só: **as mesmas conexões valem com uma peça em cada
  caderno**, e quando a carta de um age, a do outro responde. Não há carta, lista nem tela
  nova. Sozinho as regras são as mesmas; só o anúncio do nome, no começo da luta, deixou de
  quebrar em duas linhas.
  - `Conexoes::EntreOsDois` diz quais valem. A que um dos dois já tem inteira é só dele, e
    não vale de novo na dupla.
  - *Na luta*, ela vale no aluno da peça que responde (`Descricao::Alvo`; nas de código
    próprio, o `gatilho` da `Regra` serve só para isso). `AprendizadosEmCampo::Ligar` junta
    os dois campos, e cada um recebe uma cópia dos avisos do outro
    (`Campo::AvisosDoParceiro`). O anúncio diz `conexão com J1: nome`, e um tracejado
    dourado liga os dois alunos no anúncio e a cada vez que ela age. Na `MEDIDA`, o nome
    leva `(dupla)`.
  - *Na escolha*, a carta tem a etiqueta `CONEXÃO COM J2: nome`, na cor do parceiro, e a
    linha de baixo diz com que carta dele e o que muda. A etiqueta é uma só: a que fecha
    também com o que o aluno já tem diz `ATIVA 2 CONEXÕES, 1 COM J2`. **O parceiro também
    vê**: enquanto um está com o cursor nela, a linha das conexões do outro diz
    `J1 pode pegar guardrails: conecta com a sua carta 301 (desvio 301).`.
  - *No sorteio*, fechar com o parceiro pesa o mesmo que fechar sozinho, uma vez só. O
    caderno do piloto (`Semestre::CadernoDoPiloto`) não conta esse peso: as duplas da linha
    de base seguem com as mesmas cartas, mas agora com as conexões entre elas.
  - *As contas*, em 2000 semestres de oito provas, com as sete escolhas feitas. Quem procura
    fica com a carta que fecha com o parceiro e, sem nenhuma, com a que fecha sozinha:

    | A dupla | Entre os dois | Ao menos uma | Três ou mais | De cada um, somadas |
    |---|---|---|---|---|
    | escolhe ao acaso | 0,8 | 57% | 5% | 1,2 |
    | procura conexão | 1,5 | 72% | 21% | 3,9 |

    Ao acaso, a dupla passou de 1,3 para 2,0 conexões por semestre. São poucas de uma vez, e
    a tela não enche. Uma carta que fecha com o parceiro aparece em 11% das segundas
    escolhas, em 42% das quintas e em 64% das sétimas.
  - A força dela na nota ainda não foi medida.
  - *A linha de base do semestre* foi regravada de novo em 24/12/2026, com a autorização do
    Nathan, e foi de 42 para 43 lutas. No CI, as 84 tradicionais e 41 das 42 saíram
    idênticas, quadro a quadro. Só mudou a `d1_e6`, a única em que os dois cadernos fecham
    uma conexão (o *backtracking*): de reprovada, com 39,82, a aprovada, com 82,32. É a
    mesma luta que nas regravações de antes foi de 34 a 86 e de 86 a 40, e sozinha ela não
    mede a força. Entrou a `d3_e4`, com os dois cadernos montados à mão: agem oito entre os
    dois, cinco com código próprio (*await*, dados de treino, *pop* guloso, restauração e
    tabela particionada) e três que são só dados.
  - *O que as duas pegam*, visto com a ligação quebrada de propósito: sem o `Ligar`, as duas
    mudam, e a `d1_e6` volta à nota de antes; sem os avisos do parceiro, ou com a tabela
    particionada no corredor errado, muda a `d3_e4`. O que elas não pegam: o *pop* guloso
    que não olha os tiros que o parceiro já segura, porque isso não acontece nelas.
- **Conferido** na primeira entrega: a suíte (`test_conexoes.cpp` e a linha das
  conexões em `test_aprendizados.cpp`, vistos falhando antes), a fumaça
  tradicional `b0_N_1`, idêntica, e fotos da luta e da escolha. As outras dez
  foram medidas uma a uma na prova 6 (seção 7.8) e fotografadas na luta.
- **A linha de base do semestre foi regravada** em 24/12/2026, com a autorização do
  Nathan, e foi de 40 para 42 lutas. Das 40, 20 saíram idênticas, quadro a quadro: as 16
  sem caderno e as quatro em que o piloto tem as mesmas cartas. Nas outras 20 o sorteio
  deu outras cartas, porque agora toda carta tem par. Três delas estão ali por um combo
  que o caderno já não fechava, e trocaram de semente: a `c8_e4` (*off-by-one*, no lugar
  da `c22_e4`), a `c585_e4` (interrupção, no lugar da `c306_e4`) e a `c40_e8` (dois
  combos, no lugar da `c59_e8`). Entraram a `c3_e4` e a `c3_e6`, com o caderno montado à
  mão: entre as duas agem onze das que são só dados, com todo gatilho e todo efeito da
  `Regra`. Das nove em que o piloto não zerava, uma subiu e oito desceram. Três das cinco
  quedas de até 5 pontos são a mesma troca, as n-rainhas no lugar do guloso na semente 7
  (na 1 foi o contrário, e a nota subiu). A que mais desceu, a dupla da sexta prova da
  semente 1, foi de aprovada, com 86, a reprovada, com 40, com outros cadernos nos dois
  alunos: na regravação anterior ela tinha ido de 34 a 86. São poucas lutas para dizer se
  o semestre ficou mais difícil, e isso não foi medido.
- **De fora, de propósito**: *fork* + não determinismo e lista + coletor, que só
  multiplicariam uma o número da outra. As afinidades também não entraram.

### S14. As horas complementares — *feito em 24/12/2026*

O que fica de um semestre para o outro, como nos *roguelikes* que o Nathan citou (Hades,
Vampire Survivors): reprovar na segunda prova também é ter avançado. As regras são puras
(`Aluno/HorasDoSemestre.h`), e os números, do `semestre.json` (`arquivos-de-dados.md`).

**Quanto rende.** Cada prova, na hora, conforme a nota (pedido do Nathan, 25/12/2026; da 2ª à
8ª, 1 h a mais desde 28/12/2026, também a pedido dele, para comprar mais depressa sem mexer nos preços):

| Nota | Da 2ª à 8ª | A 1ª, a única no Normal |
|---|---|---|
| 90 ou mais | 5 h | 3 h |
| 70 a 89 | 4 h | 2 h |
| 60 a 69 | 3 h | 2 h |
| reprovada | 1 h | 1 h |
| zerada | nada | nada |

O semestre inteiro rende 23 h raspando, 30 h com notas de 70 a 89 e 38 h com 90 em tudo (antes, 16,
23 e 31 h). O resultado da prova diz só quanto ela rendeu.

**O que se compra.** Cinco melhorias de três níveis; o número é o que o nível dá no total.
Tudo junto custa 280 h, pouco mais de 9 semestres inteiros.

| Melhoria | O que faz | Nível 1 (8 h) | Nível 2 (16 h) | Nível 3 (32 h) |
|---|---|---|---|---|
| Monitoria | trocas de carta a mais, no semestre inteiro | 1 | 2 | 3 |
| Prova Substitutiva | refaz, uma vez por semestre, a prova em que reprovou | até a 4ª | até a 6ª | qualquer uma |
| Bolsa de Pesquisa | cada Dúvida respondida vale mais | 4% | 8% | 12% |
| Atestado | os primeiros acertos sofridos em cada prova não tiram nota | 1 | 2 | 3 |
| Veterano | escolhe poder antes da primeira prova | 1, entre 2 cartas | 1, entre 3 | 2, entre 3 |

- **O ritmo** é do Nathan (24/12/2026), em duas rodadas. Na primeira versão ele comprou três
  melhorias num semestre só, e a conta baixou para **nenhum pagar três**, com três provas pagando
  uma. Em 28/12/2026 ele quis o ritmo mais rápido: um semestre inteiro com notas de 70 a 89 **paga três do
  nível 1, e não quatro** (quatro, só com duas notas de 90 ou mais), e passar nas três primeiras provas, até raspando,
  paga uma. A 1ª prova não subiu: é a mais curta, e com 1 h a mais repeti-la com 90 renderia mais por
  minuto que seguir. Na segunda rodada, todo semestre rendia 10 h, e dava para **perder de propósito** na
  primeira prova, o que leva uns 40 s, e ganhar por minuto umas sete vezes o que rende jogar.
- **Por isso a zerada não rende**: zerar é o único jeito de uma prova acabar antes do tempo. E
  as horas acompanham o tempo de prova, para largar o semestre cedo e recomeçar não compensar.
  Uma melhoria garantida em **três** provas é o mínimo em que a conta fecha: com duas, largar
  ali renderia uns 70% a mais por minuto que ir até o fim. Com três, a diferença é de no máximo
  uns 10%, e repetir só a primeira rende menos. `test_arquivos_de_dados.cpp` confere tudo isso.
- **O preço** de cada nível é o mesmo nas cinco, para a escolha ser pelo efeito, e não pela mais
  barata.
- **O semestre continua possível sem nenhuma** (P4). Os efeitos são pequenos, os números das
  provas não mudaram, e a linha de base joga sem melhoria: o piloto parado da segunda prova
  zera a nota em 7 acertos sem nada, e em 10 com a Bolsa e o Atestado no nível 3.
- **Quando entram.** As horas são creditadas e gravadas a cada prova: quem larga o semestre no
  meio, ou fecha o jogo, fica com as que já ganhou. A prova que a Substitutiva refaz só rende
  na segunda vez.
- **De cada aluno.** Ficam na ficha dele (`"horasDoSemestre"`: o saldo e os níveis), sozinho
  ou em dupla, e valem no gabinete também. O visitante as tem enquanto joga. O que se compra
  antes da primeira prova já vale neste semestre (o Veterano até abre a escolha das cartas);
  depois que ela começou, só no próximo (`Andamento::PorMelhorias`). Vale também para o semestre
  guardado. Os cosméticos valem na hora.
- **Em dupla**, os dois ganham as mesmas horas, e cada um tem as suas melhorias: a Bolsa vale
  para as Dúvidas dele, o Atestado, para os acertos que ele leva, a Monitoria e o Veterano,
  para as cartas dele. A Substitutiva basta um ter, e é uma por semestre, e não uma para cada.
- **A Substitutiva** (`Semestre::Andamento::Registrar`): a nota reprovada não entra, e a mesma
  prova volta a ser a da vez, com outra semente, os mesmos aprendizados e as estrelas que o
  aluno tinha antes dela. A tela do semestre não avisa antes que ela existe (#89): quem reprova e
  volta para lá vê o cartão da prova, com a nota, rachar e se quebrar, e o da substitutiva descer
  no lugar dele (`Interface/SubstitutivaChega.h`). É uma vez só, e um botão pula.
- **O Veterano** (`Semestre::MateriasDoVeterano`): as cartas saem de uma matéria que não cai
  no semestre, "que ele já tinha cursado"; o segundo poder, de outra. Assim nenhuma prova
  perde carta.
- **O Atestado e a Bolsa** ficam atrás de `MelhoriasEmCampo`, que só existe no semestre e com
  quem tem uma das duas (P1). O acerto perdoado não tira nota nem conta para perder o
  100 (`Nota::Conta::Perdoar`), e mostra um carimbo ("atestado 1/3") no lugar do que a nota
  perdeu. No resto ele é um acerto sofrido: aparece no resultado, tira o bônus de fase limpa
  daquela fase e a menção Intocável.
- **Onde se gastam**: um botão embaixo da faixa do Modo Semestre, na tela da dificuldade,
  mostra as horas do aluno e acende em dourado quando alguma melhoria já cabe nelas. Ele
  abre a `TelaDasMelhorias` (em dupla, uma `ListaDeMelhorias` para cada um, com o próprio
  controle): cada linha diz o que a melhoria muda, como é hoje e como fica
  com a compra ("1 → 2") e quanto custa; o recado embaixo explica o próximo nível por extenso, e a compra paga em
  moedas que voam até ela. O fim do semestre diz quanto ele rendeu e leva para lá no Botão 1.
  A tela do semestre também a abre, antes da primeira prova e entre as provas, na opção **Horas
  complementares** (#98); de lá, sair volta para o semestre.
- **Na simulação**: `--melhorias "monitoria:2,atestado:1"` (ou `todas`) e `--horas N`
  (`build-e-testes.md`). Sem eles o aluno não tem nenhuma.
- **Os cosméticos** (24/12/2026): as mesmas horas compram também só aparência, na vitrine
  (`TelaDosCosmeticos`), que se abre no botão embaixo da lista das melhorias e tem um igual
  para voltar. São 98, catorze por lugar (cabeça, mascote, dúvida, rastro, fala, moldura e
  barra), numa grade que rola com o cursor e deixa um pedaço da linha vizinha à mostra. Cada
  coluna vai do mais barato ao mais caro, de 1 a 50 h: uma run curta já paga algum, e os de
  luxo pedem mais que um semestre inteiro com 70 em tudo, que rende 30 h. As piadas são com
  lugares, comidas e costumes da UFV e de Viçosa, e nunca com pessoas: o jogo fica anos num
  gabinete da universidade. Falam com quem ainda está na graduação, e não desfazem de uma comida que todo
  mundo ama. Em cada lugar há um de doce de leite (`lata`, `vaca`, `colher`, `pingos`,
  `prova-do-doce`, `cascata` e `barra-de-doce`), para quem quiser o conjunto completo: quem
  tirar um põe outro. Diferente das melhorias, valem em qualquer prova, porque não mudam colisão, nota nem sorteio: na
  luta, o `CosmeticosEmCampo` só nasce com alguém usando algum, e desenha por baixo dos tiros
  do professor. O chapéu, que passa da cabeça, fica translúcido enquanto há um tiro atrás
  dele, e a fala sobe para cima dele: as duas contas seguem o tamanho de cada um
  (`Enfeites::AtrasDoChapeu` e `AlturaDaFala`). Ele vai no lugar do capelo, menos na festa da
  formatura. A **moldura** e a **barra** (26/12/2026) são da tela da prova: a moldura cobre os
  trilhos e o rodapé, e em tela cheia as faixas pretas dos lados do jogo, que acompanham a luta
  (apagadas no carregamento e no resultado, e à meia-luz na pausa); nada dela entra no campo.
  A barra veste a da nota sem esconder a cor, o número nem as marcas de 40 e 60, e na luta do Ferreira, em que
  ela vira um golpe, o pedaço vazio volta a ser o de sempre. Em dupla o lado esquerdo é do
  primeiro aluno e o direito, do segundo; quem não usa nada cede o seu (`Cosmeticos::PorLado`).
  Os nomes, as piadas e as frases estão em `cosmeticos.json`
  (`arquivos-de-dados.md`), e o que o aluno tem e usa, na ficha (`"cosmeticos"`).
- **Para testar a progressão**: o **F8** tira as melhorias e os cosméticos e zera as horas de
  quem está jogando, na ficha também, e o resto do progresso fica
  (`Game::DesfazerAsMelhorias`). Vale na tela da dificuldade, na das melhorias, na dos
  cosméticos e na seleção de fases, e não existe no executável do gabinete.
- **O que saiu do Normal e do Difícil**: as dez atividades que davam horas, a tela delas e a
  compra das optativas, que abrem quando o aluno junta as menções que cada uma já pedia. Quem
  tinha comprado uma continua com ela, e as atividades antigas ficam na ficha, sem uso.

**O que espera o Nathan**: jogar e dizer se o ritmo novo está bom. Os preços e o que cada
prova rende são os primeiros botões, e estão no `semestre.json`. Não foi medido quanto cada
melhoria muda a chance de passar em cada prova.

### S15. A prova final — *feito em 27/12/2026*

A nona prova (D21; #140). O molde é a INF 216, com a essência de cada uma das sete provas, e um fim que ela não
tinha. A abertura, a escolha livre e a derrota são da #153.

**Quem a vê.** Na hora em que a oitava é aprovada, `Semestre::AbreAFinal` olha a ficha (passou na INF 216 do curso, em
qualquer nível) e as melhorias com que o semestre foi jogado (todas no nível 3). Se vale, `Andamento::AbrirAFinal`
põe mais uma prova no fim, e a tela do semestre a abre com a animação, o convite e o botão **Enfrentar a prova final**. O
Botão 2, duas vezes, encerra o semestre sem ela.

- **Recusar não custa nada**: o semestre fica concluído, como tinha acabado (`Andamento::RecusarAFinal`).
- **Perder custa o semestre.** Reprovar, ou desistir no meio, o encerra em derrota (`Andamento::PerdeuNaFinal`): a tela diz
  GAME OVER, ele não conta como concluído, e metade das horas que ele rendeu sai da carteira (`HorasDoSemestre::Perdidas`,
  arredondada a favor de quem joga; quem já gastou o que tinha não fica devendo). As oito aprovações e o CR ficam, e no recorde ele perde o
  empate para quem concluiu.
- **O recorde, as menções e o ranking** só são gravados quando ela se decide: recusada, aprovada ou perdida. Dá para guardar
  o semestre com ela por fazer, e o aprendizado da escolha livre conta neles.
- **Fechar o jogo no meio dela é perdê-la.** Nas outras provas o semestre some; neste, que já estava concluído, sumiria o
  recorde. Então ele fica no disco durante a luta, marcado (`SemestreGuardado::Dados::naLuta`), a faixa do modo diz VER O FIM
  DO SEMESTRE, e quem volta vê a derrota registrada (`Game::ContinuarSemestre`).
- **Quanto rende**: 120 h para quem passa (`"final"` no `semestre.json`), e nada para quem reprova. Um semestre de 90 em tudo
  rende 38 h.
- **A Prova Substitutiva** do nível 3, se ainda não foi gasta, vale nela também: o convite volta como CONTINUE?, com a
  última vida, e largá-la aí é perder.

**A abertura** (`Interface/ProvaGamerAbre.h`, puro, e `Scenes/AberturaDaProvaFinal`): o semestre acaba como sempre; a tela
falha, e o título ganha uma interrogação; os oito cartões racham e quebram, de fora para dentro e cada vez mais depressa; no
escuro, um terminal escreve "8 de 8... faltou uma fase."; os cacos sobem e são engolidos pelo meio da tela; e o quadro da
INF 216 abre, grande, com a moldura de neon e as falhas do quadro dela na seleção de fases (`Scenes/QuadroGamer`, que os dois
usam), o professor em silhueta, que acende, e nove estrelas de dificuldade, que não cabem no quadro. Dura 10,4 s, e dois
toques no Botão 1 a pulam.

- **Os sons**: os `gamer_*.wav` (`Ferramentas/gerar_sons.py`), a `abertura_gamer.ogg`, em que cada nota é uma coisa que chega
  no quadro, e a `convite_gamer.ogg`, que fica na tela até a prova (`Ferramentas/musicas/`). O impacto em diante anda nas
  semicolcheias dela, 0,12 s: quem muda um tempo do `ProvaGamerAbre.h` muda a partitura.

**A escolha livre** (`Scenes/EscolhaLivre`, `QuadroDosPoderes::Livres`): antes dela, no lugar das três cartas, a lista
inteira do que cada aluno ainda não tem, de todas as matérias. O que fecha um combo vem na frente, depois o que ativa uma
conexão (com o parceiro também), e o resto por classe; os lados pulam de uma parte para a outra. Não há trocas, e dá para ir sem
nenhum. No gabinete, a contagem da escolha leva o que estiver no cursor.

**As sete provas** têm as fases, os tiros e as durações de sempre (`fases-final.json`), no Difícil, com o aperto 3, os
graus mais altos (`JogosDigitais::DegrauDaFinal`) e uma peça a mais em cada uma:

| Prova | O que ela tem a mais |
|---|---|
| 1. A barra da nota | cada vez que a barra vira, a ponta dela cospe um leque mirado; e a onda do Ponto Extra não destrói mais a nota |
| 2. A câmera | as tarjas do cinema escondem o alto e o pé do campo |
| 3. A física | nada novo, só mais cheia e mais rápida: ela já é a mais longa |
| 4. O fogo amigo | ele vale para todo mundo: são três cobras, e a que bate a cabeça noutra explode em maçãs. Quem joga também come, e ganha um rabo; a cobra que bate nele explode do mesmo jeito (abaixo) |
| 5. O FPS | o jogo engasga: o vermelho para, e depois anda de uma vez tudo o que devia (o traço mostra até onde) |
| 6. O save | um segundo disquete, corrompido, que só persegue |
| 7. Os poderes | o professor compra um "conteúdo adicional": um poder que nem estava nas cápsulas |

**A prova da cobra** (`CobrasDaFinal.h`, puro, e `FerreiraCobras.cpp`) é a de sempre — o campo dá a volta, a Dúvida que
errou volta por baixo, as cobras perseguem quem joga — com o que falta num jogo da cobrinha:

- **As maçãs** (douradas: o vermelho, ali, é o tiro que volta) nascem ao alcance de quem joga, até duas por vez, e valem
  0,35 cada. As cobras também as querem: largam quem joga pela que está a menos da metade do caminho, e crescem.
- **O rabo**: cada maçã dá três pedaços, até quinze, que seguem o caminho de quem joga e não machucam ninguém. É a isca:
  corta-se a frente de uma cobra, ela bate, explode em maçãs e vale 1,2. O rabo perde dali para trás.
- **As cobras** desviam do que veem na hora de virar, mas não na reta obrigatória de três células: é aí que se fecha a
  frente delas. Voltam em 2,5 s, maiores e mais rápidas, até três vezes.

Na primeira versão (26/12/2026) esta prova só tinha uma cobra a mais e a Dúvida que voltava mirando: era a mesma prova,
mais apertada. Quem jogou achou sem graça, e ela mudou em 27/12/2026 (#159).

Depois da sétima, com 40, vêm **os créditos**, que na INF 216 são o prêmio e aqui são uma prova: a letra que ninguém
acende pisca e cai em quem joga. Com 60 no fim deles, a linha "BUGS CONHECIDOS · NENHUM" se corrige sozinha para "· 1".

**A Fase Final** (`MotorDoJogo.h`, puro, e `FerreiraMotor.cpp`): o jogo cai (*segmentation fault*), o terminal abre o
depurador, e o bug é o professor. O campo vira o editor do motor, ele vira o próprio motor, e a luta segue pelo laço que
todo jogo tem, com a linha da vez acesa no fundo:

| Ato | O que faz | O truque: ele mexe no próprio jogo |
|---|---|---|
| `processarEntrada()` | o mouse arrasta uma seleção em cima de quem joga, que tem de sair antes de ele soltar; o direcional mostra uma sequência de setas e depois a aperta, e cada seta é uma parede de pixels com um corredor | ele seleciona quem joga, **Ctrl+C**, e **Ctrl+V** três vezes: as cópias refazem o caminho de quem joga, 0,85, 1,45 e 2,05 s atrás, e encostar nelas machuca. Sete segundos depois, mais dois. No fim, doze **Ctrl+V** seguidos, em duas linhas que marcham uma para cada lado e descem na borda; quem apaga todas ganha outras. Todas levaram o que quem joga aprendeu, e na vez de cada uma ela dá **um golpe** que lembra isso (as cópias, abaixo) |
| `atualizar(dt)` | nada anda entre um passo e o outro: tudo pula uma casa da grade de uma vez, para onde o contorno já mostrava. Três vezes há um pico de `dt`: tudo trava, e pula três casas | no primeiro pico o mouse arrasta para o campo **um professor deste semestre** (`new Thiago();`), e ele **sobrescreve a função** (`Thiago::atualizar(dt)`): o que o motor tinha posto se desfaz, e quem põe os blocos na grade passa a ser ele, com um padrão da matéria dele (abaixo), até cair. Dali em diante **vem outro a cada oito passos**, de 3 s no começo a 2 s no fim, e mais um em cada pico: os das oito provas do semestre, da maior nota para a menor, e de novo do começo. Cabem três de uma vez, cada um com os blocos de uma cor. No segundo pico o `dt` é negativo: **tudo volta** |
| `desenhar()` | a tela não foi desenhada: só se vê em volta do aluno e onde a linha de varredura passa. Raios que o motor traça antes de acender | `camera.projecao = PERSPECTIVA`: **a tela tomba**, o motor aparece enorme no horizonte, e o que ele põe em cena ganha altura (o palco em 3D, abaixo). Depois `this->segurar(tela)`: **ele pega o jogo inteiro nas mãos**, HUD e tudo, e o inclina; o que está dentro cai para o lado de baixo, quem joga escorrega, as caixas soltas se quebram a tiro, e a mão do mouse clica no meio da tela, um anel por clique. No fim, a volta inteira |
| `while (jogando)` | os três, duas voltas, com cerca de oito segundos para cada função | na primeira, a fila de cópias com o mouse por cima, os professores, e a tela em perspectiva; na segunda, três cópias atrás de quem joga com o mouse e o leque, os professores com um pico de `dt`, e a tela nas mãos dele, a volta inteira. As cópias agem mais depressa, e os professores aguentam menos e chegam a cada seis passos, e na segunda volta a cada quatro; sem nenhum em campo, na hora. Quem ainda não tem 60 recomeça a segunda, até o tempo acabar. Depois, com 60, `bool jogando = true;` fica no meio da tela, e cada pergunta estraga uma letra: quando se lê `false`, o `break` — o motor racha, estoura, e o professor volta |

Os dois primeiros atos duram 42 s; o da tela, 62; e o laço, 56,5.

**As cópias** (`CopiasDaFinal.h`, puro, e `FerreiraCopias.cpp`): saíram erradas da área de transferência, e se desenham
assim: faixas fora do lugar, o ciano e o magenta separados, pedaços no xadrez de quem perdeu a textura, e o nome em cima
com letras trocadas (`Defeito.h`, puro, e `DrawCopiaComponent`). Cada uma levou um aprendizado do caderno, na ordem em que
ele foi aprendido; na dupla, uma de cada aluno. E na vez dela, ela dá o golpe que lembra o que ele fazia:

| O golpe | Os aprendizados que o dão, por exemplo |
|---|---|
| três levas de Dúvidas, miradas | o *pipeline*, o CSS responsivo; e, de quem não aprendeu nada, só este |
| Dúvidas que viram duas, e depois quatro | `fork()`, a recursão, a divisão e conquista |
| Dúvidas que fazem a curva atrás de quem joga | o ponteiro, a árvore de busca, o guloso |
| Dúvidas que param em volta dela, e disparam uma a uma | a *Promise*, o *breakpoint*, a avaliação preguiçosa |
| Dúvidas que passam por quem joga, freiam e voltam | o `return`, o *rollback*, a retropropagação |
| Dúvidas para onde quem joga vai estar | a predição, a regressão |
| Dúvidas enormes | a bala de prata, a compilação, o *event bubbling* |
| um olho, que atira cada vez que quem joga muda de rumo | o *observer*, o neurônio |
| 1, 1, 2, 3, 5 e 8 Dúvidas | o gerador, o *polling* |
| Dúvidas que aparecem em volta de quem joga, e fecham | o fecho convexo, as k-médias |
| uma mira, que segue quem joga, trava e dispara | o `JOIN`, a busca binária, o `sleep()` |
| a coluna do campo em que quem joga está, e outra ao lado | o `SELECT`, o `ORDER BY`, a partição |
| o pedaço do chão em que ele está perde a textura | o `DISTINCT`, o `LIMIT`, o coletor de lixo |
| uma estrela, que para no ar e estoura em quinze tiros | a sobrecarga, o acumulador, o *overflow* |
| ela mesma, por cima dele, e volta como um contorno | o *overclock*, a AVL, o *off-by-one* |
| um escudo, que come as perguntas e devolve uma em cada quatro | os *guardrails*, o ECC, o *try/catch* |
| Dúvidas que giram em volta dela, e depois atacam | a lista, as n-rainhas, o `while` |

- **Tudo avisa**, por 0,45 s ou mais: ela falha inteira, o nome do que copiou aparece, e o que vai machucar já se desenha.
  O bote e a mira travam antes de sair, e quem anda para o lado escapa; quem se esconde atrás de tiro só as apaga.
- **Uma de cada vez**, a cada 0,62 s na fila e a cada 1,55 s atrás de quem joga; todas uma vez antes de alguma repetir, e
  nunca o mesmo golpe duas vezes seguidas. Quem está a menos de 150 px de quem joga não age.
- As que seguem quem joga agora também se apagam a tiro, com 14 perguntas; outra é colada no lugar 2,5 s depois.
- Até 28/12/2026 as da fila só marchavam na frente do motor e atiravam para baixo. Quem jogou achou que elas ficavam ali
  como uma barreira, sem muita coisa para fazer nem do que desviar (#175).

**O palco em 3D** (`PalcoEm3D.h`, puro, e `FerreiraPalco.cpp`): com a tela tombada, cada coisa tem corpo, sombra e um
jeito de se escapar dela. Tudo entra na grade da música, meio compasso (1,25 s) por vez, e o que cai no chão cai em cima
dela:

| O que vem | Como se desvia | O que se atira |
|---|---|---|
| quatro paredes de cubos, com um leque do motor entre uma e a outra | pelo vão | dois cubos de ouro em cada uma: quebrados, abrem outro caminho |
| cinco naves em cunha, que param, atiram de uma vez e mergulham; oito em hélice, uma por vez; seis numa roda, com os tiros em espiral | dos tiros, e de baixo delas no mergulho | as naves, quatro perguntas cada uma |
| torres que sobem da beirada, acendem o chão em que vão cair e tombam: de lado, do fundo, em cruz, e quatro ou cinco em dominó | do chão aceso, em 1,25 s | nada: o motor, que com elas atira em anéis |
| cubos que caem do céu, em cima da própria sombra, e se estilhaçam em oito | da sombra, e dos estilhaços | nada |
| `new Cubo();`, o da cena vazia de todo motor, enorme, que rola uma casa por tempo atrás de quem joga | ele não volta: por cima dele, ou pelo lado | ele: quarenta perguntas, e vem outro, `Cubo (2)` |

- **Sempre há saída**: um teste põe quem joga em trinta e seis lugares, com reação de 0,3 s, e ele passa por todas as
  torres do ato e do laço andando em linha reta. Outro confere que quem fica parado leva.
- **O que machuca é o que se vê**: a torre deitada ocupa o chão que ela acendeu, e o cubo que rola, a casa em que está.
- Os sólidos são os de `Malhas.h` (puro): os cantos, as faces que se veem e a luz de cada uma. O que ficar na frente de
  quem joga sai quase transparente, e os tiros ganham corpo, para se ver cada um chegando do fundo.
- Até 27/12/2026 só vinham de lá paredes de cubos, e o laço trocava de função a cada 3 a 4 s. Quem jogou gostou de ver, e
  achou que não acontecia muita coisa e que o fim trocava depressa demais (#164).

**As aulas dos professores** (`AulasDaFinal.h`, puro): na linguagem do ato, em que tudo pula de casa em casa e todo bloco
aparece em contorno, pelo menos um passo antes de valer. Elas não são ataques trazidos da prova deles, e sim o que cada
matéria faria com o `atualizar(dt)`:

| Matéria | O que ele faz com os blocos |
|---|---|
| INF 110, André | `for (int i = 0; i <= n; i++)`: o `i` corre o chão, e de cada casa por onde passa sobe um par |
| INF 213, Salles | a árvore binária nasce nível por nível, com as arestas, e cai inteira |
| INF 250, Ricardo | registradores: palavras de bits que descem deslocando, uma para cada lado |
| INF 220, Thiago | o `SELECT` marca as colunas em que quem joga está, e outras cinco; depois, as linhas |
| INF 340, Luizinho | `while true do gira`: quatro braços em espiral, saindo dele |
| INF 331, Vladimir | a máquina de Turing escreve na fita: o 1 cai reto, e o 0 persegue |
| INF 420, Júlio | o próximo token: ele chuta onde quem joga vai estar, e manda para lá o mais provável |
| INF 221, Maria Lúcia | a cascata: as etapas descem em degraus, e sempre falta uma |
| INF 321, Lucas | `display: grid`: caixas iguais no campo inteiro, e a grade seguinte noutro lugar |
| INF 310, Vitor | as *threads* esperam na barreira, e o `V(s)` solta todas de uma vez |
| INF 332, Arroyo | dividir para conquistar: a barra se parte no meio, e cada metade de novo |
| INF 451, Goulart | Round Robin: as colunas são os processos, e o da vez despenca |
| INF 425, Daniel | k-médias: os pontos andam para o centroide, e um dos centroides é quem joga |
| INF 429, Michel | o *kernel* de 3 × 3 varre a imagem de três em três, de lado e de cima para baixo |
| INF 491, Sabrina | três duplas hélices descem torcendo, com as bases ligando as fitas |
| INF 281, Mauro | as restrições enchem a linha inteira, menos a região viável, que anda |

- Onde um bloco está sai só da idade dele, em passos. Por isso o `dt` negativo o desfaz, e o de três passos o adianta.
- **Sempre há saída**: um teste faz, para cada professor e doze sementes, a busca de todos os caminhos de quem anda metade
  do que o aluno anda. Outro confere que quem fica parado leva.
- **E com três ao mesmo tempo também**: cada aula deixa por onde passar, mas duas juntas podem fechar o caminho. Antes de
  os blocos de um entrarem, `ComSaida` procura o caminho de quem joga pelos 22 passos seguintes, por entre tudo o que está
  na grade, e deixa de fora só os que ficariam no meio dele, na média menos de 1%. Um teste põe três aulas de uma vez e
  segue esse caminho: nenhum acerto; sem a garantia, ele se fecha. No pico, em que tudo pula de uma vez, o caminho de
  antes pode não valer mais — em um de cada oitenta, medindo em treze mil —, e aí `QuemFecha` desfaz o que o fecharia.
- Quem os derruba manda no que há em campo: com o professor vão embora os blocos dele. Ele aguenta 45 perguntas, e não cai
  antes de 13 passos de aula: o padrão se vê inteiro. No laço são 34, e 6 passos.
- Eles passeiam na mesma linha, dão meia-volta antes de se esbarrar, e as etiquetas ficam em alturas alternadas, sempre
  acima deles: embaixo, esconderiam os blocos de quem joga.
- Na primeira versão (#159) eles andavam e atacavam como peças de xadrez, qualquer que fosse a matéria. Na #162 vinha um em
  cada pico, com 60 de vida, e quem jogou achou fácil (#175).

- **Os truques** têm as contas em `TruquesDoMotor.h` (puro), a trilha das cópias em `Trilha.h`, e a tela que se inclina em
  `TelaInclinada.h`; quem os põe em campo são o `FerreiraCopias.cpp`, o `FerreiraProfessores.cpp` e o
  `FerreiraTruques.cpp`, e quem desenha a tela tombada é o
  `DrawTelaInclinadaComponent`, que captura a cena numa textura entre duas ordens de desenho. **A luta não sabe que a tela
  tombou**: as posições, as colisões e a mira são as de sempre, e só onde cada ponto aparece muda.
- **A integridade**, a barra do alto: quem a zera passa para o ato seguinte antes do tempo, e ganha 3 pontos. Nenhum ato
  acaba antes de 90% dele, para todo mundo ver o truque dele. As cópias em fila e os professores também a gastam. No laço ela
  só conta quanto falta para o `break`; e quem não quebra o `jogando` até os 54,1 s vê o laço acabar do mesmo jeito.
- **A música** (`fase_final.ogg`, `Ferramentas/musicas/fase_final.py`) é o remix da música da INF 216: as melodias dela, na
  ordem das provas, com outra batida e outros sons (`Ferramentas/musicas/remix.py`). Tem uma parte para cada fase, e dentro
  de cada uma, os segundos da luta: fica atrás da porta nos menus da câmera, muda de tom com a gravidade e engasga com o
  FPS. Quem muda um desses tempos muda o trecho dele e gera a música de novo.
- **A música da Fase Final** (`Ferramentas/musicas/motor_do_jogo.py`, com os sons de `maquina.py`) é só a máquina: um baixo
  que fala, um coro de robôs que canta as vogais do nome de cada função, chapas e raios. Cada ato tem o tom dele, sempre
  menor, e a música segue os truques: cada `Ctrl+V` cola o mesmo trecho uma terça acima; as cópias cantam em cânone, e a
  fila marcha como uma procissão; cada passo do motor dá uma nota; os picos de `dt` travam o som, e no do meio a fita
  volta; cada professor que chega traz uma frase dele; tudo cai junto com a tela, os acordes dão a volta com as naves em
  roda, descem um tom a cada torre que bate no chão e sobem uma terça a cada cubo que cai do céu, enquanto o gigante rola
  uma pancada por tempo; e nas mãos do motor o som escorrega para o lado de baixo. O laço refaz tudo isso em duas voltas,
  uma terça acima a cada uma. Quando o motor racha, o jogo pula para o fim dela, em que a máquina se apaga.
- **O tema da INF 216 só aparece ali nos pontos-chave**: corrompido, quando o motor diz quem é; no pedaço que o `Ctrl+C`
  copia; inteiro, quando a câmera desce e as naves chegam; nota por nota, no `bool jogando`; e inteiro outra vez no
  `break`. Na primeira versão (27/12/2026) ele vinha em ré maior e soou alegre demais para um chefe final; na segunda,
  tocava quase o tempo todo, e cansou (#160). O lugar dele é do canto da máquina.
- **A arte do motor** sai de `Ferramentas/desenhar_motor.py`, que parte do desenho do professor.

**O que foi medido** (27 e 28/12/2026, piloto `esquiva`, `--imortal`, todas as melhorias, o caderno do piloto que monta
*build*, sementes 7, 11 e 23, cada fase sozinha, começando com 40 de nota). Acertos sofridos: antes dos truques e da prova
da cobra refeita, com eles (#159), com os atos mais longos e as aulas (#162), com o palco em 3D e o laço em duas voltas
(#164), e com as cópias que agem e até três professores (#175):

| Fase | Antes | #159 | #162 | #164 | #175 |
|---|---|---|---|---|---|
| A prova da cobra (`StateFour`) | 30, 34 e 33 | 10, 12 e 14 | a mesma | a mesma | a mesma |
| Ato 1, a entrada (`StateTen`) | 9, 7 e 10 | 5, 4 e 5 | 6, 7 e 8 | 4, 5 e 6 | 8, 8 e 8 |
| Ato 2, o `dt` (`StateEleven`) | 8, 9 e 24 | 7, 8 e 11 | 11, 13 e 17 | 12, 13 e 19 | 10, 12 e 10 |
| Ato 3, o desenho (`StateTwelve`) | 0, 1 e 0 | 2, 0 e 0 | 0, 0 e 0 | 0, 3 e 2 | a mesma |
| Ato 4, o laço (`StateFinal`) | 9, 6 e 11 | 3, 5 e 7 | 4, 3 e 7 | 6, 7 e 12 | 10, 10 e 14 |

Na #164 o piloto também passou a ver o chão que o motor acende (`Ferreira::ZonasDoPiloto`): as seleções do mouse, as
torres, os cubos que caem e o que rola. Sem isso ele ficava parado embaixo de uma torre, e a medida não dizia nada.

No ato 2 e no laço a #175 não se compara com as de antes, porque o piloto também mudou: ele segue o caminho dos contornos
(`AulasDaFinal::Caminho`) e vai para baixo do professor mais perto, como faz quem quer derrubá-lo. O mesmo piloto, com um
professor por vez, como era, leva 1, 3 e 10 acertos no ato 2, e 5, 7 e 7 no laço. O `segue`, que ali não faz mais nada
além de seguir o caminho, leva 0, 0 e 3 com um professor por vez, e 3, 2 e 7 com até três.

O piloto não é medida do que uma pessoa consegue: ele enxerga no escuro, e a tela inclinada não o confunde (para ele o campo
segue reto). Os primeiros botões são o `aperto` no `semestre.json`, os degraus de `DegrauDaFinal` e as constantes do
`MotorDoJogo.h` e do `TruquesDoMotor.h`.

**Para jogá-la direto**: `--semestre --etapa 9 --melhorias todas --aprendizados montador`; com `--estado StateTen`, da
Fase Final em diante (`build-e-testes.md`). Ela não tem linha de base ainda.

## 4. A ordem

| Passo | Branch | O que entra | Jogável? |
|---|---|---|---|
| 1 | `feat/modo-semestre` (a base) | este documento e S1 | não: regras e testes |
| 2 | `feat/semestre-esqueleto` | S2: a entrada, as seis provas seguidas e a tela do fim, sem poder nenhum | sim |
| 3 | `feat/semestre-aprendizados` | S3 e S4, com os três primeiros do catálogo: o *overclock* (movimento), a árvore de busca (tiro) e o *snapshot* (defesa) | sim |
| 4 | `feat/semestre-medir` | S10 | — |
| 5 | `feat/semestre-tela` | S8 | sim |
| 6 | `feat/semestre-poderes` | o motor dos passivos: as três cartas da matéria, sem níveis (D8, D9), a recarga na grade do canto (S8), o piloto em rodízio (S10), os três de antes ajustados — o *overclock* sem o foco — e a **INF 420 inteira** (agentes, *guardrails*, alucinação) | sim |
| 7 | `feat/semestre-sorteio` | cinco poderes por matéria, três sorteados na carta (D14): o sorteio com a semente do semestre, o piloto com ele, e a INF 420 com os cinco — mais a retropropagação e o gradiente descendente (feito) | sim |
| 8 | `feat/semestre-poderes-faceis` | a primeira leva das fáceis, com cinco cada: INF 220, INF 213 e INF 250 (feito) | sim |
| 9 | `feat/semestre-combos` | S12: o combo de três da mesma classe, as alavancas do motor, a escolha e a grade com a conta, os combos que já fecham e o piloto que monta *build* (feito) | sim |
| 10 | `feat/semestre-poderes-faceis-2` | a segunda leva das fáceis: INF 331, INF 332 e INF 321 (feito; depois dele, os aprendizados viraram uma pasta, S3) | sim |
| 11 | `feat/semestre-poderes-medias` | INF 340, INF 110 e INF 310, com os cinco de cada (feito) | sim |
| 12 | `feat/semestre-poderes-dificeis` | INF 425, INF 221 e INF 451, com os cinco de cada | sim |
| 13 | `feat/semestre-agravantes` | S7, uma matéria por vez | sim |
| 14 | `feat/semestre-placar` | S9 | sim |
| 15 | `feat/semestre-dupla` | S11, a dupla (feito) | sim |
| 16 | `feat/semestre-ponto-extra` | a classe Ponto Extra, com um poder em cada matéria e o combo dela (D16), e o semestre de oito provas (D17) (feito; 4.8) | sim |
| 17 | `feat/semestre-raspao` | a classe Raspão, com um poder em cada matéria e o combo dela, no lugar da de movimento (D18) (feito; 4.9) | sim |

O passo 6 começa pela INF 420 porque é o exemplo que pediu a revisão (os agentes
e os *guardrails*); as fáceis vêm logo depois porque todo semestre passa por
três delas. O sorteio (passo 7) vem antes das levas porque muda o que cada uma
faz — cinco poderes por matéria, e não três —, e a INF 420, a única inteira,
ganha os dois a mais para ele valer desde já. Os combos (passo 9) vêm depois da
primeira leva: antes dela, nenhum semestre de verdade junta três da mesma classe
(só quatro matérias têm poderes), e são as classes cheias que dizem que combos
fecham. As classes e as alavancas já ficam no plano (S12), para cada poder novo
nascer dizendo como o combo da classe dele o muda. Os agravantes ficaram depois do catálogo: eles existem para comer
parte do que os poderes dão (P4), e só dá para medir isso com os poderes
prontos.

### 4.1 Depois do passo 11: o que ficou e os limites conhecidos

O passo 11 seguiu o documento de design do *buildcraft*: sem piloto por poder e
sem a conta de P4 de cada matéria (não há a seção 7.7). Cada poder foi visto na
luta e em foto, com lutas de fumaça (`--aprendizados` com os cinco de cada
matéria, os pilotos `caca` e `segue`), e o código passou por revisão. No marco:

- a suíte inteira passa;
- a fumaça da linha de base tradicional (`b0_N_1`) dá idêntica: o único arquivo
  de fora do semestre que mudou é o `PlayerProjectile.h`, com o `Saltar` que só
  o RPC chama;
- a linha de base do semestre dá as mesmas 13 diferenças da base (a gravação
  está velha desde antes deste passo), e só duas lutas mudam em relação à base:
  `s1_e5_com` (36,32 → 68,92) e `s1_e6_com` (63,90 → 64,22). A INF 110, que não
  tinha carta, agora dá cinco: na semente 1 o piloto pega o `return` na etapa 4
  e fecha a linkagem, e o caderno das etapas 5 e 6 muda. A gravação nova
  espera a autorização para o `--atualizar`.

### 4.2 Depois do passo 12

O passo 12 seguiu o mesmo molde do 11, e a regra de testes do projeto: a
validação é a do CI (a suíte, os *sanitizers* e as linhas de base que o
seletor escolhe), sem piloto nem foto local. As três difíceis têm os cinco
poderes, e todo semestre de `semestre.json` passa a ter carta em cada prova
que deixa escolha, fora as optativas. O único arquivo de fora dos poderes que
mudou é o `AprendizadosEmCampo` (só do semestre), que agora repassa ao poder
o acerto do aluno no professor (`Poder::AoAcertarOProfessor`, para o
*observer*). A linha de base do semestre muda onde o piloto passa por uma
delas; a gravação nova espera a autorização para o `--atualizar`.

**O que falta** (depois do passo 13, ver 4.3): o placar (passo 14), a dupla
(passo 15), as outras conexões do documento de design e a medição de equilíbrio
dos poderes novos no próximo marco.

**Os limites conhecidos** (aceitos; nenhum trava a luta):

- Os poderes que guardam um tiro do professor (HLT, *breakpoint*, condição de
  corrida, semáforo) o reconhecem pelo endereço e pela idade. O tiro que o chefe
  renova (`RenovarTempoDeVida`) deixa de ser reconhecido em 0,15 s e é solto;
  pelo mesmo motivo, o coletor e o escopo o tratam como novo. Um tiro reciclado
  com a mesma idade de outro é o caso raro que a folga não separa.
- O *breakpoint*, a corrida e o semáforo só prendem a posição: o piloto vê a
  velocidade de antes. Com dois deles no mesmo tiro, vale o último do quadro.
- O semáforo calcula de onde o tiro veio pela velocidade: o tiro que outro poder
  reposicionou pode entrar na fila sem cruzar a porta, ou furá-la.
- O `return` que acerta o professor no mesmo quadro em que derruba um tiro
  derrubável ainda vira retorno.
- O erro de compilação trava o professor como o HLT: o chefe que atira por conta
  própria depois do `Boss::OnUpdate` segue atirando.
- Com o aluno parado, o filho do `fork()` fica embaixo dele: só o `pid` aparece.
- O balanceamento usa o espelho do não determinismo (`Poderes/INF331.h`).
- O Round Robin reconhece o tiro como o semáforo (endereço e idade) e só prende
  a posição; o *swap* usa a memória dos raspões do aluno (`Acerto::Memoria`), e
  o tiro que raspou com o *swap* cheio não volta a ser visto.
- O k-médias e o histograma tiram tiros do campo de uma vez: o chefe que conta
  os próprios tiros (os presos num posto não entram) não é avisado.


### 4.3 Depois do passo 13

Os nove agravantes da 5.4 estão feitos (S7), no mesmo molde de validação do
passo 12: a suíte e o que o seletor do CI escolhe, sem piloto local. Nenhum
arquivo do jogo de sempre mudou: a `Battle` só cria o `AgravanteEmCampo` com
`EmSemestre()`, na etapa com agravante, e os quatro que mexem nos tiros do chefe
(laço infinito, vazamento, mutação e *scope creep*) o fazem de fora, pelos tiros
soltos do `Campo`. A linha de base do semestre muda nas etapas 4 a 6; a gravação
nova espera a autorização para o `--atualizar`.

**O que falta**, na ordem: o placar (passo 14), a dupla (passo 15), as outras
conexões do documento de design e a medição de equilíbrio (poderes e
agravantes) no próximo marco.

**Os limites conhecidos** (aceitos; nenhum trava a luta):

- Os agravantes reconhecem um tiro pelo endereço e pela idade, como os poderes
  de 4.2. O vazamento renova a idade do tiro que segura (`RenovarTempoDeVida`):
  um poder que o guardava o solta, e o coletor e o escopo o tratam como novo.
- O tiro que os agravantes soltam é o do primeiro tipo do chefe, pelo nome
  (`Agravantes::Lancar`): a divisão da mutação e as rajadas repetidas do
  *scope creep* podem sair num tipo diferente do original.
- O *scope creep* não chama os ataques das fases anteriores (`ExecuteAttack` é
  do chefe): repete as rajadas que viu nascer, de onde o chefe está agora. A
  rajada é o que nasce em quadros seguidos, até 12 tiros; o clone conta como o
  chefe.
- O laço infinito e o vazamento só pegam o tiro que sai do campo antes de sair
  da tela; o de margem zero (`IsOffScreen` sem folga) morre antes.

### 4.4 Depois do passo 14

O placar está feito (S9). Diferente dos passos 12 e 13, ele mexe em
persistência compartilhada: `Progresso` ganhou o melhor semestre e as menções
dele, a `Ficha` foi à versão 13 e o `tentativas.csv` ao formato 7, todos lendo
os arquivos de antes. Na luta, a única mudança fora do semestre é a `Battle`
deixar o registro da tentativa gravar também no semestre; a prova do curso
grava a mesma linha de antes, com as três colunas novas vazias. A linha de base
tradicional tem de seguir idêntica.

**O que falta**, na ordem: a dupla (passo 15), as outras conexões do documento
de design e a medição de equilíbrio (poderes e agravantes) no próximo marco.

**A linha de base do semestre foi regravada** em 22/12/2026, com a autorização
do Nathan, no estado deste passo: as 26 lutas, com 19 diferenças da gravada de
antes (a do passo 7), que são as dos passos 11 a 13 e as quatro dos combos, que
não tinham gravada. É a gravação que as seções 4.1 a 4.3 deixavam esperando. A
sequência nova das provas pediu outra, que é a de agora (4.6).

O semestre largado pela ociosidade do gabinete não ia para a ficha; desde 24/12/2026
ele vai, como trancado (D13).

### 4.5 A nova sequência de dificuldade

Pedida em 22/12/2026 (issue #7): uma prova no Normal, uma no Difícil, e as
outras cada vez mais difíceis, com projéteis extras e fases extras do professor
da terceira em diante. Feita aos poucos:

- **Os níveis** (issue #8, feito): só a primeira prova é no Normal (D3). Mudou só
  o `semestre.json`.
- **Os projéteis extras** (issue #9, feito): da terceira prova em diante, os
  agravantes nos níveis 1, 2, 2 e 3 (D4). As quatro fáceis que podem ser a
  terceira ganharam o delas (5.4).
- **As fases extras** (#10 a #12, feito): o professor ganha uma fase a mais nas
  provas 3 e 4, e duas nas provas 5 e 6. Quantidades aprovadas pelo Nathan em
  22/12/2026. A etapa diz quantas (`"fasesExtras"`), a fase mora em
  `Assets/Attacks/<professor>/fases-semestre.json` e entra entre a terceira e a
  decisão (`Source/Attacks/FasesExtras.h`; o formato está em
  `arquivos-de-dados.md`). Fora do semestre ninguém lê o arquivo. As fases estão
  na 5.5.
- **A medição** (#13, feito): na 7.7, com o que ela mudou nas fases extras. A
  linha de base do semestre foi regravada depois dela e da dupla (4.6).

### 4.6 Depois do passo 15

A dupla está feita (S11, issue #17). O que ela mexeu fora do semestre: o cadeado
duplo conhece as fases extras (`StateFour` e `StateFive`, que só existem no
semestre), a `Ficha` ganhou uma chave opcional (a versão segue 13) e o registro
das tentativas passou a coluna `aprendizados` da prova para o aluno, sem mudar o
formato. A linha de base tradicional tem de seguir idêntica.

**A primeira medida**, com o piloto `segue` e o caderno do piloto (nota e acertos
sofridos; em dupla, os dos dois somados):

| Luta | Matéria | Sozinho | Em dupla |
|---|---|---|---|
| semente 1, etapa 2 | INF 332, Difícil | 81,8 · 17 | 84,1 · 16 |
| semente 7, etapa 3 | INF 250, Difícil, agravante 1 e uma fase extra | 67,1 · 34 | 79,5 · 43 |
| semente 1, etapa 5 | INF 425, Difícil, agravante 2 e duas fases extras | 0,0! · 39 | 77,2 · 86 |
| semente 7, etapa 6 | INF 429, Difícil, agravante 3 e duas fases extras | 0,0! · 18 | 74,3 · 58 |

Os dois pilotos juntos passam onde um sozinho reprova, como nas optativas do jogo
de sempre (INF 429 no Difícil: 0,0 sozinho e 70,2 em dupla). Não é garantia: no
semestre inteiro da semente 1, a dupla zerou na etapa 3 (INF 321).

**A linha de base do semestre foi regravada** outra vez em 22/12/2026, com a
autorização do Nathan: 24 das 26 lutas de um aluno mudaram desde a do passo 14
(só a primeira prova de cada semente segue igual), pela nova sequência (4.5) e
pelo que a medição mudou nas fases extras (7.7); e entraram as quatro em dupla
(`d1_e2`, `d7_e3`, `d1_e5` e `d7_e6`), que não tinham gravada. Os poderes
redesenhados (#16) e a dupla (#17) não mudaram nenhuma das 26. A tabela sai com
`linha-de-base-semestre.sh --tabela`. Daqui em diante uma luta diferente da
gravada reprova no CI (`SEMESTRE_ESTRITO: sim`), e uma mudança de balanceamento
pede outra autorização.

**O que faltava** — as outras conexões do documento de design e a medição de
equilíbrio dos poderes — veio na revisão do equilíbrio (4.7).

### 4.7 Depois da revisão do equilíbrio

Feita em 22 e 23/12/2026, em seis levas, todas medidas na 7.8. O que mudou:

- **Os poderes que anulavam as provas** (o Kanban, a redundância e o *swap*) ganharam
  limite ou custo, e doze dos que agiam sozinhos passaram a responder ao que o aluno faz
  (5.2).
- **As conexões** são doze, e o sorteio das cartas tem pesos (S13).
- **As zonas da arena** entram com os agravantes nas nove matérias das provas 4 a 6 (S7,
  5.4). Nenhum poder as apaga.
- **O recorde de semestre recomeça**: o `semestre.json` foi à sequência 3 (S9).

No que é do jogo de sempre só entrou o que ele não lê: a marca de cenário na hélice e no
glóbulo da Sabrina e no disco e no caixeiro do Arroyo, o `"zonas": false` de algumas fases e o
aviso de projétil derrubado aos ouvintes da batalha. Mudou também o piloto `esquiva`, que
nenhuma linha de base usa. A tradicional seguiu idêntica em todas as levas.

**A linha de base do semestre foi regravada** em 23/12/2026, uma vez só, no fim da revisão,
como o Nathan pediu. As três primeiras provas sem poderes, nas duas sementes, e a prova 2 da
semente 7, com o `SELECT`, saíram idênticas, quadro a quadro: sem zona e sem poder mudado, a
luta é a mesma. As outras 22 mudaram por três razões: as zonas das provas 4 a 6, o sorteio
com pesos, que dá outras cartas ao caderno do piloto, e as regras novas dos poderes. O
`segue`, que não vê zona nenhuma, agora zera a prova 4 com e sem o caderno do piloto. E a luta
do *cache* passou a ser a `c126_e4`, porque a semente 193 fecha agora a redundância.

**O que espera o Nathan**: as propostas D1 e D12, e jogar as provas 4 a 6. O piloto não diz se
o tamanho e o aviso das zonas são justos, se a prova 4, que continua fácil para quem só desvia
bem, pede mais, nem quanto valem o índice, a PCA e os outros de movimento na mão de alguém.

A dupla, com dois cadernos no mesmo campo, foi medida depois (7.12).

### 4.8 A classe Ponto Extra e as oito provas

Pedida pelo Nathan em 23/12/2026: o semestre não começa mais com o Ponto Extra, uma classe
de poderes o libera e o modifica, com uma *build* em que o professor solta muito mais
estrelas, e as provas passam de seis para oito, para caber mais *build*. Fora do semestre
nada muda.

- **A estrela convida** (24/12/2026): ela cai numa bolha que junta brilhos
  (`BolhaDaEstrela.h`) e, a menos de 150 px de quem tem lugar no bolso, é puxada
  (`PontoExtra::Puxao`), mais devagar do que se anda. Vale para o jogo inteiro.
- **Quem libera** (D16): sem poder nenhum da classe, o bolso fica fechado, o professor não
  solta estrela, e o Botão 2 não faz nada. O primeiro que o aluno aprende, em qualquer
  matéria, abre tudo; a carta avisa antes ("LIBERA O PONTO EXTRA"). Cada matéria que dá
  carta tem um da classe, treze ao todo (5.2), e ele disputa a mão como qualquer outro
  (S13). Quem nunca o pega joga as oito provas sem o Ponto Extra.
- **O que gastar faz** (pedido do Nathan, 23/12/2026): nada por si, além dos acertos da
  sobrecarga na nota e, em dupla, do escudo do parceiro. Cada poder da classe diz a parte dele:

  | Poder | O que o gasto faz |
  |---|---|
  | `TRIGGER` | onda de 100 px, mais 50 por estrela que havia no bolso (`AFTER DELETE`) |
  | vetor dinâmico | nada: ele aumenta o bolso, e o `TRIGGER` conta as estrelas |
  | DMA | apaga a faixa de 140 px entre o aluno e o professor |
  | lema do bombeamento | onda de 300 px, e mais duas, uma por segundo |
  | problema da mochila | os 12 tiros mais perto voltam como Dúvidas |
  | `localStorage` | onda de 240 px (`clear()`) |
  | sobrecarga de operador | o tiro sai em leque por 3 s |
  | acumulador | mais nota e mais alcance a cada gasto: de 140 a 380 px |
  | produtor-consumidor | onda de 260 px em volta do professor |
  | aprendizado por reforço | onda de 120 a 320 px, conforme os tiros em campo |
  | *bootstrap* | metade dos tiros do campo some |
  | entrega contínua | onda de 240 px (`hotfix`) |
  | *overcommit* | os 16 tiros mais perto morrem (o OOM *killer*) |
  | *overflow* (o combo) | mais 220 px na onda (era a tela toda; 7.15) |

  As ondas em volta do aluno viram uma só, com a soma dos alcances (`Campo::AlargarAOnda`):
  nenhuma se perde embaixo da outra. Em dupla vale o mesmo, e a sincronia continua soltando a onda dela.
- **De quem é a estrela**: com a classe, cada aluno conta os próprios acertos
  (`Aprendizados::Estrelas::Conta`), com a regra de sempre — uma a cada 80, oito para mais
  ou para menos —, e as que ele fecha caem do professor. Em dupla, só um dos dois pode ter
  a classe; o outro não pega nem gasta nenhuma.
- **Um gasto não paga o seguinte.** Enquanto dura a sobrecarga do gasto (1,5 s), os acertos
  no professor não contam para a próxima estrela (com a sobrecarga de operador, os 3 s do leque). Fora do semestre isso é de graça, porque
  o aluno nem atira; aqui, a mochila e a sobrecarga de operador acertam justamente nesse
  tempo. E o que o reforço e o *bootstrap* devolvem, juntos, é pouco mais de meia estrela por
  gasto. A primeira versão não tinha nenhum dos dois freios, e se pagava sozinha (7.9).
- **O *overflow*** (S12), o quinto combo: o professor solta o dobro (o triplo, até 25/12/2026), e a estrela que não cabe
  estoura. Quanto ele solta é uma constante (`Overflow::kVezes`).
- **Os andares** (`Andares`): os poderes agem ao mesmo tempo, e cada um desenha perto do aluno.
  Cada desenho reserva o lugar dele quando o poder nasce (`Campo::Reservar`): em cima do aluno,
  em fileiras em que os pequenos ficam lado a lado, ou de um dos lados, um por fileira, por fora
  das estrelas do bolso. A preferência é de quem solta Dúvidas (`Colado`), depois do que está
  sempre lá (`Sempre`) e do que só aparece agindo (`SoAoAgir`).
  **Ninguém vai para longe**: em cima, até 130 px do centro do aluno, e dos lados, até 120. O que
  passaria daí não aparece, e a barra dele na grade do canto (S8) continua. Os carimbos vão por
  cima de tudo, em até três linhas, e andam com o aluno (`Campo::LugarDoCarimbo`).
  O que não sai do lugar se declara, e os outros desviam: um anel em volta do aluno
  (`Campo::EmVolta`) ou um desenho de um lado só (`Campo::Livrar`). Um ajudante, ou uma linha que
  cruza o campo, também se declara (`Campo::DesenhaLonge`).
  Só o desenho muda de lugar: a Dúvida que sai dele sai de um ponto fixo. Quem confere é o
  `Ferramentas/desenhos-no-lugar.sh`, em cada push: joga com todos os poderes do catálogo e
  reprova o que desenha preso ao aluno sem reservar nem declarar. Na dupla, os desenhos de um
  ainda passam pelos do outro quando os dois ficam colados; a cor diz de quem é cada um.
- **As oito provas** (D17): três fáceis, duas médias, duas difíceis e uma optativa. A cada uma, a
  prova piora em alguma coisa: o grupo, o agravante, as fases extras ou o aperto.
- **O aperto** (`"aperto"` no `semestre.json`, `Ajuste::Apertada`): o contrário do ajuste automático de
  dificuldade, pelos mesmos dois fatores. Da segunda prova em diante, cada grau põe 5% na rapidez dos
  tiros do professor e 15% no que um acerto tira da nota; são 2, 1, 1, 2, 2, 3 e 4 graus (até 27/12/2026, 1, 2, 2 e 3, só da quinta em diante: 7.16 e 7.17). Sem ele,
  duas cartas a mais deixavam a nota de quem tem uma *build* parada em 92 da quarta à sétima prova
  (7.9).
- **O piloto** gasta o Ponto Extra desde esta leva (S10), só no semestre. Ele não vai buscar as
  estrelas: pega as que passam por ele.

No que é do jogo de sempre entraram: o bolso como dado (`PontoExtra::Bolso`, com o padrão de
sempre), o alcance da onda (a de sempre é a de tela toda) e os avisos de estrela pega e gasta. A
linha de base tradicional seguiu idêntica nas 84 batalhas.

**A linha de base do semestre foi regravada** em 23/12/2026, com a autorização do Nathan, e foi de
30 para 40 lutas: entraram as provas 7 e 8, a luta do *overflow*, uma com dois combos e as duplas
das provas 6 e 8. Das 25 que já existiam, as três primeiras provas sem poderes, nas duas sementes,
saíram idênticas, quadro a quadro. As outras 19 mudaram por três razões: o sexto poder de cada
matéria, que dá outras cartas ao caderno do piloto; as matérias, que da quarta prova em diante
quase sempre são outras; e a dificuldade delas (o agravante menor na quarta, e o aperto da quinta
à oitava). Com o sorteio novo, os quatro combos de antes têm outras sementes, e a `c7_e4` passou a
ser a do *overflow*. O `segue`, que não desvia, sozinho zera da quinta prova em diante, com e sem
poderes.

**Depois da regravação, o gasto e a troca mudaram**, e a linha de base foi regravada outra vez no
mesmo dia, com autorização, com eles e com a revisão que os poderes de movimento tiveram. As
medidas da 7.9 são as da onda de tela toda em todo gasto; as de depois estão na 7.10.

**O recorde de semestre recomeça**: o `semestre.json` foi à sequência 4 (S9).

**O que espera o Nathan**: jogar com a classe. O piloto não busca estrela, e quem busca gasta
mais que ele; se a *build* de Ponto Extra ficar forte ou fraca demais na mão, o primeiro botão é o
`Overflow::kVezes`.

### 4.9 A classe Raspão, no lugar da de movimento

Pedida pelo Nathan em 23/12/2026: efeitos que acontecem quando o aluno passa de raspão em
tantos tiros, com uma *build* só deles. Ela entrou no lugar da classe de movimento inteira: os
treze poderes, o *cache* (o combo) e a peça de movimento de quatro conexões saíram. Correr
numa tela cheia de tiros mais atrapalhava do que ajudava, e proteger quem corre invadia a
defesa; o que a classe tinha de melhor era pagar o raspão, e isso virou a classe.

- **O raspão** é o de sempre (`Regras/Raspao.h`): o tiro que entra na faixa de 24 px do centro
  do aluno, passando por ele. Cada tiro raspa uma vez só, e raspa também quem acerta o aluno
  logo depois. Com um poder da classe no caderno, a faixa se vê: um anel fino em volta do
  aluno, que acende do lado em que o tiro passou (`FaixaDoRaspao`).
- **A conta** (`Raspoes::Conta`): cada poder age depois de tantos raspões — de dois, na AVL, a
  cinco. Três contam de outro jeito: o neurônio soma o peso de cada um, a AVL só soma os que
  desequilibram, e o fecho de Kleene junta letras até o aluno parar de raspar. A conta fecha no
  meio das colisões, e o poder age no quadro seguinte.
- **O descanso** (`Raspoes::kDescanso`, 6 s): depois de agir, o raspão não conta para aquele
  poder. Na primeira prova passa um tiro rente a cada seis segundos, e na oitava, mais de um por
  segundo; sem o descanso, o mesmo poder agiria dez vezes mais no fim do semestre que no
  começo. Com ele, no campo cheio, cada um age a cada 8 a 10 s, o ritmo dos de campo.
- **O risco é do aluno.** Nenhum deles protege do tiro que acerta: quem perdoa o erro é a
  defesa. O que eles dão é tempo, espaço ou acerto no professor.
- **O que saiu junto**: o embalo, a carga e o combo que devolvia o aluno a um lugar guardado
  (`Impulso.h`), a alavanca `naEspera` dos relógios e o impulso que esperava o embalo no
  `Player`. O impulso dos professores (o FPS da INF 216, o Ferreira) não mudou.

No que é do jogo de sempre entraram valores que só o semestre muda: o alcance da faixa no
`Player` (o padrão é o de sempre), o freio dos tiros (`ProjectileManager::Frear`; sem pedido, o
passo inteiro) e, no aviso de raspão, qual tiro passou. A linha `MEDIDA` ganhou `raspoes=`. O
piloto que desvia conta com o freio: ele vê os tiros lentos, como todo mundo vê.

**A linha de base do semestre foi regravada** em 23/12/2026, com a autorização do Nathan. Das 40
lutas, 23 saíram idênticas, quadro a quadro: as 16 sem caderno, e as sete em que ele não tem carta
da classe. Mudaram 16. Em 15, o caderno do piloto passou a ter um poder de raspão. Na outra, a
`c5_e4`, só o sorteio mudou: com a fila circular saiu a conexão dela com o *observer*, que pesava
nas cartas da INF 213, e o *heap* veio no lugar da lista encadeada. A luta com dois combos trocou
de semente (é a `c59_e8`, no lugar da `c26_e8`), porque a antiga já não fechava os dois. Das nove em
que o piloto não zera, cinco subiram e quatro desceram, a que mais desceu, 3,7 pontos; e a dupla da
sexta prova da semente 1 passou de reprovada, com 34, a aprovada, com 86.

**O que espera o Nathan**: jogar com a classe. O piloto raspa sem querer, só por desviar
rente; quem procura o raspão tira mais dela, e leva mais tiro. O descanso e o alcance da faixa
são os dois primeiros botões. As medidas estão na 7.11. E falta decidir se a primeira carta de
cada classe libera algo, como a de Ponto Extra faz; ficou para depois, a pedido dele.

### 4.10 A classe Foco

Pedida pelo Nathan em 25/12/2026: uma *build* para o Modo Foco, com poderes que agem de tanto em
tanto tempo enquanto o aluno segura o foco, ou que carregam enquanto ele segura e saem quando ele
solta. Como a de Ponto Extra (4.8), a classe tem um poder em cada matéria que dá carta, treze ao
todo, fecha um combo, e o primeiro dela libera o botão. Fora do semestre nada muda.

- **Quem libera** (D20): sem poder nenhum da classe, segurar o Botão 4 não faz nada na prova. O
  primeiro que o aluno aprende, em qualquer matéria, o abre, e a carta avisa antes (`LIBERA O MODO
  FOCO`). Em dupla, cada aluno abre o seu; o fio da explicação, que pede os dois segurando, só
  aparece com os dois abertos.
- **O foco é o de sempre**: segurando, o aluno anda pela metade e vê onde pode ser acertado. O que
  cada poder faz com ele:

  | Poder | Enquanto o aluno segura | Quando ele solta |
  |---|---|---|
  | `JOIN` | a cada 1,5 s, os dois tiros mais perto viram uma Dúvida | |
  | recursão | uma chamada por segundo, até cinco | uma onda por chamada, de 80 a 260 px |
  | SIMD | cada Dúvida do botão sai em duas | |
  | palavra vazia | o raio da hitbox dele cai de 6,4 para 3 px | |
  | busca binária | a cada 5 s, somem os tiros da metade longe dele | |
  | *polling* | a cada 4 s, uma onda de 140 px | |
  | gerador | a cada 1 s, Dúvidas a mais: 1, 1, 2, 3, 5 e 8 | |
  | `while` | uma Dúvida por segundo, que gira em volta e barra um tiro, até quatro | as que sobraram vão no professor |
  | *mutex* | depois de 1 s, segura um acerto; volta em 10 s | o cadeado se abre |
  | lote | ele não atira, e junta até 32 Dúvidas em 3 s | todas saem para cima |
  | amostragem | marca três tiros por segundo, até dez | os marcados viram Dúvidas |
  | *code freeze* | os tiros a até 170 px param por 1,5 s, e quebram; volta em 10 s | os parados quebram na hora |
  | `sleep()` | guarda até 3 s | por esse tempo, corre a 1,6 vez e atira em dobro |
  | modo kernel (o combo) | ele anda a 80%, e o tempo dos outros corre um quarto mais depressa | |

- **A lentidão se paga**: era o cuidado do pedido. Sete dos treze protegem enquanto o aluno segura (a
  palavra vazia, o *mutex*, o `while`, o *code freeze*, o *polling*, a busca binária e o `JOIN`), dois
  abrem espaço quando ele solta (a recursão e a amostragem), e o `sleep()` e o combo devolvem a
  velocidade.
- **Paga, e não sobra.** Na primeira versão, os que protegem somavam demais: com três deles e o combo, o
  Nathan tirou mais de 90 nas provas mais difíceis quase sem desviar, e pegar as de defesa deixava de valer
  a pena. No mesmo dia (issue #72), as esperas e as cargas deles cresceram, de um quarto a mais (o `while`)
  ao dobro (o *polling*), o combo passou a acelerar o tempo em um quarto, e não em metade, e a palavra
  vazia, que deixava 1 px de raio, para em 3. Os que só atacam (o SIMD, o gerador, o lote e o `sleep()`)
  ficaram como estavam. As medidas estão na 7.14.
- **Só o lote para o tiro.** Se todos parassem, a classe brigaria com os poderes que contam as Dúvidas
  do aluno (o `SELECT`, o *pipeline*, a árvore).
- **Soltar para desviar não custa caro**: quem age de tanto em tanto tempo para onde está, e continua
  quando o aluno segura de novo (`Aprendizados::Foco::Conta`). Só recomeça o que se junta para o
  momento de soltar, e a trava do *mutex*.
- **As onze conexões** (S13) são só dados, uma por poder; a barreira (*mutex* + lote) e o *long
  polling* (*polling* + `sleep()`) gastam dois da classe, e por isso são as únicas de duas peças da
  mesma. A peça da classe Foco age **mesmo com o foco solto** quando a outra a chama.
- **O molde** (`PoderesDoAluno/FocoEmCampo.h`): `PoderDoFoco` diz a cada um quanto tempo o aluno
  segurou (`NoFoco`), quando ele soltou (`AoSoltar`) e o quadro de sempre (`Andar`). Com qualquer um
  deles no caderno, quem segura tem o visor em volta (`VisorDoFoco`): os quatro cantos, a forma da
  classe.

No que é do jogo de sempre entraram valores que só o semestre muda: se o Botão 4 vale, quanto o aluno
anda segurando e se ele atira segurando (`Player`), o raio do ponto em que ele é acertado
(`CircleColliderComponent::DefinirRaio`), o freio só em volta de um lugar
(`ProjectileManager::FrearEmVolta`) e a cor da onda (`EfeitosDaBatalha::SoltarOnda`).

**A linha de base do semestre foi regravada** em 25/12/2026, com a autorização do Nathan: com sete cartas
por matéria o sorteio é outro, e com ele os cadernos. Das 47 lutas, 20 saíram idênticas, quadro a quadro: as 16
sem caderno e as quatro de caderno montado à mão que já existiam. Em 21, o caderno do piloto mudou. Seis são
novas: as das quatro sementes em que os combos agora se fecham, no lugar de outras quatro, a do modo kernel
(`c9_e4`) e a das outras oito conexões da classe (`c9_e6`).

Com o peso novo da classe (7.14), quatro delas foram regravadas no mesmo dia, também com a autorização dele: as
únicas com uma carta de Foco que protege. A `c9_e4` foi de 98,2 a 89,9, com 20 acertos sofridos, e não 11; a
`c9_e6`, de dezesseis poderes, de 96,2 a 100, com um só nas duas; a `s1_e7_com`, de 12,2 a zero; e a `s1_e8_com`
zera como antes. As outras 43 saíram idênticas.

**O que espera o Nathan**: jogar com a classe. O piloto segura o foco pelo relógio; na mão de alguém, o que
carrega (o lote, a recursão, o `sleep()`) rende pela hora em que se solta. Os primeiros botões são os 4 s do
*polling*, o 1,5 s do `JOIN` e o segundo da recursão, a *build* de que ele reclamou; as medidas estão na 7.13 e
na 7.14. E três efeitos da classe no que já existia: em dupla, o fio da explicação só acende com o foco aberto
nos dois; a
*Turma Fechada* dourada pede seis classes, e não cinco; e, com uma carta a mais no sorteio, cada uma das
outras classes aparece um pouco menos (S13).

## 5. O catálogo

O molde é o da prova 7 da INF 216: o aluno escolhe entre cartas, e o poder fica
com ele. O conteúdo é novo. Os sete poderes de lá (tiro duplo, leque, escudo,
teleguiado, ricochete, gigante e drone) são genéricos de propósito, porque a
prova é sobre o sistema de poderes, e ficam só nela. Aqui cada aprendizado é um
conceito do curso, **passivo** (P2), com uma regra que muda o jeito de jogar e
uma cara que não se confunde com nenhuma outra.

Os poderes dos orientadores do TCC (`Poder.h`) são base de ideia, e não o
próprio poder: a versão do semestre age sozinha, de tempos em tempos, e não
carrega nem sai num botão.

Tudo aqui é proposta: os números são o ponto de partida da medição (S10).

### 5.1 Como os poderes se veem

| # | Regra |
|---|---|
| V1 | **A forma é o conceito.** O efeito desenha a ideia da matéria (o galho da árvore, a onda do clock, o `λ`, o olho do *observer*, a fita da máquina de Turing), e não um brilho genérico ou um tiro de outra cor. |
| V2 | **O que é do aluno tem a cor do aluno.** O miolo e o contorno de tudo o que um poder põe em campo são da cor do aluno (`Hud::CorDoAluno`: azul o primeiro, laranja o segundo), com branco e um acento próprio do poder. O vermelho fica com o perigo (o contorno do derrubável, o anel do dano) e o dourado com o Ponto Extra: nos poderes da classe dele, a estrela é dourada, e o resto, da cor do aluno. |
| V3 | **O contorno vermelho não muda de sentido.** Ele continua dizendo só o que o tiro do aluno derruba. O poder que apaga outros tiros apaga com o efeito dele, à vista, como a onda do Ponto Extra, e nunca pondo contorno. |
| V4 | **Nada esconde o perigo.** Os efeitos ficam embaixo dos tiros do professor, transparentes nas áreas e finos nos traços; o aluno e o ponto de acerto dele ficam sempre por cima. |
| V5 | **O momento tem carimbo.** Quando um poder age (o retorno pego, o *snapshot* restaurado, o tiro barrado), sai um carimbo curto na língua do conceito (`return 3`, `restaurado`, `bloqueado`), que pula e some em menos de um segundo. Um por poder de cada vez. |
| V6 | **A recarga se vê.** Todo poder mostra quando vai agir de novo: o contador de Dúvidas, o mostrador do clock, a casa que enche — no aluno ou na grade do canto (S8). O aluno nunca é pego de surpresa por um poder dele. |
| V7 | **A Dúvida continua reconhecível.** O poder a muda (larga, em grade, com uma sílaba ao lado), mas o `?` fica, e tudo o que o poder solta tem a cor do aluno: ele sempre sabe o que é dele. |
| V8 | **Sem depender só da cor.** Tudo passa por `Pincel::Cor` (o modo daltônico) e, quando a cor diz alguma coisa (os grupos das k-médias), um símbolo diz também. |
| V9 | **Feito de traço, ponto e texto**, como os golpes dos chefes e a prévia dos poderes (`Poder::Previa`). As figuras que já existem (a capivara do Salles, os agentes do Júlio) podem voltar; folha nova, quase nunca. Cada poder tem uma prévia animada para a carta (S4). Os símbolos saem da fonte Carlito, que tem `λ`, `ε`, `÷`, `×` e `°`; o resto é desenhado em traço. Todo traço de poder brilha: em volta dele, uma luz da mesma cor, que some em 7 px e só soma ao que está embaixo, sem cobrir nada (V4) — na luta e na prévia da carta. |
| V10 | **Todo poder avisa do mesmo jeito.** Quando um age, sai do aluno uma onda com a forma da classe dele: a seta do tiro, o aluno entre dois tiros que passam do raspão, o escudo da defesa, os anéis do campo, a estrela do Ponto Extra, o visor do Foco. Quando ele termina de recarregar, a mesma forma fecha no aluno. O combo e a conexão soltam três, maiores; a da conexão é dourada e reveza as formas das duas peças. O que age sem parar aparece só na primeira vez, até descansar 3 s. A Dúvida que um poder solta ou desvia leva um rastro curto e um anel; a do gatilho segue sem nada. As regras são de `Aprendizados::Sinais`, e o desenho, de `SinaisEmCampo`: poder novo já nasce com isso, sem código próprio. |
| V11 | **Onde o poder agiu, um clarão.** O tiro que some, o par que se choca, a saída e a chegada de um salto: um anel que abre e uma luz que apaga em meio segundo (`Clarao`, no `Campo`), por baixo dos tiros (V4). O traço que se lê no meio da luta é grosso (`Grossa`, `Tracejado`, `PontaDeSeta`, `Xis`). O que fica na borda do campo é desenhado dentro da moldura (`Campo::DentroDaMoldura`), que cobre o fim dele. |

### 5.2 Os sete poderes de cada matéria

As treze matérias das sete primeiras etapas — as fáceis, as médias e as
difíceis — têm sete poderes cada (D14, D16, D20): um de cada classe e mais um, de
qualquer uma das quatro primeiras. As classes são **tiro** (o ataque), **defesa**
(o aluno e o que chega nele), **campo** (os tiros do professor, ou o próprio
professor), **raspão** (o que acontece quando os tiros passam rente; 4.9), **Ponto Extra**
(as estrelas: quem as solta, quantas cabem e o que gastar faz; 4.8) e **Foco** (o que acontece
enquanto o aluno segura o foco, ou quando ele solta; 4.10). A escolha mostra três deles,
sorteados. Os três primeiros de cada uma foram desenhados na revisão do passo 6, o quinto, na
leva de cada matéria (a defesa da INF 250, o ECC, também), os de raspão, todos juntos, no
lugar dos de movimento, e os do Foco, por último. As optativas (INF 281, INF 429 e
INF 491) só caem na oitava etapa, que não dá escolha, e ficam sem poderes; se
`semestre.json` as puser antes, a escolha delas é pulada até elas ganharem os
seus (o detector e o PCR estão na reserva, seção 5.3).

| Matéria | Tiro | Defesa | Campo | Raspão | O quinto | Ponto Extra | Foco |
|---|---|---|---|---|---|---|---|
| INF 220 · Thiago · Banco de Dados | `SELECT` | `ROLLBACK` | `DISTINCT` | `ORDER BY` | `LIMIT` (campo) | `TRIGGER` | `JOIN` |
| INF 213 · Salles · Estruturas de Dados | árvore de busca | lista encadeada | pilha | árvore AVL | *heap* (defesa) | vetor dinâmico | recursão |
| INF 250 · Ricardo · Organização de Computadores | *pipeline* | ECC | `HLT` | *overclock* | predição de desvio (tiro) | DMA | SIMD |
| INF 331 · Vladimir · Linguagens Formais e Autômatos | máquina de Turing | não determinismo | o autômato rejeita | fecho de Kleene | estado morto (campo) | lema do bombeamento | palavra vazia |
| INF 332 · Arroyo · Projeto e Análise de Algoritmos | divisão e conquista | n-rainhas | partição | fecho convexo | algoritmo guloso (tiro) | problema da mochila | busca binária |
| INF 321 · Lucas · Programação Web | CSS responsivo | `404` | `301` | *event bubbling* | `Promise` (tiro) | `localStorage` | *polling* |
| INF 340 · Luizinho · Linguagens de Programação | avaliação preguiçosa | `try`/`catch` | coletor de lixo | *duck typing* | escopo (campo) | sobrecarga de operador | gerador |
| INF 110 · André · Programação 1 | `return` | *breakpoint* | erro de compilação | `malloc` sem `free` | ponteiro (tiro) | acumulador | `while` |
| INF 310 · Vitor · Programação Concorrente e Distribuída | `fork()` | condição de corrida | semáforo | *deadlock* | RPC (tiro) | produtor-consumidor | *mutex* |
| INF 420 · Júlio · Inteligência Artificial | agentes | *guardrails* | alucinação | neurônio | retropropagação (tiro) | aprendizado por reforço | lote |
| INF 425 · Daniel · Ciência de Dados | regressão | *outlier* | k-médias | correlação | histograma (campo) | *bootstrap* | amostragem |
| INF 221 · Maria Lúcia · Engenharia de Software | *observer* | testes | Kanban | caso de borda | bala de prata (tiro) | entrega contínua | *code freeze* |
| INF 451 · Goulart · Sistemas Operacionais | *swap* | *snapshot* | Round Robin | `chmod 777` | `kill -9` (defesa) | *overcommit* | `sleep()` |

Onze vêm do catálogo de antes (o `return`, a árvore, o *overclock*, o
`SELECT`, a avaliação preguiçosa, o não determinismo, o CSS, o `fork()`, a
divisão e conquista, o *observer* e o *snapshot*) e a regressão vem da reserva,
agora sem níveis; os que pediam o foco agem sozinhos. Os outros vinte e sete
são novos, e nove deles são a versão passiva de um poder de orientador. Essa
conta é a dos três primeiros de cada matéria; os das levas são todos novos: os
da INF 420 no passo 7 e os das outras nos passos 8 a 12, sendo da reserva o guloso, o
ponteiro, o histograma, a bala de prata e o `kill -9`. Os treze da classe Ponto
Extra vieram juntos, no passo 16; só o `TRIGGER` tinha o nome na reserva, com outra
regra. Os treze de raspão também vieram juntos, no lugar dos de movimento: o
*overclock* e o fecho de Kleene ficaram com o nome e mudaram de regra, e o `ORDER BY` e o
*deadlock* saíram da reserva. Os treze da classe Foco são todos novos.

#### INF 420 · Júlio · Inteligência Artificial (feito nos passos 6 e 7)

- **agentes** (tiro), cada um com um objetivo desde a revisão do equilíbrio (7.8).
  *Joga*: a cada 12 s, dois agentes nascem do lado do aluno e voam com ele por 6 s,
  cada um lançando uma Dúvida a cada 0,4 s. Um ataca: mira no professor. O outro
  defende: mira onde vai estar o derrubável mais perto do aluno, a até 460 px, e,
  sem nenhum, ataca também. *Se vê*: os agentes da fase do Júlio (a folha dos
  *tokens*, a mesma do poder dele de orientador), cada um com um fio tracejado até o
  alvo e um `…` de quem está pensando antes de cada tiro; o defensor leva um escudo
  (um hexágono em volta dele), e o alvo dele, uma mira.
- ***guardrails*** (defesa). *Joga*: a cada 15 s, os *guardrails* sobem em volta
  do aluno por 5 s e barram até três tiros: o tiro que encosta neles some.
  Barrados os três, eles caem antes da hora. *Se vê*: uma grade de proteção de
  estrada (a faixa com os postes) em volta do aluno; o trecho que barra acende,
  sai o carimbo `bloqueado`, e um dos três olhos-de-gato do contador — os
  refletores âmbar no alto da faixa — apaga.
- **alucinação** (campo). *Joga*: a cada 12 s, por 2,5 s, o professor alucina:
  um em cada cinco tiros dele vira falso e passa pelo aluno sem acertar. Os que
  nascem nesse tempo também. *Se vê*: o tiro falso desbota (fica a 30%) e
  ganha um contorno roxo fino, que pulsa; o carimbo `alucinação` sai em cima do
  professor. Era um em cada três, com cópias fantasmas e um `?`: poluía a tela e
  tirava tiro demais.
- **retropropagação** (tiro; passo 7). *Joga*: cada acerto que o aluno sofre
  volta para o professor — o erro propagando para trás: três Dúvidas saem do
  aluno, uma a cada 0,1 s, miradas no professor mais perto. Uma vez a cada
  1,5 s, no máximo; o acerto que o *snapshot* desfaz não volta, porque não foi
  sofrido. *Se vê*: o carimbo `backward()` no aluno e um fio tracejado dele até
  o professor, com os traços correndo para cima, por onde as três sobem; o fio
  some em 0,6 s. Na grade, a barra fica cheia esperando o acerto, acende com o
  fio e enche de novo até o fim da recarga.
- **neurônio** (raspão). *Joga*: cada raspão é uma sinapse, e pesa mais quanto mais rente o
  tiro passou: 1, 2 ou 3, pelo terço da faixa a que ele chegou, conferido quando ele começa a
  se afastar. Com 8, o neurônio dispara: um pulso corre até o professor e vale cinco Dúvidas.
  Depois vem o período refratário (o descanso, 4.9), e sinapse nenhuma soma. *Se vê*: o
  potencial, um anel em volta do aluno que se fecha até o limiar; um dendrito de cada tiro que
  passou, mais grosso quanto mais pesa; e o axônio, ondulado, com o pulso correndo nele e o
  carimbo `disparou!`.
- **aprendizado por reforço** (Ponto Extra; passo 16). *Joga*: gastar é a ação, e o
  campo naquela hora, a recompensa: cada dois tiros do professor em campo contam como
  um acerto para a próxima estrela, até 20 — um quarto dela — e mais 10 px na onda, que
  parte de 120. Gastar com a tela vazia rende pouco. *Se vê*: um medidor ao lado do aluno, que enche até a recompensa; o
  laço que sai do aluno e volta para ele; o carimbo `r = +14`.
- **lote** (Foco; 4.10). *Joga*: a rede não aprende um exemplo por vez, e sim um lote deles. Com o
  foco segurado o aluno não atira, e as Dúvidas vão para o lote: 32 em 3 s, contra as 25 que o
  botão atiraria. Ao soltar, ele inteiro sai para cima, sem mirar (até 25/12/2026, ia no professor). Os
  poderes de tiro que fazem a Dúvida seguir o professor valem para as do lote sem conexão nenhuma: o
  ponteiro e a regressão as contam como as do gatilho (`Campo::ContaParaSeguir`), e a árvore de busca, a
  predição e o guloso já contavam todas. *Se vê*: a matriz do lote em cima do
  aluno, quatro linhas de oito entre colchetes, enchendo; cheia, os colchetes ficam brancos. Ao
  soltar, sai uma linha por vez, com o carimbo `batch = 32`.

#### INF 220 · Thiago · Banco de Dados (feito no passo 8)

- **`SELECT`** (tiro). *Joga*: a cada oito Dúvidas, a próxima é uma consulta: a
  coluna inteira do aluno, do pé ao alto do campo, é selecionada de uma vez. Sem
  tempo de voo, ela acerta o professor se ele estiver na coluna (a resposta nasce
  nele), e derruba os derrubáveis do caminho. O aluno vê o contador e se põe
  embaixo dele. *Se vê*: a coluna acende como uma coluna da tabela `alunos` da
  fase do Thiago, com o cabeçalho `SELECT` e a linha dupla dele no alto, e se
  apaga de cima para baixo em 0,45 s; o contador são oito casas numa coluna do
  lado esquerdo do aluno (o *pipeline* fica do direito), enchendo de baixo para
  cima.
- **`ORDER BY`** (raspão) — *da reserva*. *Joga*: cinco raspões, e os tiros a até 300 px do aluno
  vão, em 0,3 s, para a coluna mais perto de cada um, e dali caem retos (a 140 px/s, ou na
  rapidez que tinham). As colunas ficam a 64 px uma da outra, com o aluno no meio de duas:
  parado, ele só leva raspão delas; o tiro grande vai para a primeira em que não encosta nele.
  *Se vê*: as colunas tracejadas, descendo, por 2 s, e o carimbo `ORDER BY x`.
- **`ROLLBACK`** (defesa). *Joga*: a cada 20 s, `BEGIN`: uma transação de 5 s se
  abre em volta do aluno. Se a nota cair até o fim, `ROLLBACK`: ela volta ao que
  era no `BEGIN`; se não, `COMMIT`. Dentro da transação, dá para arriscar mais.
  Se a fase que decide a nota acabar antes do fim, a transação fecha ali
  (`Battle::FecharPendencias`). *Se vê*: a moldura tracejada da transação,
  correndo em volta do aluno e encolhendo até o fim; o carimbo `BEGIN` e, no fim,
  `COMMIT` ou `ROLLBACK`, com um anel verde que fecha no aluno quando a nota
  volta.
- **`DISTINCT`** (campo). *Joga*: a cada 8 s, `SELECT DISTINCT` no campo: dos
  tiros do professor a menos de 28 px um do outro, fica um de cada grupo, e os
  outros somem. As rajadas de tiros colados abrem buracos. *Se vê*: por meio
  segundo, cada par desfeito se liga por um traço, do que fica ao que saiu, com
  um X no que saiu; o carimbo `DISTINCT` sai em cima do aluno.
- **`LIMIT`** (campo; o quinto), sem apagar nada desde a revisão do equilíbrio
  (7.8). *Joga*: a cada 12 s, por 3 s, `LIMIT 16`: só 16 tiros do professor andam no
  campo. O que nasce a mais é da próxima página: espera parado onde nasceu, e sai,
  por ordem de chegada, quando abre vaga. Os que já estavam andando seguem. No fim da
  vez, a fila que sobrou sai aos poucos: toda em até 8 s, antes da próxima vez, e com
  no máximo 0,2 s entre um e outro. O tiro na fila ainda machuca quem encosta nele.
  *Se vê*: a placa `LIMIT 16` embaixo do professor enquanto vale, com uma casa por
  vaga; um anel em cada tiro que espera, aceso nos três que vão sair; e o carimbo
  dela em cima do aluno no começo.
- **`TRIGGER`** (Ponto Extra; passo 16). *Joga*: `AFTER INSERT OR DELETE ON bolso`: a estrela que
  entra no bolso, e a que é gasta, dispara o gatilho, uma onda que apaga os tiros em volta do aluno: 100 px, e
  mais 50 por estrela no bolso, até 400. Até 26/12/2026 eram 200 px fixos, e a que cresce era do vetor
  dinâmico, que fazia coisa demais; agora as duas cartas, das primeiras provas, se somam sem ser uma
  conexão: o vetor dá as seis casas, e o `TRIGGER`, a onda. Não foi medido; as duas lutas gravadas que têm uma delas, `c3_e4` e `c7_e4`, mudaram menos de 2 pontos. Buscar a estrela no meio dos tiros passa a compensar. *Se vê*: em cima do aluno,
  uma linha entra na tabela pela direita, com as estrelas do bolso; a onda; o carimbo
  `AFTER INSERT`.
- **`JOIN`** (Foco; 4.10). *Joga*: a cada 1,5 s com o foco segurado, os dois tiros mais perto do
  aluno, a até 260 px, se juntam no meio do caminho entre eles, e saem dali como uma Dúvida no
  professor. Com menos de dois por perto, ele espera pronto. *Se vê*: o tracejado que liga os dois
  da vez, cada vez mais aceso; os dois correndo um para o outro, e o carimbo `JOIN` onde se juntam.

#### INF 213 · Salles · Estruturas de Dados (feito nos passos 3 e 8)

- **árvore de busca** (tiro) — *já em jogo* (passo 3). *Joga*: uma Dúvida em
  cada duas busca o professor como a chave desce na árvore binária: a cada
  trecho ela compara a posição dela com a dele (`<` ou `>`) e vira para aquele
  lado, com uma curva menor a cada vez. *Se vê*: cada comparação deixa um nó com
  `<` ou `>`, ligado ao anterior: o galho, que some em meio segundo. Sem os
  níveis, fica uma em cada duas (eram uma em três, todas, e todas com o outro
  filho).
- **árvore AVL** (raspão). *Joga*: cada raspão pesa para o lado em que o tiro passou. Com dois a
  mais de um lado que do outro, a árvore desequilibra e gira: os tiros a até 170 px dão
  meia-volta no aluno em 0,8 s, sem chegar a menos de 56 px dele — fora da faixa do raspão —, e
  saem para longe. Pesou a direita, a rotação é à esquerda. Em dupla, quem passaria em cima do
  colega some. *Se vê*: um peso ao lado do aluno, no lado que pende; girando, ele é a raiz, e
  cada tiro, um nó preso nela por um galho; o carimbo `rotação à esquerda`.
- **lista encadeada** (defesa). *Joga*: quatro nós em arco em cima do aluno, como
  um guarda-chuva. O tiro que encosta num nó some, e o nó também (`free()`); a
  cada 4 s, enquanto falta algum, um nó novo entra no fim da lista (`malloc()`).
  Os que restam escorregam para fechar o arco. *Se vê*: cada nó é a caixa do dado
  com a do ponteiro colada; a seta `head` sai do aluno para o primeiro, cada
  ponteiro aponta para o seguinte, e o do último é riscado (`NULL`). O lugar do
  próximo `malloc()` fica tracejado, enchendo até ele chegar; o nó liberado
  deixa um X que some, com o carimbo `free()`.
- **pilha** (campo). *Joga*: a capivara do Salles anda embaixo do aluno, no
  passo dela, e come o tiro do professor que encosta nela (`push`), até oito.
  Cheia, ou 10 s depois do primeiro que entrou na pilha vazia, `pop`: ela
  devolve todos no professor mais perto, o último que entrou primeiro, um a cada
  0,5 s. Devolvendo, ela não come: cheia, são uns 4 s em que o aluno está sem ela
  (até a revisão do equilíbrio, 7.8, era um a cada 0,12 s). *Se vê*: a capivara da
  fase do Salles, menor, e os blocos da pilha ao lado dela, como no poder dele de
  orientador, com o de cima — o próximo a sair — aceso; os carimbos `push()` e
  `pop()`, e no `pop` os blocos saem de cima para baixo, como Dúvidas.
- ***heap*** (defesa; o quinto). *Joga*: a cada 9 s (a primeira aos 6 s), se há
  tiros do professor a menos de 160 px, os sete mais perto do aluno viram uma
  *heap* de mínimo pela distância, e o mais perto sai primeiro: `extractMin()`
  três vezes, um a cada 0,25 s. Sem tiro no alcance, ela espera pronta. *Se vê*:
  a árvore da *heap* desenhada nos próprios tiros — um nó em volta de cada um,
  ligado ao pai, e a raiz, a próxima a sair, em branco —; cada um que sai some
  numa faísca, com o carimbo `extractMin()`.
- **vetor dinâmico** (Ponto Extra; passo 16). *Joga*: a prova começa com duas estrelas, e
  cabem seis. O vetor nasce com as três casas de sempre; quando chega a quarta estrela,
  `realloc()`: ele dobra, e não encolhe mais na prova. Gastar é um `pop_back()`, e só
  esvazia uma casa: a onda que cresce com as estrelas é do `TRIGGER`. *Se vê*: as casas em cima do aluno,
  com uma estrela em cada ocupada; no `realloc()`, o vetor novo, com o dobro delas.
- **recursão** (Foco; 4.10). *Joga*: com o foco segurado, a função chama ela mesma, uma vez por
  segundo, até cinco. Ao soltar chega o caso base, e as chamadas retornam, uma atrás da outra: cada
  retorno é uma onda que apaga os tiros, a primeira de 80 px e cada seguinte 45 px maior, até 260.
  *Se vê*: um quadrado dentro do outro em volta do aluno, um por chamada, com `f(4)`, `f(3)`… até
  `f(0)` ao lado; ao soltar, o carimbo `return` e as ondas.

#### INF 250 · Ricardo · Organização de Computadores (feito nos passos 3 e 8)

- ***pipeline*** (tiro). *Joga*: cada Dúvida do aluno enche um dos cinco
  estágios (`IF`, `ID`, `EX`, `MEM`, `WB`). Com o *pipeline* cheio, sai uma Dúvida
  a mais a cada duas, logo atrás da que a puxou e no mesmo rumo: uma vez e meia
  as Dúvidas de sempre. Sem atirar por 0,3 s, uma bolha esvazia um estágio. Levar
  tiro é um *hazard*: o *pipeline* esvazia todo (`flush`). *Se vê*: as cinco
  casas numa coluna do lado direito do aluno, de `IF` embaixo a `WB` em cima,
  com a sigla do último estágio cheio ao lado; cheio, todas em branco; no
  *hazard*, as cheias se apagam, com o carimbo `flush`.
- **predição de desvio** (tiro; o quinto). *Joga*: uma Dúvida em cada quatro sai
  no rumo de onde o professor vai estar, e não de onde ele está: o jogo mede a
  velocidade dele (a média de um quarto de segundo de passos; o salto de quem
  some e aparece recomeça a conta) e mira no encontro. Se ele foge mais rápido
  que a Dúvida, ela vai para onde ele está. *Se vê*: por meio segundo, o
  tracejado da Dúvida até o encontro e uma mira lá, com o carimbo `previsto`.
- ***overclock*** (raspão) — *em jogo desde o passo 3*, com outra regra desde a 4.9. *Joga*:
  cada raspão sobe o clock do aluno em 1 GHz, de 3 a 8. Em 8, ele roda mais depressa que o
  professor: por 2,5 s, o professor e os tiros dele andam a 25%, em câmera lenta. Os tiros
  freiam por igual (`ProjectileManager::Frear`), e o professor, aos pulsos: de cada 0,07 s, ele
  só anda e atira na parte dele (`Overclock::ProfessorAnda`) — se ele seguisse na rapidez de
  sempre, os tiros sairiam uns em cima dos outros, e chegariam num bloco só. Levar tiro
  esquenta: na subida, corta pela metade o que o clock subiu. *Se vê*: a onda quadrada em cima
  do aluno, que aperta e acelera com o clock; de 5 GHz em diante, o mostrador; na câmera lenta,
  o véu no campo e o anel do que falta.
- **ECC** (defesa). *Joga*: armado — a primeira vez aos 6 s de luta, e de novo
  15 s depois de cada correção —, o código de correção de erro desfaz o próximo
  acerto: o acerto vira um bit virado, que o ECC desvira, e a nota não cai. Como
  o acerto não houve, o aluno não pisca de quem apanhou: só fica protegido por
  0,5 s, enquanto o bit volta (e o mesmo tiro não acerta de novo por 1,2 s,
  `Acerto.h`).
  *Se vê*: a palavra de oito bits e a paridade em cima do aluno — armado, todos
  acesos; recarregando, acendendo um a um —; no acerto, um bit vira em vermelho
  com o carimbo `bit virado`, e na metade da correção volta, com
  `ECC: corrigido` em verde.
- **`HLT`** (campo). *Joga*: a cada 18 s, `HLT`: por 1,5 s o professor e todos
  os tiros dele param onde estão — a fase dele não anda e nada sai —, e o aluno
  continua. Os tiros que nascem nesse tempo também param. *Se vê*: a onda do
  clock da fase do Ricardo corre no alto do campo nos 0,6 s antes e achata numa
  linha reta, com o carimbo `HLT`; o campo escurece um tom, por baixo dos tiros,
  até o clock voltar.

Os poderes que contam Dúvidas (o `SELECT`, o *pipeline* e a predição) contam
também as que os outros poderes soltam — a resposta do `SELECT`, a a mais do
*pipeline*, o que a pilha devolve: são todas Dúvidas do aluno (V7) —, mas não as
que eles mesmos soltam, para a conta de um não alimentar a dele. Juntos, eles
não disparam: o `SELECT` solta no máximo uma a cada nove Dúvidas, e o *pipeline*
uma a cada duas.
- **DMA** (Ponto Extra; passo 16). *Joga*: ninguém busca a estrela: ela sai do pulo de
  quando nasce, faz a curva e vem até o aluno, a 600 px/s. Vêm só as que cabem no bolso;
  com o *overflow* (S12), todas, porque a que não cabe também serve. Gastar limpa o
  barramento: os tiros na faixa entre ele e o professor. *Se vê*: um tracejado
  da estrela até o aluno — o barramento —, com o rótulo `DMA`.
- **SIMD** (Foco; 4.10). *Joga*: uma instrução, vários dados. Com o foco segurado, cada Dúvida do
  botão sai em duas, lado a lado, a 18 px uma da outra. Com o lote, que no foco não atira, é o lote
  que enche duas vezes mais depressa. *Se vê*: o traço que liga as duas, subindo com elas por um
  instante, e o carimbo `ADDPS`.

#### INF 331 · Vladimir · Linguagens Formais e Autômatos (feito no passo 10)

- **máquina de Turing** (tiro). *Joga*: uma fita de oito casas vai em cima do
  aluno — embaixo não cabe, que o aluno vive no fundo do campo —, e a cabeça
  anda nela de um lado para o outro, uma casa a cada 0,2 s. Cada `1` lido solta
  uma Dúvida daquela casa, para cima. O programa é um castor ocupado: a cada
  volta ele escreve mais um `1`, do meio para as pontas, e mais Dúvidas saem;
  com a fita cheia, ela é apagada e o programa recomeça. Na linkagem (S12), a
  cabeça lê a fita toda de uma vez. *Se vê*: a fita, com `0` e `1` em traço de
  letra de código; a cabeça, um triângulo em cima da casa lida, e o estado
  (`q2`) no fim da fita; o `1` lido pisca quando a Dúvida sai.
- **não determinismo** (defesa) — *do catálogo de antes*, agora sozinho.
  *Joga*: a cada 12 s, o aluno abre um ramo: por 2 s ele está em dois estados,
  ele e o espelho dele, do outro lado do campo (nos mesmos limites do aluno),
  que anda espelhado e atira junto — cada Dúvida do gatilho sai também do
  espelho, espelhada; as dos outros poderes, não. Se o aluno leva um tiro, o ramo dele é rejeitado e ele
  segue no do espelho: o acerto não conta, e ele aparece lá, protegido por
  0,5 s. O espelho que leva um tiro só some. No modo de plataforma e preso na
  câmera do Lucas Ferreira não há o outro lado, e o ramo não abre. *Se vê*: o
  espelho é o aluno em contorno, ligado a ele por uma seta pontilhada com `ε`,
  e cada um tem o rótulo do estado (`q1`, `q2`); o carimbo `ε` quando o ramo
  abre; o ramo rejeitado se quebra num `×`, e o aluno reaparece num círculo
  duplo, o estado de aceitação, com o carimbo `aceita`.
- **o autômato rejeita** (campo). *Joga*: a cada 10 s, o autômato lê os tiros do
  professor a até 160 px do aluno, até oito, do mais perto ao mais longe: cada
  um é rejeitado e volta como Dúvida no professor mais perto. *Se vê*: o
  diagrama do autômato abre em volta do aluno, na metade de cima — `q0`, `q1` e
  o estado de rejeição, com um `×`, e as transições —; um traço vai até cada
  tiro lido, que vira `×` e sai como Dúvida; o carimbo `rejeita`.
- **fecho de Kleene** (raspão), com outra regra desde a 4.9. *Joga*: cada raspão escreve uma
  letra: `a`, se o tiro passou pela esquerda; `b`, se pela direita. Com 1,5 s sem raspar, ou com
  dez letras, a palavra acaba e é aceita: cada letra sai como Dúvida, direto no professor, uma a
  cada 0,05 s — e duas por letra, se ela tiver cinco ou mais. Levar tiro rejeita a palavra, e
  dela não sai nada: seguir raspando é a aposta. *Se vê*: a palavra em cima do aluno, com a
  linha que encurta até ela acabar, brancas quando já vale em dobro; o carimbo `(a|b)*: 10` ou
  `rejeitada`.
- **estado morto** (campo; o quinto), reativo desde a revisão do equilíbrio
  (7.8). *Joga*: o aluno escreve andando. Cada virada é uma letra, depois de
  40 px para o lado novo (o toque curto não conta), e com três em 2 s o autômato
  do professor não tem para onde ir: ele cai no estado morto, de onde nada sai.
  Por 1,5 s, nenhum tiro dele nasce — o que nasceria some ao nascer, como no
  `LIMIT` —, e os que já estavam no campo seguem. O autômato lê pela primeira vez
  aos 4 s, e de novo 12 s depois de cada palavra. Na interrupção (S12), o
  professor cai com o IRQ, e a leitura do aluno não se gasta. *Se vê*: os três
  estados em cima do aluno, um aceso por letra; no estado morto, um círculo em
  volta do professor, com a volta em si mesmo em cima e o rótulo `sem saída`; um `×`
  por um instante onde cada tiro não nasceu; o carimbo `sem saída`. O professor nunca é
  chamado de morto na luta: o jogo fica anos no gabinete, com professores de verdade.
- **lema do bombeamento** (Ponto Extra; passo 16). *Joga*: cada gasto se repete. Sai uma
  onda de 300 px na hora, e mais duas, uma a cada 1 s, de onde o aluno estiver.
  *Se vê*: a palavra em cima do aluno, com o meio bombeado a cada onda: `uvwxy`,
  `uvvwxxy`, `uvvvwxxxy`.
- **palavra vazia** (Foco; 4.10). *Joga*: a única palavra de tamanho zero. Com o foco segurado, o
  ponto em que os tiros acertam o aluno encolhe, em 0,25 s, de 6,4 para 3 px de raio, e volta ao
  soltar. Menos que isso, não, a pedido do Nathan: com 1 px, desviar deixava de importar. O tiro que
  passa por onde ele seria acertado conta como raspão. *Se vê*: um par de aspas que se fecha dos dois lados do
  aluno, sem nada no meio; o tiro que acertaria, e passa, dá um clarão, com o carimbo `""`.

#### INF 332 · Arroyo · Projeto e Análise de Algoritmos (feito no passo 10)

- **divisão e conquista** (tiro) — *do catálogo de antes*. *Joga*: uma Dúvida
  do gatilho em cada quatro se divide no voo: depois de 0,075 s, vira duas,
  abertas 0,22 rad (uns 13 graus) para cada lado, e cada filha se divide de
  novo depois do mesmo tempo — quatro no fim, uns 260 px acima do aluno. Até
  25/12/2026 era 0,15 s, e a segunda divisão só vinha na altura do professor. A Dúvida do gatilho que derruba
  um tiro (o de contorno vermelho) também se divide, ali, em duas que não se
  dividem mais. Os poderes não recebem aviso da derrubada: a Dúvida que ia
  passar a até 40 px de um derrubável e some junto com ele o derrubou. Só
  contam as Dúvidas do gatilho: as extras — as filhas e as que os outros
  poderes soltam (`PlayerProjectile::Extra`, marcado por
  `Player::DispararExtra`) — não se dividem, para um poder não multiplicar o
  que o outro soltou (com o CSS em grade, os dois contando tudo, seriam sete
  Dúvidas por disparo, em média). A Dúvida que outro poder segura (a
  promessa no ar, a que gira no CSS; abaixo) espera para se dividir: o voo dela
  conta de novo quando ela é solta. Na
  linkagem (S12), a próxima Dúvida do gatilho já se divide. *Se vê*: cada
  divisão deixa um `÷` e o traço da recursão, de onde ela se dividiu até cada
  filha, que some em 0,3 s.
- **n-rainhas** (defesa). *Joga*: a cada 10 s, um tabuleiro de 4 × 4 casas de
  40 px abre com o aluno no meio — dentro do campo — e fica ali; as rainhas são
  uma das duas soluções das quatro rainhas, alternadas a cada vez. Por 0,6 s, o
  tiro do professor na linha, na coluna ou numa diagonal de alguma rainha
  (até 4 px além do raio dele), dentro do tabuleiro, se apaga. *Se vê*: as casas
  em tracejado, as coroas em traço e as linhas de ataque acesas até a borda; um
  `×` onde cada tiro se apagou; o carimbo `n = 4`.
- **partição** (campo). *Joga*: a cada 12 s, por 1,5 s, o aluno é o pivô do
  quicksort: os tiros soltos numa faixa de 240 px acima dele e a menos de 44 px
  da linha dele deslizam para o seu lado, a 480 px/s — os da esquerda para a
  esquerda, os da direita para a direita, o do meio para a esquerda —, até a
  borda do corredor. O pivô anda com o aluno, e o deslize anda no tempo da luta
  (é o tiro do professor que se move). *Se vê*: a linha do pivô sobe do aluno;
  as bordas do corredor, tracejadas, com `<` e `>` para fora; o carimbo `pivô`.
- **fecho convexo** (raspão). *Joga*: cada raspão marca no campo o lugar em que o aluno estava. No
  quinto, o contorno dos pontos se fecha (`FechoConvexo::Fecho`), e 0,3 s depois os tiros dentro
  dele, ou a até 48 px, somem. Raspar em lugares diferentes cerca mais; parado, ele limpa só
  em volta. *Se vê*: os pontos e o contorno que eles já dão, fino; ao fechar, ele acende e o
  miolo clareia, com o carimbo `fecho convexo`.
- **algoritmo guloso** (tiro; o quinto) — *da reserva*. *Joga*: uma Dúvida em
  cada três (as do aluno e as dos outros poderes) é gulosa: a cada quadro ela
  vira, na mesma rapidez, para o derrubável mais perto dela, até 260 px; sem
  nenhum à vista, vai no professor mais perto. A que outro poder segura não
  vira. *Se vê*: o tracejado de cada
  gulosa até o alvo da vez, um círculo no derrubável escolhido e `min` no alvo
  da mais nova.
- **problema da mochila** (Ponto Extra; passo 16). *Joga*: gastar enche a mochila com os
  doze tiros mais perto do aluno, e cada um volta dali mesmo como Dúvida, no professor.
  *Se vê*: cada tiro vai para a casa dele numa mochila de quatro por três, à esquerda do
  aluno; o carimbo diz quantos couberam (`12/12`).
- **busca binária** (Foco; 4.10). *Joga*: o professor procura o aluno no campo. A cada 5 s com o
  foco segurado, a metade em que ele não está é descartada, com os tiros dela; depois, metade do que
  sobrou, até quatro passos, e a busca recomeça do campo inteiro. Sair do trecho também a faz
  recomeçar. *Se vê*: a metade descartada riscada por um instante; as divisas do trecho que resta,
  tracejadas, com `lo` e `hi` no pé; o carimbo `mid` e, no quarto passo, `O(log n)`.

#### INF 321 · Lucas · Programação Web (feito no passo 10)

- **CSS responsivo** (tiro) — *do catálogo de antes*. *Joga*: uma Dúvida do
  gatilho em cada quatro leva o estilo do momento, como uma página com
  `@media`. Parado (0,12 s sem andar), `display: grid`: ela e três cópias em
  bloco, 7 px do meio para cada lado. Andando, `transform: rotate`: ela para de
  voar, dá uma volta de 44 px de raio em volta do aluno em 0,45 s — sai de
  cima, no sentido do relógio — e sobe; na volta, derruba o derrubável perto
  dele. No foco, `width: 200%`: ela e uma cópia lado a lado, 9 px do meio (só com
  algum poder da classe Foco no caderno, que é o que libera o foco; D20). O
  foco vale sobre o resto, e andando sobre parado. As cópias são extras e não
  contam, como na divisão. Enquanto gira, a Dúvida é do CSS: os outros poderes
  não mexem no rumo dela (`Campo::Prender`); a que a promessa já segura não
  gira. *Se vê*: a regra em letra de código acima do aluno
  (`{ display: grid }`), quando o `@media` muda ou no máximo uma vez a cada
  3 s; uma caixa em volta do bloco novo; a volta tracejada enquanto alguma gira.
- **`404`** (defesa). *Joga*: a cada 15 s, por 1,5 s, o tiro do professor que
  encosta no aluno é lembrado como se já o tivesse acertado e raspado
  (`Player::FoiAcertadoPor` e `Raspou`, antes das colisões): passa sem dano. Não
  é o escudo (`Player::Proteger`), que apaga os tiros: aqui eles seguem. A
  memória do acerto dura 1,2 s (a invencibilidade do Normal) depois do último
  quadro em que o tiro encostou; a do raspão, a vida do tiro: o que atravessou o
  aluno não vale raspão, nem depois do 404. O que só passa na faixa raspa como
  sempre: dele o aluno desviou. *Se vê*: o aluno em
  contorno, com `404` em cima; um `?` onde cada tiro o atravessou; o carimbo
  `Not Found`.
- **`301`** (campo). *Joga*: a cada 10 s, os tiros soltos a menos de 180 px do
  aluno recebem um `301 Moved Permanently`: perdem o movimento próprio (a
  *Motion*) e seguem reto na volta — a mesma rapidez, para o outro lado e para
  cima, pelo menos 30 graus acima do horizonte; o que estava parado sobe a
  200 px/s. O que cai reto volta reto para cima. O tiro que tem um modificador
  de velocidade (os `Modifier` de `Attacks/Behaviors.cpp`, como a promessa do
  próprio Lucas, que espera e depois mira no aluno) se reaponta quando o
  modificador age: para ele, o `301` não é permanente. *Se vê*: o alcance tracejado em
  volta do aluno e, onde estava cada tiro, uma seta curva do rumo antigo ao
  novo; o carimbo `301`.
- ***event bubbling*** (raspão). *Joga*: quatro raspões, e um evento borbulha do aluno até o
  professor (`bubbles: true`), a 280 px/s: a bolha cresce de 24 a 48 px de raio, estoura até oito
  tiros no caminho e, chegando, vale três Dúvidas. *Se vê*: a bolha, com o brilho e as
  bolhinhas atrás, e ao lado dela o elemento por onde o evento passa: `<div>`, `<body>`, `<html>`.
- **`Promise`** (tiro; o quinto). *Joga*: uma Dúvida em cada quatro (as do aluno
  e as dos outros poderes) é uma promessa: voa 0,12 s, para no ar, pendente,
  por 0,6 s — e já derruba o que encostar —, e resolvida sai duas vezes mais
  rápida (3200 px/s; o teto do corpo sobe junto) no professor mais perto
  (`Promise::EmQue`). Do nascer ao resolver, a Dúvida é dela
  (`Campo::Prender`): o guloso não a vira, a divisão espera e o CSS não a gira;
  a que o CSS já gira conta, mas não promete. *Se vê*: o anel de espera, um arco que gira e fecha até resolver, e `pending` na
  mais nova; o carimbo `.then()` quando ela resolve, no máximo um a cada 2 s.
- **`localStorage`** (Ponto Extra; passo 16). *Joga*: as estrelas que sobram no bolso no fim
  de uma prova ficam guardadas, e a próxima começa com elas e mais a de sempre. Vale já
  para as que sobraram da prova em que ele foi aprendido. Gastar é um `clear()`, uma onda de
  240 px. *Se vê*: no começo da prova, por
  2,5 s, a gaveta em cima do aluno, com `estrelas: 3`, e o carimbo `getItem()`.
- ***polling*** (Foco; 4.10). *Joga*: a cada 4 s com o foco segurado, o aluno pergunta ao servidor
  se há novidade, e a resposta é uma onda que apaga os tiros a até 140 px dele. *Se vê*: as
  reticências da espera, acendendo em cima do aluno; a onda, com o carimbo `200 OK`, ou `304` (nada
  mudou) quando não havia tiro nenhum na área.

#### INF 340 · Luizinho · Linguagens de Programação (feito no passo 11)

- **avaliação preguiçosa** (tiro) — *do catálogo de antes*, sem o foco. *Joga*:
  uma Dúvida em cada quatro não é avaliada: fica parada onde saiu, como um
  *thunk*. Quando o professor passa em cima dela, ela é forçada e dispara três
  Dúvidas para o alto. Cabem quatro no campo; a quinta força a mais velha. *Se
  vê*: cada *thunk* é um `λ` numa caixinha que pulsa devagar, com um pontilhado
  subindo até o alto; forçada, o `λ` vira um `!` e a caixa solta a rajada. Na
  linkagem (S12), a análise de rigor do `-O2` força os *thunks* do campo todos
  de uma vez.
- **`try`/`catch`** (defesa). *Joga*: a cada 15 s, um bloco `try` se abre em
  volta do aluno por 3 s. O acerto que vier nele é capturado: não tira nota, e o
  `finally` responde com um leque de cinco Dúvidas. *Se vê*: as chaves do bloco
  nos dois lados do aluno, como no poder do Luizinho orientador; o acerto
  capturado vira o carimbo `catch`, e o leque sai do lugar dele. A redundância
  (S12) adianta a próxima abertura.
- **coletor de lixo** (campo). *Joga*: a cada 10 s, o coletor passa: marca o
  terço mais velho dos tiros do professor (os que estão no ar há mais tempo) e
  uma varredura atravessa o campo e os leva. *Se vê*: um ponto em cada tiro
  marcado (o *mark*) e uma linha vertical que corre da esquerda para a direita,
  apagando cada marcado que alcança (o *sweep*); o carimbo `GC`. Na
  interrupção (S12), ele passa junto com o IRQ; a varredura, com a vez mais
  longa, vai mais devagar, e leva o que foi marcado do mesmo jeito.
- ***duck typing*** (raspão). *Joga*: três raspões, e os tiros mais perto passam no teste — se
  anda, nada e grasna como um pato, é um pato: até quatro, a até 150 px do aluno, viram patos,
  voam para o professor a 620 px/s e valem uma Dúvida cada um. *Se vê*: `anda()`, `nada()` e
  `grasna()`, um por raspão, e os patos, batendo a asa.
- **escopo** (campo; o quinto). *Joga*: a cada 12 s, por 3 s, um bloco `{ }` se
  abre em volta do professor, de 240 por 170 px: o tiro que nasce dentro dele
  morre ao sair do bloco — a variável sai do escopo —, e no `}` morrem os que
  ainda estavam dentro. O que já estava no campo, ou nasce fora do bloco, segue.
  Na interrupção (S12), o bloco dura 50% mais. *Se vê*: as chaves `{` e `}` dos
  dois lados do professor e o retângulo do bloco, pontilhado; um `~` por um
  instante onde cada tiro morreu (o destrutor); o carimbo `}` no fim.
- **sobrecarga de operador** (Ponto Extra; passo 16). *Joga*: gastar um Ponto Extra trava o
  tiro do aluno por 1,5 s, que é a sobrecarga dele. Com este poder, ela não trava nada: o
  tiro ganha outro significado, e por 3 s cada Dúvida do gatilho sai com mais uma de
  cada lado, a 14°. *Se vê*: o `<<` em pé em cima do aluno enquanto dura; o carimbo
  `operator<<`.
- **gerador** (Foco; 4.10). *Joga*: a cada 1 s com o foco segurado, um `yield` solta o próximo termo
  da sequência de Fibonacci em Dúvidas a mais, num leque no professor: 1, 1, 2, 3, 5 e 8, e de novo.
  Solto o foco, ele lembra onde parou. *Se vê*: as seis colunas da sequência em cima do aluno, com a
  da vez enchendo, e o carimbo `yield 5`.

#### INF 110 · André · Programação 1 (feito no passo 11)

- **`return`** (tiro) — *do catálogo de antes*. *Joga*: a cada seis Dúvidas sai
  uma chamada, um cartão `f(x)` que sobe até o professor, acerta e volta como
  retorno, derrubando o que for derrubável no caminho; no chefe de escudo
  erguido ela só murcha, sem retorno. Quem pega o retorno chama a função de novo
  na hora, e o cartão sobe mais rápido. O retorno cai no meio do campo: buscá-lo
  é uma escolha. Enquanto o retorno espera, não sai chamada nova: uma função por
  vez. *Se vê*: um cartão branco com `f(x)` em letra de código, logo acima da
  Dúvida (ela cobre o meio do cartão); na volta ele diz `return 3` (as chamadas
  seguidas); pegá-lo fecha um `{ }` em volta do aluno. Na linkagem (S12), a
  chamada sai na hora.
- ***breakpoint*** (defesa). *Joga*: o primeiro tiro que chega a 60 px do aluno
  para ali por 1,5 s, como num depurador; um a cada 2 s. O aluno sai do caminho
  com calma, e o tiro segue depois. Só conta o tiro que vem na direção dele e o
  machucaria; só a posição fica presa, e a velocidade não é tocada (assim o HLT,
  que guarda e devolve a dele, nunca guarda um zero). *Se vê*: o círculo do
  *breakpoint* (o da margem do editor, na cor do aluno) à esquerda do tiro
  parado, como na margem (em cima, o desenho do tiro o cobriria), com `‖` e o
  número da linha ao lado (`linha 42`). Cada tiro parado conta como uma vez
  dele; a redundância (S12) enche metade da espera de 2 s.
- **erro de compilação** (campo), reativo desde a revisão do equilíbrio (7.8).
  *Joga*: cada projétil que o aluno derruba é um erro do professor, e cada quinze
  acertos nele, outro. Com três, o compilador desiste e ele trava por 1,5 s: não anda
  nem atira. Os tiros que já saíram seguem, e a próxima trava só vem 8 s depois; os
  erros de sobra esperam por ela. *Se vê*: um X vermelho em cima do professor para
  cada erro que ele já tem; travado, `error: expected ';'` com o sublinhado ondulado
  do editor e um `^` embaixo dele (com ele no alto do campo, tudo vai para baixo). Na
  interrupção (S12), ele trava junto, sem gastar os erros, e a trava dura 50% mais.
- **`malloc` sem `free`** (raspão). *Joga*: quatro raspões, e a memória do professor começa a
  vazar: ele perde um acerto por segundo, por 8 s. Cabem quatro vazamentos ao mesmo tempo, e
  mais um recomeça o mais velho. Entre duas fases, nada vaza. *Se vê*: quatro blocos embaixo do
  professor, cheios os que vazam, cada um pingando no seu tempo; o carimbo `malloc()`.
- **ponteiro** (tiro; o quinto) — *da reserva*. *Joga*: uma Dúvida em cada cinco
  é um ponteiro, e aponta para o último alvo que o aluno acertou. Se foi o professor
  (`*p`), ela sabe onde ele está, e não onde estava, e voa atrás dele, virando até
  240° por segundo, sem perder a rapidez. Se foi um projétil derrubável, ela vai no
  seguinte (`*p++`, desde a revisão do equilíbrio, 7.8): o mais perto de onde aquele
  caiu, a até 360 px; se esse some, no seguinte dele, e sem vizinho, no professor.
  Quem quer limpar o campo derruba um, e os ponteiros seguem a lista. Na linkagem
  (S12), a próxima já é um ponteiro. *Se vê*: o rótulo `*p` ou `*p++` em cima dela, e
  uma seta tracejada até o alvo enquanto ela voa.
- **acumulador** (Ponto Extra; passo 16). *Joga*: cada Ponto Extra gasto na prova vale mais
  que o anterior: doze acertos o primeiro, como sempre, catorze o segundo, e assim até
  vinte e quatro. E limpa mais longe: 140 px, e mais 40 a cada um, até 380. *Se vê*: as parcelas em barras em cima do aluno, uma por gasto, cada uma
  mais alta que a de antes, e o carimbo `soma += 14`.
- **`while`** (Foco; 4.10). *Joga*: enquanto o aluno segura o foco, o laço roda: a cada segundo entra
  nele mais uma Dúvida, até quatro, girando a 46 px do aluno. Cada uma barra um tiro, e some com ele.
  Ao soltar, `break`: as que sobraram vão no professor. *Se vê*: o laço tracejado em volta do aluno,
  com a seta de quem volta ao começo, e as Dúvidas nele; o carimbo `break;`.

#### INF 310 · Vitor · Programação Concorrente e Distribuída (feito no passo 11)

- **`fork()`** (tiro) — *do catálogo de antes*, sem o `join()` do foco. *Joga*:
  a cada 10 s, `fork()`: um processo filho nasce e repete o caminho do aluno com
  meio segundo de atraso, por 6 s, atirando junto: cada Dúvida do gatilho sai
  também dele, no mesmo rumo (as dos outros poderes não se repetem). Ele não
  leva tiro: é só processo. *Se vê*: o filho é o aluno em contorno, com o `pid`
  em cima (`pid 2`), ligado ao pai por um traço fino que pulsa; no fim,
  `exit(0)`. Na linkagem (S12), o `fork()` é na hora.
- **condição de corrida** (defesa), reativa desde a revisão do equilíbrio (7.8).
  *Joga*: dois tiros do professor que chegam ao mesmo lugar, na mesma hora, se
  destroem. Eles se encostam a até 200 px do aluno, vindos de rumos diferentes (25
  graus ou mais) e se aproximando: os que andam lado a lado, e os pedaços de um que
  acabou de se abrir, não contam. Um par a cada 0,4 s, o mais perto do aluno. Onde os
  tiros se cruzam é onde vale a pena ficar. Só os tiros soltos (`Campo::TirosSoltos`)
  que machucariam o aluno: o que está num posto do professor, o enfeite, o falso e o
  da classe do aluno ficam fora. *Se vê*: uma seta do rumo de cada um até o ponto do
  choque, um clarão e o carimbo `race`, no máximo um a cada 2,5 s. A redundância (S12)
  enche metade da espera.
- **semáforo** (campo). *Joga*: a cada 15 s, `P(s)`: uma porta se fecha acima do
  aluno, de parede a parede, por 4 s. O tiro que chega nela para e espera; passa
  um de cada vez, a cada 0,7 s de luta. No `V(s)`, quem ainda esperava morre de
  inanição. Chega quem desce e cruza a linha; os que nascem abaixo dela seguem.
  Na fila, só a posição fica presa. *Se vê*: a faixa da seção crítica, como na
  fase do Vitor, na cor do aluno; a fila dos tiros parados, e o que passa pisca.
  Na interrupção (S12), ela fecha junto, e a porta fica fechada 50% mais (a fila
  não anda mais devagar).
- ***deadlock*** (raspão) — *da reserva*. *Joga*: cinco raspões, e os seis tiros mais perto do aluno,
  a até 200 px, entram em espera circular: ninguém anda, e 1,5 s depois todos morrem. Travados,
  eles ainda acertam quem encostar. Com menos de dois por perto não há ciclo, e ele espera. *Se
  vê*: um colchete em volta de cada um e a seta tracejada até o que ele espera, a do último até o
  primeiro.
- **RPC** (tiro; o quinto). *Joga*: uma Dúvida em cada seis é uma chamada
  remota: some do aluno e aparece a 120 px do professor, entre ele e o aluno, já
  voando para ele, na mesma rapidez. Com o aluno já a menos de 120 px do
  professor, ou com a Dúvida nas mãos de outro poder (o ponteiro, o `return`),
  ela segue como estava: ela é chamada logo antes das colisões, depois de os
  outros poderes andarem, e a que outro já pegou fica com ele. O salto não varre
  o caminho (`PlayerProjectile::Saltar`): ela não acerta o que ficou entre o
  aluno e o professor. Na linkagem (S12), a próxima já é remota. *Se vê*: onde
  ela some, `rpc()`; onde aparece, `200 OK`; e um tracejado entre os dois
  lugares — a rede — que some em meio segundo.
- **produtor-consumidor** (Ponto Extra; passo 16). *Joga*: o professor produz as estrelas, e
  o aluno as consome. Com o bolso vazio, a produção dobra: cada acerto conta por dois. Com
  ele cheio, a estrela pronta espera a vaga — uma só — em vez de cair e se perder, e cai
  quando o aluno gasta. Gastar consome a produção: a onda, de 260 px, sai do professor. *Se vê*: a vaga ao lado do professor, com a esteira que leva a ela —
  mais depressa com o bolso vazio — e a próxima enchendo embaixo; os carimbos `wait()`,
  quando a estrela para nela, e `signal()`, quando é solta.
- ***mutex*** (Foco; 4.10). *Joga*: a região crítica é o aluno. Depois de 1 s com o foco segurado,
  `lock()`: o próximo tiro que o acertar não conta, o cadeado se abre, e por 0,6 s nada acerta o
  aluno. Usado, ele leva 10 s para poder trancar de novo, com o foco ou sem ele. Soltar o foco também
  o abre. *Se vê*: o cadeado em cima do aluno, que enche na recarga e baixa a alça ao trancar;
  trancado, um anel duplo em volta do aluno; os carimbos `lock()` e `unlock()`.

#### INF 425 · Daniel · Ciência de Dados (feito no passo 12)

- **regressão** (tiro) — *da reserva de antes* —, que aprende desde a revisão do
  equilíbrio (7.8). *Joga*: uma Dúvida em cada quatro mira onde o professor vai
  estar: a reta dos últimos lugares dele diz para onde ele vai, e ela vai lá. As que
  acertam treinam o modelo: a cada cinco acertos, mais delas miram — uma em cada
  três, uma em cada duas, todas. Três erros seguidos (as que passam dele), e o modelo
  recomeça: o professor mudou de jeito. *Se vê*: os pontos dos últimos lugares do
  professor, a reta tracejada que passa por eles e segue adiante, e o `x` do
  previsto, onde a Dúvida mira; o carimbo `R² = 0,99` quando todas miram e `R² = 0`
  quando ele recomeça. A reta é a dos mínimos quadrados dos lugares do último
  segundo, um a cada 0,1 s; a mira é uma só, quando ela sai. Na linkagem (S12), a
  próxima já mira.
- ***outlier*** (defesa). *Joga*: a cada 15 s, por 2,5 s, o aluno fica fora da
  curva: os tiros que chegam a 90 px dele desviam. *Se vê*: o sino da gaussiana
  em cima do aluno, com a cauda acesa (`3σ`); o tiro que desvia deixa um traço
  curvo. O desvio vira o tiro para longe do aluno, até 540 graus por segundo,
  sem mudar a rapidez. A redundância (S12) adianta a próxima vez.
- **k-médias** (campo). *Joga*: a cada 12 s, os tiros do professor a 220 px do
  aluno viram três grupos, e cada grupo vira um tiro só, no centróide. *Se vê*:
  como no poder do Daniel orientador: cada tiro ligado ao centróide por um traço
  da cor do grupo, os losangos dos centróides e o puxão até lá; cada grupo com o
  símbolo dele (V8). O tiro que fica é o mais perto do centróide; com o
  centróide a menos de 60 px do aluno, ele fica onde estava. Na interrupção
  (S12), ele age junto com o IRQ.
- **correlação** (raspão). *Joga*: quatro raspões, e somem os tiros que andam no mesmo rumo do
  último que raspou o aluno, no campo todo: a correlação entre dois rumos é o cosseno do ângulo
  entre as velocidades, e saem os de 0,97 para cima (uns 14 graus), do maior ao menor, até dez.
  Rende mais contra a cortina que contra o leque: escolher qual tiro raspar por último é a
  jogada. *Se vê*: uma reta com seta em cada um que some, todas paralelas, e o carimbo `r = 0,98`.
- **histograma** (campo; o quinto), reativo desde a revisão do equilíbrio (7.8).
  *Joga*: o campo vira oito colunas, e a que tem mais tiros do professor (três ou
  mais; no empate, a mais perto do aluno) fica marcada. O aluno que fica 0,8 s
  dentro dela a corta: os tiros dela somem. É a coluna mais perigosa do campo, e
  entrar nela é a escolha. A marca fica pelo menos 1,2 s no lugar, e não sai
  dali com o aluno dentro; a primeira aparece aos 4 s, e outra 8 s depois de cada
  corte. Na interrupção (S12), a mais cheia é cortada com o IRQ, sem gastar a
  espera. *Se vê*: as barras no pé do campo, a mais alta acesa com o rótulo
  `max`, e os lados da coluna tracejados; com o aluno dentro, ela enche de baixo
  para cima; no corte, a coluna riscada e o carimbo `max`.
- ***bootstrap*** (Ponto Extra; passo 16). *Joga*: a amostragem é com reposição: o primeiro
  Ponto Extra gasto na prova volta para o bolso, e depois um a cada quatro. Cada gasto
  sorteia uma amostra: metade dos tiros em campo some. *Se vê*: a urna
  em cima do aluno, uma bolinha por gasto, e uma estrela no lugar da que vai voltar; quando
  volta, ela faz um arco até o bolso, com o carimbo `com reposição`.
- **amostragem** (Foco; 4.10). *Joga*: com o foco segurado, três vezes por segundo o tiro mais
  perto do aluno, a até 320 px, entra na amostra, até dez. Marcado, ele ainda acerta. Ao soltar, os
  da amostra viram Dúvidas no professor. *Se vê*: um círculo em volta de cada tiro da amostra, e
  `n = 7` em cima do aluno.

#### INF 221 · Maria Lúcia · Engenharia de Software (feito no passo 12)

- ***observer*** (tiro) — *do catálogo de antes*. *Joga*: a cada quinze Dúvidas
  que acertam, um olho se inscreve no professor e fica no campo, onde o aluno
  estava; até três. Toda vez que o professor muda de direção, ele notifica os
  inscritos, e cada olho atira nele. *Se vê*: o olho da fase dela, na cor do
  aluno, ligado ao professor por um fio pontilhado (a inscrição); no `notify()`,
  um pulso corre do professor até cada olho, que pisca e atira. Mudar de
  direção é virar mais de 60 graus, no máximo um `notify()` a cada 0,4 s. Na
  linkagem (S12), um olho se inscreve na hora.
- **testes** (defesa). *Joga*: a cada 8 s sem levar tiro, um teste passa, até
  três. O acerto que viria quebra um teste em vez de tirar nota. *Se vê*: os três
  testes em cima do aluno, `✓` quando passam e `✗` quando quebram; o carimbo
  `teste quebrou`. A redundância (S12) enche metade da espera do próximo.
- **Kanban** (campo). *Joga*: o professor tem limite de trabalho em andamento, e
  quem o cumpre é o aluno. A cada dez acertos no professor, ou um projétil
  derrubado, um cartão fica pronto; com mais de 40 tiros dele em campo, o cartão
  é usado e cancela até seis dos mais velhos. Sem passar de 40, os cartões
  esperam, até três. *Se vê*: o cartão `WIP 52/40` ao lado do professor, com a
  barra do próximo e um quadrado por cartão pronto; cada tiro cancelado é riscado
  e some. Na interrupção (S12), o IRQ dá um cartão a mais, com o limite em 30.
  Até a revisão do equilíbrio (7.8), o limite de 40 valia o tempo todo, de graça.
- **caso de borda** (raspão). *Joga*: raspar é testar a borda, e uma borda pede três testes — um a
  menos, ela, e um a mais. No terceiro raspão o teste falha: achado o defeito, as oito próximas
  Dúvidas do gatilho valem dois acertos cada uma na nota. *Se vê*: `n - 1`, `n` e `n + 1`, um por
  raspão; depois, um risco em cima do aluno por Dúvida que ainda sai carregada, e o anel branco
  nas que voam.
- **bala de prata** (tiro; o quinto) — *da reserva* —, carregada pelo aluno desde a
  revisão do equilíbrio (7.8). *Joga*: dezesseis acertos no professor a carregam, e
  ela sai, mirada nele: cinco Dúvidas juntas, uma em cima da outra, que voam como uma
  só e acertam como cinco. Levar um tiro tira metade da carga. Na linkagem (S12),
  ela sai na hora, sem gastar a carga. *Se vê*: a bala, maior, num anel prateado; o
  carimbo `no silver bullet?` quando ela sai.
- **entrega contínua** (Ponto Extra; passo 16). *Joga*: a cada 20 s sem levar tiro, uma
  estrela é entregue ao lado do aluno, a 90 px, do lado de dentro do campo. Levar um tiro
  quebra o *build*, e o *pipeline* recomeça. Gastar é um *hotfix*, uma onda de 240 px. *Se vê*: as três etapas em cima do aluno —
  `build`, `test`, `deploy` —, que acendem uma depois da outra; os carimbos `entregue!` e
  `build quebrou`.
- ***code freeze*** (Foco; 4.10). *Joga*: na véspera do prazo, nada mais muda. Com o foco
  segurado, os tiros a até 170 px do aluno param, e os que entram também. Depois de 1,5 s, ou na
  hora em que ele solta o foco, todos quebram. Parado, o tiro não acerta: o que o aluno encosta
  quebra antes. Volta em 10 s, e sem tiro nenhum por perto a vez espera. *Se vê*: um círculo com
  cristais de gelo na borda, e um cristal em cada tiro parado, que treme antes de quebrar; os
  carimbos `freeze` e `release`.

#### INF 451 · Goulart · Sistemas Operacionais (feito no passo 12)

- ***swap*** (tiro). *Joga*: o tiro do professor que raspa o aluno (o raspão,
  `Raspao.h`) e sai da faixa sem acertar vai para o *swap*: some, e 2 s depois
  volta do disco como Dúvida, do pé do campo, direto no professor. Enquanto está
  na faixa, ele ainda acerta: antes (7.8), sumia no instante do raspão, e o *swap*
  era um escudo em volta do aluno. Quanto mais cheia a tela, mais raspões e
  mais Dúvidas. *Se vê*: o tiro raspado encolhe num risco até o ícone do disco,
  no pé do campo, que acende com o contador; na volta, a Dúvida sai do disco.
  Cabem oito no *swap*. Na linkagem (S12), os que estão nele voltam na hora.
- ***snapshot*** (defesa) — *já em jogo* (passo 3). *Joga*: a VM do aluno tira
  um *snapshot* a cada 5 s em que ele não leva tiro. O acerto que viria é
  desfeito: a VM restaura, o aluno volta para onde estava no *snapshot*, pelo
  caminho que fez, com a nota de antes, e o *reboot* apaga os tiros em volta de
  lá. Depois, a VM leva 8 s para tirar outro. Sem os níveis, fica o que eram o 2
  e o 3; e "são" passa a ser só "sem levar tiro" — a regra do tiro a menos de
  60 px não deixava o *snapshot* sair no Difícil (seção 7.1).
- **Round Robin** (campo). *Joga*: a cada 15 s, por 4 s, os tiros do professor
  entram no rodízio: só um quarto anda de cada vez, por 0,35 s, e os outros
  esperam parados. *Se vê*: cada tiro parado leva o arco do grupo dele, um quarto de
  volta, e no grupo da vez o anel se fecha; um relógio de quatro fatias, perto do
  aluno, gira com o *quantum*, e o quarto aceso é o arco que anda. Na interrupção
  (S12), a vez dura 50% mais.
- **`chmod 777`** (raspão). *Joga*: quatro raspões, e os dez tiros mais perto do aluno, a até
  240 px, ganham permissão para todos: viram derrubáveis, com o contorno vermelho de sempre (V3).
  Quem os derruba é o tiro do aluno. *Se vê*: um clarão em cada um e, embaixo dele, os nove
  quadradinhos de `rwxrwxrwx`; o carimbo `chmod 777`.
- **`kill -9`** (defesa; o quinto) — *da reserva* —, reativo desde a revisão do
  equilíbrio (7.8). *Joga*: armado, ele espera o tiro que vai acertar o aluno, se o
  aluno seguir como vai: o que chegaria primeiro, a menos de 0,25 s dele, recebe
  `SIGKILL` e some. O próximo arma 8 s depois; sem nenhum vindo, ele segue armado. Era
  o mais perto, a cada 5 s, viesse ou não. A redundância (S12) enche metade da
  espera. *Se vê*: o sinal que sai do aluno, a mira que fecha no tiro, um `X` onde ele
  sumiu e o carimbo `kill -9`; armado, a barra dele fica acesa na grade.
- ***overcommit*** (Ponto Extra; passo 16). *Joga*: o sistema promete mais memória do que tem:
  com o bolso vazio, o aluno ainda gasta um, fiado, e a próxima estrela paga a dívida. E cada
  gasto chama o OOM *killer*, que mata os 16 tiros mais perto.
  *Se vê*: devendo, uma estrela vermelha no lugar do bolso, com `−1`; os carimbos
  `overcommit`, ao gastar fiado, e `pago`.
- **`sleep()`** (Foco; 4.10). *Joga*: com o foco segurado o processo dorme, e cada segundo fica
  guardado, até três. Ao soltar ele acorda: por esse mesmo tempo, o aluno corre a 1,6 vez a
  velocidade, e cada Dúvida do botão sai com outra. *Se vê*: um `z` por segundo guardado ao lado do
  aluno, e a barra do sono; acordado, o carimbo `wake()`, a barra gastando e os riscos de quem corre.

### 5.3 Na reserva

Para trocar um poder que não der certo na medição.

| Matéria | Outra ideia |
|---|---|
| INF 110 (André) | laço `for`: a cada oito Dúvidas, as três seguintes saem juntas, em fila (`i = 0, 1, 2`) |
| INF 213 (Salles) | fila: os tiros derrubados entram na fila e saem dela, na ordem, como Dúvidas |
| INF 250 (Ricardo) | interrupção: o tiro que chega perto gera um `IRQ`, e a rotina de tratamento o apaga |
| INF 220 (Thiago) | *trigger*: levar tiro dispara um leque |
| INF 340 (Luizinho) | JIT: atirando sem parar, o laço quente é compilado e as Dúvidas saem mais rápido |
| INF 331 (Vladimir) | compilador: três Dúvidas viram *tokens*, a árvore sintática as junta, e sai uma instrução maior |
| INF 420 (Júlio) | temperatura (do catálogo de antes, pelo foco); retropropagação: cada acerto sofrido ensina a rede, e o acerto dado vale mais |
| INF 321 (Lucas) | *cookies*: cada acerto deixa um *cookie* no professor, e o próximo acerto vale mais; `Promise.all()`: várias promessas resolvem juntas |
| INF 332 (Arroyo) | programação dinâmica: o padrão de tiro que já acertou o aluno fica na tabela, e da próxima vez se apaga |
| INF 425 (Daniel) | classificador (do catálogo de antes, pelo foco) |
| INF 429 (Michel) | detector: o tiro que vai acertar ganha uma caixa (`bala 0.97`) e para por um instante; *data augmentation* |
| INF 491 (Sabrina) | PCR: acertos seguidos amplificam a Dúvida; CRISPR |
| do campus | plantão de dúvidas (o raspão vira Dúvida), xerox (o Ponto Extra com cópia), biblioteca (o foco desacelera os tiros) — não são de matéria, e as cartas agora são só da matéria aprovada |

Os treze de movimento saíram com a classe (4.9), e as regras deles estão no histórico do Git: o
índice, a fila circular, a análise amortizada, a `transition`, o despacho dinâmico, o `goto`, o
balanceamento de carga, o gradiente descendente, a PCA, a *sprint* e a troca de contexto, além
do *overclock* e do fecho de Kleene de antes.

### 5.4 Agravantes

Para as matérias que caem da terceira prova em diante (seção 6): as quatro
últimas das fáceis e as dos grupos de cima. Cada um tem três níveis: mais coisa,
mais rápido, mais tempo. Parte dos tiros lentos de cada agravante é
derrubável (contorno vermelho): é nela que os aprendizados de tiro (a divisão e
conquista, o `SELECT`, o CSS) mostram o que valem.

| Matéria | Agravante | O que faz |
|---|---|---|
| INF 332 (Arroyo) | recursão | a chamada se divide em duas menores, até o caso base. *Feito*: a cada 7, 6 ou 5 s (nível 1, 2 ou 3), uma chamada cai do alto, a 70, 80 ou 90 px/s; a cada 1,5 s ela vira duas menores, abertas para os lados, e cada uma de novo, 2, 2 ou 3 vezes, até 4, 4 ou 8 casos base em leque. A árvore fica desenhada enquanto cresce, e quem derruba uma chamada antes da divisão corta o galho dali para baixo. O lugar da próxima acende 0,8 s antes |
| INF 331 (Vladimir) | fita | a cabeça lê uma fita no alto do campo, e cada 1 lido cai. *Feito*: a cada 8, 7 ou 6 s, uma fita de 10 casas atravessa o campo, logo abaixo do quadro e da grade, com 4, 5 ou 6 delas em 1; 1 s depois, a cabeça a lê, uma casa a cada 0,25 s, numa vez da esquerda para a direita e na outra de volta, e cada 1 lido solta um tiro, a 70, 85 ou 100 px/s |
| INF 321 (Lucas) | *pop-up* | janelas se abrem em cima do aluno e descem. *Feito*: a cada 8, 7,5 ou 6,5 s, 1, 2 ou 2 janelas se abrem no alto, a primeira na coluna do aluno, e descem a 65, 75 ou 90 px/s. Cada uma é uma moldura de 3 por 3 tiros, com o meio vazio; o do canto de cima, à direita, é o "x": só ele é derrubável, e derrubá-lo fecha a janela inteira |
| INF 250 (Ricardo) | barramento | os bits descem as linhas de dados no ritmo do *clock*. *Feito*: o campo tem 8 linhas; a cada 6,5, 5,5 ou 4,5 s, um byte entra pelo alto, com um tiro em cada linha em 1 (3, 4 ou 5 delas). Os bits só andam na subida do *clock*: a cada 0,9, 0,8 ou 0,7 s, descem 56 px em 0,25 s e esperam a próxima. As linhas com bit acendem na subida |
| INF 340 (Luizinho) | vazamento de memória | os tiros não somem: ficam boiando devagar, e a tela enche se ninguém os desfizer. *Feito*: dos tiros do chefe que saem do campo, um em cada 3, 2 ou 2 (nível 1, 2 ou 3) volta para dentro da borda e boia de volta por onde veio, a 20, 25 ou 30 px/s, derrubável e marcado por um anel, até ser derrubado ou recolhido depois de 12 s; no máximo 6, 9 ou 12 ao mesmo tempo. *Com zonas* (S7): o campo é o *heap*, em 8 blocos (4 colunas por 2 andares); a cada 7,5 s, o coletor avisa por 1,7 s e libera (`free()`) 2, 3 ou 4 deles, nunca dois lado a lado, por 1,0, 1,2 ou 1,4 s. Das cinco coletas que ele sabe fazer, escolhe a que leva mais vazados, e os que estão nela somem: quem os junta num canto limpa o campo |
| INF 110 (André) | laço infinito | os tiros dão a volta nas bordas, em vez de sair. *Feito*: dos tiros do chefe que saem do campo, um em cada 3, 2 ou 1 (nível 1, 2 ou 3) reaparece pela borda oposta, com a mesma velocidade, e fica marcado por um anel por 0,6 s; cada tiro volta uma vez só. Nenhum tiro novo: só os do próprio chefe. *Com zonas* (S7): o campo é uma matriz de 4 por 5; a cada 7 s, a linha `i` e a coluna `j` inteiras do elemento da vez (`m[i][j]`) avisam por 1,9 s e fecham juntas por 0,8, 1,0 ou 1,2 s. Em vinte vezes, os dois laços passam pela matriz toda |
| INF 310 (Vitor) | *deadlock* | duas cortinas lentas fecham pelos lados e deixam corredores que abrem e fecham. *Feito*: cada cortina é uma coluna de 12 vagas, de ponta a ponta, com corredores de duas vagas (3, 3 ou 2, no nível 1, 2 ou 3) que não batem com os da outra e mudam a cada vez; a cada 9, 8 ou 7 s, uma sai de cada parede para o meio, a 45, 55 ou 65 px/s. As paredes acendem 0,8 s antes. *Com zonas* (S7): a exclusão mútua (`mutex`). O campo são 4 regiões críticas lado a lado, duas de cada *thread*; a cada 9 s, uma entra (avisa por 1,6 s e fecha as duas dela por 1,0, 1,1 ou 1,3 s) e, 0,8 s depois de ela sair, entra a outra. Quem espera na divisa troca de lado a tempo. No nível 1, entra uma só |
| INF 420 (Júlio) | mapa de calor | o professor aprende onde o aluno fica e enche esses lugares de tiros lentos: é preciso usar a tela inteira. *Feito*: o campo vira uma grade de 8 por 6, e o calor de cada célula é o tempo que o aluno passou nela, esquecido pela metade a cada 8 s. *Com zonas* (S7): a cada 7 s, as 4, 5 ou 6 células mais quentes (nível 1, 2 ou 3; com meio segundo de calor ou mais) avisam por 1,6 s e fecham por 1,0, 1,2 ou 1,4 s; quando fecham, 3, 4 ou 5 tiros caem do alto da coluna da mais quente, a 70, 85 ou 100 px/s. As que fechariam agora ficam pintadas de leve: dá para ver o que ele já aprendeu |
| INF 221 (Maria Lúcia) | *scope creep* | cada fase traz os ataques das anteriores junto. *Feito*: o agravante guarda as rajadas que o chefe solta em cada fase (até 8 por fase, de até 12 tiros; a rajada fecha no primeiro quadro sem tiro novo) e, da segunda fase em diante, a cada 6, 5 ou 4 s (nível 1, 2 ou 3), repete uma das fases anteriores, em rodízio, de onde o chefe estiver, a 0,7 da velocidade; um anel em volta do chefe marca a repetição. *Com zonas* (S7): a cada 10 s, o escopo cresce pelas bordas em 2, 3 ou 3 passos, cada um com 1,7 s de aviso, e o que fechou continua fechado até o prazo, 1,0, 1,2 ou 1,5 s depois do último; aí, volta tudo. Numa vez em três ele cresce dos dois lados, um décimo da largura de cada por passo; nas outras, de um lado só, um quinto |
| INF 451 (Goulart) | paginação | a página que saiu da memória não pode ser acessada. *Feito*, com zonas (S7): o campo vira 4 páginas (colunas); a cada 7 s, a próxima, da esquerda para a direita, avisa por 1,6 s e fecha (`page fault`). Do nível 2 em diante são duas: enquanto a primeira está fora, a que está duas adiante avisa e fecha também, e as duas voltam juntas, 1,2 s (nível 2) ou 1,8 s (nível 3) depois. Entre elas sobra sempre uma página inteira. Quando a página fecha, 3, 3 ou 4 tiros começam a cair do alto dela, a 60, 75 ou 90 px/s: ela volta do disco devagar |
| INF 425 (Daniel) | *overfitting* | os tiros se juntam em cima do caminho que o aluno acabou de fazer. *Feito*: o caminho é o dos últimos 3 s, um ponto a cada 0,25 s, sem o último segundo; a cada 6, 5 ou 4 s (nível 1, 2 ou 3), 3, 4 ou 5 pontos espalhados dele recebem um tiro cada, da parede mais perto, a 80, 95 ou 110 px/s; os pontos aparecem ligados por um instante. *Com zonas* (S7): a validação cruzada. O campo vira 5 dobras (colunas); a cada 11 s, 3, 4 ou 5 delas são o teste, uma depois da outra (1,4 s de aviso, que começa quando a anterior fecha, e 0,8, 0,9 ou 1,0 s fechada), nunca a vizinha da anterior: decorar um lugar não generaliza |
| INF 429 (Michel) | convolução | uma grade de tiros lentos varre o campo como um *kernel*. *Feito*: o *kernel* é uma grade de 3 por 3 tiros, a 30 px um do outro, com dois furos (nível 1 e 2) ou um (nível 3) que mudam de lugar a cada vez; a cada 8, 7 ou 6 s, ele varre uma das 4 faixas do campo, de cima para baixo, alternando o lado de onde vem, a 55, 65 ou 75 px/s, com a grade desenhada em volta. *Com zonas* (S7): a cada 11 s, a janela varre uma imagem de 2 linhas por 4 colunas, uma posição a cada 1,0, 0,9 ou 0,8 s, cada uma com 2 s de aviso; quem está na linha dela muda de linha, ou passa por trás. No nível 1, uma linha só; o lado e a linha por onde ela começa mudam a cada vez |
| INF 491 (Sabrina) | mutação | os tiros mudam de tipo enquanto voam: maiores, mais rápidos, divididos. *Feito*: a cada 6, 5 ou 4 s (nível 1, 2 ou 3), 2, 3 ou 4 tiros soltos do chefe, espalhados entre os que estão no campo, andando e a mais de 150 px do aluno, mudam no ar, em rodízio: ficam 1,6 vez maiores, 1,5 vez mais rápidos, ou se dividem em dois, abertos 25° para cada lado. Cada tiro muda uma vez só, e um anel marca o lugar. *Com zonas* (S7): a seleção. A cada 10 s, três gerações, em pulsos de 0,5, 0,6 ou 0,7 s com 1,4 s de aviso, fecham o campo todo, menos três nichos; de uma para a outra os nichos andam 6% da largura e estreitam, de 24% a 16%: sobrevive quem acompanha o seu |
| INF 281 (Mauro) | plano de corte | uma restrição a mais corta um canto do campo (o corte de Gomory). *Feito*: a cada 8, 7 ou 6 s (nível 1, 2 ou 3), uma reta inclinada de 8, 9 ou 10 ladrilhos, a 58 px um do outro, desce de um canto do alto, alternando o lado, a 70, 80 ou 90 px/s; faltam nela dois ladrilhos seguidos, num lugar que muda a cada vez, e é por ali que se passa. Sem zonas: nas fases dele o lugar onde se fica já é a pergunta |

### 5.5 As fases extras

As fases que o professor ganha da terceira prova em diante (D4), uma para cada
matéria das provas 3 a 5 e duas para as das provas 6 a 8. Cada uma é um conceito
da matéria que as fases de sempre não têm, dura os 20 s de toda fase e é mais
difícil que a terceira; a segunda, mais que a primeira. Estão escritas em
`fases-semestre.json`, quase todas só com os ataques, as regras e os projéteis que
o jogo já tinha. As do Daniel pediram a regra `classe`, para o tiro ter tipo, e a
difusão do Michel, a família `desenho` do `formas.json`, para uma imagem sair do
ruído: as duas são gerais, e servem a qualquer fase. O sorteio do que varia de um
disparo para o outro sai da semente, como em toda fase.

| Matéria | Fase | O que faz |
|---|---|---|
| INF 310 (Vitor) | *Monitores: `wait()` e `notify()`* | as threads saem em anel e dormem no meio do campo; quem as acorda é o professor, e cada uma acorda mirada no aluno. Nos primeiros 10 s ele acorda duas de cada vez, uma de cada lado do anel (`notify`); nos outros 10, o anel inteiro de uma vez (`notifyAll`), com o seguinte já indo dormir. Um leque de dados cai por cima, para não bastar andar para o lado |
| INF 420 (Júlio) | *Beam search: a árvore de tokens* | a frase "o mo de lo" desce por um tronco que se abre em dois, quatro, oito e dezesseis galhos (a família `ArvoreDeBusca`, que estava sem uso em `formas.json`), e o aluno escolhe a fresta entre duas folhas. Na segunda metade, a poda: em cada árvore dois galhos inteiros somem no meio da descida, e a seguinte já espera na raiz |
| INF 340 (Luizinho) | *Coleta de lixo* | a cada 2 s o coletor varre o campo de um lado ao outro, com os zeros esperando na borda antes. Só uma das três faixas de baixo fica livre, e ela muda a cada volta; os ponteiros nulos caem mirados. Na segunda metade a coleta é a da geração jovem, mais rápida: uma volta a cada 1,66 s |
| INF 110 (André) | *Matrizes: `m[i][j]`* | o campo é uma matriz, e dois laços a percorrem: nos primeiros 10 s linha por linha, de cima para baixo; nos outros 10, coluna por coluna. O número da linha ou da coluna espera na borda, e o aluno passa para trás do índice que acabou de correr |
| INF 332 (Arroyo) | *Grafos: largura e profundidade* | oito vértices param no alto do campo, e na busca em largura ele os visita camada por camada: cada visitado atira no aluno. Na busca em profundidade ele desce por um caminho só até o fundo, com a profundidade escrita em cada tiro, e do fundo o caminho todo volta para cima |
| INF 331 (Vladimir) | *A hierarquia de Chomsky* | cada etapa atira uma cadeia da sua classe de linguagem: a regular alterna "a" e "b"; a livre de contexto solta tantos "a" quantos "b" numa varredura só; a irrestrita junta anéis e varreduras. O "a" segue reto, o "b" persegue, e o intercâmbio os troca, como nas outras fases dele |
| INF 321 (Lucas) | *@media: a tela encolhe* | as media queries fecham o campo: no desktop caem regras de CSS só nas beiradas, no tablet sobra a metade do meio, e no celular uma faixa de 300 px. Dentro dela vêm os leques de tags e as promessas miradas |
| INF 250 (Ricardo) | *Deslocamento: x << 2, x >> 2* | a cada pulso do clock cai uma palavra de 16 bits com duas brechas de dois zeros. Na seguinte, uma andou duas casas para a direita e a outra, duas para a esquerda: elas saem das bordas, viram uma só no meio e voltam. O aluno escolhe uma e anda com ela, e os LEDs mirados o tiram do lugar |
| INF 425 (Daniel) | *Validação cruzada: k = 5* | o campo são cinco dobras. Em quatro chovem dados dos três tipos: o aluno passa pelos do seu e absorve os do que ele vence. Na quinta o professor aplica a prova, uma parede que vale contra todos. São cinco rodadas, e cada dobra é a prova uma vez só |
| INF 425 (Daniel) | *Floresta aleatória: as árvores votam* | cinco árvores em volta do professor votam cada uma num tipo, e atiram o tipo do voto no aluno. Fechada a urna, elas caem, e vêm os anéis do tipo da maioria. São três votações, e cada tipo ganha uma |
| INF 221 (Maria Lúcia) | *Dívida técnica: os juros* | junto com os requisitos novos, ela deixa blocos de dívida parados no campo, que dois tiros derrubam; o que ninguém paga vira bug e vem no aluno. A cada etapa a dívida é maior, e os juros chegam antes |
| INF 221 (Maria Lúcia) | *Código espaguete* | as setas são o fluxo do programa. No primeiro commit elas descem em linhas retas; três anos depois os caminhos ondulam e se cruzam, e o aluno vive nas bolhas entre um nó e o seguinte, que andam com a professora |
| INF 451 (Goulart) | *Interrupções: o programa para e volta* | o programa sai em duas varreduras de instruções e congela no ar quando a interrupção que esperava na borda é atendida: os traps cruzam o campo de lado a lado, e ele volta de onde parou. O relógio, o teclado e o disco pedem cada vez mais faixas |
| INF 451 (Goulart) | *Kernel panic: o dump da memória* | o oops, com os traps mirados; depois a memória inteira cai em fileiras de molduras, e só se passa pelas livres; no fim, a contagem para reiniciar, com os nove processos, os anéis e os traps juntos |
| INF 429 (Michel) | *GAN: o gerador contra o discriminador* | o gerador é ele: primeiro só ruído, depois borrões, e no fim imagens quase reais, a cada época mais certeiras. As duas câmeras ao lado dele são o discriminador, e atiram no aluno |
| INF 429 (Michel) | *Modelo de difusão: do ruído à imagem* | uma nuvem de ruído vira, passo a passo, a imagem do prompt (uma vila, uma floresta, uma cidade à noite), que para um instante e cai inteira. O aluno passa pelas ruas, pelos vãos e pelas vielas |
| INF 491 (Sabrina) | *BLAST: a semente e a extensão* | as sementes param em alturas diferentes do campo, e dali o alinhamento se estende para os dois lados, letra por letra. Cada linha fecha uma altura, e o aluno fica no vão entre duas, com as bases caindo em cima |
| INF 491 (Sabrina) | *Evolução: mutação e seleção* | cada anel é uma geração, e cada letra, um jeito de voar: reto, ondulado, disparado ou perseguindo. A seleção deixa os que mais acertam, e a espécie que sobra persegue e dispara. É a última fase do semestre |
| INF 281 (Mauro) | *Problema do transporte: origens e destinos* | três origens despacham carga para quatro destinos, as colunas do campo. Em cada uma das cinco rotas, um destino já foi atendido, e nele não cai nada; o seguinte é sempre vizinho do de agora |
| INF 281 (Mauro) | *Dualidade: o primal e o dual* | o que no primal vem deitado, em linhas, no dual vem em pé, em colunas, e no lugar trocado. No fim, a dualidade forte: os dois juntos, com um anel |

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
| INF 425 (Daniel) | 73,1 (75,5 até 25/12/2026) | 0,0 (30,9) | difíceis |
| INF 221 (Maria Lúcia) | 63,3 | 67,0 | difíceis |
| INF 451 (Goulart) | 63,2 | 36,0 | difíceis |
| INF 281 (Mauro) | 70,2 | 60,1 | optativas |
| INF 429 (Michel) | 35,0 | 0,0 | optativas |
| INF 491 (Sabrina) | 4,0 | 0,0 | optativas |

Ficam de fora o TCC (pede orientador), a INF 216 (a secreta, que mexe nos
sistemas do jogo e tem os poderes dela) e a INF 191 (o tutorial). A INF 425 vai
com as difíceis apesar do Normal alto: é optativa, e o Difícil dela é dos mais
baixos. A INF 281 entrou em 25/12/2026, medida do mesmo jeito (a semente é 129), e
fica entre as optativas mesmo sendo mais fácil que as médias: o grupo só cai na oitava
prova, a que não dá escolha, e ela ainda não tem poderes. Com ela, a sequência passou a
ser a 5, e a da dupla, a 6.

## 7. Como medir

Cada passo roda a suíte, a linha de base de sempre — que não pode mudar com nada
do semestre (P1) — e a do semestre (`bash Ferramentas/linha-de-base-semestre.sh`,
S10). Cada aprendizado e cada agravante novo entra com a conta de P4 de antes e
de depois, como as mudanças de balanceamento do resto do jogo, e a linha de base
do semestre nova vai no mesmo commit.

### 7.1 A primeira conta de P4 (passo 4)

De antes da revisão: o caderno ainda tinha níveis (`árvore 2`), e as cartas
vinham do catálogo inteiro.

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

### 7.2 A conta de P4 no passo 6

Gravada em 13/12/2026, com o motor dos passivos: as cartas são as da matéria
aprovada, e por enquanto só quatro matérias têm poderes — a INF 213 (a árvore),
a INF 250 (o *overclock*), a INF 420 (agentes, *guardrails* e alucinação) e a
INF 451 (o *snapshot*). O piloto escolhe pelo rodízio (S10). Ainda sem agravante
nenhum (S7).

| Semente | Etapa | Matéria | Nível | Sem | Com | Diferença | Acertos sofridos (sem/com) | O caderno |
|---|---|---|---|---|---|---|---|---|
| 1 | 1 | INF 213 | Normal | 74,3 | 74,3 | 0 | 12/12 | — |
| 1 | 2 | INF 332 | Normal | 74,8 | 76,4 | +1,7 | 15/15 | árvore |
| 1 | 3 | INF 321 | Normal | 82,0 | 80,7 | −1,3 | 10/14 | árvore |
| 1 | 4 | INF 110 | Difícil +1 | 29,0! | 69,5 | +40,5 | 33/38 | árvore |
| 1 | 5 | INF 425 | Difícil +2 | 70,1 | 0,0! | −70,1 | 26/25 | árvore |
| 1 | 6 | INF 491 | Difícil +3 | 0,0! | 0,0! | 0 | 11/22 | árvore |
| 7 | 1 | INF 220 | Normal | 87,0 | 87,0 | 0 | 9/9 | — |
| 7 | 2 | INF 332 | Normal | 83,0 | 83,0 | 0 | 15/15 | — |
| 7 | 3 | INF 250 | Normal | 78,2 | 78,2 | 0 | 16/16 | — |
| 7 | 4 | INF 420 | Difícil +1 | 37,3! | 78,9 | +41,5 | 31/38 | overclock |
| 7 | 5 | INF 425 | Difícil +2 | 0,0! | 60,9 | +60,9 | 19/32 | overclock, agentes |
| 7 | 6 | INF 429 | Difícil +3 | 0,0! | 0,0! | 0 | 14/18 | overclock, agentes |

O que ela diz:

- **As lutas sem aprendizado não mudaram**: as doze são as do passo 4, quadro a
  quadro. O motor novo não mexe na luta de quem não aprendeu nada.
- **O caderno ficou menor**: com as cartas da própria matéria, só passar numa
  das quatro que têm poderes dá aprendizado. Na semente 1, só a INF 213 dá (a
  árvore); na 7, só a INF 250 (o *overclock*) e a INF 420 (os agentes). O resto
  vem com o catálogo (passos 7 a 9).
- **Um aprendizado só já pesa onde a prova aperta**: a árvore leva a INF 110 de
  29,0 a 69,5; o *overclock*, a INF 420 de 37,3 a 78,9; e o *overclock* com os
  agentes, a INF 425 da semente 7 de 0 a 60,9.
- **A árvore sozinha zera a INF 425 da semente 1** (de 70,1 a 0). Ela está na
  frente até o quadro 1440 de luta (56,9 contra 48,5) — a busca acerta mais —, e
  por isso o professor chega antes às fases do fim, em que o piloto que segue
  apanha mais. A luta sem nada também quase zerou ali (13,2 no quadro 2640) e se
  recuperou. É a fragilidade de medir com uma luta só, e não um defeito da
  árvore; fica para conferir quando a medida tiver mais sementes.
- **A sexta etapa segue zerando**, com ou sem: as optativas (INF 491 e INF 429)
  pedem o piloto `esquiva` (`build-e-testes.md`, o perfil das optativas).
- **Os *guardrails* e a alucinação não entram na tabela**: a INF 420 cai sempre
  na quarta etapa, e ali o rodízio pega a primeira carta, os agentes. Medidos à
  parte, na mesma prova (semente 7, etapa 4; sem nada, 37,3!), cada um sozinho:
  alucinação 72,3, agentes 62,5 e *guardrails* 56,5! — o único que ainda
  reprova —; os três juntos, 66,8. Com qualquer um, o aluno acerta mais (492 a
  498 acertos dados, contra 356 sem nada) e a luta chega às fases mais duras,
  em que ele apanha mais (de 32 a 40 acertos sofridos, contra 31).

### 7.3 A conta de P4 no passo 7

Gravada em 13/12/2026, com o sorteio (D14): as cartas de cada escolha são três
sorteadas entre os poderes da matéria que o aluno ainda não tem, presas na
semente do semestre, e a INF 420 tem os cinco. O piloto escolhe pelo rodízio
entre as sorteadas (S10). A INF 213, a INF 250 e a INF 451 ainda têm um poder
cada, e ele sai sempre. Ainda sem agravante nenhum (S7).

| Semente | Etapa | Matéria | Nível | Sem | Com | Diferença | Acertos sofridos (sem/com) | O caderno |
|---|---|---|---|---|---|---|---|---|
| 1 | 1 | INF 213 | Normal | 74,3 | 74,3 | 0 | 12/12 | — |
| 1 | 2 | INF 332 | Normal | 74,8 | 76,4 | +1,7 | 15/15 | árvore |
| 1 | 3 | INF 321 | Normal | 82,0 | 80,7 | −1,3 | 10/14 | árvore |
| 1 | 4 | INF 110 | Difícil +1 | 29,0! | 69,5 | +40,5 | 33/38 | árvore |
| 1 | 5 | INF 425 | Difícil +2 | 70,1 | 0,0! | −70,1 | 26/25 | árvore |
| 1 | 6 | INF 491 | Difícil +3 | 0,0! | 0,0! | 0 | 11/22 | árvore |
| 7 | 1 | INF 220 | Normal | 87,0 | 87,0 | 0 | 9/9 | — |
| 7 | 2 | INF 332 | Normal | 83,0 | 83,0 | 0 | 15/15 | — |
| 7 | 3 | INF 250 | Normal | 78,2 | 78,2 | 0 | 16/16 | — |
| 7 | 4 | INF 420 | Difícil +1 | 37,3! | 78,9 | +41,5 | 31/38 | overclock |
| 7 | 5 | INF 425 | Difícil +2 | 0,0! | 64,7 | +64,7 | 19/30 | overclock, gradiente |
| 7 | 6 | INF 429 | Difícil +3 | 0,0! | 0,0! | 0 | 14/15 | overclock, gradiente |

O que ela diz:

- **Só mudou o que o sorteio mudou**: as vinte outras lutas são as do passo 6,
  quadro a quadro — as doze sem aprendizado, as da semente 1 (lá só a INF 213
  dá aprendizado, e com um poder só na matéria a carta é sempre a árvore) e as
  da semente 7 até a quarta etapa (o caderno vazio, ou só o *overclock*).
- **Na semente 7, o gradiente entrou no lugar dos agentes**: as cartas da
  INF 420 foram o gradiente, os *guardrails* e a alucinação, e o rodízio da
  quarta escolha pega a primeira. Com o *overclock* e o gradiente, a INF 425
  fica com 64,7 (com os agentes, no passo 6, 60,9), e o aluno sofre menos (30
  acertos, contra 32). A INF 429 segue zerando (15 acertos sofridos, contra
  18), como no passo 6: as optativas pedem o piloto `esquiva`.
- **A retropropagação, medida à parte** na mesma prova da seção 7.2 (semente
  7, etapa 4; sem nada, 37,3!), sozinha: 82,6, acima das três de lá
  (alucinação 72,3, agentes 62,5, *guardrails* 56,5!). O aluno sofre um pouco
  mais (36 acertos, contra 31), porque a luta vai mais longe, e cada acerto
  volta: 579 acertos dados, contra 356 sem nada.
- **O gradiente sozinho não ajuda o piloto**. Nas provas do Normal da semente
  7, ele mal mexe (etapa 1, de 87,0 a 86,9; etapa 2, de 83,0 a 83,1, com os
  mesmos acertos sofridos). No Difícil, piora: na etapa 4 da semente 7, de
  37,3! a 0,0! (34 acertos sofridos, contra 31), e na da semente 20, de 0,0! a
  5,3! (38, contra 34). O bônus do plano (andar 1,5 vez mais rápido na
  descida) foi medido antes e saiu quase igual ou pior: semente 1, etapa 1, de
  74,3 a 74,5; etapa 2, igual; etapa 3, de 82,0 a 81,7; semente 7, etapa 1, de
  87,0 a 85,0; etapa 2, de 83,0 a 78,4; etapa 3, igual; etapa 4, de 37,3! a
  0,0!.
- **Por quê**: é o primeiro poder que mexe no aluno sem ele pedir, e o piloto
  não sabe disso. Ele escolhe o desvio olhando até 0,5 s à frente, com a
  rapidez dele, e o escorregão soma outro movimento por cima do plano. Um
  jogador sente o empurrão e anda com ele; o piloto, não. Com o *overclock*, na
  INF 425, o par foi melhor que o dos agentes — uma luta só, como na seção 7.2.
  A conta do gradiente fica em aberto: a medida não diz se ele ajuda quem joga.
  **Proposta**: no passo 9, com o segundo piloto, o desvio passa a contar com
  o escorregão (o `Simulacao::Desviar` somando a descida ao passo de cada
  direção); se o gradiente ainda piorar a luta, ele perde força
  (`kEscorregao`) ou muda de forma.

### 7.4 A conta de P4 no passo 8

Medida em 13/12/2026, com a primeira leva das fáceis: a INF 220, a INF 213 e a
INF 250 com os cinco poderes cada, e o sorteio valendo para as três. Ainda sem
agravante nenhum (S7) e sem combo (S12). A tabela é a da rodada de comparação
com o passo 7; a gravada em `Ferramentas/linha-de-base-semestre/` só muda com
`--atualizar`.

| Semente | Etapa | Matéria | Nível | Sem | Com | Diferença | Acertos sofridos (sem/com) | O caderno |
|---|---|---|---|---|---|---|---|---|
| 1 | 1 | INF 213 | Normal | 74,3 | 74,3 | 0 | 12/12 | — |
| 1 | 2 | INF 332 | Normal | 74,8 | 76,4 | +1,7 | 15/15 | árvore |
| 1 | 3 | INF 321 | Normal | 82,0 | 80,7 | −1,3 | 10/14 | árvore |
| 1 | 4 | INF 110 | Difícil +1 | 29,0! | 69,5 | +40,5 | 33/38 | árvore |
| 1 | 5 | INF 425 | Difícil +2 | 70,1 | 0,0! | −70,1 | 26/25 | árvore |
| 1 | 6 | INF 491 | Difícil +3 | 0,0! | 0,0! | 0 | 11/22 | árvore |
| 7 | 1 | INF 220 | Normal | 87,0 | 87,0 | 0 | 9/9 | — |
| 7 | 2 | INF 332 | Normal | 83,0 | 83,5 | +0,5 | 15/15 | `SELECT` |
| 7 | 3 | INF 250 | Normal | 78,2 | 76,0 | −2,2 | 16/17 | `SELECT` |
| 7 | 4 | INF 420 | Difícil +1 | 37,3! | 74,7 | +37,3 | 31/26 | `SELECT`, ECC |
| 7 | 5 | INF 425 | Difícil +2 | 0,0! | 74,7 | +74,7 | 19/18 | `SELECT`, ECC, gradiente |
| 7 | 6 | INF 429 | Difícil +3 | 0,0! | 0,0! | 0 | 14/19 | `SELECT`, ECC, gradiente |

O que ela diz:

- **Só mudou a semente 7 com o caderno**: as dezessete outras lutas são as do
  passo 7, quadro a quadro. Na semente 1, a INF 213 agora sorteia três dos
  cinco, e o rodízio da primeira escolha pegou a árvore de novo (ela é a
  primeira da matéria no catálogo). Na semente 7, a INF 220, a primeira prova,
  passou a dar carta — o `SELECT` —, e a INF 250 dá o ECC no lugar do
  *overclock*, que era o único dela.
- **O `SELECT` sozinho mal mexe no Normal**: +0,5 na INF 332 (os mesmos 15
  acertos sofridos) e −2,2 na INF 250 (um a mais).
- **Com o `SELECT` e o ECC, o Difícil passa com folga**: na quarta prova, 74,7 com 26
  acertos sofridos (sem nada, 37,3! e 31; no passo 7, com o *overclock*, 78,9 e
  38); na quinta, 74,7 com 18 (no passo 7, com o *overclock* e o gradiente,
  64,7 e 30). O ECC desfaz um acerto a cada 15 s, e nas duas o piloto sofre
  menos acertos do que sem nada (26 contra 31; 18 contra 19).
- **A INF 429 segue zerando** (19 acertos sofridos), como nos passos 6 e 7: as
  optativas pedem o piloto `esquiva`.
- **Cada um sozinho**, na prova de referência das seções 7.2 e 7.3 (semente 7,
  etapa 4: INF 420, Difícil +1), com o piloto `segue`:

| Poder | Matéria | Classe | Nota | Acertos sofridos | Acertos dados |
|---|---|---|---|---|---|
| — (sem nada) | — | — | 37,3! | 31 | 356 |
| `SELECT` | INF 220 | tiro | 65,2 | 41 | 546 |
| índice | INF 220 | movimento | 0,0! | 36 | 342 |
| `ROLLBACK` | INF 220 | defesa | 38,6! | 29 | 356 |
| `DISTINCT` | INF 220 | campo | 63,1 | 38 | 492 |
| `LIMIT` | INF 220 | campo | 65,3 | 40 | 534 |
| fila circular | INF 213 | movimento | 37,3! | 31 | 356 |
| lista encadeada | INF 213 | defesa | 72,9 | 31 | 492 |
| *heap* | INF 213 | defesa | 61,9 | 38 | 492 |
| pilha | INF 213 | campo | 86,1 | 38 | 578 |
| *pipeline* | INF 250 | tiro | 73,4 | 30 | 526 |
| predição de desvio | INF 250 | tiro | 30,7! | 32 | 355 |
| ECC | INF 250 | defesa | 64,5 | 25 | 356 |
| `HLT` | INF 250 | campo | 12,9! | 40 | 410 |
| os quinze das três matérias juntos | — | — | 99,99 | 10 | 887 |

- **Oito dos treze passam a prova sozinhos**, de 61,9 (a *heap*) a 86,1 (a
  pilha, que barra e devolve: 578 acertos dados). O ECC é o que mais baixa os
  acertos sofridos (25, contra 31), e a lista os mantém (31) com mais acertos
  dados. O `ROLLBACK` mal mexe (38,6!, com 29 sofridos).
- **A fila circular não mexe nada com o piloto**: a luta é a sem nada, quadro a
  quadro. Nenhum piloto encosta na borda andando para fora — o `segue` fica
  embaixo do professor, e o `vaivem` vira antes da borda
  (`Simulacao::SentidoDoVaiVem`). Num teste à parte, com o `vaivem` sem virar (a
  mudança não ficou no código), a fila deu 27,7 contra 9,4 sem ela, na primeira
  prova da semente 7: ela funciona para quem empurra a borda, como o jogador
  faz.
- **O índice, a predição e o `HLT` pioram esta luta, mas não a outra**. Na
  segunda amostra, a prova de Difícil da semente 1 (etapa 4: INF 110, Difícil
  +1; sem nada, 29,0!, com 33 acertos sofridos e 380 dados), os três ajudam: o
  índice dá 39,3! (33 e 397), a predição 61,1 (40 e 537) e o `HLT` 72,9 (38 e
  576). Uma luta só é uma amostra só, como as seções 7.2 e 7.3 já diziam. O que
  se vê nas duas: o desvio do piloto já conta com a rapidez do índice
  (`Player::VelocidadeDeAndar`), e não é o caso do gradiente; e o `HLT` alonga a
  luta, porque a fase do professor para com ele — na semente 7, 4080 quadros
  contra 3720, os 6 s das quatro vezes —, com mais tempo para acertar e para ser
  acertado.
- **Os quinze juntos** (as três matérias inteiras, só para ver se convivem: um
  semestre de verdade dá um por matéria) passam com 99,99 e 10 acertos
  sofridos, sem erro.
- **Proposta** para o passo 9, junto com o piloto que monta *build*: medir cada
  poder novo em mais provas (as quatro de Difícil das duas sementes, e não uma
  só), antes de mexer nos números de algum.

### 7.5 A conta de P4 no passo 9

Medida em 13/12/2026, com os quatro combos (S12) e o piloto que monta *build*.
Ainda sem agravante nenhum (S7).

- **As 22 lutas de antes não mudaram**: com o relógio de cada poder (S12) e sem
  combo, saíram as do passo 8, quadro a quadro. Contra a gravada, seguem
  diferentes as cinco da semente 7 com o caderno (`s7_e2_com` a `s7_e6_com`),
  como na seção 7.4: a gravada é a do passo 7, e só muda com `--atualizar`. As
  quatro dos combos ainda não têm gravada (o script as mostra como
  `--- sem gravada`). A rodada inteira levou 374 s, com `PARALELO=3`.
- **As quatro lutas dos combos** (`c<semente>_e<etapa>`, todas na quarta prova,
  Difícil +1), com a nota e os acertos sofridos sem nada, com o caderno sem o
  combo e com ele:

| Luta | Matéria | Sem nada | O caderno sem o combo | Com o combo | O caderno |
|---|---|---|---|---|---|
| `c166_e4` | INF 420 | 0,00! · 30 | 77,62 · 38 | 71,72 · 28 | `SELECT`, árvore, *pipeline* e a linkagem |
| `c193_e4` | INF 420 | 0,00! · 15 | 0,00! · 44 | 64,82 · 36 | índice, fila circular, *overclock* e o *cache* |
| `c296_e4` | INF 310 | 0,00! · 36 | 57,09! · 34 | 83,25 · 9 | `ROLLBACK`, lista, ECC e a redundância |
| `c7_e4` | INF 420 | 37,35! · 31 | 65,25 · 35 | 81,37 · 30 | `DISTINCT`, pilha, `HLT` e a interrupção, montado à mão |

  As três primeiras são do piloto que monta *build*, em três sementes em que ele
  fecha um combo a tempo da quarta prova, uma para cada combo que ele fecha
  (S12) — e por acaso com as mesmas três da classe que a tabela de baixo monta
  à mão. A interrupção ele nunca fecha. As duas que o caderno sozinho perdia (a
  `c193` e a `c296`) passam com o combo, e na `c166` a linkagem baixa a nota
  (77,62 → 71,72) com dez acertos sofridos a menos: uma luta só é uma amostra
  só, como as seções 7.2 a 7.4 já diziam, e a tabela de baixo é a leitura
  melhor.

- **Cada combo nas quatro provas de Difícil das duas sementes** (a proposta da
  seção 7.4), com a *build* de três da classe montada à mão, sem e com o combo
  (nota e acertos sofridos):

| Caderno | s1 e4: INF 110, Difícil +1 | s1 e5: INF 425, Difícil +2 | s7 e4: INF 420, Difícil +1 | s7 e5: INF 425, Difícil +2 |
|---|---|---|---|---|
| — (sem nada) | 28,97! · 33 | 70,15 · 26 | 37,35! · 31 | 0,00! · 19 |
| `SELECT`, árvore, *pipeline* | 86,35 · 39 | 78,87 · 24 | 75,59 · 35 | 72,84 · 26 |
| … e a linkagem | 86,74 · 36 | 86,26 · 19 | 77,28 · 29 | 79,22 · 24 |
| índice, fila circular, *overclock* | 78,92 · 38 | 68,77 · 24 | 78,71 · 39 | 38,64! · 29 |
| … e o *cache* | 77,07 · 31 | 74,23 · 19 | 79,60 · 24 | 71,27 · 20 |
| `ROLLBACK`, lista, ECC | 83,49 · 23 | 70,97 · 16 | 71,64 · 18 | 66,13 · 23 |
| … e a redundância | 81,84 · 6 | 90,48 · 2 | 89,57 · 6 | 84,45 · 6 |
| `DISTINCT`, pilha, `HLT` | 86,62 · 18 | 75,71 · 20 | 65,25 · 35 | 75,44 · 21 |
| … e a interrupção | 73,96 · 17 | 75,39 · 16 | 81,37 · 30 | 77,20 · 16 |

O que elas dizem:

- **Os quatro ajudam na média e baixam os acertos sofridos**, somadas as quatro
  provas: a linkagem dá +4,0 na nota (124 acertos sofridos viram 108), o
  *cache* +9,3 (130 → 94), a redundância +13,5 (80 → 20) e a interrupção +1,2
  (94 → 79).
- **A redundância é o mais forte**: com o `ROLLBACK`, a lista e o ECC, o aluno
  quase não é acertado (6, 2, 6 e 6 vezes): cada vez que um deles age, os
  outros dois enchem metade da espera, e o primeiro acerto da prova é
  desfeito. É o primeiro a rever com os agravantes (S7), que existem para comer
  parte do que os poderes dão (P4).
- **O *cache* salva a prova que a *build* perdia** (s7 e5: 38,64! → 71,27); nas
  outras, mexe pouco na nota e tira acertos.
- **A interrupção é o mais fraco, e misto**: +16,1 na s7 e4 e −12,7 na s1 e4.
  Nessa, a luta ficou mais longa: com o `HLT` e o `IRQ`, o professor para mais
  e as fases se alongam. Ela ia na frente quase o tempo todo (96,8 contra 77,6
  sem o combo no quadro 3660), e os acertos do fim a baixaram.
- **A primeira versão de dois combos piorou a prova, e foi refeita** (S12, "O
  que mudou depois da primeira medida"). O *cache* saltava antes do acerto,
  com um tiro a menos de 70 px vindo para o aluno: na s7 e4, com índice, fila e
  *overclock*, deu 27,74! (quatro saltos, um de 408 px), contra 78,71 sem ele.
  Um teste à parte separou as duas partes dele (a mudança não ficou no
  código):

| O *cache* | s7 e4 (índice, fila, *overclock*) | s193 e4 (o do piloto que monta *build*) |
|---|---|---|
| sem ele | 78,71 | 0,00! |
| a primeira versão: o salto antes do acerto, e a espera 30% menor | 27,74! | 15,74! |
| só o salto | 27,89! | 0,00! |
| só a espera menor | 63,20 | 37,10! |
| a de agora: o salto só no acerto (`Cache::Destino`), e a espera menor | 79,60 | 64,82 |

  O salto era o que piorava. A linkagem da primeira versão, do tamanho de uma
  Dúvida e mirando onde o professor estava, mal mexeu na nota (75,6 → 73,1 na
  s7 e4; 77,6 → 71,3 na s166 e4).
- **Os números do plano ficam**: nenhum combo piora a média, e o mais forte e o
  mais fraco são medidos de novo com os agravantes, quando o que os poderes
  dão já não fica todo com o aluno.
- **A proposta da seção 7.3 segue aberta**: o segundo piloto do passo 9 é o que
  monta *build*, e ele escolhe cartas, não desvia diferente. O desvio que conta
  com o escorregão do gradiente fica para quando se medir o gradiente de novo.
- **Proposta** para o passo 10: medir os poderes novos (INF 331, INF 332 e
  INF 321) do mesmo jeito, nas quatro provas de Difícil, e ver se algum muda o
  que o combo da classe dele leva (a linkagem leva o efeito de cada poder de
  tiro do caderno).

### 7.6 A conta de P4 no passo 10

Medida em 13/12/2026, com a segunda leva das fáceis: a INF 331, a INF 332 e a
INF 321 com os cinco poderes cada. Ainda sem agravante nenhum (S7).

- **Na linha de base do semestre, as doze lutas sem caderno não mudaram**, e os
  quatro combos repetem os números da seção 7.5. Mudaram as nove com o caderno
  em que a INF 332 ou a INF 321 entram: agora elas dão carta, e o rodízio pega
  o guloso e o `301` na semente 1 e as rainhas na semente 7. Contra a seção 7.4
  (nota e acertos sofridos com o caderno):

| Semente | Etapa | Matéria | Nível | Passo 8 | Passo 10 | O caderno agora |
|---|---|---|---|---|---|---|
| 1 | 3 | INF 321 | Normal | 80,7 · 14 | 84,0 · 10 | árvore, guloso |
| 1 | 4 | INF 110 | Difícil +1 | 69,5 · 38 | 69,4 · 38 | árvore, guloso, `301` |
| 1 | 5 | INF 425 | Difícil +2 | 0,0! · 25 | 63,9 · 25 | árvore, guloso, `301` |
| 1 | 6 | INF 491 | Difícil +3 | 0,0! · 22 | 36,3! · 23 | árvore, guloso, `301` |
| 7 | 3 | INF 250 | Normal | 76,0 · 17 | 75,9 · 17 | `SELECT`, rainhas |
| 7 | 4 | INF 420 | Difícil +1 | 74,7 · 26 | 76,1 · 23 | `SELECT`, rainhas, ECC |
| 7 | 5 | INF 425 | Difícil +2 | 74,7 · 18 | 70,2 · 19 | `SELECT`, rainhas, ECC, gradiente |
| 7 | 6 | INF 429 | Difícil +3 | 0,0! · 19 | 0,0! · 20 | `SELECT`, rainhas, ECC, gradiente |

  A `s7_e2_com` também difere da gravada, que é a do passo 7 (seção 7.4); contra
  o passo 8, é a mesma (83,5 · 15).

- **Cada poder novo sozinho, nas quatro provas de Difícil** (a proposta da seção
  7.5), com o piloto `segue`; a média é a diferença para sem nada:

| Caderno | s1 e4: INF 110, Difícil +1 | s1 e5: INF 425, Difícil +2 | s7 e4: INF 420, Difícil +1 | s7 e5: INF 425, Difícil +2 | Média da nota | Acertos sofridos |
|---|---|---|---|---|---|---|
| — (sem nada) | 28,97! · 33 | 70,15 · 26 | 37,35! · 31 | 0,00! · 19 | — | 109 |
| máquina de Turing | 78,85 · 39 | 77,41 · 23 | 70,21 · 30 | 75,12 · 35 | +41,3 | 127 |
| fecho de Kleene | 38,31! · 32 | 75,05 · 25 | 20,98! · 34 | 0,00! · 19 | −0,5 | 110 |
| não determinismo | 70,84 · 34 | 63,55 · 21 | 64,32 · 35 | 24,02! · 27 | +21,6 | 117 |
| o autômato rejeita | 68,14 · 38 | 76,79 · 26 | 25,47! · 34 | 0,00! · 21 | +8,5 | 119 |
| estado morto | 35,48! · 30 | 65,72 · 20 | 70,54 · 36 | 0,00! · 22 | +8,8 | 108 |
| divisão e conquista | 80,56 · 39 | 70,77 · 24 | 71,15 · 30 | 36,52! · 31 | +30,6 | 124 |
| guloso | 69,00 · 38 | 63,09 · 24 | 31,49! · 32 | 0,00! · 24 | +6,8 | 118 |
| análise amortizada | 26,43! · 35 | 67,70 · 27 | 0,00! · 34 | 0,00! · 21 | −10,6 | 117 |
| n-rainhas | 30,43! · 32 | 73,13 · 25 | 65,79 · 36 | 0,00! · 21 | +8,2 | 114 |
| partição | 31,45! · 31 | 34,40! · 26 | 63,45 · 25 | 57,66! · 28 | +12,6 | 110 |
| CSS responsivo | 61,07 · 33 | 62,40 · 24 | 32,53! · 34 | 0,00! · 24 | +4,9 | 115 |
| `Promise` | 68,60 · 38 | 81,78 · 26 | 36,38! · 31 | 0,00! · 22 | +12,6 | 117 |
| `transition` | 67,93 · 37 | 0,00! · 22 | 0,00! · 35 | 0,00! · 22 | −17,1 | 116 |
| `404` | 36,67! · 31 | 62,19 · 21 | 57,61! · 39 | 0,00! · 22 | +5,0 | 113 |
| `301` | 30,56! · 32 | 69,80 · 26 | 37,51! · 31 | 0,00! · 19 | +0,4 | 108 |

- **As *builds* de três da classe, só com poderes novos, sem e com o combo:**

| Caderno | s1 e4: INF 110, Difícil +1 | s1 e5: INF 425, Difícil +2 | s7 e4: INF 420, Difícil +1 | s7 e5: INF 425, Difícil +2 | Média da nota | Acertos sofridos |
|---|---|---|---|---|---|---|
| Turing, divisão, CSS | 60,54 · 32 | 80,90 · 24 | 70,30 · 45 | 72,35 · 31 | +36,9 | 132 |
| … e a linkagem | 65,48 · 31 | 85,95 · 23 | 85,90 · 32 | 79,72 · 29 | +45,1 | 115 |
| Kleene, amortizada, `transition` | 26,91! · 35 | 70,37 · 26 | 59,99! · 38 | 0,00! · 19 | +5,2 | 118 |
| … e o *cache* | 73,23 · 36 | 78,87 · 23 | 36,90! · 31 | 17,97! · 28 | +17,6 | 118 |
| não determinismo, rainhas, `404` | 69,31 · 32 | 70,74 · 17 | 72,97 · 30 | 62,34 · 20 | +34,7 | 99 |
| … e a redundância | 62,53 · 34 | 62,15 · 21 | 66,64 · 25 | 30,02! · 26 | +21,2 | 106 |
| rejeita, partição, `301` | 73,95 · 34 | 68,04 · 28 | 71,58 · 36 | 62,36 · 29 | +34,9 | 127 |
| … e a interrupção | 73,00 · 36 | 74,46 · 21 | 80,92 · 39 | 75,59 · 22 | +41,9 | 118 |

O que elas dizem:

- **A máquina de Turing é o mais forte da leva**: +41,3 na média, e passa nas
  quatro; sozinha, chega perto da *build* de `SELECT`, árvore e *pipeline* da
  seção 7.5 (+44,3). Depois vêm a divisão (+30,6) e o não determinismo (+21,6).
- **Os de movimento baixam a nota do piloto**: a `transition` (−17,1, zerando
  três das quatro), a análise amortizada (−10,6) e o fecho de Kleene (−0,5). Os
  acertos sofridos quase não mudam (116, 117 e 110, contra 109): o que cai é a
  nota. Na s1 e5, com a `transition`, o piloto deu 162 acertos no professor,
  contra 352 sem nada. **Ainda não está investigado** se é o piloto `segue` —
  que casa o x com o do professor e, mais rápido, pode perder a mira — ou um
  defeito dos poderes; é o primeiro a ver no passo seguinte, antes dos
  agravantes. (Visto na revisão do equilíbrio, 7.8: na `transition`, era a regra,
  que fazia de todo toque para o lado um impulso.)
- **O combo da classe ajuda em três das quatro *builds***: a linkagem (+36,9 →
  +45,1), o *cache* (+5,2 → +17,6) e a interrupção (+34,9 → +41,9). **A
  redundância, aqui, piora** (+34,7 → +21,2; 99 → 106 acertos sofridos), ao
  contrário da seção 7.5. Também fica para investigar; uma hipótese, não
  medida: o não determinismo e o `404` agem pelo relógio, e encher a espera
  deles pode fazê-los agir fora da hora em que o tiro chega.
- **O guloso, o CSS, o `404` e o `301` mal mexem sozinhos** (+0,4 a +6,8).

### 7.7 A nova sequência de dificuldade

Medida em 22/12/2026, com os níveis, os agravantes e as fases extras da seção 4.5
(#8 a #12). Cada prova sozinha, em oito semestres (as sementes 1, 2, 7, 42, 51,
82, 95 e 105, escolhidas para passar por quase todas as matérias), sem poder
nenhum e com o caderno do piloto naquela altura. São dois pilotos: o `esquiva`
desvia do que está para chegar, mas só enxerga meio segundo à frente; o `segue`
fica embaixo do professor e não desvia de nada. Quem joga fica entre os dois. Em
cada casa, a nota média, quantas provas aprovadas e, depois do ponto, os acertos
sofridos.

| Prova | Matérias, nível, agravante e fases extras | `esquiva`, sem poderes | `esquiva`, com | `segue`, sem poderes | `segue`, com |
|---|---|---|---|---|---|
| 1 | fáceis, Normal, 0 e 0 | 95,5 (8 de 8) · 2,6 | — | 78,5 (8 de 8) · 10,5 | — |
| 2 | fáceis, Difícil, 0 e 0 | 89,7 (8 de 8) · 5,1 | 92,4 (8 de 8) · 5,2 | 43,6 (4 de 8) · 21,8 | 48,6 (5 de 8) · 25,0 |
| 3 | fáceis, Difícil, 1 e 1 | 85,5 (8 de 8) · 11,6 | 87,7 (8 de 8) · 9,6 | 23,8 (3 de 8) · 34,9 | 44,0 (4 de 8) · 33,2 |
| 4 | médias, Difícil, 2 e 1 | 85,1 (8 de 8) · 10,5 | 88,9 (8 de 8) · 9,8 | 16,1 (0 de 8) · 37,2 | 30,6 (2 de 8) · 44,4 |
| 5 | difíceis, Difícil, 2 e 2 | 72,4 (8 de 8) · 13,8 | 79,0 (7 de 8) · 10,2 | 1,0 (0 de 8) · 38,9 | 15,9 (1 de 8) · 48,8 |
| 6 | optativas, Difícil, 3 e 2 | 35,4 (2 de 8) · 19,9 | 79,2 (8 de 8) · 13,1 | 0,0 (0 de 8) · 12,8 | 7,9 (1 de 8) · 33,6 |

O que ela diz:

- **Cada prova sai mais difícil que a anterior.** A média dos dois pilotos, com
  poderes, é 87, 70, 66, 60, 47 e 44; sem poderes, 87, 67, 55, 51, 37 e 18.
- **A 3 e a 4 são as mais parecidas.** Quem desvia tira o mesmo nas duas; a 4 pesa
  mais para quem não desvia. Com oito semestres, uma diferença de 3 pontos na média
  ainda é sorteio.
- **Os poderes seguram o fim do semestre** (P4). Na última prova, o `esquiva` vai de
  35 para 79, e aprova oito vezes em vez de duas.

O que a medição mudou nas fases extras, só nos dados:

- **Os professores andavam devagar demais nelas**: de 60 a 130 px/s, contra 200 a 800
  das fases de sempre da maioria deles. A fase que devia ser a mais difícil era a que
  mais dava nota: a prova 4 saía mais fácil que a 3 e, para o `segue`, a 6, mais fácil
  que a 5. Nas provas 4 a 6 eles agora andam de 130 a 280 px/s (menos o Daniel, que
  persegue o aluno: andar mais só o deixaria mais fácil de acertar).
- **A palavra da INF 250 tinha uma brecha só**, que atravessava o campo: quem perdia
  uma queda levava as seguintes, e a fase custava de 8 a 13 acertos. Agora são duas
  brechas, que se cruzam no meio.
- **A coleta de lixo da INF 340 ficou mais rápida na segunda metade**, e as bases do
  BLAST da INF 491, mais juntas.
- **Leques mais seguidos nas fases extras da prova 4 não mudaram a nota** de nenhum
  dos dois pilotos, e não ficaram.

### 7.8 A revisão do equilíbrio

Pedida em 22/12/2026: com uma build coerente, as últimas provas ficavam triviais. A
revisão vai em levas, e cada uma é medida do mesmo jeito: cada prova sozinha
(`--etapa K`), com o `esquiva`, nas sementes 1 a 16, com seis builds escritas à mão e
sem poderes. As builds entram na prova 4 com três cartas, na 5 com quatro e na 6 com
cinco:

| Build | Prova 4 | Prova 5 | Prova 6 |
|---|---|---|---|
| defesa | lista, n-rainhas, ECC (e a redundância) | *breakpoint* | *snapshot* |
| campo | `DISTINCT`, pilha, `HLT` (e a interrupção) | coletor | Kanban |
| tiro | árvore, Turing, *Promise* (e a linkagem) | ponteiro | *observer* |
| movimento | fila, amortizada, *transition* (e o *cache*) | gradiente | troca de contexto |
| híbrida | árvore, rejeita, *Promise* | retropropagação (e a linkagem) | *observer* |
| só defesa | `ROLLBACK`, lista, ECC (e a redundância) | *breakpoint* | `kill -9` |

Para isso, a luta do semestre com `--relatorio` ganhou a linha `MEDIDA`
(`MedidaDoSemestre.h`): a parte do tempo sob pressão, o que cada poder apagou, desfez
e pôs no campo, e a causa de cada acerto. As linhas de base não a leem.

**Leva 1: o Kanban, a redundância e o *swap*.** A nota média e, depois do ponto, os
acertos sofridos na prova 6:

| Build | Antes | Depois |
|---|---|---|
| sem poderes | 49,6 · 17,1 | 49,6 · 17,1 |
| movimento | 66,7 · 12,5 | 66,7 · 12,5 |
| híbrida | 80,0 · 17,2 | 80,0 · 17,2 |
| só defesa | 97,3 · 0,5 | 80,2 · 5,5 |
| tiro | 82,1 · 17,1 | 82,1 · 17,1 |
| campo | 100 · 2,6 | 83,5 · 9,0 |
| defesa | 99,1 · 0,0 | 87,1 · 3,4 |
| só o Kanban | 96,7 · 2,8 | 53,1 · 17,4 |
| só o *swap* | 95,2 · 5,2 | 67,0 · 16,1 |

- **Eram três peças, e não a progressão inteira.** As builds que não as tinham saem
  iguais, e as outras param entre 80 e 87.
- **O Kanban era um limite sem custo**: apagava uns 2.300 tiros por minuto. O campo da
  prova 6 tem uns 120 tiros vivos, e ele deixava 40.
- **A redundância se realimentava**: com três defesas, o que uma gastava as outras
  devolviam. As n-rainhas apagavam onze vezes mais tiros com ela do que sozinhas.

**Leva 2: as dez conexões e o sorteio com pesos** (S13). Cada par sozinho na prova 6,
nas mesmas 16 sementes, com a conexão e sem ela (o jogo da leva 1), e quantas vezes ela
agiu por luta:

| Conexão | Sem | Com | Vezes |
|---|---|---|---|
| *await* | 68,2 | 67,0 | 6 |
| fita paga | 62,3 | 68,0 | 29 |
| tabela particionada | 62,5 | 59,1 | 3 |
| desvio previsto | 64,3 | 67,3 | 25 |
| pop guloso | 82,3 | 82,6 | 30 |
| *write-back* (80 sementes) | 65,1 | 64,3 | 12 |
| limpeza de dados | 70,6 | 67,9 | 4 |
| passo a passo | 65,2 | 68,6 | 38 |
| restauração | 70,4 | 73,6 | 5 |
| notificação circular | 62,1 | 62,1 | 0 |

- **Nenhuma conexão é um multiplicador escondido.** Na média das dez, a nota é a mesma
  (67,5 e 67,4); com 16 sementes, uma diferença de até uns 5 pontos num par é ruído. O
  que elas mudam é o que vale a pena fazer: guardar o tiro para o `HLT`, virar logo depois
  do raspão, dar a volta pela borda.
- **O piloto não joga para elas.** O `esquiva` nunca dá a volta pela borda, e a
  notificação circular não age com ele; quem joga decide quando.
- **O *write-back* foi remedido em 80 sementes** porque nas primeiras 16 parecia piorar a
  nota (57 contra 67): era ruído. Ainda assim, o leque passou a fechar no professor, para
  adiantar a volta do disco sem errar o que ela acertaria.
- **A linha `MEDIDA` ganhou `serviu`**: quantas vezes cada poder e cada conexão agiu.

**Leva 3: a primeira zona da arena** (S7), a paginação da INF 451. Na prova 5, nas 16
primeiras sementes em que a INF 451 cai nela, antes (o agravante só de tiros) e depois:

| Build | Antes | Depois |
|---|---|---|
| sem poderes | 73,3 · 12,5 | 72,5 · 13,2 |
| movimento | 80,6 · 6,9 | 70,8 · 9,0 |
| defesa | 93,0 · 3,0 | 87,7 · 3,2 |
| campo | 97,3 · 2,3 | 95,4 · 2,9 |

- **Ela custa posição, e não acertos**: o `esquiva` quase nunca é pego por ela. O que ele
  perde é o tempo longe de baixo do professor, e isso nenhum poder devolve.
- **Quanto tempo com as duas páginas fora** é o que regula a força: 1,6 s levava o
  movimento a 66 e quem não tem poder a 65; uma de cada vez custava tanto quanto agora, mas
  não pedia decisão nenhuma. Com 1,2 s juntas, e mais descanso entre as vezes, o aluno
  escolhe em qual das duas que sobram vai ficar.
- **Os tiros do agravante caíram** de 5 para 3 por página: eles só pesavam para quem não
  os apaga.
- **A build de campo ainda sobra na INF 451**, a prova em que ela vai melhor: a zona lhe
  custa 2 pontos porque a nota dela já batia no teto.

**Leva 4: três poderes que respondem ao que o aluno faz.** O estado morto, o
histograma e o *overclock* agiam pelo relógio, sem o aluno decidir nada. Agora o
aluno os provoca, andando (as regras estão na 5.2). Cada um sozinho, na prova 6, com o
`esquiva`, nas sementes de 1 a 16 (o *overclock* de depois, de 1 a 24):

| Caderno | Antes | Depois |
|---|---|---|
| — (sem nada) | 49,6 · 17,1 | 49,6 · 17,1 |
| estado morto | 51,1 · 16,7 | 53,8 · 15,6 |
| histograma | 51,0 · 16,8 | 55,3 · 15,9 |
| *overclock* | 49,5 · 20,8 | 47,1 · 19,0 |

- **Agem menos vezes e rendem mais**: o estado morto, cinco por luta (eram oito), e o
  histograma, seis (eram nove). O piloto os provoca sem querer; quem os procura faz mais.
- **O *overclock* o piloto não sabe usar**: ele não sobe até perto do professor, que é
  onde o clock corre. O que a medição mostra é o arranque atrapalhar menos: 3,7 ± 1,4
  acertos sofridos a mais que sem poder nenhum, antes; 1,3 ± 1,1, depois que ele espera
  uma corrida e poupa o desvio curto.

**Leva 5: as zonas nas outras oito matérias** (S7, com a forma de cada uma na 5.4).
Antes e depois, nas três provas, nas sementes 1 a 16:

| Build | Prova 4 | Prova 5 | Prova 6 |
|---|---|---|---|
| sem poderes | 87,0 · 11,9 → 83,7 · 13,6 | 75,1 · 15,2 → 72,3 · 14,9 | 49,6 · 17,1 → 44,0 · 19,0 |
| movimento | 91,9 · 9,0 → 85,1 · 8,9 | 79,5 · 10,8 → 77,6 · 11,7 | 66,7 · 12,5 → 67,5 · 12,4 |
| híbrida | 88,0 · 11,6 → 91,3 · 12,0 | 83,5 · 12,1 → 84,8 · 11,6 | 80,0 · 17,2 → 82,3 · 16,4 |
| tiro | 91,4 · 11,2 → 94,0 · 11,8 | 86,4 · 11,0 → 87,5 · 13,3 | 82,1 · 17,1 → 81,8 · 16,4 |
| só defesa | 82,8 · 5,4 → 95,0 · 3,3 | 89,6 · 4,5 → 90,4 · 4,9 | 80,2 · 5,5 → 71,8 · 7,6 |
| defesa | 90,6 · 3,8 → 94,6 · 3,4 | 89,0 · 4,5 → 88,4 · 6,1 | 87,1 · 3,4 → 81,9 · 5,5 |
| campo | 97,2 · 5,1 → 96,2 · 6,4 | 89,4 · 6,2 → 89,1 · 6,4 | 83,5 · 9,0 → 83,9 · 9,2 |

- **Quem mais sente é quem se escondia atrás de um escudo**: as duas builds de defesa
  perdem de 5 a 8 pontos na prova 6, porque a zona não se apaga nem se bloqueia. A de
  campo e as de tiro ficam onde estavam.
- **A zona às vezes ajuda**: na INF 110, ela tira o aluno de baixo dos balões, e a "só
  defesa", que reprovava em quatro das dezesseis sementes, passa em todas (a fase 3
  custava 4,0 acertos, e a 4, 7,0; com as zonas, 0,8 e 2,2).
- **Cada uma foi medida na matéria dela**, em dez sementes, sem poderes e com a build
  de campo. A que destoou foi a INF 491: os três nichos da seleção eram estreitos demais
  para as bases que perseguem, e a nota de quem não tem poder caía de 62 a 29. Com os
  nichos mais largos (24% a 16% da largura) e as zonas paradas na fase da evolução, ela
  cai a 40.

**Leva 6: os doze poderes que agiam pelo relógio, ou que repetiam outro** (as regras
estão na 5.2). O que cada um passou a pedir de quem joga, e a nota e os acertos sofridos
dele sozinho na prova 6, nas sementes 1 a 16, no jogo de antes da revisão e no do fim
dela:

| Poder | O que ele passou a pedir | Antes | Depois |
|---|---|---|---|
| — (sem nada) | — | 49,4 · 17,1 | 42,1 · 19,6 |
| *sprint* | acertar doze vezes sem levar tiro, e mais doze dentro dela | 59,6 · 17,3 | 66,4 · 19,3 |
| índice | voltar pelo caminho que já fez | 38,1 · 19,4 | 34,8 · 20,7 |
| regressão | acertar: a cada cinco acertos, mais Dúvidas miram | 64,9 · 18,3 | 61,2 · 21,1 |
| ponteiro | escolher o alvo: o professor, ou a lista dos derrubáveis | 63,1 · 19,2 | 62,1 · 20,0 |
| agentes | ficar perto do que falta derrubar: um deles cuida disso | 65,8 · 18,9 | 71,3 · 17,8 |
| bala de prata | acertar para carregar, sem levar tiro | 45,4 · 19,1 | 58,0 · 19,4 |
| PCA | manter um eixo | 48,8 · 17,9 | 47,8 · 20,2 |
| condição de corrida | ficar onde os tiros se cruzam | 50,0 · 16,6 | 48,2 · 17,8 |
| `kill -9` | nada: ele guarda a vez para o tiro que vai acertar | 48,2 · 18,9 | 49,5 · 17,7 |
| `LIMIT` | aproveitar a folga, porque os que passam do limite saem depois | 68,7 · 11,5 | 61,3 · 17,0 |
| erro de compilação | derrubar e acertar: o terceiro erro trava o professor | 58,5 · 18,9 | 65,1 · 19,4 |
| *round robin* | nada: só o desenho mudou | 46,5 · 18,2 | 44,0 · 18,8 |

- **Uma linha destas tem uns 5 pontos de erro.** A de cima mostra quanto: sem poder
  nenhum, são 7 pontos a menos nestas 16 sementes, e nenhum em 48 (43,5 antes e 44,0
  depois).
- **O `LIMIT` deixou de ser um Kanban de três segundos**: ele apagava uns 6.600 tiros por
  luta, tudo o que nascia na vez dele. Agora os que passam do limite esperam, e saem
  depois, com vazão: ele adia a prova, em vez de tirá-la.
- **Três são de quem joga**: o índice, a PCA e o ponteiro no derrubável pedem uma escolha
  (a coluna, o eixo, o que derrubar) que o piloto não faz. A medida deles diz que não
  estragam a luta, e não quanto valem na mão de uma pessoa.
- **O *round robin* só mudou de desenho**: o arco de cada tiro parado diz de que grupo ele
  é, e o relógio, de quem é a vez.
- **O cenário saiu da conta dos poderes**: a hélice e o glóbulo da Sabrina, o disco e o
  caixeiro do Arroyo são repostos a cada quadro, e os poderes de campo os apagavam sem
  parar (64 mil "tiros" numa luta da INF 491), gastando a vez neles. Agora só agem no que é
  tiro solto.

**O que a conta de todos os poderes achou.** No fim, cada um dos 65 foi medido sozinho na
prova 6. Daí saíram quatro correções:

- **A pilha** era a mais forte sozinha: em 48 sementes, 32,6 ± 3,9 pontos a mais que sem
  poder nenhum, contra o teto de 25. Ela não tem espera: enchia, devolvia tudo em 1 s e
  voltava a encher. Com um `pop` a cada 0,5 s (era 0,12), são 4 s devolvendo, e cada bloco
  se vê sair do topo: 24,2 ± 3,1.
- **A `transition`** atrapalhava: qualquer toque para o lado virava impulso, e acertar a
  mira ficava mais difícil com ela (12,0 ± 2,7 pontos a menos). É o que a 7.6 tinha deixado
  para investigar. Agora só vira quem vinha correndo há 0,25 s, e o que ela custa ao piloto
  cabe no erro da medida (3,5 ± 2,8).
- **O `HLT` com a interrupção não soltava os tiros**: eles ficavam parados até os 20 s de
  vida, umas 300 vezes por luta. Vinha do passo 9: o combo age no meio do quadro, e o `HLT`
  esquecia a velocidade que tinha guardado (S12). Toda medida da build de campo até aqui
  tinha esse defeito.
- **O piloto `esquiva` se enganava duas vezes** (`build-e-testes.md`): fugindo para cima, às
  vezes ficava preso atrás do professor, atirando para fora; e contava com um impulso para
  além da hora de ele acabar. As tabelas das levas 1 a 5 são de antes dessas correções; a
  desta leva e as de baixo foram medidas depois delas, também no jogo de antes da revisão.

**O fim da revisão.** As mesmas builds, nas mesmas 16 sementes, antes e depois:

| Build | Prova 4 | Prova 5 | Prova 6 |
|---|---|---|---|
| sem poderes | 87,7 · 11,9 → 84,6 · 13,1 | 73,8 · 15,6 → 72,3 · 14,9 | 49,4 · 17,1 → 42,1 · 19,6 |
| movimento | 90,8 · 9,0 → 89,7 · 9,9 | 81,2 · 9,6 → 80,8 · 9,9 | 71,5 · 10,6 → 65,6 · 12,7 |
| híbrida | 91,2 · 10,8 → 90,5 · 12,2 | 82,7 · 12,2 → 84,8 · 11,6 | 80,0 · 17,2 → 81,1 · 16,5 |
| tiro | 95,4 · 9,9 → 93,6 · 11,7 | 86,4 · 10,7 → 88,7 · 13,1 | 82,4 · 16,4 → 82,9 · 16,6 |
| só defesa | 99,1 · 1,5 → 95,4 · 3,2 | 98,6 · 0,6 → 90,4 · 4,9 | 97,3 · 0,5 → 76,4 · 6,9 |
| defesa | 99,6 · 1,0 → 94,0 · 3,4 | 100 · 0,0 → 90,2 · 5,2 | 99,1 · 0,0 → 86,3 · 4,1 |
| campo | 97,2 · 5,1 → 97,2 · 6,4 | 89,7 · 6,2 → 89,5 · 7,1 | 100 · 2,6 → 84,4 · 8,6 |

O que se pretendia, e o que deu:

| Meta | Deu |
|---|---|
| Com build, a prova 6 entre 65 e 88 | cumprida: de 65,6 (movimento) a 86,3 (defesa) |
| Nenhuma build passa pela prova 6 sem levar tiro | cumprida: em nenhuma das 96 lutas; a de defesa, a que menos leva, leva 4,1 (era 0,0) |
| Nenhum poder sozinho com mais de 25 pontos na prova 6 | no limite: os quatro mais fortes (*swap*, agentes, árvore e *snapshot*) ficam entre 25,2 e 26,4 em 48 sementes, com uns 3 de erro |
| Sob pressão em mais de metade do tempo | cumprida na média de todas (a menor, 0,61, é a da build de campo); em 5 das 336 lutas, todas dela, ficou abaixo |
| Nenhum poder com mais de 60% dos tiros apagados pela build | cumprida na de campo (o `DISTINCT`, 40% de uns 1.400 por luta); na de defesa, não: as n-rainhas são 88%, de 360 |
| Quem procura conexão fecha uma em mais de 40% dos semestres | cumprida: 71% (S13) |
| Sem poderes, a prova 6 perto de 50 | não: 44, como antes da revisão (em 48 sementes) |
| Sem poderes, a prova 4 perto de 78 | não: 85 (era 88) |

- **A prova 4 continua fácil para quem só desvia bem.** O `esquiva` lê a zona no instante em
  que ela aparece e nunca se perde; ela custa posição, e posição ele tem de sobra. Apertar
  mais as zonas com base nele seria adivinhar: o tamanho e o aviso delas ficam para quando
  alguém jogar.
- **Os de movimento valem pouco para o piloto**: ele já desvia de quase tudo com a rapidez de
  sempre, e não escolhe caminho por causa deles. A build de movimento fica na borda da faixa;
  quanto ela vale na mão de uma pessoa, a simulação não diz.
- **A dupla não foi medida aqui**: ela está na 7.12.

### 7.9 A classe Ponto Extra e as oito provas

Medida em 23/12/2026, como a 7.8 — cada prova sozinha (`--etapa K`), com o `esquiva`, que
agora também gasta o Ponto Extra —, mas com cadernos de verdade: o que teria, naquela prova,
quem fica sempre com a carta da mesma classe que aparece na mão, com os combos que isso
fecha. Sementes 1 a 16 na oitava prova, e 1 a 8 nas outras. Os poderes que agem no gasto do
Ponto Extra entram na linha `MEDIDA` com `estrelas=`: quantas a conta fechou, e quantas o
aluno pegou, gastou e guardou.

**A primeira versão da *build* de Ponto Extra se pagava sozinha.** Na oitava prova, ainda sem o
aperto:

| Versão | Nota | Tempo sob pressão | Gastos por minuto |
|---|---|---|---|
| a primeira | 94,4 ± 2,4 | 48% | 8,3 |
| com os freios | 92,7 ± 2,8 | 53% | 6,8 |
| com os freios, e o *overflow* em dobro | 89,0 ± 2,2 | 60% | 5,3 |

- **O laço**: com DMA, mochila, sobrecarga de operador, reforço, *bootstrap* e o *overflow*, um
  gasto pagava o seguinte. Na semente 14 foram 39 gastos em 120 s, com o aluno sob pressão em 9%
  do tempo.
- **Os freios**: os acertos durante a sobrecarga do gasto não contam para a próxima estrela
  (4.8); o reforço paga um acerto a cada dois tiros em campo, até 20 (era um a um, até 32); o
  *bootstrap* devolve um gasto a cada quatro (era a cada três).

**Cada poder da classe sozinho**, na oitava prova sem o aperto, contra ninguém nas mesmas 16
sementes. Cada um já traz o Ponto Extra junto; o erro é de uns 6 pontos:

| Poder | Nota a mais | | Poder | Nota a mais |
|---|---|---|---|---|
| DMA | +17,6 | | reforço | +5,3 |
| sobrecarga de operador | +17,1 | | bombeamento | +5,2 |
| vetor dinâmico | +15,0 | | acumulador | +4,9 |
| *bootstrap* | +15,0 | | `TRIGGER` | +4,6 |
| *overcommit* | +15,0 | | `localStorage` | +4,2 |
| produtor-consumidor | +12,5 | | entrega contínua | +3,1 |
| problema da mochila | +12,2 | | | |

- **Os três do meio são iguais para o piloto**: cada um lhe dá um gasto a mais, na mesma hora.
- **O piloto gasta duas ou três por luta**: ele não vai atrás das estrelas, e só pega as que
  passam por ele — com o DMA, todas. Quem vai buscá-las tira mais dos que dependem disso (o
  `TRIGGER`, o reforço, o acumulador).

**Oito provas pediam um aperto.** A nota e os acertos sofridos, antes e depois dele (na quarta
não há; na quinta é 1; na sexta e na sétima, 2; na oitava, 3):

| *Build* | Prova 4 | Prova 5 | Prova 6 | Prova 7 | Prova 8 |
|---|---|---|---|---|---|
| sem poderes | 87,4 · 13,4 | 85,6 · 10,4 → 88,5 · 10,5 | 72,5 · 16,6 → 63,9 · 13,8 | 77,0 · 13,8 → 58,8 · 12,8 | 40,6 · 19,7 → 2,1 · 10,8 |
| Ponto Extra | 93,0 · 8,9 | 94,3 · 8,6 → 95,3 · 7,4 | 88,4 · 9,5 → 91,8 · 6,4 | 92,1 · 6,6 → 89,1 · 7,9 | 92,7 · 11,2 → 87,2 · 12,7 |
| defesa | 93,1 · 9,9 | 93,0 · 5,4 → 90,9 · 5,9 | 95,2 · 6,8 → 89,9 · 7,4 | 92,1 · 4,9 → 91,4 · 4,2 | 90,4 · 5,2 → 82,1 · 6,7 |
| tiro | 93,2 · 12,4 | 90,6 · 11,5 → 90,2 · 9,8 | 89,8 · 10,2 → 89,0 · 10,8 | 89,5 · 9,6 → 86,9 · 10,1 | 84,4 · 15,6 → 76,4 · 14,9 |
| campo | — | 92,0 · 8,6 | 84,9 · 8,9 | 91,5 · 7,1 | 91,4 · 10,5 → 81,2 · 12,2 |
| movimento | — | — | — | — | 85,4 · 13,4 → 79,1 · 14,1 |
| quem procura conexão | — | — | — | 89,3 · 7,2 | 87,1 · 11,8 → 78,5 · 13,3 |
| o rodízio do piloto | — | — | — | 83,9 · 6,1 | 79,3 · 11,2 |

Nas provas 5 a 7, a coluna do Ponto Extra de antes é a do *overflow* em dobro. Onde há um número
só, é o de depois.

- **Sem o aperto, a *build* crescia junto com a prova**: 93 na quarta e 92 na sétima, que a de
  defesa passava sem levar tiro em duas das oito sementes. Com ele, a oitava volta para perto de
  onde a revisão do equilíbrio tinha posto a última prova (de 67 a 84), com as mesmas marcas de
  tensão: sob pressão em mais de metade do tempo, e uma só luta em 112 sem levar tiro.
- **A de Ponto Extra é a mais forte da última prova, por uns 5 pontos.** Com o *overflow* em dobro
  ela cai a 74,1 ± 6,4, abaixo de todas, e reprova em duas das dezesseis sementes; em triplo, passa
  em todas.
- **Quem chega ao fim sem *build* nenhuma não passa**: sem poderes, a oitava reprova nas dezesseis.
  O rodízio do piloto, que pega de tudo um pouco, passa em quinze.

**Não foi medido**: o que muda para quem vai buscar as estrelas. A dupla com a classe em um dos dois
só está na 7.12.

### 7.10 O gasto do Ponto Extra pela *build*, e os poderes de movimento

A oitava prova, com o aperto, nas mesmas 16 sementes e com o mesmo piloto `esquiva` da 7.9: a
nota, os acertos sofridos e quantas das dezesseis passam. Entre as duas colunas mudaram duas
coisas: o gasto do Ponto Extra só faz o que os poderes pegos fazem (4.8), e os poderes de
movimento tinham o embalo, a recompensa e a variedade (a classe saiu depois: 4.9).

| *Build* | Antes (7.9) | Agora | Passam |
|---|---|---|---|
| sem poderes | 2,1 · 10,8 | 2,1 ± 1,8 · 10,8 | 0 |
| Ponto Extra | 87,2 · 12,7 | 82,2 ± 4,7 · 14,1 | 14 |
| defesa | 82,1 · 6,7 | 82,1 ± 3,2 · 6,6 | 16 |
| campo | 81,2 · 12,2 | 82,8 ± 2,3 · 12,4 | 16 |
| quem procura conexão | 78,5 · 13,3 | 80,9 ± 2,6 · 12,4 | 16 |
| tiro | 76,4 · 14,9 | 77,5 ± 2,5 · 16,0 | 16 |
| movimento | 79,1 · 14,1 | 76,0 ± 1,8 · 14,6 | 16 |

- **A de Ponto Extra deixou de ser a mais forte**: sem a limpeza da tela toda, ela fica junto das
  de defesa e de campo. É a única que reprova alguma vez.
- **A de movimento ficou onde estava**, dentro do erro: o que o embalo e a proteção perdida
  tiraram do piloto, o raspão quase devolve. O piloto foge de todo tiro, e não raspa de
  propósito; quem arrisca deve tirar mais da recompensa. Isso não foi medido.

### 7.11 A classe Raspão

A oitava prova, com o aperto, nas mesmas 16 sementes e com o mesmo piloto `esquiva` da 7.10: a
nota, os acertos sofridos e quantas das dezesseis passam. Com as cartas novas, os cadernos das
outras *builds* também mudaram em parte dos semestres.

| *Build* | Nota · acertos sofridos | Passam |
|---|---|---|
| sem poderes | 2,1 ± 1,8 · 10,8 | 0 |
| campo | 84,0 ± 2,5 · 12,6 | 16 |
| defesa | 83,3 ± 3,1 · 6,4 | 16 |
| raspão | 82,9 ± 2,7 · 11,1 | 16 |
| Ponto Extra | 82,3 ± 3,0 · 13,8 | 16 |
| quem procura conexão | 81,9 ± 2,4 · 14,0 | 16 |
| tiro | 77,8 ± 2,3 · 14,8 | 16 |

- **A de raspão fica no meio das outras**; a de movimento, que saiu, tirava 76,0 na mesma prova.
  Sem o combo ela tira 80,2 ± 3,6, e quinze passam: o *off-by-one* ajuda, e não carrega a *build*.
- **O piloto raspa sem querer**, só por desviar rente: 101 vezes por minuto com o combo, que alarga
  a faixa, e de 50 a 75 nas outras *builds*. Quem procura o raspão enche as contas mais depressa, e
  se arrisca mais. Isso não foi medido.
- **O descanso saiu daqui.** Sem ele, a *build* tirava 95,5 ± 1,4, com 7,5 acertos sofridos: longe das
  outras. Com 4 s, tirou 88,1 ± 2,8. Ficou em 6 s, e as quatro que mais rendiam perderam um pouco:
  a bolha, os patos, a correlação e a palavra de Kleene.
- **A câmera lenta do *overclock*** passou por três versões, na sexta prova. Freando só os tiros, ela
  atrapalhava: o professor seguia atirando na rapidez de sempre, e os tiros vinham empilhados. Com
  o professor junto, a 40%, a nota ainda caía 10,2 ± 8,9; a 25%, sobe 2,6 ± 8,3. O piloto reage na
  hora, e o que a câmera lenta dá é tempo de reação: na mão de alguém, ela deve valer mais.

Cada carta sozinha, na sexta prova (a INF 221 ou a INF 425, difíceis), com o mesmo piloto: quanto a
nota muda na mesma luta. Sem poderes, ele passa em 16 de 24, e quando não passa tira zero: o erro é
grande, e a tabela só diz que nenhuma atrapalha além dele.

| Carta | Nota | Lutas | Vezes por minuto |
|---|---|---|---|
| *event bubbling* | +16,3 ± 11,7 | 8 | 5,7 |
| *duck typing* | +14,2 ± 10,1 | 8 | 6,5 |
| árvore AVL | +12,6 ± 10,8 | 8 | 5,8 |
| fecho de Kleene | +11,7 ± 9,6 | 8 | 4,8 |
| correlação | +8,4 ± 4,5 | 8 | 5,8 |
| `malloc` sem `free` | +7,8 ± 6,9 | 16 | 6,0 |
| fecho convexo | +6,6 ± 6,1 | 24 | 5,3 |
| neurônio | +5,3 ± 8,5 | 16 | 4,5 |
| `ORDER BY` | +5,0 ± 4,4 | 8 | 5,2 |
| *deadlock* | +4,2 ± 9,0 | 24 | 5,5 |
| *overclock* | +2,6 ± 8,3 | 24 | 5,1 |
| caso de borda | +2,3 ± 4,6 | 8 | 6,3 |
| `chmod 777` | −2,3 ± 6,6 | 16 | 5,8 |

O `chmod 777` é o que o piloto menos aproveita: ele mira no professor, e não caça o tiro que abriu.

### 7.12 A dupla

Medida em 24/12/2026 (issue #29), com o piloto `esquiva` nos dois alunos, cada prova sozinha
(`--etapa K`), nas sementes 1 a 16, na versão `ccc5629`. Os cadernos são os que os dois teriam naquela
prova, com as cartas sorteadas da tela, o peso das conexões com o parceiro inclusive. As três primeiras
tabelas são de antes do aperto da dupla, que veio dela (no fim da seção). Três jeitos de escolher: ninguém pega carta; os dois pegam **ao acaso**; os dois **combinam** (a
carta que mais fecha conexão com o parceiro e, no empate, a que mais fecha no próprio caderno). Sozinho,
quem combina é quem procura conexão no próprio caderno.

A nota e, depois do ponto, os acertos sofridos (na dupla, os dos dois somados):

| Quem | Prova 4 | Prova 5 | Prova 6 | Prova 7 | Prova 8 | Passam | Nota de 99 para cima |
|---|---|---|---|---|---|---|---|
| sozinho, sem poderes | 85,8 · 12,5 | 85,4 · 12,2 | 48,5 · 14,7 | 55,5 · 12,9 | 2,1 · 10,8 | 52 de 80 | 0 |
| sozinho, ao acaso | 89,9 · 10,8 | 94,3 · 9,1 | 91,4 · 10,8 | 87,1 · 6,4 | 80,8 · 10,4 | 79 de 80 | 9 |
| sozinho, procurando conexão | 91,7 · 10,7 | 93,7 · 9,7 | 88,0 · 12,9 | 89,5 · 7,9 | 83,7 · 11,5 | 79 de 80 | 13 |
| dupla, sem poderes | 92,9 · 13,9 | 93,4 · 15,7 | 86,6 · 23,1 | 84,7 · 13,6 | 71,5 · 22,6 | 79 de 80 | 2 |
| dupla, ao acaso | 98,4 · 7,8 | 97,8 · 8,9 | 96,4 · 11,6 | 97,7 · 4,6 | 96,9 · 8,9 | 80 de 80 | 36 |
| dupla, combinando | 98,3 · 8,5 | 98,1 · 9,1 | 97,1 · 12,9 | 98,3 · 5,8 | 97,9 · 9,0 | 80 de 80 | 46 |

- **A dupla está fácil demais.** Com poderes, ela não reprovou em nenhuma das 160 lutas, e metade delas
  acaba com 99 ou mais. A última prova não aperta: 97 ou 98, contra 81 a 84 sozinho.
- **Já é assim sem carta nenhuma**: na oitava, a dupla passa em 15 de 16, e sozinho ninguém passa. Um
  acerto sofrido custa 2,4 pontos na dupla e 6 sozinho, antes do aperto (`Nota::PerdaPorJogador`).

**As conexões entre os dois não são a causa.** As mesmas lutas, com os mesmos cadernos, com elas e com
elas desligadas; só entram as provas em que já há alguma entre os dois:

| Piloto | Provas | Lutas | Com | Sem | Diferença |
|---|---|---|---|---|---|
| `esquiva` | 4 a 8 | 55 | 98,3 | 97,2 | +1,1 ± 0,4 |
| `segue` (não desvia) | 6 a 8 | 44 | 84,0 | 83,9 | +0,1 ± 1,5 |

- **Com o `esquiva`, a nota está perto do teto** e esconderia uma diferença maior; por isso o `segue`, que
  fica longe dele. Também com ele, a diferença cabe no erro.
- **Uma luta só engana**: a `d1_e6` da linha de base foi de 39,8 a 82,3 com o *backtracking*. Nestas 44, 21
  subiram mais de um ponto e 16 desceram.
- **Quantas são**: em 3000 semestres, 0,8 entre os dois por semestre ao acaso, e 1,6 para quem combina;
  45% e 26% não têm nenhuma.

**As classes, na oitava prova.** Nenhum par reprova nas dezesseis sementes:

| J1 e J2 | Nota · acertos sofridos | 99 ou mais | Tempo sob pressão |
|---|---|---|---|
| Ponto Extra e Ponto Extra | 99,3 ± 0,4 · 5,2 | 13 | 25% |
| defesa e campo | 99,1 ± 0,3 · 6,7 | 11 | 51% |
| campo e campo | 98,4 ± 0,5 · 11,7 | 8 | 44% |
| Ponto Extra e tiro | 98,1 ± 0,7 · 8,2 | 10 | 48% |
| defesa e defesa | 97,3 ± 1,1 · 6,3 | 9 | 61% |
| Ponto Extra e defesa | 97,0 ± 0,8 · 7,2 | 6 | 45% |
| tiro e tiro | 96,3 ± 0,9 · 13,1 | 5 | 61% |
| raspão e raspão | 95,6 ± 1,1 · 11,1 | 4 | 63% |

- **O Ponto Extra nos dois é o que mais esvazia a prova**: sob pressão em um quarto do tempo. Num só dos
  dois, a nota fica junto da dos outros pares.
- **Defesa nos dois** passa sem levar tiro em 4 das 16.

**Ajustes experimentados numa cópia à parte**, antes de escolher um. *Ganho*: tudo o que sobe a nota da
dupla, vezes 0,6. *Perda*: cada acerto sofrido, de 2,4 para 4 pontos. Sementes 1 a 8, a nota e quantas
passam:

| Quem | Prova | Hoje | Só a perda | Só o ganho | Os dois | Sozinho, nas mesmas sementes |
|---|---|---|---|---|---|---|
| sem poderes | 6 | 87,0 · 8 | 81,0 · 8 | 79,4 · 8 | 49,0 · 5 | 63,9 · 7 |
| sem poderes | 8 | 72,3 · 7 | 26,8 · 2 | 37,7 · 1 | 4,8 · 0 | 3,6 · 0 |
| ao acaso | 6 | 96,3 · 8 | — | 94,5 · 8 | 89,7 · 8 | 89,3 · 8 |
| ao acaso | 8 | 96,3 · 8 | 94,4 · 8 | 93,6 · 8 | 76,6 · 7 | 77,1 · 7 |
| combinando | 6 | 96,9 · 8 | 93,8 · 8 | 94,0 · 8 | 88,9 · 8 | 86,5 · 8 |
| combinando | 8 | 99,9 · 8 | 99,4 · 8 | 98,9 · 8 | 97,3 · 8 | 84,8 · 8 |

- **Os dois juntos põem a dupla que escolhe ao acaso onde está quem joga sozinho.** Quem combina ainda
  sobra na oitava.
- Cobrar por acerto sofrido o mesmo que sozinho (6 pontos), sem mexer no ganho, derruba quem não tem
  poderes (4,5 na oitava) e não alcança quem combina (98,8).

**O que a medida não diz**: os pilotos desviam bem e não se atrapalham. Uma dupla de verdade deve tirar
menos.

**O aperto da dupla.** O Nathan escolheu os dois juntos, da quarta prova em diante, no mesmo dia:
`"apertoDaDupla"` no `semestre.json`, `Ajuste::ComADupla` e `Nota::Conta::DefinirGanho`. Tudo o que sobe a
nota da dupla vale 60%, e cada acerto sofrido tira 4 pontos, e não 2,4, antes do aperto da prova. As provas
que faltavam, com ele no jogo, nas sementes 1 a 8 (a 6 e a 8 são as da tabela de cima; a oitava ao acaso foi
refeita no jogo e deu o mesmo):

| Quem | Prova 4 | Prova 5 | Prova 7 |
|---|---|---|---|
| dupla, sem poderes | 92,1 → 75,6 | 93,1 → 76,0 | 84,0 → 61,8 (2 reprovam) |
| dupla, ao acaso | 98,1 → 92,4 | 97,8 → 93,1 | 97,1 → 92,2 |
| dupla, combinando | 98,6 → 94,3 | 98,8 → 94,6 | 99,1 → 94,7 |
| sozinho, ao acaso | 92,1 | 91,4 | 87,0 |

- **Ao acaso, a dupla fica de 0 a 5 pontos de quem joga sozinho** nas cinco provas.
- **Sem carta nenhuma, ela fica abaixo de sozinho na quarta e na quinta** (87,4 e 88,5), e ainda passa.
- **A linha de base**: das cinco em dupla, as das provas 2 e 3 seguem idênticas, e as outras três foram
  regravadas. O `segue`, que não desvia, passa a zerar a `d1_e6` (82,3) e a `d7_e8` (65,8), como sozinho; a
  `d3_e4` vai de 92,1 a 74,1.
- **O recorde em dupla recomeça** (`"sequenciaDaDupla"`, a 5); o de quem joga sozinho segue na 4.

### 7.13 A classe Foco

Medida em 25/12/2026 (issue #67), com o piloto `esquiva`. Com um poder da classe no caderno, ele segura o
foco por 3,2 s e solta por 0,8 s, sem olhar o que está em volta (`PilotoDoAluno::SeguraOFoco`): é quem mais
paga pela lentidão. A oitava prova, com o aperto, nas sementes 1 a 16, com o caderno de quem sempre fica com
a carta da classe e, sem ela na mão, com a que mais fecha conexão:

| *Build* | Nota · acertos sofridos | Passam |
|---|---|---|
| sem poderes (7.11) | 2,1 ± 1,8 · 10,8 | 0 |
| Foco | 87,7 ± 3,2 · 8,2 | 16 |
| defesa | 86,6 ± 2,6 · 7,1 | 16 |
| campo | 85,6 ± 3,0 · 14,4 | 16 |
| Ponto Extra | 84,9 ± 3,3 · 10,5 | 16 |
| tiro | 82,1 ± 2,6 · 12,7 | 16 |
| quem procura conexão | 81,4 ± 3,0 · 12,2 | 16 |
| raspão | 75,6 ± 3,1 · 13,8 | 16 |

- **A classe fica junto das outras, na ponta de cima**, e a diferença para a defesa cabe no erro. É o que o
  pedido queria: a lentidão se paga, e não sobra.
- **A busca binária quase a tirou de lá.** Com um passo por segundo, ela apagava de 2100 a 3000 tiros por
  luta, e a nota ia a 100; com um a cada 2 s, ainda ia. Com um a cada 3 s, os sete semestres que a têm tiram
  88,2, e os nove sem ela, 87,4.

Cada carta sozinha, na sexta prova (a INF 221 ou a INF 425, difíceis), nas sementes 1 a 8. Sem carta nenhuma
o piloto tira 63,9 ± 9,7. Segurando o foco **sem ganhar nada com isso**, tira 30,5 ± 13,0: é quanto a lentidão
custa. Quando não passa ele tira zero, e o erro é grande.

| Carta | Nota | Contra o foco sem poder | Passam |
|---|---|---|---|
| lote | 79,9 ± 2,7 | +49,4 ± 11,0 | 8 |
| `JOIN` | 79,2 ± 3,1 | +48,7 ± 14,4 | 8 |
| recursão | 71,2 ± 11,0 | +40,7 ± 17,2 | 7 |
| palavra vazia | 70,4 ± 10,7 | +39,8 ± 11,8 | 7 |
| *mutex* | 61,7 ± 13,9 | +31,1 ± 13,8 | 6 |
| SIMD | 59,7 ± 13,6 | +29,2 ± 15,6 | 6 |
| *code freeze* | 59,5 ± 10,2 | +29,0 ± 14,3 | 5 |
| `while` | 53,7 ± 12,1 | +23,1 ± 11,1 | 5 |
| gerador | 48,8 ± 14,5 | +18,2 ± 12,0 | 5 |
| amostragem | 48,4 ± 14,3 | +17,9 ± 10,3 | 5 |
| *polling* | 47,5 ± 14,1 | +17,0 ± 10,7 | 5 |
| `sleep()` | 47,3 ± 14,1 | +16,7 ± 12,6 | 5 |
| busca binária | 45,2 ± 13,5 | +14,7 ± 10,8 | 5 |

- **Uma carta sozinha empata com não segurar o foco**: na média das treze, 59,4, contra 63,9 de quem anda
  solto o tempo todo (−4,5 ± 9,2). A partir da segunda, a classe ganha. As cinco últimas são as primeiras a
  olhar, se a primeira carta parecer fraca na mão.
- **O *code freeze* mudou por causa desta tabela.** Na primeira versão, os tiros a até 170 px andavam a 40%, e
  o piloto tirava 6,1 ± 5,6, menos do que com o foco sem poder: os tiros lentos se empilhavam em volta dele, o
  mesmo que a câmera lenta do *overclock* tinha mostrado (7.11). Apagar os que demoravam 2 s lá dentro não
  bastou (8,9 ± 3,7). Parar todos e quebrar no fim resolveu.
- **O que a medida não diz**: o piloto segura pelo relógio. Quem escolhe a hora, com o *mutex* ou o *code
  freeze* no aperto e o lote na folga, deve tirar mais de cada um.

### 7.14 A classe Foco, depois de jogada

O Nathan jogou com a recursão, o *polling*, o `JOIN` e mais uma carta, com o modo kernel fechado, e tirou mais
de 90 nas provas mais difíceis quase sem desviar: a classe protegia mais que vários poderes de defesa juntos
(issue #72). A 7.13 não mostrava isso, porque o piloto dela desvia, e para quem desvia a lentidão custa. Medida de
novo em 25/12/2026, com dois pilotos: o `segue`, que só acompanha o professor, e o `esquiva`. É a oitava prova,
com o aperto, nas sementes 1 a 6, e com o `--imortal`, para a luta não acabar quando a nota zera. Tiros levados a
cada 100 s, e a nota no fim:

| *Build* | Sem desviar | Desviando |
|---|---|---|
| sem poderes | 68,0 ± 3,0 · 3,3 | 17,5 ± 2,0 · 31,4 |
| três de defesa e a redundância (duas *builds*) | 49,4 ± 2,5 · 5,1 | 5,6 ± 0,8 · 80,5 |
| cinco de defesa e a redundância | 33,7 ± 4,4 · 18,9 | 0,3 ± 0,2 · 98,0 |
| a dele, antes | 22,6 ± 3,2 · 69,5 | 7,2 ± 0,7 · 88,1 |
| a dele, agora | 43,0 ± 2,5 · 12,4 | 10,8 ± 0,6 · 70,5 |
| a dele e a palavra vazia, antes | 16,1 ± 3,2 · 85,3 | 5,0 ± 0,6 · 94,1 |
| a dele e a palavra vazia, agora | 38,0 ± 2,2 · 20,0 | 10,8 ± 0,7 · 71,7 |

- **A queixa se confirma.** Sem desviar, três cartas da classe e o combo protegiam mais que cinco de defesa e o
  combo delas, e passavam em cinco das seis lutas. Agora ficam entre as três e as cinco, e não passam em
  nenhuma: a prova volta a pedir que o aluno desvie.
- **A espera do `JOIN` cresceu menos que a do *polling*** porque, das cartas dessa *build*, ele é o que mais ajuda
  quem desvia (7.13) e o que menos ajuda quem não. A cada 2 s, quem desvia caía para 54,7, e quem não desvia
  levava quase o mesmo (45,5). Com o *polling* a cada 3 s e a recursão a cada 0,8 s, a *build* ainda protegia como
  cinco de defesa (35,3).

Cada carta sozinha, na mesma prova, sem desviar: tiros levados a cada 100 s.

| Carta | Antes | Agora |
|---|---|---|
| recursão | 44,2 ± 1,4 | 50,7 ± 1,1 |
| *mutex* | 48,2 ± 2,5 | 51,5 ± 2,4 |
| *code freeze* | 49,0 ± 2,3 | 53,0 ± 2,3 |
| palavra vazia | 51,5 ± 2,3 | 55,0 ± 2,2 |
| *polling* | 49,8 ± 2,3 | 57,5 ± 2,3 |
| `JOIN` | 54,3 ± 2,8 | 57,7 ± 3,5 |
| busca binária | 54,2 ± 1,2 | 58,8 ± 1,6 |
| amostragem | 62,0 ± 2,1 | 61,2 ± 2,1 |
| `while` | 59,0 ± 2,8 | 61,7 ± 2,8 |
| SIMD, que não protege | 64,5 ± 2,7 | |
| as oito de defesa | de 60,8 (o ECC) a 66,3 (os testes) | |

- **Sozinha, uma carta da classe ainda protege mais que uma de defesa.** É de propósito: é o que paga a lentidão, e
  o `segue`, que não desvia, não a sente. As de defesa valem com o foco solto também.
- **A classe inteira continua junto das outras.** Refeita a conta da 7.13, com o mesmo piloto e os mesmos
  cadernos, ela foi de 87,7 ± 3,2 para 83,3 ± 2,9, e passa nas dezesseis: abaixo da defesa (86,6), do campo e do
  Ponto Extra, e acima do tiro, de quem procura conexão e do raspão.
- **O que a medida não diz**: uma pessoa fica entre os dois pilotos, e segura o foco quando quer, e não pelo
  relógio.

### 7.15 As builds completas, depois de jogadas

O Nathan sentiu o Foco e o Ponto Extra acima das outras: vinha um deles, e era obrigatório pegar. O pedido
(25/12/2026) é que fechar uma *build* de qualquer classe valha a pena, com as duas ou sem elas, sem mexer nas
batalhas. A medida é da *build* completa: quatro cartas sorteadas da classe, o combo dela e três de tiro,
defesa e campo, as mesmas três para todas em cada semente. As de dois combos têm três cartas de cada classe,
os dois combos e mais uma. É a oitava prova, com o aperto, nas sementes 1 a 16: a nota e quantas passam. Sem
desviar é o `segue` com `--imortal`; desviando, o `esquiva`.

| *Build* | Sem desviar, antes | Agora | Desviando, antes | Agora |
|---|---|---|---|---|
| Ponto Extra | 67,2 ± 5,4 · 13 | 43,3 ± 8,0 · 7 | 81,5 ± 2,0 · 16 | 73,5 ± 6,0 · 15 |
| campo | 39,2 ± 6,7 · 5 | 42,5 ± 7,7 · 7 | 71,6 ± 5,8 · 13 | 78,9 ± 2,4 · 16 |
| defesa | 15,7 ± 4,8 · 1 | 39,0 ± 6,7 · 6 | 77,8 ± 3,9 · 14 | 84,7 ± 3,1 · 16 |
| raspão | 35,9 ± 6,5 · 5 | 37,5 ± 6,8 · 6 | 77,2 ± 1,9 · 16 | 77,2 ± 3,8 · 15 |
| tiro (não mudou) | 44,6 ± 6,0 · 7 | | 77,0 ± 5,9 · 15 | |
| Foco (não mudou) | 35,2 ± 6,5 · 5 | | 68,2 ± 6,0 · 13 | |
| sem combo, de tudo um pouco | 23,6 ± 6,3 · 2 | | 69,6 ± 6,1 · 12 | |
| Foco e Ponto Extra | 80,5 ± 4,5 · 15 | 62,4 ± 7,5 · 11 | 82,1 ± 3,8 · 16 | 79,3 ± 3,5 · 15 |
| campo e raspão | | 57,3 ± 6,6 · 12 | | |
| tiro e campo | | 56,6 ± 7,4 · 12 | | |
| tiro e defesa | | 49,7 ± 6,2 · 10 | | |

- **O Ponto Extra sobrava, e o Foco sozinho não**: o que o *overflow* limpava, a tela toda com o triplo de
  estrelas, valia por qualquer outra classe para quem não desvia. Só o combo mudou: o dobro de estrelas, e
  220 px a mais na onda. As cartas da classe são as mesmas.
- **Os outros combos subiram**: a redundância desfaz mais um acerto a cada 20 s, e não só o primeiro da prova,
  e espelha a cada 3 s; a interrupção vem a cada 10 s, e não 12, e para o professor por 1,5 s; o *off-by-one*
  alarga a faixa em 40%, e não 25%, e solta até cinco Dúvidas por segundo, e não três.
- **Fechar combo vale**: as de um combo ficam entre 35 e 45 sem desviar, e as de dois, entre 50 e 62; quem pega
  de tudo um pouco, 24.
- **As classes fecham parecido**: em 3000 semestres, quem só quer uma delas a fecha em 67% (Ponto Extra) a 91%
  (tiro). O sorteio não favorece as duas novas.
- **A linha de base do semestre foi regravada**, com a autorização do Nathan: 13 das 47 lutas, só as que têm a
  divisão, o lote, o *overflow*, a redundância, a interrupção ou o *off-by-one*. As outras 34 saíram idênticas.
- **O que a medida não diz**: o piloto não busca estrela, não raspa de propósito e segura o foco pelo relógio.
  Diferenças de menos de uns 8 pontos cabem no erro. Se o Ponto Extra ainda sobrar na mão, o primeiro botão é o
  `Overflow::kNoGasto`; se faltar, também.

### 7.16 O aperto da segunda à quarta prova

O Nathan passou em Análise de Algoritmos (INF 332) sem prestar atenção no jogo, com cartas de Foco, e achou que
não devia (27/12/2026). O Foco não era a causa principal: na segunda prova, o `segue`, que não desvia de nada, já
passava nela sem poder nenhum. Medido em cada prova sozinha, sem poderes e com o caderno de quem sempre fica com a
carta de Foco: o `segue` nas sementes 1 a 12 e o `esquiva` nas 1 a 8. A nota média e quantas passam:

| Prova e aperto | `segue`, sem poderes | `segue`, Foco | `esquiva`, sem poderes | `esquiva`, Foco |
|---|---|---|---|---|
| 2, sem aperto | 50,8 ± 8,9 · 7 | 55,5 ± 9,6 · 8 | 97,3 ± 0,9 · 8 | 97,5 ± 1,2 · 8 |
| 2, aperto 1 | 43,8 ± 9,1 · 5 | 52,6 ± 9,3 · 9 | 94,3 ± 1,2 · 8 | 96,3 ± 1,3 · 8 |
| **2, aperto 2** | 33,0 ± 7,5 · 3 | 38,0 ± 8,9 · 5 | 95,0 ± 1,8 · 8 | 96,4 ± 1,6 · 8 |
| 2, aperto 3 | 24,8 ± 7,4 · 2 | 31,9 ± 8,9 · 4 | 96,2 ± 1,0 · 8 | 97,0 ± 1,4 · 8 |
| 3, sem aperto | 5,2 ± 5,2 · 1 | 31,6 ± 9,3 · 5 | 83,3 ± 1,7 · 8 | 87,4 ± 3,6 · 8 |
| **3, aperto 1** | 5,3 ± 3,7 · 0 | 15,2 ± 7,4 · 2 | 66,1 ± 11,9 · 6 | 86,3 ± 4,5 · 8 |
| 4, sem aperto | 6,7 ± 5,5 · 1 | 48,5 ± 9,1 · 8 | 89,0 ± 2,0 · 8 | 85,8 ± 2,7 · 8 |
| **4, aperto 1** | 1,7 ± 1,7 · 0 | 42,3 ± 9,5 · 6 | 80,4 ± 3,3 · 8 | 84,5 ± 3,0 · 8 |

- **A segunda pede dois graus**: com um só, quem não desvia e tem Foco passava do mesmo jeito. Quem desvia quase não
  sente. Só na INF 332, das oito lutas do `segue`, passam 2 sem poderes (eram 6) e 4 com Foco (eram 7).
- **Ela continua mais fácil que a terceira**, que tem o agravante e a fase extra.
- **Na quarta, o Foco ainda leva quem não desvia**: 6 de 12, contra nenhuma sem poderes.
- **O que a medida não diz**: o piloto está sempre embaixo do professor, e não conta as melhorias compradas.

### 7.17 O aperto da quinta à oitava prova

O Nathan pediu as provas 5 a 8 um pouco mais apertadas, sem ficarem impossíveis para quem não tem melhoria nenhuma
(27/12/2026). Medido com um grau a mais em cada uma, com o `esquiva`, que desvia bem, nas sementes 1 a 12, sem poderes e
com o caderno do piloto. Nenhuma melhoria comprada entra na conta. A nota média e quantas passam, de 12:

| Prova | Com as cartas, antes | Um grau a mais | Sem carta nenhuma, antes | Um grau a mais |
|---|---|---|---|---|
| 5 (1 → 2) | 90,0 ± 2,8 · 12 | 88,6 ± 1,6 · 12 | 86,7 ± 2,2 · 12 | 81,6 ± 2,9 · 12 |
| 6 (2 → 3) | 76,7 ± 7,8 · 11 | 62,0 ± 11,0 · 9 | 31,5 ± 11,4 · 5 | 31,2 ± 11,4 · 5 |
| 7 (2 → 3) | 85,9 ± 2,4 · 12 | 82,6 ± 3,1 · 12 | 53,9 ± 8,5 · 7 | 26,4 ± 10,0 · 4 |
| 8 (3 → 4) | 71,7 ± 8,2 · 10 | 77,9 ± 5,9 · 11 | 3,5 ± 2,4 · 0 | 0,0 ± 0,0 · 0 |

- **A quinta, a sétima e a oitava ganham um grau; a sexta fica como estava**, porque com o grau a mais era a que mais
  reprovava quem tem cartas (de 11 para 9).
- **Sem melhoria, dá**: com as cartas do semestre, o piloto passa em 10 ou mais das 12 em toda prova.
- **Sem carta nenhuma, a oitava já não passava antes** (0 de 12), e a sétima fica mais dura (de 7 para 4).
- **A prova final fica no aperto 3**, abaixo do da oitava, por escolha do Nathan: o mesmo piloto, com todas as
  melhorias, não passa nela em nenhuma das 12, com 3 ou com 4. O que a faz a mais difícil são as fases dela.
- **O que a medida não diz**: 12 lutas por linha são poucas, e a oitava subir de 10 para 11 cabe no erro.
