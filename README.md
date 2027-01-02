# DPI Bullet Hell

Um *bullet hell* em que o jogador é um aluno de Ciência da Computação da UFV e os
chefes são os professores do DPI. No lugar de vidas há uma **Nota**: os tiros do
aluno são **Dúvidas**, que sobem a nota quando chegam ao professor, e ser
atingido a derruba. Passar numa matéria é terminar a prova com 60 ou mais.

O jogo é escrito em C++20 com SDL2 e roda num **gabinete de fliperama de duas
posições** no departamento. Isso explica boa parte das decisões: tudo se joga com
manche e botões, o aluno se identifica pela matrícula, dá para jogar em dupla e as
notas viram ranking e planilha.

<p align="center">
  <img src="Documentacao/imagens/menu.png" width="32%" alt="O menu principal, com o título DPI Bullet Hell sobre a foto do corredor do departamento">
  <img src="Documentacao/imagens/mapa-do-curso.png" width="32%" alt="A seleção de fases: a grade do curso em losangos, da INF 110 ao TCC">
  <img src="Documentacao/imagens/prof-ricardo.png" width="32%" alt="A prova do Ricardo: palavras de bits atravessando portas lógicas">
</p>

Autor: Nathan da Silva Lopes. Esta é uma reescrita do
[projeto original](https://github.com/ufv-inf216/projeto-final-NathanLopes0), feito na
disciplina INF 216.

**Sumário:** [Baixar](#baixar) · [Como jogar](#como-jogar) · [A batalha](#a-batalha) ·
[A nota](#a-nota) · [Em dupla](#em-dupla) · [O curso](#o-curso) ·
[O que se conquista](#o-que-se-conquista) ·
[O Modo Semestre](#o-modo-semestre) · [Os professores](#os-professores) ·
[O visual](#o-visual) · [O que fica gravado](#o-que-fica-gravado) ·
[Para quem desenvolve](#para-quem-desenvolve) · [Versão Super Nintendo](#versão-super-nintendo) ·
[Licença](#licença)

---

## Baixar

| Sistema | Pacote |
|---|---|
| **Windows** | [`DPIBulletHellRe-windows.zip`](https://github.com/NathanLopes0/DPIBulletHellRe/releases/tag/teste-semestre) |
| **Linux** | [`DPIBulletHellRe-linux.tar.gz`](https://github.com/NathanLopes0/DPIBulletHellRe/releases/tag/linux-master) |
| **Mac** (chip Apple ou Intel) | [`DPIBulletHellRe-mac.zip`](https://github.com/NathanLopes0/DPIBulletHellRe/releases/tag/mac-master) |
| **Super Nintendo** | [`DPI-Bullet-Hell-SNES.sfc`](snes/rom/DPI-Bullet-Hell-SNES.sfc), uma versão à parte ([mais abaixo](#versão-super-nintendo)) |

É só descompactar e abrir. As versões de Windows e Linux saem sempre da `master` e **se
atualizam ao abrir**: se há uma versão nova, o jogo a baixa, troca os arquivos e abre de
novo, sem mexer nas fichas em `Saves/`. Sem internet, ele abre na versão que tem.

A do **Mac** também sai da `master`, mas não se atualiza sozinha: baixe de novo e troque o
aplicativo. Da primeira vez o macOS o bloqueia, porque ele não tem a assinatura paga da
Apple: feche o aviso e clique em **Abrir Mesmo Assim** em Ajustes do Sistema > Privacidade
e Segurança.

## Como jogar

### O painel

O jogo é feito para o painel do gabinete: **duas posições**, cada uma com manche e
quatro botões, mais o Start e o Select. **Toda tela funciona só com eles**, e o
rodapé de cada uma diz o que cada botão faz ali. No computador, o teclado faz as
vezes do painel:

| Painel | Jogador 1 | Jogador 2 | O que faz |
|---|---|---|---|
| **Manche** | setas | W A S D | move o aluno e escolhe nas telas |
| **Botão 1** | Espaço | F | lança Dúvidas (segurado, atira sem parar); confirma; digita |
| **Botão 2** | B | E | volta e apaga; na batalha, gasta um Ponto Extra |
| **Botão 3** | N | H | na criação da personagem, passa do objeto para a cor; na dificuldade, troca a personagem; na seleção, abre o boletim; entre as provas do Modo Semestre, abre os seus poderes em detalhe; na dupla, dá um sinal ao parceiro; no TCC, solta o poder do orientador; os dois juntos, no fim da dupla aprovada, fazem o toca aqui |
| **Botão 4 (foco)** | Shift | Q | segurado na batalha, o aluno anda na **metade da velocidade** e a hitbox (o círculo onde um tiro acerta de verdade, bem menor que o desenho) aparece, só enquanto ele segura; na seleção de fases, troca de aluno(s) |
| **Start** | P | T | pausa a batalha; na seleção de fases, volta ao menu principal (depois de um "Tem certeza?") |
| **Select** | O | R | abre as Opções em qualquer tela; na batalha, pausa antes de abrir |
| — | Enter, Esc, 0–9, Backspace | — | atalhos de teclado para quem desenvolve |

**Com um controle no computador**, a tela mostra os botões dele: os símbolos da PlayStation,
ou as letras do Xbox e da Nintendo. Cada jogador vê o aparelho em que mexeu por último.

> As setas **não são atalho do W A S D**: são o manche do jogador 1, e o W A S D é
> o do jogador 2.

### Uma partida, do começo ao fim

O menu principal tem **Modo Solo**, **Modo Dupla**, **Como Jogar** (o manual, em
seis páginas de tópicos curtos com imagens: a matéria, os botões, a vida no curso,
duas da dupla e as menções), o
**Ranking** e as **Opções**. Uma partida segue assim:

1. **A matrícula.** Cada aluno digita a sua no teclado da tela (o manche escolhe
   a tecla, o Botão 1 digita, o Botão 2 apaga) e confirma em **ENTRAR**. Se a
   matrícula já tem perfil, ele abre com a personagem de sempre; se não, o perfil
   nasce ali. A tecla **MODO VISITANTE** entra sem se identificar, e nada é gravado.
2. **A personagem.** Quem ainda não passou na INF 110 escolhe entre **Jogar
   agora** (uma personagem sorteada) e **Personalizar personagem**.
3. **A dificuldade**: Normal ou Difícil (mais abaixo). A escolha é da partida e
   não fica gravada: toda partida nova começa no Normal.
4. **O tutorial**, na primeira vez de uma matrícula (mais abaixo).
5. **A seleção de fases**, o mapa do curso, onde se escolhe a matéria.
6. **A batalha**, depois de uma tela de carregamento com o código, o nome e o
   professor da matéria. A luta só começa com tudo pronto.
7. **O resultado**, com **Voltar às matérias** (em foco) ou **Tentar de novo**.

**A personagem** é vista de costas, olhando para o professor, e é montada peça por
peça: **19 cabelos** em 16 cores, 9 tons de pele, 12 camisas, 10 calças e saias, 6
sapatos e 4 jeitos de carregar o material (ou nenhum), cada peça na cor que se
quiser. As listas andam em ordem: as peças da menor para a maior (do careca ao
cabelo longo, do short à saia longa, do chinelo à bota), o tom de pele do mais
claro ao mais escuro e as outras cores dos neutros para a roda de cores. A tela é
uma tabela, uma linha por parte, com o **objeto** numa coluna e a **cor** na
outra. O manche para cima e para baixo escolhe a linha, e para os lados percorre
as opções ("3 de 19"). O **Botão 3** passa do objeto para a cor e volta, e a
própria linha ensina isso: entre as duas colunas fica o disco do botão 3, que
pisca até ele ser usado, e a célula de destino aparece tracejada. A personagem só
é gravada no botão **CONFIRMAR**. Quem já tem perfil troca a personagem quando
quiser: na tela de dificuldade, com o Botão 3, ou no boletim, com o manche para
cima. Quem passa no **TCC** se forma e ganha o **capelo** para sempre, por cima de
qualquer cabelo.

<p align="center">
  <img src="Documentacao/imagens/personagem.png" width="49%" alt="A criação de personagem: a tabela de objeto e cor, com o disco do botão 3 entre as colunas">
  <img src="Documentacao/imagens/tutorial.png" width="49%" alt="O tutorial: o manche e o botão 1 desenhados em cima do aluno">
</p>

**O tutorial** é a **INF 191 — Introdução à Ciência da Computação**, com o Prof.
Silva, um professor genérico de óculos e gravata. Dura pouco mais de um minuto, e
menos para quem já joga bem: cada etapa acaba quando o aluno mostra o que ela
ensina. Fora o letreiro do começo e o do fim, **não tem uma palavra**: o manche
aparece desenhado acima do aluno apontando para cada lado (desviar); o Botão 1,
sendo segurado, com uma linha tracejada até o professor (atirar); um "+" verde voa
até a nota a cada acerto, e um "−" vermelho a cada tiro levado; o Botão 4 aparece
nos anéis lentos (o foco); e o Ponto Extra cai acima do aluno, com o Botão 2
piscando no meio de uma chuva cheia. Fora do gabinete, a tecla de cada botão
aparece numa plaquinha. Ninguém reprova (a nota não desce de 15), e a INF 191 não
conta em lugar nenhum do curso. Depois dele vem a página das **menções** do Como
Jogar, e então as matérias. A dupla tem um tutorial próprio (em
[Em dupla](#em-dupla)).

**O resultado** mostra a nota, se ela bateu o recorde, as fases limpas, os
acertos sofridos e o que a luta deu: menções novas, o lugar na prova da semana e o
rival que ficou para trás. Quem reprovou vê a
**devolutiva**, como numa prova corrigida: a fase em que a nota mais caiu, quanto
ela custou e o desenho do que mais acertou o aluno. Quem passa no TCC vê antes a
**formatura**: atravessa as Quatro Pilastras da UFV e, do outro lado, recebe o
capelo e o diploma dos professores das matérias em que já passou, que comemoram
junto. São cinco segundos, e o Botão 1 pula; o resultado abre por cima da festa,
com o título **FORMADE!** na primeira vez. O menu só aceita o botão depois de um
instante, para o tiro que estava apertado não escolher sozinho; no gabinete, sem
ninguém escolher em 20 segundos, ele volta às matérias.

<p align="center">
  <img src="Documentacao/imagens/resultado.png" width="49%" alt="A tela de resultado: aprovade, a nota final e as menções novas">
  <img src="Documentacao/imagens/dificil.png" width="49%" alt="Uma prova no Difícil, com o selo DIFÍCIL na ponta da faixa da nota">
</p>

**Normal e Difícil.** O Normal são as fases como foram medidas. O **Difícil** é um
degrau acima para quem já tira 100, dentro da mesma ideia de cada professor (mais
tokens, leques mais largos, relógios mais curtos), medido para reprovar quem só
persegue o professor sem desviar. E quase não há respiro depois de um acerto: no
Normal o aluno pisca 1,2 s sem levar outro tiro; no Difícil, 0,4 s. A nota vale o
mesmo nos dois, e a batalha no Difícil mostra o selo **DIFÍCIL** na faixa da nota.

**Na seleção de fases**, o Botão 4 passa a vez: a tela **TROCAR ALUNO(S)**
pergunta se quem vem joga sozinho ou em dupla e segue para a matrícula, sem voltar
ao menu. Num gabinete com fila, quem acabou de jogar deixa o próximo entrar na
hora. Ao voltar de uma batalha, o cursor fica na última matéria escolhida.

**As Opções** (do menu, da pausa da batalha, ou do Select em qualquer tela de menu e na luta) têm o volume da
música e o dos efeitos, a tela cheia (só no computador; nela o cursor do mouse some) e o submenu
**Acessibilidade**, com o **daltonismo** e os **menos flashes e tremor**. O daltonismo tem três tipos: deuteranopia, protanopia ou tritanopia. Ligado, o jogo ajusta
todas as cores — imagens, linhas, caixas e texto — para aquela visão (a simulação
de Machado, Oliveira e Fernandes e a correção de Fidaner), e o contorno de quem o tiro
derruba vira um anel solto do desenho, branco para quem não vê o vermelho. Com **menos
flashes e tremor**, a tela não treme, os clarões ficam fracos, nada pisca mais de duas vezes por
segundo e o aluno protegido fica transparente em vez de piscar; a luta é a mesma. As opções são da
máquina, e não do aluno.

**Parado no menu**, o gabinete entra na tela de atração, que reveza cartazes: a
chamada, os melhores do curso (no Normal, no Difícil e em dupla, cada um com a sua
personagem) e o **mural dos formados**, de capelo, com a data em que passaram.

## A batalha

O tiro do aluno é uma **Dúvida**: um balão de fala com um **?**, azul no jogador 1
e laranja no jogador 2. Quando ela acerta o professor, o **?** vira um **!** que
sobe e some: a dúvida foi respondida. Quando o professor está **blindado** (o
escudo do Hugo, um cadeado da dupla), o balão **murcha e fica cinza**: a pergunta
não foi ouvida e não vale nota.

Alguns projéteis o tiro **destrói**: os workers do Elixir, os agentes do Júlio, os
blocos da pilha do Salles, as moedas do troco do Arroyo... Todos têm o mesmo sinal,
um **contorno vermelho** em volta do desenho. Sem contorno, o tiro passa direto.

**O Ponto Extra.** A cada uns 80 acertos no professor cai uma estrela, e quem a
pega guarda um Ponto Extra (até três). Gasto com o Botão 2, uma **onda dourada**
sai do aluno e desfaz os tiros do professor por onde passa; o aluno fica 1,5 s sem
atirar e, em troca, ganha a nota que ganharia acertando todos os tiros desse
tempo. Em dupla ele vira um presente para o parceiro ([Em dupla](#em-dupla)).

**A pausa** (Start, ou Esc no computador) tem Continuar, Opções, Recomeçar a fase e
Sair da fase sem registrar a nota. A batalha também pausa sozinha quando a janela
perde o foco; no gabinete, a pausa esquecida volta ao menu. Ao continuar, uma
contagem **3, 2, 1** dá tempo de achar o aluno no meio dos tiros.

**A tela da batalha conta o que acontece sem texto:**

- **as bordas do campo** são onde o aluno para: dois trilhos dos lados e a faixa
  da nota embaixo. A parede acende quando ele chega perto;
- **onde está o professor**, na horizontal: um brilho vermelho na borda de baixo,
  com um "prof" pequeno embaixo de cada corpo dele, para saber em que coluna ele
  está sem tirar o olho do aluno;
- **o tempo da fase** é a ampulheta colada no professor: a areia cai, pulsa em
  vermelho nos últimos 3 segundos e a ampulheta vira meia volta na fase seguinte;
- **o quadro de giz** no canto diz o que a parte da prova é ("Pilha: LIFO",
  "temperatura = 0,8"), e o apagador passa quando o texto troca;
- **o campo pisca pelas bordas** a cada acontecimento: vermelho no acerto sofrido,
  ouro no Ponto Extra, lilás na troca de fase;
- **cada tiro responde**: uma faísca no acerto no professor, uma explosão no
  projétil derrubado, um anel vermelho em quem é acertado, um dourado em quem pega
  uma estrela e três riscos azuis quando um tiro passa raspando.

O fundo do campo é um caderno quadriculado no escuro, para os tiros saltarem aos
olhos. Na abertura e a cada troca de fase, um desenho da matéria aparece sem foco e
some antes de a luta esquentar. Quando chega a prova final, o fundo esquenta para o
vermelho escuro e fica assim até o fim.

## A nota

Toda prova começa em **40**, mesmo para quem já foi bem na matéria (a nota
anterior fica guardada na ficha, mas não é o ponto de partida). Cada professor tem
**três fases de 20 segundos** (as etapas do TCC duram 30), e o fim da terceira
decide: abaixo de 40 reprova, e com 60 ou mais aprova. Entre 40 e 59, vem a **fase
final**, o exame, a última chance de passar. Quem termina com **100** também a joga:
é o **teste final**.

A **barra da nota**, na base da tela, tem duas marcas: a âmbar no 40 (o exame) e a
verde no 60 (a aprovação). Ela corre atrás da nota em vez de saltar: um acerto
sofrido deixa um **rastro vermelho** do que foi perdido, e a barra sacode; a nota
que sobe dá um clarão. Abaixo do 40 a moldura pulsa em vermelho, e no 100 a barra
inteira fica dourada, com raiozinhos passando por ela. No terceiro acerto sofrido,
quando o 100 deixa de ser possível, um "100" dourado se quebra em cima da ponta da barra.

- **Subir até 60 é fácil**: 43 acertos. Acima disso cada ponto custa mais que o
  anterior, e a nota cheia sai por **301 acertos**. Uma batalha de 60 segundos tem
  tempo para uns 500 tiros. O ganho de cada acerto acompanha a duração das fases:
  a nota sobe por segundo o mesmo que subia quando as fases tinham 17 segundos.
  Apesar de ser possível, ainda estou achando difícil, porque é necessário seguir
  o professor, que em alguns movimentos é mais rápido. Talvez eu diminua esse
  número depois de receber feedback externo.
- **Cada acerto sofrido tira 6 pontos**, e **quem é atingido três vezes para em
  99,99**, por mais tempo que fique em tela. O 100 quer dizer "subiu a curva
  inteira e quase não foi atingido", e por isso as notas têm duas casas decimais.
- **Uma fase sem levar acerto** paga um bônus.
- **Arriscar compensa.** A Dúvida lançada perto do professor vale mais: de 1 vez,
  a 470 px dele ou mais, até **1,5 vez**, a 170 px ou menos. A partir de 1,35 a
  resposta sobe com dois pontos de exclamação dourados (**!!**), a nota ganha de perto
  se soma num número ao lado do professor ("+4.5 DE PERTO"), a ponta da barra da nota
  acende em dourado e um som fica mais agudo a cada tantos pontos. Encostar no professor
  continua derrubando a nota.
- **O raspão.** O projétil que passa raspando sem acertar paga um terço de um
  acerto, com três riscos azuis na borda do aluno. Cada projétil vale um raspão só.
- **A nota extra.** A nota para em 100, mas a prova continua contando por trás: o
  que o aluno ganharia acima da nota cheia vira a **nota extra**, e cada acerto
  sofrido tira dela o mesmo que tiraria da nota. Ela não muda a aprovação, as
  menções nem a medalha: só desempata os 100 no ranking ("+37.5").

**O ajuste automático de dificuldade.** Quem vem reprovando numa matéria que ainda
não passou ganha, sem aviso, uma prova um pouco mais leve: a cada **duas
reprovações seguidas**, um degrau, até dois. Cada degrau deixa os tiros do
professor **6% mais lentos** e tira **15% a menos** da nota por acerto sofrido.
Aprovar zera a conta. Só vale no Normal (no Difícil o aluno escolheu o desafio), e
na dupla vale o menor degrau dos dois. É o canal de *flow* de Csikszentmihalyi:
desafio demais para a habilidade vira ansiedade, e a prova volta devagar para
dentro do canal.

**Cada luta é outra.** Toda batalha sorteia uma semente, e cada professor tira
dela o que varia **dentro do conceito de cada fase**: a ordem das portas lógicas
do Ricardo, a temperatura de cada etapa do Júlio, o *planning poker* das sprints da
Maria Lúcia, a fita da máquina de Turing do Vladimir. O conceito é o mesmo em toda
luta; muda o exemplo, como numa lista de exercícios em que cada aluno pega outros
números. Decorar o padrão não serve.

## Em dupla

<p align="center">
  <img src="Documentacao/imagens/dupla-cadeado.png" width="45%" alt="O cadeado duplo em volta do Salles, metade azul e metade laranja">
  <img src="Documentacao/imagens/resultado-dupla.png" width="45%" alt="O resultado da dupla aprovada, com os dois avatares e o título de cada aluno">
</p>

No **Modo Dupla** cada aluno se identifica, os dois jogam a mesma batalha e a
**nota é uma só, da dupla**. O que um jogador causa sozinho (o acerto no
professor, o acerto sofrido, o Ponto Extra) é dividido entre os dois, e o que a
dupla conquista junta, como o bônus de fase limpa, vale inteiro. A dupla é
levemente mais fácil que o solo, de propósito. Uma matéria só abre para a dupla
se estiver aberta para **os dois**, e o cartão da matéria diz quem ainda falta
("J2 precisa passar em INF 110"). As decisões do modo, e o porquê de cada uma,
estão em `Documentacao/requisitos-coop.md` e `requisitos-coop-2.md`.

**Quem é visado e quem cobre.** Os ataques mirados vão em **quem mais acerta o
professor** (um **v** vermelho em cima do aluno avisa), e, quando os dois acertam
parecido, ele reveza. O outro fica livre para **cobrir**: derrubar um projétil que
ia no parceiro vale inteiro, como a fase limpa. Para isso se ver, o projétil
destrutível que vai num aluno **brilha na cor dele**. Quem foi coberto solta uma
**joinha** na cor de quem cobriu: o valeu.

**O Ponto Extra é do outro.** Em vez de limpar a tela, um feixe sai de quem o
gastou e dá ao parceiro um **escudo** que destrói os projéteis do chefe por três
segundos, e quem gastou segue atirando. Ao gastar, o Ponto Extra do parceiro
**acende**: um anel dourado que se fecha em 1,2 s, com o Botão 2 desenhado. Se ele
responder a tempo, é a **sincronia**: além dos dois escudos, a onda dourada do
solo sai do meio dos dois.

**O que a dupla faz junta** (a parte 2 do modo, depois da coleta no gabinete):

| Mecânica | Como funciona |
|---|---|
| **O sinal** | O Botão 3 solta um anel na cor do aluno e um som curto, para chamar o parceiro sem tirar o olho do campo |
| **A turma** | A até 70 px um do outro, os dois perguntam como turma: cada Dúvida sai maior, com as duas cores, e vale **1,5 vez** |
| **O fio da explicação** | Com os dois segurando o foco a até 300 px, uma linha liga os dois, e a questão de contorno vermelho que a cruza é desfeita — o contorno quer dizer o mesmo em toda fase: o tiro desfaz, e o fio também. Em toda fase, na dupla, parte do que o professor lança tem o contorno — o que no assunto da aula é sobra, ruído ou erro, vindo em fileira, cortina ou anel —, sem aviso: a dupla descobre sozinha que o fio limpa o caminho e enche o medidor |
| **O branco** | Quem erra três questões em seis segundos dá branco: fica cinza, com uma nuvem de "?", e não pergunta por até 6 s. O parceiro que **encosta nele** por 0,8 s explica a matéria e acaba com o branco; dois de branco juntos se lembram em 2 s |
| **O cadeado duplo** | O professor para e se fecha num cadeado de duas metades, cada uma na cor de um aluno, que só abre com as Dúvidas do dono: oito marcas cada (doze no Difícil), em 8 s |
| **O professor sem resposta** | Cadeado aberto: por 5 s, cada Dúvida vale o **dobro**, com um "×2" ao lado dele |
| **O medidor da dupla** | Cada ajuda enche um lado de uma barra fina, acima da nota, com um "+" que voa até ela. Cheia, vem o **estudo em grupo**: a onda dourada do meio dos dois, um Ponto Extra para cada e 6 s de Dúvidas valendo o dobro |

O cadeado fecha sempre na primeira fase e, em metade das provas, na terceira, no
instante sorteado da semente; não fecha no TCC, na INF 216 nem no tutorial.

**O tutorial da dupla.** A primeira partida de uma dupla em que nenhum dos dois o
fez passa por ele, sem palavras, com o Prof. Silva: o presente do Ponto Extra, a
resposta, o branco, o fio, o cadeado e, no fim, a festa (o medidor
cheio e o toca aqui). Cada etapa acaba quando a dupla mostra o que ela ensina.

**No resultado**, cada aluno ganha um **título** pelo que mais fez (**quem mais
cobriu**, **quem mais perguntou** ou **quem mais desviou**) e a parte dele:
acertos no professor, coberturas e acertos sofridos. Os títulos nunca se repetem
e nunca são uma posição: quem não está à frente em nada ganha o que fez, como "fez
12 perguntas". Na **dupla aprovada**, os dois avatares ficam dos lados do título,
e os dois apertando o **Botão 3 juntos** fazem o **toca aqui**: os avatares pulam, o
título estoura em dourado e se ouve uma palma.

## O curso

<p align="center">
  <img src="Documentacao/imagens/mapa-do-curso.png" width="49%" alt="O mapa do curso, com as matérias aprovadas em verde e a prova da semana marcada">
  <img src="Documentacao/imagens/optativa.png" width="49%" alt="A ala das optativas, com o painel do que a INF 425 pede: as menções que o aluno já tem e as que faltam">
</p>

As matérias formam uma grade, e cada uma abre conforme o que já foi aprovado. Na
seleção de fases cada matéria é um losango em pixel art, verde quando o aluno já passou
nela, com a maior nota embaixo. Ao trocar de matéria, um risco de luz corre de uma à
outra, e o caminho até o que a nova abre fica aceso: a trancada diz quanto falta ("TCC
0 de 2"). Quem escolhe uma leva um carimbo de MATRICULADE antes da batalha.

| Coluna | Matérias | Abre quando |
|---|---|---|
| 0 | INF 110 — Programação 1 *(André)* | sempre |
| 1 | INF 213 — Estruturas de Dados *(Salles)* | INF 110 aprovada |
| 2 | INF 250 — Organização de Computadores *(Ricardo)*, INF 220 — Banco de Dados *(Thiago)*, INF 340 — Linguagens de Programação *(Luizinho)*, INF 331 — Linguagens Formais e Autômatos *(Vladimir)*, INF 332 — Projeto e Análise de Algoritmos *(Arroyo)* | INF 213 aprovada |
| 3 | INF 420 — Inteligência Artificial *(Júlio)*, INF 221 — Engenharia de Software *(Maria Lúcia)*, INF 321 — Programação Web *(Lucas)*, INF 310 — Programação Concorrente e Distribuída *(Vitor)*, INF 451 — Sistemas Operacionais *(Goulart)* | 2 aprovações na coluna 2 |
| 4 | TCC — Trabalho de Conclusão de Curso *(Hugo)* | 2 aprovações na coluna 3 |
| optativa | INF 425 — Ciência de Dados *(Daniel)* | INF 213, 5 menções de ouro, 3 "prestando atenção" e 1 no Difícil |
| optativa | INF 429 — Visão Computacional *(Michel)* | INF 213, 4 menções de ouro, 3 "sentar na frente" e 2 no Difícil |
| optativa | INF 491 — Tópicos Especiais, Bioinformática *(Sabrina)* | INF 213, 3 menções de ouro, 3 no Difícil, 2 "prestando atenção" e 2 "sentar na frente" |
| optativa | INF 281 — Pesquisa Operacional 2 *(Mauro)* | INF 213, 2 menções de ouro, 1 "prestando atenção" e 1 "sentar na frente" |
| secreta | INF 216 — Projeto e Implementação de Jogos Digitais *(Lucas Ferreira)* | **não aparece** até o aluno ter 10 matérias aprovadas no Difícil e 6 com a nota cheia |

Quem decide tudo isso é `Assets/materias.json`: a ordem, as regras de
desbloqueio, o professor e qual chefe atende cada matéria. A coluna de cada uma sai
dos pré-requisitos dela, e a grade se ajeita sozinha quando entra uma matéria nova.
Não há lista de matérias no C++.

**As optativas** ficam numa ala à direita da grade: com o cursor passando do TCC, a
seleção desliza até ela. São **mais difíceis** que as obrigatórias e pedem **menções** além das aprovações: o painel ao lado do cartão mostra o que falta, item por item, explica
os desafios que ela pede ("prestando atenção", "sentar na frente"), e
a optativa abre sozinha com o último. Cada uma puxa para um jeito de jogar (a
precisão, o de perto, o Difícil), e nenhuma é "a próxima" da outra. No dia em que ela
abre há uma festinha: o cursor vai até o losango, que pula e solta faíscas douradas. O
prêmio é um **orientador novo** no TCC.

**A optativa secreta.** A INF 216 nem aparece, nem no mapa nem no boletim, até a
regra estar cumprida. Mas os números do jogo **a contam desde o começo** ("Aprovadas:
N de 18"), e quem conta os losangos acha 17: a conta não fecha de propósito. A luta
que cumpre a regra leva a uma **revelação**: a tela escurece, quadradinhos dourados
giram em espiral, tudo estoura num clarão e o losango da INF 216 nasce no meio da
tela, com **"MATÉRIA SECRETA DESBLOQUEADA!"**. Depois disso o cartão dela na seleção
vira um fliperama em néon, com linhas de varredura, *glitch*, **CHEFE SECRETO** e
**NOVO DESAFIANTE!**, e a batalha tem música própria.

**O código secreto.** No menu inicial, **cima, cima, baixo, baixo, esquerda,
direita, esquerda, direita, B, A** (no gabinete, o B é o Botão 2 e o A o Botão 1)
abre um atalho: na partida seguinte, a INF 216 aparece assim que o aluno passa na
INF 213, sem a regra. Vale para uma partida só.

## O que se conquista

<p align="center">
  <img src="Documentacao/imagens/boletim.png" width="49%" alt="O boletim do semestre: as matérias período a período, as notas, a situação e as menções">
  <img src="Documentacao/imagens/horas.png" width="49%" alt="A tela das horas complementares: as cinco melhorias do Modo Semestre, o nível de cada uma e o preço do próximo">
  <br>
  <img src="Documentacao/imagens/cosmeticos.png" width="60%" alt="A loja de cosméticos: o aluno no provador com uma bandeja do RU na cabeça e a vaca do doce de leite atrás, a plateia de vacas dos lados e a barra da nota coberta de doce de leite, e o começo da grade de cosméticos, com o preço em horas">
</p>

**As menções.** Passar abre a matéria seguinte; as menções são o que ainda há para
buscar depois disso. São sete selos por matéria: **B** bronze (aprovação), **P**
prata (80), **O** ouro (90), **100** nota cheia, **D** aprovado no Difícil, **2**
aprovado em dupla e **T** (o professor daquela matéria orientou um TCC seu
aprovado; o TCC não tem este). E quatro **desafios**, passar jogando de outro
jeito: **Q** quietinhe da turma, sem fazer nenhuma pergunta; **I** intocável, sem
ser acertado; **A** prestando atenção, com Dúvidas que não erram (até 3 erros a cada 10); e
**F** sentar na frente, com metade dos acertos feitos de perto. São onze selos por
matéria e **197 no curso**. Os selos são pixel art pintada por código (moeda para as
notas, placa para o Difícil, a dupla e o TCC, escudo para os desafios), e quem tira
**100 no Difícil** ganha ainda uma **medalha de ouro** com fita no cartão da
matéria.

**O boletim** (Botão 3 na seleção de fases) mostra as matérias período a período:
a melhor nota, a situação (aprovade, reprovade, a cursar ou fechada), quantas
provas foram feitas, o **CR** (a média das melhores notas), as menções e a posição
no curso. Do boletim, o Botão 3 leva ao ranking da matéria.

**A prova da semana.** Toda semana, de segunda a domingo, uma matéria obrigatória é
a prova da semana, e quem a joga enfrenta **a mesma prova**: a mesma semente, a
mesma ordem, os mesmos números. A nota entra num ranking que só vale até domingo, um
por modo e por dificuldade, e o mapa marca a matéria com um selo dourado.

**O rival da turma.** O cartão da matéria mostra quem está logo acima do aluno no
ranking dela e quanto falta para passá-lo ("Rival: 90112 (2º) · faltam 2.41"). No
resultado, uma linha diz quem a nota passou, ou quanto faltou, se ficou a menos de 5
pontos.

**O ranking** (do menu, a média do curso; do boletim, a matéria em foco) tem
**quatro listas**: Normal, Difícil, Normal em dupla e Difícil em dupla. Cada nível
tem o seu topo. O do curso ganha mais duas, **Semestre** e **Semestre em dupla**, quando
alguém libera o Modo Semestre. Cada linha traz a personagem do aluno, de capelo para quem
já se formou, e as matrículas dos **outros** alunos aparecem com os dois últimos dígitos
borrados. A matrícula **1**, de quem desenvolve o jogo, fica fora de todos os rankings,
sozinha ou em dupla.

## O Modo Semestre

<p align="center">
  <img src="Documentacao/imagens/semestre-entrada.png" width="49%" alt="A tela da dificuldade com a faixa do Modo Semestre: as oito provas em fila até o capelo, e embaixo o botão das horas complementares">
  <img src="Documentacao/imagens/semestre.png" width="49%" alt="A tela entre as provas: as oito matérias do semestre, três já aprovadas e a quarta, a INF 310, marcada como a próxima">
  <br>
  <img src="Documentacao/imagens/semestre-escolha.png" width="49%" alt="A escolha depois da INF 310: as cartas fork(), deadlock e condição de corrida, cada uma com a prévia animada, a classe e o botão de trocar">
  <img src="Documentacao/imagens/semestre-luta.png" width="49%" alt="A sétima prova do semestre, a da Maria Lúcia: Dúvidas que se ramificam como uma árvore de busca, e a grade do canto com as notas e a recarga dos poderes">
</p>

Quem passa no TCC abre uma terceira resposta na tela da dificuldade: um
semestre inteiro de uma vez, **oito provas seguidas**, sorteadas das mais fáceis às
optativas, cada uma mais apertada que a anterior. A cada aprovação o aluno escolhe **um
de três poderes** da matéria em que acabou de passar, e eles se juntam em combos e
conexões; embaixo de cada carta há um botão para trocá-la por outra. Em dupla, as conexões
valem também entre os dois: uma carta de cada um, e a escolha vira conversa. Reprovar encerra o
semestre, e o próximo começa do zero, com outras provas. As notas dele não mexem no curso:
o semestre tem o recorde e o ranking dele. Na tela entre as provas dá para sair, ou fechar o
jogo, e continuar depois da mesma prova; no meio de uma, não.

**Os poderes** são conceitos do curso: a árvore de busca ramifica as Dúvidas, o `ROLLBACK`
desfaz o acerto sofrido, o `fork()` põe em campo uma cópia do aluno. São sete em cada uma das
treze matérias que dão carta, 91 ao todo, e agem sozinhos. O semestre começa **sem o Ponto Extra e
sem o Modo Foco**: o primeiro poder de cada uma dessas classes devolve o botão. Três poderes
da mesma classe fecham o **combo** dela:

| Classe | O que os poderes fazem | O combo |
|---|---|---|
| **Tiro** | mudam as Dúvidas ou lançam mais | **linkagem**: os poderes de tiro agem juntos numa Dúvida grande e lenta, o `a.out` |
| **Defesa** | barram, apagam ou desfazem o que chega no aluno | **redundância**: o poder que serviu recarrega outro, e um acerto sofrido é desfeito de tempos em tempos |
| **Campo** | mexem nos tiros do professor, ou nele | **interrupção**: o professor para, e os poderes de campo agem juntos |
| **Raspão** | contam os tiros que passam rente | ***off-by-one***: a conta começa em 1, a faixa do raspão cresce, e cada um solta uma Dúvida |
| **Ponto Extra** | mudam as estrelas e o que gastá-las faz | ***overflow***: o professor solta o dobro, e a que não cabe no bolso estoura em volta do aluno |
| **Foco** | agem enquanto o aluno segura o foco, ou quando ele solta | **modo kernel**: segurar o foco quase não deixa mais lento |

As **conexões** são pares de poderes que mudam um ao outro, 65 ao todo, e se ativam sozinhas
quando o aluno tem os dois. Do outro lado, a prova também aperta: da terceira em diante o
professor ganha fases extras e ataques a mais, e nas quatro últimas os tiros correm mais.

**As menções do semestre** são catorze, à parte das matérias: concluir com CR de 90 para cima,
com um aprendizado só ou recusando todas as cartas, em dupla, com três conexões ativas... A
**Turma Fechada** (fechar um combo) tem uma versão dourada, para quem fecha os seis. Cada uma é
um **broche** no boletim, e o aluno escolhe um para levar ao lado do nome.

**As horas complementares** são o que fica de um semestre para o outro. Cada prova rende
conforme a nota: 5 h com 90 ou mais, 4 h de 70 a 89 e 3 h de 60 a 69 (a primeira, 3, 2 e 2 h). A
reprovada rende 1 h, menos com a nota zerada: perder de propósito não rende nada. Três provas
aprovadas já pagam o nível 1 de qualquer melhoria. As horas se
gastam embaixo da faixa do Modo Semestre, em cinco melhorias de três níveis, que ficam na
ficha de cada aluno e só valem ali:

| Melhoria | Nível 1 (8 h) | Nível 2 (16 h) | Nível 3 (32 h) |
|---|---|---|---|
| **Monitoria** | 1 troca de carta a mais por semestre | 2 trocas | 3 trocas |
| **Prova Substitutiva** | refaz uma prova reprovada, uma vez por semestre, até a 4ª | até a 6ª | qualquer uma |
| **Bolsa de Pesquisa** | cada Dúvida respondida vale 4% a mais | 8% | 12% |
| **Atestado** | o primeiro acerto sofrido em cada prova não tira nota | os 2 primeiros | os 3 primeiros |
| **Veterane** | começa com um poder, escolhido entre 2 cartas | entre 3 cartas | dois poderes |

**Os cosméticos** ficam na vitrine, que o botão embaixo das melhorias abre: só aparência, e valem em todas
as provas do jogo. São 98, de 1 a 50 h. O aluno usa um de cada tipo ao mesmo tempo, e o
provador mostra como fica antes de comprar:

| | Para começar | Para juntar | De luxo |
|---|---|---|---|
| **Cabeça** | Bandeja do RU, Pato de Borracha | Tela Azul, Lata do Recorde | As Quatro Pilastras |
| **Mascote** | Capivara Veterana, Bug de Estimação | Cigarra do Recanto, Vaca do Doce de Leite | Capivarão, Piscina do DCE |
| **Dúvida** | Pão de Queijo, E-mail das 3h58 | Pastel do Vitamina Silva, Queijo Minas | Vaga em Turma Lotada |
| **Rastro** | Cafezinho do DCE, Craque do Intervalo | Pingos de Doce de Leite, Contas da Final | Memórias da Nico Lopes |
| **Fala** | Fome de RU, Isso Cai na Prova? | Mineirês Fluente, Coach de Palco | Discurso de Formatura |
| **Moldura**, em volta do campo | Varal da República, A Fila Deu a Volta | Plateia de Vacas, Arraiá do Fim do Período | Entre as Quatro Pilastras |
| **Barra**, a da nota | Barra de Cereal, Barra de Rolagem | Barra de Chocolate, Barra de Vida | Barra de Ouro |

## Os professores

Cada professor tem uma identidade de ataque própria, e cada fase é um assunto da
matéria dele. O quadro de giz diz o título da fase; o resto se lê no campo.

### André — INF 110

<img src="Documentacao/imagens/prof-andre.png" width="480" alt="A prova do André: o vetor no chão e os balões do BOCA subindo de cada casa">

Programação 1, um conceito por fase, e os balões do BOCA. Na primeira, o
fluxograma do `if`: balões numerados descem até o losango e seguem pelo ramo que a
condição escolhe; depois vêm o `else if`, o `switch` sem `break` caindo de case em
case e a pegadinha `if (n = 0)`. Na segunda, o chão vira o vetor `v[0..11]`, e de
cada casa por onde o `i` do laço passa sobe um cacho de balões; o `i <= 12` estoura
em *segmentation fault* e o `while (1)` só para no *Time limit exceeded*. Na
terceira, funções: os argumentos voam até o cartão da função e o retorno volta; a
passagem por valor ataca onde o aluno estava, e `segue(&aluno)` vai atrás dele. O
exame é a maratona no BOCA: um problema de cada fase, e o último capota em *Runtime
error*.

### Salles — INF 213

<img src="Documentacao/imagens/prof-salles.png" width="480" alt="A prova do Salles: a tabela hash com os baldes numerados">

Estruturas de dados, uma por fase: uma pilha pendurada ao lado dele (push, pop e
stack overflow), uma tabela hash que encadeia, busca e faz rehash na frente do
aluno, e uma árvore binária de busca em que a chave desce comparando. O tiro do
aluno também é uma operação: tira o topo, derruba o nó e a subárvore junto. O exame
é um bubble sort: os pares trocam na tela, e o vetor ordenado cai em rampa. Em
qualquer fase pode atravessar uma capivara: embaixo dela os tiros não alcançam o
aluno, e o dele não alcança o professor.

### Ricardo — INF 250

<img src="Documentacao/imagens/prof-ricardo.png" width="480" alt="A prova do Ricardo: palavras de bits atravessando portas lógicas">

Uma matéria de hardware por fase: palavras de bits atravessando portas lógicas
(AND, OR, NOT, XOR, sorteadas por luta), o clock e os registradores que andam nele,
de 1 Hz ao overclock de 8 Hz, o pipeline com a instrução no estágio de execução e,
no exame, quatro Arduinos rodando o Blink.

### Thiago — INF 220

<img src="Documentacao/imagens/prof-thiago.png" width="480" alt="A prova do Thiago: a tabela alunos no campo e o WHERE varrendo as linhas">

Banco de dados. A tabela `alunos` está escrita no campo, e cada ataque é uma
consulta sobre ela: o `WHERE` varre as linhas que satisfazem a condição, a projeção
varre a coluna e o `ORDER BY` troca as linhas de lugar. Em vez de desviar de
projétil, o aluno lê a consulta e sai da faixa que ela vai buscar. Na segunda fase a
tabela muda: o `INSERT` arremessa o registro novo, o `DELETE` risca a linha, que
despenca, e o `UPDATE` chuta o valor velho no aluno. Na terceira, as transações:
cada uma abre com um selo (T1, T2…) e prepara comandos que ficam como rascunho, e no
`COMMIT` tudo acontece de uma vez. Derrubar o selo antes é `ROLLBACK`. O exame é o
produto cartesiano, casa por casa.

### Luizinho — INF 340

<img src="Documentacao/imagens/prof-luizinho.png" width="480" alt="A prova do Luizinho: o laço que gira desenhando uma espiral de tiros">

Linguagens de Programação, e Teoria da Computação, que ele também dá. Quase tudo é
sorteado por luta, e todo código do campo é **Pascal**, a linguagem favorita dele, no azul e amarelo do Turbo
Pascal. Na primeira, as **amarrações**: o campo é um programa com um procedimento
declarado dentro do outro, e a busca do `x` anda do de dentro para fora até achar quem
o declara; esse responde com um leque de tantos tiros quanto o valor. No fim, `G`
chama `F`, e o escopo estático e o dinâmico dão respostas diferentes. Na segunda, os
**conjuntos**: o campo é um vetor de nove colunas, que pode começar em `1`, em `'a'`
ou em `60`, e chove nas que cumprem a condição, como `x in ['a'..'c', 'g'..'i']`. Na
terceira, o programa **Termina** responde se cada laço para, e o laço roda, desenhando
uma espiral; no fim, o Paradoxo pergunta ao Termina sobre ele mesmo até ele se
contradizer e estourar. O exame é uma exceção subindo pela pilha de chamadas: cada
faixa que não a trata cai em cima do aluno, e o programa acaba em `end.`

### Vladimir — INF 331

<img src="Documentacao/imagens/prof-vladimir.png" width="480" alt="A prova do Vladimir: o autômato finito, com os estados ligados por transições">

Teoria da computação: um autômato que lê a palavra e atira cada letra lida; um
compilador que quebra uma linha em tokens, monta a árvore sintática no campo e a
transforma em instruções mirando no aluno; uma máquina de Turing de verdade, o
castor mais ocupado de 4 estados, que escreve, apaga e relê a fita por 107 passos
até parar com 13 marcas; e, no exame, o problema da parada com o 3x + 1. O "a" vai
reto e o "b" persegue, até o Programa de Intercâmbio trocar os dois.

### Júlio — INF 420

<img src="Documentacao/imagens/prof-julio.png" width="480" alt="A prova do Júlio: a frase gerada token a token, com o leque das chances">

Inteligência artificial, e a batalha é um modelo de linguagem. Na primeira fase ele
gera a frase "o mo de lo te pre diz" token a token, cada um com um leque que mostra
as chances do próximo: fria, a frase é uma curva lisa; quente, ela ziguezagueia e
alucina. Na segunda, convoca agentes que trabalham no ciclo ReAct: pensam, agem
mandando a ferramenta no aluno e observam. Na terceira, ganha guardrails que comem o
tiro do aluno, e o modelo o prediz de verdade, mirando onde ele **vai estar**. No
exame, o modelo entrou em loop e só gera "e".

### Maria Lúcia — INF 221

<img src="Documentacao/imagens/prof-marialucia.png" width="480" alt="A prova da Maria Lúcia: o quadro do Scrum, com A FAZER, FAZENDO e FEITO">

Engenharia de Software, um processo ou padrão por fase. Na **cascata**, cinco caixas
descem em escada, e da caixa da etapa da vez cai o que ela produz, cada vez mais
rápido; quando o cliente pede outra coisa, o pedido desce a escada inteira, pagando
em cada caixa o custo de mudar ali (1, 2, 3, 5 e 8 tiros: a curva de Boehm no
planning poker). No **Scrum**, o quadro A FAZER · FAZENDO · FEITO: a cada daily o
cursor dela arrasta o quadro, a história em FAZENDO atira, e o burndown mostra os
pontos que faltam. Nos **padrões de projeto**, o Observer (os olhos que se inscrevem
no aluno e atiram quando ele muda de direção) e o Decorator (a bala que ganha
camadas no caminho). No exame, **não há bala de prata**: o lobisomem de Brooks
persegue o aluno, blindado, e as promessas que batem nele só o fazem crescer.

### Lucas — INF 321

<img src="Documentacao/imagens/prof-lucas.png" width="480" alt="A prova do Lucas: a div com as regras de JavaScript acumuladas">

Programação Web, e tudo gira em torno de uma `<div>` que nunca some. Ela começa no
meio, indo e voltando devagar numa linha reta. No **CSS**, ele
joga regras no campo, e cada uma que chega na `<div>` a muda para pior (`width:
200%`, `display: grid`, `border-radius`, `z-index`...). Cada regra é derrubável:
deixá-la passar, derrubá-la ou atirar no professor é escolha do aluno. No
**JavaScript** é a **mesma** `<div>`, com tudo o que o CSS fez, e as regras mudam o
comportamento dela: o `setInterval` a faz atirar, o `requestAnimationFrame` a tira da
linha reta, o `mousemove` a faz seguir o aluno, o `Math.random()` a teletransporta, o
`cloneNode` a duplica. O **Elixir** é
uma sala de masmorra ("É perigoso ir sem ajuda!"): o aluno derrota as gosmas, pega a
chave e abre o baú antes do professor, que precisa acender as tochas primeiro (o
tiro as apaga). Com o Elixir, as Dúvidas saem de duas em duas. O exame é o
**Phoenix**: uma fênix que segue o aluno como o LiveView segue o estado e, se as
cinzas não forem apagadas, renasce mais rápida.

### Vitor — INF 310

<img src="Documentacao/imagens/prof-vitor.png" width="480" alt="A prova do Vitor: as threads descendo até a seção crítica, com o semáforo">

Programação Concorrente e Distribuída. Na primeira, **semáforos**: cada thread é uma
coluna de instruções descendo até a seção crítica, quem não tem o semáforo se
empilha na porta e o `V(s)` solta a pilha seguinte; e **correntes** saem dos cantos
do campo e prendem quem pegam. Na segunda, ele se divide em **quatro threads**
(produtor e consumidor, fork/join, barreira), e o escalonador as põe para rodar
num núcleo só, em dois ou nos quatro: a thread que perde o processador congela, ela
e os tiros dela. Na terceira, ele se divide pela nuvem em cliente e servidor, que
trocam mensagens; a caixa postal tem limite, e o envelope que chega com ela cheia
estoura. O exame é o jantar dos filósofos, e o deadlock vira um cerco até o `kill
-9`.

### Arroyo — INF 332

<img src="Documentacao/imagens/prof-arroyo.png" width="480" alt="A prova do Arroyo: as Torres de Hanói, com o disco 3 no alto de um arco que atravessa o campo e o aluno lançando Dúvidas embaixo do professor">

Projeto e Análise de Algoritmos, e nenhuma luta é igual à outra. A fase 1 são as
**Torres de Hanói**: três pinos no chão do campo e uma torre de discos. O professor
resolve a torre como em sala, em 2ⁿ − 1 lances, mas às vezes se distrai: faz um
lance fora do plano, e o algoritmo recalcula dali, ou tenta pôr um disco maior
sobre um menor, que bate e volta. Ninguém atira: o perigo é o disco no ar, grande
e rápido, no caminho que ele faz até o lugar dele. Cada lance sorteia o caminho
(rente às pilhas, alto no campo, num arco ou rente aos pés do professor), que
aparece tracejado um instante antes de o disco sair, às vezes com o anterior ainda
no ar: o campo inteiro é varrido, e quem fica parado embaixo do professor lançando
Dúvidas leva disco. Os discos parados nas pilhas não machucam, mas tapam a Dúvida
de quem se esconde no pé da torre, e a torre nem sempre fica pronta. Na fase 2, o
aluno tem de
lembrar **uma técnica**, sorteada por luta: o **guloso** (o troco, que cai do alto
e erra nos sistemas de moedas ruins), a **divisão e conquista** (o quicksort com o
pivô sorteado, um nível da recursão por linha) ou a **programação dinâmica** (a
tabela da maior subsequência comum, em ondas). Na fase 3, o **backtracking das N
rainhas** é o campo inteiro: 6, 7 ou 8 casas de lado, cada rainha atira pelas oito
direções, e a casa segura encolhe conforme a busca afunda. O exame é o **caixeiro
viajante**: o vizinho mais próximo monta a rota, o 2-opt a descruza troca a troca,
e no ótimo local um cliente se muda ou chega um novo, enquanto os caixeiros correm
a rota da vez. Em todas, ele anda para onde a prova pede, mas devagar, um trecho
por vez, e para um pouco em cada lugar: é a vez de acertá-lo.

### Goulart — INF 451

<img src="Documentacao/imagens/prof-goulart.png" width="480" alt="A prova do Goulart: a paginação, com as oito páginas no chão e as molduras no alto">

Sistemas Operacionais, com o sistema inteiro em campo. Nos **processos**, ele é a CPU,
o escalonador é Round Robin de verdade e chove instrução na faixa de quem está
rodando: é a fila que diz para onde fugir no próximo quantum. Na **memória**, o
aluno é a referência: o chão são as oito páginas, a falta de página faz o ponteiro
do relógio varrer, e a vítima desaba; a memória encolhe até o **thrashing**. Na
**entrada e saída**, ele é o braço do disco, atendendo em FCFS, SSTF e SCAN, e o
pedido esquecido passa fome. O exame é a **nuvem**: ele é o hipervisor, e as VMs
andam pelo campo com os tiros presos dentro.

### Daniel — INF 425, optativa

<img src="Documentacao/imagens/prof-daniel.png" width="480" alt="A prova do Daniel: o gráfico de dispersão com os monstrinhos de fogo, água e planta">

Ciência de Dados. O campo é um gráfico de dispersão, e os dados são **monstrinhos**
de fogo, água e planta. No começo, o aluno fica em cima de um até o anel fechar, e
esse é o tipo dele até o fim: o tiro do seu tipo passa, o do tipo que você vence
você **absorve**, e o do que vence o seu machuca. Depois vêm as **k-médias** (os
grupos atacam com o tipo da maioria, e os outliers puxam um centróide para fora), o
**overfitting** (a mira do modelo fica onde o aluno vai estar se continuar andando
igual; ela trava, e as esferas atiram nela: quem muda o caminho faz o modelo errar, e
elas abrem) e, no exame, a **matriz de confusão**: cada
monstrinho mal classificado atira, e o tiro do aluno o corrige. Das k-médias em
diante, três **esferas** do tipo que vence o do aluno giram em volta do professor e
atiram: o dano nelas se guarda de uma fase para a outra, e a quebrada não volta.

### Michel — INF 429, optativa

<img src="Documentacao/imagens/prof-michel.png" width="480" alt="A prova do Michel: a rede neural cobrindo o campo, com os pulsos correndo pelas ligações">

Visão Computacional, uma optativa de menos reflexo e mais pensar em como a máquina
vê. Na **imagem**, o meio do campo é uma câmera escura, e o perigo maior é a imagem
invertida de cada objeto. Nos **descritores**, o gradiente leva os tiros pelas
setas, e na **convolução** os tiros do aluno são a imagem: onde o filtro responde, a
célula dispara nele. Na **rede**, as camadas de neurônios cobrem o campo, e
**derrubar um neurônio é o dropout**, com um tiro ou encostando nele: os pulsos das
ligações dele se perdem. O exame é no **MaVIlab**: segmentação, uma rede recorrente
que prevê o caminho do aluno e um detector que o procura entre os colegas de jaleco.

### Sabrina — INF 491, optativa

<img src="Documentacao/imagens/prof-sabrina.png" width="480" alt="A prova da Sabrina: a transcrição, com a fita molde no alto e o RNA descendo">

Bioinformática, a mais pesada das optativas e a única em que **o aluno carrega um
estado**. Na **dupla hélice**, a molécula é um modelo 3D que gira, e só a frente
machuca. No **código**, o aluno carrega uma base: a que pareia com ela (A com T, C
com G; no RNA, A com U) não machuca e vale nota; as outras machucam. Na
**proteína**, a cadeia persegue o aluno, e o tiro dele é a protease. O exame é o
**sequenciamento**: PCR, shotgun e CRISPR, em que a Cas9 só corta onde o guia casa.

### Mauro — INF 281, optativa

<img src="Documentacao/imagens/prof-mauro.png" width="480" alt="A prova do Mauro: a região viável no meio do campo, a seta do objetivo e o aluno pegando a bala de caramelo no vértice ótimo, com o professor sorrindo no alto">

Pesquisa Operacional 2. O Mauro dá **bala de caramelo a quem pergunta**, e nesta prova **só as
balas dão nota**: acertar o professor enche o anel em volta dele, e a cada tantas dúvidas ele joga
uma em algum lugar do campo. É preciso ir buscá-la, e ela solta uma onda que limpa os tiros em volta. O **Ponto Extra
dele também é uma bala**, com o mesmo brinde. O resto é ler o problema antes de correr. Na
**programação linear**, a região viável protege da chuva de restrições, o Simplex só anda pelos
vértices, e a seta do objetivo diz em qual deles está a bala de verdade (as outras são só o
papel); na **sensibilidade**, uma restrição aperta. Nas **redes**, os pacotes vão da fonte ao
destino até alguém atirar nos arcos finos: é o corte mínimo. Na **programação inteira**, o campo
se divide em dois ramos com o limite de cada um, e o pior é podado (cuidado com o "min z"). O
exame é a **não linear**: tudo desce para o mínimo mais perto, e só um deles é o global.

### Lucas Ferreira — INF 216, a optativa secreta

<p>
  <img src="Documentacao/imagens/prof-ferreira-camera.png" width="49%" alt="A INF 216: o professor abre a pausa de verdade e liga Inverter eixos nas Opções da câmera">
  <img src="Documentacao/imagens/prof-ferreira-fps.png" width="49%" alt="A INF 216: o contador de 165 FPS, a espiral vermelha sem deltaTime e as paredes azuis">
</p>

Projeto e Implementação de Jogos Digitais: a batalha mais difícil do jogo e a mais
longa, com **sete provas e os créditos** (190 s ao todo). Ele não ensina matéria:
**mexe nos sistemas do próprio jogo**, e cada prova abre com um *glitch*. Antes do
primeiro tiro, ele arranca o número da nota da HUD e o reescreve até 100.

1. **A barra da nota.** Ele arranca a barra da HUD e a joga no campo, cheia até a
   nota do aluno: só o pedaço vazio deixa passar. O Ponto Extra quebra a barra, e a
   nota escorre até zero.
2. **A câmera.** O manche passa a mover a câmera, e não o aluno. No meio da prova,
   ele **pausa o jogo** de verdade e liga *Inverter eixos* nas opções.
3. **A física.** O jogo vira de plataforma, e ele escolhe para que lado a gravidade
   puxa: caixas para pular, lanças, blocos que caem e uma esteira.
4. **O fogo amigo.** O campo dá a volta: o tiro que erra sai por cima e volta por
   baixo. E duas cobrinhas, do jogo da cobrinha, caçam o aluno.
5. **O FPS.** O tiro vermelho foi programado sem deltaTime e corre com o FPS (a 165
   FPS, quase três vezes mais rápido); segurar o foco derruba o jogo para 30 FPS.
6. **O save.** O quick save guarda a nota num disquete que foge (se vale mais) ou
   persegue (se vale menos); quando encosta, é o quick load.
7. **Os poderes.** Três cápsulas descem com poderes sorteados entre sete; o aluno
   pega um, e o que ele não pegar, o professor ganha.
8. **Os créditos.** O lançamento do jogo, sem perigo: cada letra acesa vale um
   pouco de nota.

### Hugo — TCC

<img src="Documentacao/imagens/prof-hugo.png" width="480" alt="O TCC: a defesa, com a banca, o Hugo de mira dourada e o orientador ao lado do aluno">

A última matéria e a batalha mais difícil do curso (só a secreta é mais dura):
quatro etapas de 30 s — a **proposta**, o **desenvolvimento** (na área do
orientador, com os ataques da matéria dele), a **defesa**, com dois outros
professores na banca, e as **correções**.

<img src="Documentacao/imagens/orientador.png" width="480" alt="A escolha do orientador: os cartões dos professores, cada um com o poder funcionando em miniatura">

**O orientador.** Antes do TCC, o aluno escolhe um orientador entre os professores
em que tirou as maiores notas (e os das optativas aprovadas), e ele luta ao lado:
o tiro dele tem a cara da matéria. E traz um **poder**, que carrega com o tempo e
com os acertos do aluno e sai no **Botão 3**. A tela da escolha mostra cada poder
funcionando num campo em miniatura:

| Orientador | Poder |
|---|---|
| André | `for (i) for (j)`: uma matriz de 5 × 8 tiros |
| Salles | `push()` e `pop()`: a capivara empilha os tiros que come e os devolve no Hugo |
| Ricardo | `HLT`: o clock para, e o Hugo e os tiros dele congelam |
| Thiago | `BEGIN`: se a nota cair em seis segundos, `ROLLBACK` |
| Luizinho | `try { } catch`: o acerto vira exceção capturada, e o `finally` responde |
| Vladimir | o autômato rejeita: os tiros em volta do aluno viram dele |
| Júlio | agentes autônomos: os tiros caçam o alvo |
| Maria Lúcia | a bala de prata: quebra o escudo do Hugo |
| Lucas | `Promise.all()`: doze promessas que vão e voltam desfazendo tiros |
| Vitor | `P(s)`: uma porta acima do aluno, por onde os tiros passam um de cada vez |
| Arroyo | busca binária: some a metade dos tiros, de novo e de novo |
| Goulart | Round Robin: os tiros andam um grupo por vez |
| Daniel | k-médias: dezenas de tiros viram quatro |
| Michel | câmera escura: o tiro que cruza a parede volta de cabeça para baixo |
| Sabrina | dupla hélice: um rastro de bases que varre os tiros |
| Mauro | balas de caramelo: os tiros em volta viram balas, e cada uma pega vale nota |
| Lucas Ferreira | modo deus: 18 s invencível, com raios que apagam tiros e valem nota |

**O Hugo é blindado**, porque o TCC ainda não está pronto, e cada etapa tem
objetivos que abrem uma janela em que ele toma dano. Uma maneira é derrubar a tiro
(as assinaturas, os bugs, os slides da apresentação na ordem, as marcas em vermelho); a outra
é **andar** no meio dos tiros (a reunião de orientação, as referências, a arguição,
a entrega da versão final). Blindado, ele fica escuro, com um cadeado no peito e um
escudo de placas, uma por coisa a fazer; aberto, uma mira dourada o cerca com o
tempo que falta — 9 s no Normal (10 nas correções, a repescagem) e 6,5 s no
Difícil.

## O visual

<p align="center">
  <img src="Documentacao/imagens/menu-natal.png" width="49%" alt="O menu em dezembro: o D do título de gorro e neve caindo">
  <img src="Documentacao/imagens/dupla-estudo-em-grupo.png" width="49%" alt="O estudo em grupo no tutorial da dupla: os dois alunos com anéis dourados">
</p>

- **O título do menu** é feito em peças: o DPI em degradê, com as letras
  balançando, e o "Bullet Hell" inclinado. Balas cruzam a tela, dão a volta no
  título e passam atrás do menu.
- **A troca de tela** é um dissolver de pixel art: a cena velha some em blocos, e a
  nova aparece do mesmo jeito.
- **Os professores** são pixel art com quatro animações: parado, andando,
  atacando e recebendo perguntas.
- **Nas datas do ano**, os professores e o D do título ganham um chapéu, a linha do DPI
  encolhe para ele caber, e o menu, a seleção de fases e a atração se enfeitam:

  | Data | Quando | O que aparece |
  |---|---|---|
  | Ano-Novo | 31/12 a 6/1 | cartola e fogos |
  | Carnaval | da sexta da semana anterior à quarta de cinzas | chapéu de bobo, serpentina e confete |
  | Páscoa | do Domingo de Ramos ao de Páscoa | orelhas de coelho, ovos e coelhos |
  | 1º de abril | o dia | boné de hélice, e o menu "com defeito" |
  | Festa junina | junho | chapéu de palha, bandeirinhas e fogueira |
  | Aniversário do Alan Turing | 23/6 | a fita da máquina dele, contando em binário |
  | Aniversário da UFV | 25/8 a 31/8 | chapéu de festa, balões, bolo e as Quatro Pilastras |
  | Dia de quem programa | o 256º dia do ano | xícara de café e chuva de bits |
  | Dia de quem ensina | 11/10 a 17/10 | maçã, lousa e livros |
  | Halloween | 18/10 a 31/10 | chapéu de bruxa, abóboras e morcegos |
  | Natal | dezembro (no dia 31, com a cartola e os fogos do Ano-Novo) | gorro e neve |

  O Carnaval, a Páscoa e as idades saem do ano, sem tabela que acabe (`Regras/DatasDoAno.h`).
  O dia é o do relógio do computador: se ele voltar no tempo (a pilha da placa-mãe acabou),
  o jogo fica sem enfeite até alguém acertar a data. Para ver uma data antes do dia, abra o
  jogo com `--dia 2027-06-23`.
- **A trilha** é do próprio jogo, no estilo de um console de 16 bits: uma música calma
  na seleção de fases, uma para as batalhas, uma mais pesada para a sexta e a sétima
  provas do Modo Semestre, a da última prova dele, a do TCC e a da matéria secreta, que
  começa devagar. Nas três últimas, a música muda junto com cada fase da luta. As seis
  variam o mesmo tema.
- **O som** tem limite: o disparo do professor e o tiro do aluno não empilham
  cópias a ponto de cobrir a música. Cada um dos dois tem quatro variações, para não
  cansar, e os efeitos também são do próprio jogo.

## O que fica gravado

Ao lado de `Assets/`, o jogo cria uma pasta `Saves/`:

- **`<matrícula>.json`**: uma ficha por aluno, com a personagem, os recordes de
  cada matéria (sozinho e em dupla, no Normal e no Difícil), as tentativas, as
  datas de aprovação, o currículo de orientações, as reprovações seguidas (de onde sai
  o ajuste de dificuldade), o melhor semestre, as horas e melhorias do Modo Semestre
  e os cosméticos.
  A nota vai para o disco **uma vez, no fim da batalha**.
- **`semestre-<matrícula>.json`**: o Modo Semestre que parou entre duas provas, até ele
  continuar (na dupla, com as duas matrículas). Some quando a prova começa.
- **`notas.csv`**: a planilha do professor, uma linha por aluno e matéria, com os
  quatro recordes. É regravada a cada batalha e é **derivada** das fichas: apagá-la
  não perde nada.
- **`prova_da_semana.csv`**: as notas da prova da semana; o ranking da semana sai
  dele.
- **`opcoes.cfg`**: as opções da máquina.
- **`tentativas*.csv`**: os dados para pesquisa: uma linha a cada tentativa, a cada
  fase, a cada toca aqui, e o resumo por aluno. Para comparar o jogo com e sem uma
  mecânica, o gabinete abre com `--condicao` (por exemplo, `--condicao
  sem-brilho`). As colunas, as condições e o cuidado com a privacidade estão em
  `Documentacao/dados-das-tentativas.md`, e o relatório pronto sai de `python3
  Ferramentas/relatorio_tentativas.py`.
- **`semestre_resumo.html`** e **`semestre_dados.csv`**: os dados gerais do Modo Semestre
  (poderes, combos, notas, onde param e o que as horas compram), sem matrícula. O primeiro abre
  no navegador; o segundo tem os dados brutos (`Documentacao/dados-do-semestre.md`).

As chaves dos arquivos são sempre códigos, nunca posições: reordenar as matérias no
JSON não muda a nota de ninguém.

---

## Para quem desenvolve

### Como compilar

Precisa de **CMake 3.26+**, um compilador **C++20** e as quatro bibliotecas da SDL2
(`SDL2`, `SDL2_image`, `SDL2_mixer`, `SDL2_ttf`). Em Linux, os pacotes
`libsdl2-dev`, `libsdl2-image-dev`, `libsdl2-mixer-dev` e `libsdl2-ttf-dev`
bastam; no Windows, o
[tutorial de instalação da SDL2](https://github.com/sagedemage/SDL2_windows_setup)
cobre o essencial.

```bash
cmake -S . -B build
cmake --build build
./build/DPIBulletHellRe
```

O executável acha a pasta `Assets/` subindo os diretórios a partir de onde está.

**Para distribuir**, `bash Ferramentas/executavel-windows.sh` e `bash
Ferramentas/executavel-linux.sh` montam um pacote pronto, com as bibliotecas e os
`Assets/`. O GitHub também os gera: uma tag que comece com `v` publica uma Release
com os dois, ou rode o workflow **Executaveis** na aba Actions. Os pacotes da seção
[Baixar](#baixar) saem a cada push na `master` que mexe no jogo.

**No gabinete**, o jogo abre com `--arcade`: tela cheia, sem cursor, sem saída
acidental e voltando ao menu quando fica parado. O que isso muda, como sair da
máquina e o pacote para o Ubuntu 20.04 do gabinete, sem internet
(`Ferramentas/executavel-gabinete.sh`), estão em `Documentacao/gabinete.md`.

Atalhos de desenvolvimento na seleção de fases: **F9** faz as festas das optativas e
as revelações acontecerem de novo, e fecha a secreta que o F10 abriu; **F10** abre as
secretas, com a revelação; **F8** tira as melhorias e os cosméticos e zera as horas
complementares do Modo Semestre, de quem está jogando, e vale também na tela da
dificuldade, na das melhorias e na dos cosméticos. Nenhum pede confirmação.

### Os testes

```bash
./build/dpi_tests
```

São **2137 casos**. Eles cobrem a parte do jogo que não depende de SDL nem de disco
(a aritmética da nota, as regras de desbloqueio, a navegação da seleção, a
montagem da personagem, as regras da dupla, o poder do orientador) e também **leem
os arquivos de `Assets/` de verdade**: um JSON com erro de digitação, um chefe sem
fábrica ou um projétil inexistente derrubam a suíte em vez de virarem uma matéria
que não abre.

Os testes foram na sua grande maioria gerados pelo Claude por enquanto, mas to
confiando.

O jogo também **roda sozinho**, sem tela (o modo de simulação: `--batalha`,
`--piloto`, `--semente`, `--fotos`...), para medir a dificuldade e fotografar. É
assim que roda a **linha de base** (`Ferramentas/linha-de-base.sh`): 89 batalhas,
cada professor no Normal e no Difícil, sozinho e em dupla, e o TCC com cada
orientador, comparadas byte a byte com as gravadas. Uma refatoração tem de dar todas
idênticas. O Modo Semestre tem a dele (`Ferramentas/linha-de-base-semestre.sh`), com 47
lutas, sozinho, em dupla e com cada combo. As fotos deste README saíram do
mesmo modo.

**No GitHub, a cada push**, o workflow **Testes** roda a suíte, a suíte com
AddressSanitizer e UBSan, e as batalhas. As batalhas rodam só as que a mudança pode
ter mexido (`Ferramentas/batalhas-afetadas.py`): nenhuma para documentação, uma para
a criação de personagem ou as telas, as do professor para uma mudança num professor,
e as 89 para o motor e as regras. Os detalhes estão em
`Documentacao/build-e-testes.md`.

### Organização do código

```
Source/          o jogo
  Motor/           o laço do jogo (Game), a matemática, o sorteio, a fonte, o som,
                   o JSON, os caminhos, as opções e o modo gabinete
  Entrada/         o painel do gabinete, o teclado da matrícula, o código secreto
  Aluno/           matrícula, sessão, ficha, progresso, menções, horas, ranking,
                   rival, prova da semana e a planilha
  Curso/           as matérias, o mapa, a revelação, quem pode orientar o TCC e as
                   regras do Modo Semestre
    Aprendizados/  os poderes do semestre, os combos e as conexões
  Personagem/      o catálogo de peças e a montagem da personagem
  Regras/          as regras puras: a nota, o Ponto Extra, o raspão, o ajuste, a
                   dupla (o branco, o fio, a turma, o cadeado), o poder
                   do orientador, as datas do ano e os chapéus delas
  Interface/       as contas da HUD, da barra da nota, da pausa, do resultado, do
                   título, da troca de tela e o manual do Como Jogar
  Simulacao/       o jogo rodando sozinho: o piloto, as fotos, o relatório
  Pesquisa/        o registro das tentativas
  Actors/          o aluno, os professores, o orientador, os projéteis
  Attacks/         as estratégias de ataque e os comportamentos de projétil
  Scenes/          as telas: menu, matrícula, personagem, seleção, batalha...
    Battle/        a luta, e o desenho de cada poder do semestre (PoderesDoAluno/)
    Festas/        os enfeites de cada data do ano, um arquivo por data
    Selecao/       as partes da seleção de fases (StageSelect): câmera, linhas, rótulos, cartões...
  Components/      desenho, colisão, física, máquina de estados
  Movements/       o movimento dos professores
Assets/          sprites, fontes, sons e os JSON que descrevem o jogo
  Attacks/         uma pasta por professor, com as fases e os projéteis dele
  materias.json    o curso inteiro
  semestre.json    as oito provas do Modo Semestre, as horas e as melhorias
  cosmeticos.json  a vitrine de cosméticos
  personagens.json o catálogo de peças da personagem
  como-jogar.json  o texto do Como Jogar
  Manual/          as imagens do Como Jogar
Documentacao/    receitas para quem for mexer no código, e as imagens deste README
Ferramentas/     as medições (linha-de-base.sh, parado-reprova.sh,
                 medir-dificuldade.sh), a escolha das batalhas do GitHub, os
                 sanitizers e o clang-tidy (qualidade.sh), as partituras que a
                 versão de SNES lê (musicas/) e os pacotes para distribuir
tests/           a suíte
```

A arte, os sons e as músicas do jogo já estão prontos em `Assets/`. Os scripts que os
geraram (`gerar_*.py`, `desenhar_*.py`, `animar_professores.py`...) saíram do repositório em
29/12/2026. Para refazer uma folha ou um som, pegue o dele no histórico:
`git show a5432d8:Ferramentas/<script>`.

Dentro de cada pasta, o par `X.cpp` / `XArquivo.cpp` separa a camada pura (sem SDL
nem disco) da ponte que lê arquivo e fala com SDL. É essa separação que torna a
suíte possível.

### Padrões de projeto

| Padrão | Onde | O que resolve |
|---|---|---|
| **Component** | `Actor` + `Components/` | um ator é a soma do que ele tem (desenho, colisor, corpo, máquina de estados), e não uma hierarquia de tipos |
| **State** | `FSMComponent` / `FSMState` | as fases de cada professor: cada uma é um estado com a sua duração e os seus ataques |
| **Strategy** | `IAttackStrategy`, `IMovementStrategy` | o ataque e o movimento do professor são trocáveis por fase, e vêm do JSON |
| **Strategy** | `PoderEmCampo` | o poder do orientador: um objeto por poder, criado por uma fábrica |
| **Factory Method + Template Method** | `IBossFactory::CreateBoss`, `FabricaDeChefe<T>` | a montagem de todo professor tem os mesmos passos, escritos uma vez; o que é de cada um é uma linha em `Chefes.cpp` |
| **Object Pool** | `ProjectilePool` | os projéteis são reaproveitados, e não alocados no meio da luta |
| **Observer** | `OuvinteDaBatalha` | a batalha anuncia o que acontece; o registro da tentativa, os clarões da moldura e o relatório da simulação ouvem |
| **Inversão de dependência** | `Colisoes::Regras` | as colisões acham quem encostou em quem; o que cada contato vale é a batalha que decide |

### A batalha

`Battle` é a cena da luta: orquestra o quadro e guarda o estado da prova. O resto
mora em colaboradores, um por assunto:

| Classe | O que faz |
|---|---|
| `Nota::Conta` | a nota, os acertos sofridos e as fases limpas (pura, e testada) |
| `FaixaDaNota` | a barra da nota, o número e os avisos na base da tela |
| `Colisoes` | quem encosta em quem, na ordem em que vale |
| `EfeitosDaBatalha` | as faíscas, a onda do Ponto Extra e as moedas |
| `DesenhoSobreOsAlunos` | o feixe e o escudo da dupla, o sinal, o valeu, a mira presa |
| `MedidorDaDupla` | a barra das ajudas e o estudo em grupo |
| `MomentosDaDupla` | o cadeado duplo e o professor sem resposta |
| `PausaDaBatalha` | o menu da pausa, as opções dentro dela (`PainelDeOpcoes`) e a contagem 3-2-1 |
| `TelaDoResultado` | o resumo, a devolutiva e o toca aqui |
| `TelaDeCarregamento` | o véu enquanto os projéteis são preparados |

### Os dados

Quase tudo que define uma batalha está em JSON, não em C++: as fases de cada chefe,
os ataques de cada fase, o comportamento de cada projétil, a grade de matérias e as
peças da personagem. Mudar a dificuldade de uma fase, trocar a ordem das matérias
ou dar um ataque novo a um professor é editar arquivo, não recompilar. O que
continua em C++ é o que **não é dado**: a mira que depende de onde o jogador está no
instante do disparo, e as mecânicas próprias de cada professor. Como os arquivos são
lidos campo a campo, e como adicionar um professor novo, está em `Documentacao/`.

Ainda estou pensando se continuo com essa arquitetura de dados ou se volto tudo para
ser editado no C++ mesmo.

## Versão Super Nintendo

A pasta [`snes/`](snes/README.md) tem uma versão experimental do jogo para o SNES
(em desenvolvimento), com a grade do curso inteira: as 12 obrigatórias, as 5 optativas, a
secreta incluída, e o tutorial, em modo solo e dupla, no Normal e no Difícil, com o
desbloqueio, as menções e o boletim. Tem também um Modo Semestre reduzido, de oito provas e
doze aprendizados, e a trilha sonora do jogo em quatro vozes. A ROM roda em emulador ou em flash card (EverDrive, FXPAK Pro). Detalhes e o que
ainda falta estão no [README dela](snes/README.md).

<p align="center">
  <img src="snes/docs/prints/grade.png" width="32%" alt="A grade do curso na versão SNES">
  <img src="snes/docs/prints/arroyo.png" width="32%" alt="As Torres de Hanói do Arroyo na versão SNES">
  <img src="snes/docs/prints/semestre.png" width="32%" alt="A escolha de um aprendizado no Modo Semestre da versão SNES">
  <br>
  <img src="snes/docs/prints/vladimir.png" width="32%" alt="A prova do Vladimir na versão SNES: a árvore sintática vira instruções">
  <img src="snes/docs/prints/mauro.png" width="32%" alt="A prova do Mauro na versão SNES: o Simplex e as balas de caramelo">
  <img src="snes/docs/prints/lucas-phoenix.png" width="32%" alt="A fênix do Phoenix na versão SNES">
</p>

## Licença

- **O código** é livre, sob a licença [MIT](LICENSE).
- **O conteúdo não é**: arte, músicas, sons, textos, e os nomes e as caricaturas dos
  professores têm os direitos reservados e só podem ser usados dentro deste jogo
  ([`Licencas/CONTEUDO.txt`](Licencas/CONTEUDO.txt)).
- **As bibliotecas e as fontes** têm as licenças delas
  ([`Licencas/TERCEIROS.txt`](Licencas/TERCEIROS.txt)), e os créditos estão em
  [`Licencas/CREDITOS.txt`](Licencas/CREDITOS.txt). Os pacotes do jogo levam tudo isso na
  pasta `Licencas/`.

Este é um projeto de estudante, e não um produto oficial da UFV.
