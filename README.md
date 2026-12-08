# DPI Bullet Hell

Um *bullet hell* em que o jogador é um aluno de Ciência da Computação da UFV e os
chefes são os professores do DPI. No lugar de vidas há uma **Nota**: os projéteis
do aluno são Dúvidas que sobem a nota, e ser atingido a derruba. Passar de uma
prova é terminar o tempo dela com 60 ou mais.

O jogo é escrito em C++17 com SDL2 e vai rodar num arcade de duas posições no
departamento, o que explica as decisões adiante: a identificação por
matrícula, a planilha de notas pra fazer um ranking.

Autor: Nathan da Silva Lopes

Esta é uma reescrita do [projeto original](https://github.com/ufv-inf216/projeto-final-NathanLopes0),
feito na disciplina INF 216.

---

## Como jogar

O jogo é feito para o painel do gabinete — **duas posições**, cada uma com
manche e três botões — e **toda tela é inteiramente operável com eles**. As
teclas do computador são o mesmo painel, mais alguns atalhos que não aparecem
escritos na tela.

| Painel | Jogador 1 | Jogador 2 | O que faz |
|---|---|---|---|
| **Manche** | **setas** | **W A S D** | mover o aluno, escolher na tela |
| **Botão 1** | **Espaço** | **F** | lançar Dúvidas (os balões com **?**); confirmar; digitar |
| **Botão 2** | **B** | **E** | voltar e apagar; na batalha, gastar um Ponto Extra: sozinho, uma onda dourada sai de você e desfaz os tiros do professor por onde passa, e você fica 1,5 s sem atirar — em troca, ganha a nota que ganharia acertando todos os tiros desse tempo; em dupla, dá ao parceiro um escudo que destrói os projéteis do chefe, e quem gastou segue atirando — e, se os dois gastarem juntos, a onda sai do meio deles, além dos escudos |
| **Botão 3** | **N** | **H** | na criação da personagem, passar do objeto para a cor; na dificuldade, trocar a personagem (no boletim, é o manche para cima); na seleção, o boletim (e dele, o ranking da matéria); na batalha em dupla, dar um sinal ao parceiro; na batalha do TCC, soltar o poder do orientador quando o anel dele enche; no resultado da dupla aprovada, os dois juntos: o toca aqui |
| **Start** | **P** | **T** | na batalha: pausa — continuar, recomeçar a fase ou sair dela sem registrar a nota. No computador o **Esc** faz o mesmo, e a batalha também pausa sozinha quando a janela perde o foco; no gabinete, a pausa esquecida volta ao menu sozinha. Na seleção de fases: **voltar ao menu principal**, depois de um "Tem certeza?" (o foco começa no "não"; o Botão 2 ou o Start de novo fecham) |
| **Select** | **O** | **R** | nas telas de menu (o menu principal, a seleção, a dificuldade, o boletim, as horas, o Como Jogar): abre as **Opções**, e de lá volta para a mesma tela |
| **Botão 4 (foco)** | **Shift** | **Q** | segurado na batalha: o aluno anda na **metade da velocidade** — o clássico dos bullet hell, para passar num vão apertado — e a hitbox dele aparece. Na seleção de fases, **trocar aluno(s)**. No gabinete, o botão mais perto do manche |
| — | **Enter**, **Esc**, **0–9**, **Backspace** | — | atalhos de teclado para quem desenvolve |

> As setas **não são atalho do W A S D**: elas são o manche do jogador 1, e o
> W A S D é o do jogador 2.

Ao lado da opção em foco, o menu principal mostra **BOTÃO 1 confirmar**, e o
**Modo Dupla** em foco fica dourado, com a moldura respirando devagar — um
convite discreto para jogar junto. O menu tem **Modo Solo**, **Modo Dupla** e **Como Jogar** — o manual,
quatro páginas (o manche vira a página): como a matéria funciona, os botões, a
personagem com o convite para a dupla, e as menções — cada selo, o nome e como se
ganha. É curto de propósito — a nota, o que se
destrói, o Ponto Extra e o que a dupla faz junta ficam para o aluno descobrir. O texto mora em
`Assets/como-jogar.json`: dá para revisar uma frase sem recompilar. Em dupla, cada aluno se
identifica, os dois jogam a mesma batalha e a **nota é uma só, da dupla**: o
que um jogador causa sozinho — o acerto no professor, o acerto sofrido, o Ponto
Extra — é dividido entre os dois, e o que a dupla conquista junta, como o bônus
de fase limpa, vale inteiro. Os ataques mirados vão em **quem mais acerta o
professor** — um **v** vermelho em cima do aluno avisa que a mira está nele —, e,
quando os dois acertam parecido, ele reveza um disparo para cada: quem ataca
chama a mira, e o outro fica livre para **cobri-lo**. Derrubar um projétil que ia
no parceiro é uma **cobertura**, e vale inteira, como a fase limpa: é da dupla.
Como o tiro só sobe, cobre quem está **embaixo** do projétil, entre ele e o
parceiro — e, para isso se ver, o projétil destrutível que vai num aluno
**brilha na cor dele**, por fora do contorno vermelho: o brilho laranja, para o
aluno azul, quer dizer "derrube este".
O **Ponto Extra em dupla é do outro**: em vez de
limpar a tela, um feixe sai de quem o gastou e dá ao parceiro um escudo que
destrói os projéteis do chefe por três segundos. **Gastos juntos** — com até
meio segundo de diferença —, os dois Pontos Extras ainda soltam a onda dourada
do solo, do meio dos dois: é a **sincronia**. Quem cobre o parceiro vê, na
hora, um **coração** na sua cor subir de quem foi coberto — o valeu —, e o
**Botão 3**, na batalha em dupla, dá um **sinal**: um anel na sua cor e um som
curto, para chamar o parceiro sem tirar o olho do campo (no TCC, o Botão 3
continua sendo o poder do orientador). As decisões do modo, e o
porquê de cada uma, estão em `Documentacao/requisitos-coop.md`.

O que cada botão faz **na tela em que você está** fica escrito no rodapé dela.

O tiro do aluno é uma **Dúvida**: um balão de fala com um **?**, azul no
jogador 1 e laranja no jogador 2 — em dupla, dá para ver de quem é cada
pergunta. Quando ela acerta o professor, o **?** vira um **!** na mesma cor, que
sobe e some: a dúvida foi respondida. Quando o professor está **blindado** (o
escudo do Hugo, a história que o cursor da Maria Lúcia arrasta), o balão
**murcha e fica cinza**: a pergunta não foi ouvida, e não vale nota.

Alguns projéteis o seu tiro **destrói** — os workers do Elixir, os agentes do
Júlio, os blocos da pilha do Salles, a bala de prata da Maria Lúcia, os alvos
do objetivo do TCC... Todos têm
o mesmo sinal: um **contorno vermelho** em volta do desenho. Sem contorno, o tiro
passa direto ou some nele.

Depois da identificação, **quem vai jogar escolhe a dificuldade**, numa tela
com dois cartões — o manche troca, o botão 1 confirma e leva à seleção de
fases, e o botão 2 volta para trocar de aluno (da seleção de fases, o botão 2
volta para esta tela):

- **Normal**: as fases como foram medidas;
- **Difícil**: um degrau acima para quem já tira 100 — mais coisa para desviar,
  e **quase sem respiro depois de um acerto**: no Normal o aluno pisca 1,2 s sem
  levar outro tiro; no Difícil, 0,4 s, e o tiro que vinha atrás do primeiro
  também acerta (o mesmo tiro, ou o corpo do professor, ainda espera 1,2 s para
  acertar de novo — ficar preso não é o que se cobra).

A nota vale o mesmo nos dois, e a batalha no Difícil mostra o selo **DIFÍCIL**
na ponta da faixa da nota. A escolha é **da partida**: não fica gravada, e toda
partida nova começa com o cursor no Normal — quem chega ao gabinete não herda o
Difícil de quem jogou antes.

**Ao continuar da pausa**, a luta não volta na hora: uma contagem **3, 2, 1**
aparece no meio do campo, com tudo ainda parado, para dar tempo de achar o
aluno no meio dos tiros. `Esc` durante a contagem reabre o menu.

**Quando a luta acaba**, a tela de resultado mostra a nota, se ela bateu o
recorde da matéria, as fases limpas e os acertos sofridos, e oferece **Voltar
às matérias** — a que abre em foco, para quem já aperta o botão ir para outra
fase — ou, na outra ponta, **Tentar de novo** (a mesma matéria, do zero). Quem reprovou
vê também a **devolutiva**, como numa prova corrigida: a fase em que a nota
mais caiu, com quanto ela custou, e o desenho do que mais te acertou, com
quantas vezes. Na dupla, cada aluno, na cor dele, ganha um **título** pelo que
mais fez — **quem mais cobriu**, **quem mais perguntou** ou **quem mais
desviou** — e, embaixo, a parte dele: acertos no professor, coberturas e acertos
sofridos. Quem cobriu o parceiro vê que contou. Os títulos nunca se repetem e
nunca são uma posição: quem não está à frente em nada (por pelo menos 10%)
ganha o que fez, como "fez 12 perguntas". Quem acaba de passar no TCC vê **FORMADE!**, em dourado,
com a personagem de capelo dos dois lados do título. Na **dupla aprovada**, os
dois avatares ficam dos lados do título, e os dois apertando o **Botão 3 juntos**
fazem o **toca aqui**: os avatares pulam, o título estoura em dourado e se ouve
uma palma — o rodapé ensina. O menu só
aceita o botão depois de um instante, para o tiro que estava apertado não
escolher sozinho. No gabinete, se ninguém escolher em 20 segundos, ela volta
sozinha para as matérias.

Na seleção de fases, o **Botão 4** passa a vez: a tela **TROCAR ALUNO(S)** pergunta
se quem vem joga no **Modo Solo** ou no **Modo Dupla** e segue para a matrícula de
sempre, sem voltar ao menu principal — num gabinete com fila, quem acabou de jogar
deixa o próximo entrar na hora. O progresso de quem saiu já está na ficha, e o
**Botão 2** desiste da troca e volta para as matérias de quem estava jogando.

Na seleção de fases, o **Botão 3** abre o **boletim do semestre**: as matérias
período a período (o período na primeira linha dele, e as optativas numa seção
própria no fim), com a melhor nota, a situação (aprovade, reprovade, a cursar
ou fechada), quantas provas você terminou em cada uma, o **CR** — a média das
melhores notas das matérias cursadas —, quantas matérias foram aprovadas, as **menções**
e a sua posição no curso. Em dupla, o manche para os lados troca de aluno, e o
**manche para cima** troca a personagem de quem está em tela — a qualquer hora,
voltando para o boletim. Do boletim, o Botão 3 de novo leva ao ranking da
matéria em foco.

Passar abre a matéria seguinte; as **menções** são o que ainda há para buscar
em cada uma depois disso. São sete selos por matéria: **B** bronze (aprovação),
**P** prata (nota 80), **O** ouro (nota 90), **100** nota cheia, **D** aprovado
no Difícil, **2** aprovado em dupla e **T** — o professor daquela matéria
orientou um TCC seu aprovado (o TCC não tem este). Aparecem no boletim, no
cartão da matéria em foco na seleção de fases (com o total do curso no alto) e,
quando uma luta dá uma nova, numa linha dourada do resultado. Na tela que
escolhe o orientador, o canto de cada cartão diz quem **já orientou** você e
quem ainda é **novo**: defender o TCC com cada professor completa o currículo
de orientações.

Depois dos sete, separados por uma folga, vêm os quatro **desafios**: passar
na matéria jogando de outro jeito. **Q** quietinho da turma, sem fazer nenhuma
pergunta (a nota sobe só com as fases limpas, os raspões e o Ponto Extra — e, no
TCC, com os tiros do orientador); **I** intocável, sem ser acertado nenhuma vez;
**A** prestando atenção, com 70% das dúvidas chegando ao professor (de pelo menos
50); **F** sentar na frente, com metade dos acertos feitos de perto (de pelo menos 50). Na dupla, valem os
números da dupla inteira, e os dois ganham. São onze selos por matéria e **142**
no curso. Os desafios não saem dos recordes, como os outros: a batalha conta
como a prova foi jogada (`ContagemDaProva`), e a ficha guarda o cumprido na
lista de atividades (`desafio-intocavel@INF213`), sem mudar de versão — as
chaves guardam os nomes da primeira versão (`desafio-pacifista`, `desafio-mira`,
`desafio-de-perto`), para nenhum save perder o que já ganhou. A última página do
**Como Jogar** mostra cada selo, o nome e como se ganha.

Os selos são pixel art de 13 × 10, desenhada em 2x e pintada por código
(`Ferramentas/gerar_interface.py`): moeda para as notas, placa para o Difícil,
a dupla e o TCC, e escudo para os desafios. A luz vem de cima e da esquerda,
cada cor tem poucos tons, sem degradê, e um pontilhado faz a passagem de um tom
para outro. Apagado, o selo mostra o contorno e a letra em cinza.

**A medalha do 100 no Difícil.** Quem tira a nota cheia no Difícil numa
matéria, sozinho ou em dupla, ganha uma medalha de ouro com fita, presa no canto
de cima do cartão dela na seleção de fases. Ela aparece em qualquer dificuldade
da vez, e de tempos em tempos um reflexo atravessa a moeda. Fica fora da conta
das menções (`Progresso::CemNoDificil`; a arte é a `DPIBHMedalha`, do mesmo
`gerar_interface.py`).

**A prova da semana.** Toda semana, de segunda a domingo, uma matéria do curso
é a prova da semana (em rodízio entre as obrigatórias; o TCC e as optativas não entram). Quem a joga nessa semana
enfrenta **a mesma prova** — a mesma semente: a mesma ordem, os mesmos números,
os mesmos tempos — e a nota entra num ranking que só vale até domingo, um por
modo e por dificuldade. A seleção de fases marca a matéria com um selo dourado e,
com o cursor nela, abre no canto um cartão com quanto falta, o pódio e o seu
lugar; o resultado diz o lugar ao lado da nota. A
matéria continua valendo como sempre (recorde, menções), e continua fechada
para quem ainda não chegou nela. Visitante joga a mesma prova, mas não entra no
ranking.

**As horas complementares.** Do boletim, o **Botão 1** abre o quadro das
atividades complementares: feitos de uma prova aprovada, cada um valendo horas,
uma vez. Três contam **por matéria** e levam o nome dela no resultado ("Fase
limpa em INF 213"): uma fase sem levar acerto (2 h), aprovado com até 10
acertos sofridos (3 h) e três aprovações na matéria (3 h). As outras valem uma
vez no curso: a virada (aprovado depois de a nota cair abaixo de 25), 15
raspões numa prova, 2 pontos extras usados, 10 coberturas ao parceiro, 3
poderes do orientador num TCC, a prova da semana e o pódio dela. A meta é de
**100 horas**; o boletim mostra quantas você tem, e o resultado, as que a luta
deu. As horas também são **moeda**: as optativas se compram com elas. Uma
optativa com preço (`"preco"` no desbloqueio, em `materias.json`) abre com a
regra dela cumprida e comprada — o Botão 1 duas vezes, na seleção de fases, onde o
painel de matrícula mostra o que ela pede, item por item, as suas horas contra o
preço e o botão de matricular-se. A
carga de 100 h conta tudo o que foi ganho e nunca desce; o que se gasta sai do
**saldo**, que o quadro das horas mostra ao lado ("para optativas: 14 h"). Além
das horas, a optativa pode pedir **requisitos** — pelo menos uma menção de ouro,
uma aprovação no Difícil, um tanto de horas ganhas, um tanto de aprovações — e o
cartão diz o que falta. Aprovado nela, o professor dela vira **orientador** do
TCC: ele aparece **a mais**, além dos três candidatos das maiores notas — e,
com mais de três cartões, a tela do orientador desliza para mostrar os outros.

**A nota extra, depois do 100.** A nota para em 100, mas a prova continua
contando por trás: o que o aluno ganharia acima da nota cheia vira a **nota
extra**, e cada acerto sofrido tira dela o mesmo que tiraria da nota (sem
passar de zero). Quem levou dano demais e perdeu a cheia não junta extra. Ela
não muda a nota, a aprovação, as menções nem a medalha: só desempata os 100.
No ranking de cada matéria, quem tem 100 aparece com ela ao lado ("+37.5"), e
entre dois 100 vem antes a extra maior; no resultado, ela vai ao lado da nota
final, e um 100 com extra maior que a do recorde é um recorde novo
(`Nota::Conta::Extra`). O ranking geral, o rival da turma e a prova da semana
continuam olhando só a nota.

**O rival da turma.** O cartão da matéria, na seleção de fases, mostra quem
está logo acima de você no ranking dela — na lista do modo e da dificuldade da
vez — e quanto falta para passá-lo ("Rival: 90112 (2º) · faltam 2.41"). Quem
lidera vê quem vem atrás; quem nunca jogou vê o último da turma. Na tela do
resultado, uma linha diz quem a nota passou e o lugar novo ("Você passou 90112:
agora é o 2º da turma"), ou quanto faltou para o mais perto, se ficou a menos
de 5 pontos. O visitante, que não entra no ranking, lê no condicional ("você
passaria").

O **Ranking** — do menu, a média do curso; do boletim, a matéria em foco — tem
**quatro listas**: **Normal**, **Difícil**, **Normal em
dupla** e **Difícil em dupla**, trocadas com o manche para os lados. Cada nível
tem o seu topo: quem joga no Normal não disputa com quem escolheu o Difícil.
A tela abre na lista da partida, e a tela de resultado diz "NOVO RECORDE!"
pelo recorde **dessa** lista. Para o mapa do curso, passar é passar: a matéria
abre com 60 em qualquer uma das quatro. Cada linha traz a personagem do aluno
(as duas, na dupla), de capelo para quem já se formou.

**Na dupla, o mapa é o de quem está mais atrás.** Uma matéria só abre para a
dupla se estiver aberta para **os dois**: quem tem menos matérias liberadas não
joga o que ainda não alcançou. Quando só um dos dois falta, o cartão da matéria
diz quem ("J2 precisa passar em INF 110"). Passar jogando em dupla destranca a
próxima matéria para cada um, como no solo.

Parado no menu, o gabinete entra na tela de atração, que reveza os cartazes:
a chamada, os melhores do curso — no Normal, no Difícil e as melhores duplas
nos dois, cada um com a sua personagem ao lado da matrícula — e o **mural dos formados** — quem passou no
TCC, de capelo, dos mais recentes, com a data em que passou.

Ao sair de uma batalha (ou do ranking), a seleção de fases volta com o cursor
na **última matéria escolhida**, e não no INF 110. Uma partida nova começa do
começo da grade. Trocar de matéria acende, num lampejo ciano, só a ligação de uma
à outra — a luz corre do ramo de quem saiu, pelo pedaço do tronco entre as duas,
até o de quem chegou, e some em meio segundo — e o losango em foco dá um pulo e
o reflexo de luz passa por ele. Os losangos são pixel art de 64 × 32,
desenhada em 2x (`Ferramentas/gerar_interface.py`): aresta em escada 2:1,
rampa de sete tons com a matiz andando (a sombra puxa para o violeta, a luz para
o amarelo), contorno seletivo, luz de borda e luz refletida, as facetas
lapidadas e o pontilhado só na passagem da mesa para elas.

Na tela de **Opções** — do menu principal, ou do **Select** de qualquer jogador
numa tela de menu —, ficam:

- o volume da **música** e o dos **efeitos**, de mudo a 10;
- a **tela cheia** (só no computador: no gabinete o jogo é sempre em tela cheia,
  e a linha nem aparece);
- a **hitbox**: mostra na batalha o círculo cheio onde um tiro acerta o aluno de
  verdade, bem menor que o desenho dele;
- o **daltonismo**: desligado, **deuteranopia**, **protanopia** ou
  **tritanopia**. Ligado, o jogo ajusta todas as cores — as imagens, as linhas,
  as caixas e o texto — para cada tipo de visão de cores: a diferença entre o
  vermelho e o verde (nas duas primeiras, as mais comuns) ou entre o azul e o
  amarelo é levada para as cores que aquela visão distingue bem (a simulação de
  Machado, Oliveira e Fernandes, e a correção de Fidaner). As linhas e o texto mudam na hora; as imagens, ao sair
  da tela de Opções.

O manche para cima e para baixo escolhe a opção, e para os lados (ou o botão 1)
troca. As opções são da máquina, e não do aluno: ficam em `Saves/opcoes.cfg` e
valem para todos que jogarem ali até alguém trocar.


Uma partida começa pela matrícula. Depois de escolher **Modo Solo** ou **Modo
Dupla**, cada aluno digita a sua no teclado da tela — o manche escolhe a tecla, o
botão 1 digita e o botão 2 apaga (com o campo vazio, volta ao menu) — e confirma em **ENTRAR**. Não é preciso dizer
se a conta é nova: se já existe um perfil com aquela matrícula, ele abre e traz
de volta a aparência escolhida; se não existe, o perfil nasce ali. Quem ainda
não passou na **INF 110** — o aluno novo, o visitante e quem ainda está no
começo — escolhe então entre **Jogar agora** (uma personagem sorteada, sem
montar nada; quem já tem uma fica com a dele) e **Personalizar personagem** (a
criação de sempre, peça por peça), e o perfil novo só é gravado depois dessa
escolha. Na dupla, cada um escolhe a sua. Na primeira vez de
uma matrícula, depois da dificuldade e antes da seleção de fases, vem a **fase
tutorial**: a **INF 191 — Introdução à Ciência da Computação**, com o Prof.
Silva, um professor genérico de óculos e gravata. Ela dura pouco mais de um
minuto — e menos para quem já joga bem: cada etapa acaba antes quando o aluno já
mostrou o que ela ensina (seis segundos sem levar tiro para desviar e para o
foco, oito acertos para atirar, os dois juntos na nota que sobe e desce, e o
Ponto Extra gasto), e quem desvia e acerta tudo termina em uns 40 segundos. Ela abre com um letreiro, **TUTORIAL**
("INF 191 · aprenda a jogar em um minuto"), e fora ele e o do fim não tem uma palavra na
tela: primeiro cai uma chuva lenta com o **manche**
desenhado acima do aluno, apontando para cada lado (desviar); depois o professor
para, e aparece o **Botão 1** sendo apertado e uma linha tracejada até ele
(atirar); a cada acerto, um **"+" verde** voa até a ponta da barra da nota, que
ganha uma seta para cima, e a cada tiro levado, um **"−" vermelho** e a seta
para baixo; então vêm anéis cheios e lentos com o **Botão 4** segurado (o
foco); depois o professor solta um **Ponto Extra** acima do aluno, com uma seta
verde tracejada até ele, e quem já tem um vê o **Botão 2** piscando no meio de
uma chuva cheia — o botão que a limpa; e no fim, um visto verde, o som de vitória e o
letreiro **TUTORIAL CONCLUÍDO!**, por quatro segundos. Fora do gabinete, a tecla de cada botão
aparece numa plaquinha embaixo do desenho. Ninguém reprova (a nota não desce
de 15), e a prova acaba sozinha, sem tela de resultado: a nota não vai para a
ficha, não conta tentativa e a INF 191 não aparece na seleção, no boletim nem
em conta nenhuma do curso. Dali, a página das **menções** do "Como Jogar" —
cada selo e como se ganha —, e o botão 1 segue para as matérias (na dupla,
basta um dos dois ser novo; quem sai do tutorial pela pausa segue o mesmo
caminho). A tecla
**VISITANTE** entra sem se identificar, e nesse caso nada é gravado.

A personagem é vista de costas, olhando para o professor, e é montada peça por
peça: **15 cabelos** em 16 cores, 9 tons de pele, 8 camisas, 7 calças, 4
sapatos e mochila ou bolsa, cada peça na cor que você quiser. A tela é uma
tabela: uma linha por parte, com o **objeto** numa coluna e a **cor** na do lado
(com a amostra dela). O manche para cima e para baixo escolhe a linha, para os
lados percorre as opções da coluna em foco — a célula diz em qual delas você
está ("3 de 15") —, e o **Botão 3** passa do objeto para a cor e de volta.
Para terminar, há o botão **CONFIRMAR** depois da última linha: o manche desce até
ele passando por todas as linhas, e o **Botão 1** só vale nele — a personagem
só é gravada quando se aperta o Botão 1 com o CONFIRMAR aceso.
Quem já tem perfil troca a personagem quando quiser: na tela de dificuldade,
com o **Botão 3** do próprio painel, ou no boletim, com o **manche para cima**.

Quem passa no **TCC** se forma, e a personagem ganha o **chapéu de formatura**
para sempre — já na tela do resultado, e depois em toda prova e na criação de
personagem. Ele não é uma peça: não se escolhe nem se tira, e vai por cima de
qualquer cabelo. Nem fica gravado à parte: quem se formou é quem tem o TCC
aprovado, e o recorde só sobe. O visitante também se forma, mas só até o fim da
sessão.

Antes de cada batalha, uma **tela de carregamento** escura cobre o campo: o
código e o nome da matéria, o professor e uma barra enchendo. A batalha só
aparece pronta — o véu some, e só então o professor ataca e a música começa.

**A HUD da batalha conta o que acontece sem texto:**

- **as bordas do campo** são onde você para: dois trilhos dos lados e o painel
  da faixa da nota embaixo, exatamente onde o desenho do aluno encosta (em
  cima, uma linha tracejada discreta, porque ali é o lugar do professor). A
  parede **acende** quando você chega perto dela;
- **onde está o professor**, na horizontal: um brilho vermelho leve na borda de
  baixo, com um "prof" pequeno no painel, embaixo de cada corpo dele — dá para
  saber em que coluna ele está sem tirar o olho do próprio pé;
- **o campo pisca pelas bordas** a cada acontecimento: vermelho no acerto
  sofrido, ouro no Ponto Extra, lilás na troca de fase;
- **o tempo da fase** é a ampulheta colada no professor: a areia cai do bulbo de
  cima para o de baixo, pulsa em vermelho nos últimos 3 segundos (com o relógio
  piscando) e, na fase seguinte, a ampulheta vira meia volta e recomeça. Antes
  era uma cápsula do verde ao vermelho que se enchia de volta — e o aluno a lia
  como a vida do professor ("ele recuperou tudo?");
- **o quadro** no canto é de giz: diz o que a parte da prova é, e o apagador
  passa quando o texto troca;
- **cada tiro responde**: uma faísca miúda no acerto no professor, uma explosão
  laranja no projétil derrubado, um anel vermelho em volta de quem é acertado,
  um dourado em quem pega um Ponto Extra e três riscos azuis na sua borda
  quando um projétil passa raspando.

## A nota

Toda prova começa em **40**, inclusive para quem já foi bem naquela matéria — a
nota anterior continua guardada na ficha como informação, mas não é o ponto
de partida.

A **barra da nota**, na base da tela, tem duas marcas: a âmbar no **40**
(terminar entre ela e a verde leva ao exame) e a verde no **60** (a
aprovação). Ela corre atrás da nota em vez de saltar: um acerto sofrido deixa um
**rastro vermelho** do que foi perdido, que encolhe em seguida, e a barra
sacode; a nota que sobe dá um clarão. Abaixo do 40 a moldura pulsa em vermelho,
e no 100 ela brilha em ouro.

Subir até **60** é fácil e custa poucos acertos. Acima disso cada
ponto custa mais que o anterior: a nota cheia sai por **301 acertos**, e uma
batalha de 60 segundos tem tempo para até 500 tiros (a do TCC é mais longa,
mas o Hugo blindado só toma dano nas janelas). O ganho de cada acerto
acompanha a duração das fases: a nota sobe por segundo o mesmo que subia quando
as fases tinham 17 segundos. Apesar de ser possível, ainda estou achando
difícil, porque é necessário seguir o Boss que em alguns movimentos são mais rápidos. Talvez eu diminua
esse número depois de receber feedback externo.

**Arriscar compensa.** A Dúvida lançada perto do professor vale mais: o ganho
do acerto cresce de 1 vez, a 470 px dele ou mais, até **1,5 vez**, a 170 px ou
menos — e, a partir de 1,35, a resposta sobe com dois pontos de exclamação
(**!!**) em vez de um. Do fundo do campo, onde você nasce, vale o de sempre; e
encostar no professor continua derrubando a nota. O projétil que passa
**raspando** em você sem acertar — entre o seu colisor e a borda do desenho —
paga um terço de um acerto, com três riscos azuis na sua borda. Cada projétil
vale um raspão só; o que está parado não conta, nem o de quem ainda pisca
depois de ser atingido. Em dupla, os dois se repartem como os acertos.

Há um segundo freio, independente da curva: **quem é atingido três vezes para em
99,99** naquela tentativa, por mais tempo que fique em tela. É isso que faz o 100
significar "subiu a curva inteira **e** quase não foi atingido" em vez de ser só
uma questão de paciência — e é por isso que as notas aparecem com duas casas
decimais em todo lugar.

**O ajuste automático de dificuldade.** Quem vem reprovando numa matéria que
ainda não passou ganha, sem aviso, uma prova um pouco mais leve: a cada **duas
reprovações seguidas** ali, um degrau, até dois. Cada degrau deixa os tiros do
professor **6% mais lentos** e tira **15% a menos** da nota por acerto sofrido.
Aprovar zera a conta, e quem já passou na matéria joga a prova de sempre. Só no
**Normal**: no Difícil o aluno escolheu o desafio. Na dupla vale o menor degrau
dos dois — só alivia quando os dois vêm reprovando. É o canal de *flow*
(Csikszentmihalyi): desafio demais para a habilidade vira ansiedade, e a prova
volta devagar para dentro do canal. O degrau de cada tentativa vai para o
`tentativas.csv` (coluna `ajuste`), e a condição `sem-ajuste` desliga o ajuste
para o experimento (`Regras/Ajuste.h`).

## O curso

As matérias formam uma grade de cinco colunas, e cada uma abre conforme o que já
foi aprovado:

| Coluna | Matérias | Abre quando |
|---|---|---|
| 0 | INF 110 — Programação 1 *(André)* | sempre |
| 1 | INF 213 — Estruturas de Dados *(Salles)* | INF 110 aprovada |
| 2 | INF 250 — Organização de Computadores *(Ricardo)*, INF 220 — Banco de Dados *(Thiago)*, INF 340 — Linguagens de Programação *(Luizinho)*, INF 331 — Linguagens Formais e Autômatos *(Vladimir)*, INF 332 — Projeto e Análise de Algoritmos *(Arroyo)* | INF 213 aprovada |
| 3 | INF 420 — Inteligência Artificial *(Júlio)*, INF 221 — Engenharia de Software *(Maria Lúcia)*, INF 321 — Programação Web *(Lucas)*, INF 310 — Programação Concorrente e Distribuída *(Vitor)*, INF 451 — Sistemas Operacionais *(Goulart)* | 2 aprovações na coluna 2 |
| 4 | TCC — Trabalho de Conclusão de Curso *(Hugo)* | 2 aprovações na coluna 3 |
| 5 *(optativas)* | INF 425 — Ciência de Dados *(Daniel)* | INF 213 aprovada, pelo menos 5 menções de ouro, 3 "prestando atenção" e 1 no Difícil, e 25 h de horas complementares — a da precisão |
| 6 *(optativas)* | INF 429 — Visão Computacional *(Michel)* | INF 213 aprovada, pelo menos 4 menções de ouro, 3 "sentar na frente" e 2 no Difícil, e 20 h de horas complementares — a de quem vê de perto |
| 7 *(optativas)* | INF 491 — Tópicos Especiais, Bioinformática *(Sabrina)* | INF 213 aprovada, pelo menos 3 menções de ouro, 3 no Difícil, 2 "prestando atenção" e 2 "sentar na frente", e 22 h de horas complementares — a do Difícil |
| 8 *(optativa secreta)* | INF 216 — Projeto e Implementação de Jogos Digitais *(Lucas Ferreira)* | **não aparece** até o aluno passar em 10 matérias no Difícil e ter a nota cheia (o 100) em 6 — quaisquer, as optativas inclusive; não custa horas |

Toda matéria tem professor e batalha — as doze do curso, o TCC, do Hugo, que é
a última e a mais difícil do curso, e as optativas INF 425, do Daniel, INF 429, do Michel, INF 491, da Sabrina, e a secreta INF 216, do Lucas Ferreira. A INF 332 e a INF 451 entraram depois: no
`materias.json` elas ficam no fim da lista (o índice de cada matéria é o da
batalha na simulação e na linha de base, e nenhum podia mudar), e na grade, a
INF 332 embaixo da INF 331 e a INF 451 embaixo da INF 310, à direita dela. Ter professor e
ter batalha são coisas separadas de propósito (uma matéria pode existir na grade
antes de ter luta), e cada professor aparece uma vez só na grade.

Quem decide tudo isso é `Assets/materias.json` — a ordem, as colunas, as regras
de desbloqueio, o professor e qual chefe atende cada matéria. Não há lista de
matérias no C++.

**As optativas.** Uma matéria com `"optativa": true` fica numa ala à direita da
grade: com o cursor passando do TCC, a seleção de fases desliza até ela e o
título vira "OPTATIVAS" (a borda direita avisa "OPTATIVAS »" enquanto ela
existir, e a esquerda, "« OBRIGATÓRIAS", para voltar). Cada página da ala tem
até quatro colunas; com mais, ela continua para a direita ("MAIS »"). As
optativas contam no "Aprovadas: N de M", como as obrigatórias. São **mais difíceis** que as
obrigatórias, pedem **requisitos** além das aprovações (uma menção de ouro,
horas ganhas...) e se **compram** com horas complementares; o prêmio é um
**orientador novo** no TCC — o professor da optativa aprovada aparece a mais,
além dos três candidatos das obrigatórias. A primeira é a INF 425, Ciência de Dados, do Daniel; a
segunda, a INF 429, Visão Computacional, do Michel; a
terceira, a INF 491, Tópicos Especiais, Bioinformática, da Sabrina. Uma optativa
não pede outra, nem matéria além da INF 213: o que ela pede são menções, e as
horas da compra. As três pedem **mais ou menos o mesmo esforço** — nove ou dez
menções e de 20 a 25 h —, e nenhuma é "a próxima" da outra: cada uma puxa para um
jeito de jogar (a precisão, o de perto, o Difícil). Todas pedem aprovações no
**Difícil**, e a tela de dificuldade diz isso no cartão dele. A matrícula é uma festinha: as horas
pagam em fichas douradas, que saltam do painel até o losango girando como
moedas, e ele dá dois pulinhos, com um anel dourado e faíscas
(`FestaDaMatricula.h`). Para ver a compra e a festa de novo, quem
desenvolve aperta **F9** na seleção de fases: as matrículas nas optativas são
desfeitas, as horas voltam e a ficha é gravada (as notas ficam).

**A optativa secreta.** Uma matéria com `"secreta": true` nem aparece — nem o
losango na grade, nem a linha no boletim — até a regra dela estar cumprida;
então ela surge na ala das optativas, aberta. Mas **os números do jogo a
contam desde o começo**: o "Aprovadas: N de 17", as menções possíveis, o "de
quantas" das horas e a média do ranking ("sobre as 17 matérias"). Quem conta os
losangos da grade acha 16 — uma a menos —, e a conta não fecha de propósito: é a
pulga atrás da orelha de que há mais uma.
É a INF 216, Projeto e Implementação de Jogos Digitais, do Lucas Ferreira: pede
**10 matérias aprovadas no Difícil** e **6 com a nota cheia** (o 100) — quaisquer,
as optativas inclusive —, e não custa horas: quem chegou até ali já pagou.

**O código secreto.** No menu inicial, o clássico dos fliperamas — **cima, cima,
baixo, baixo, esquerda, direita, esquerda, direita, B, A** (no gabinete, o B é o
Botão 2 e o A o Botão 1; no teclado, as setas e as teclas B e A) — abre um atalho:
um aviso dourado pisca ("Um segredo te espera depois da INF 213...") e, na
partida que começa em seguida, cada aluno que entra leva `atalho@INF216` para a
ficha. Com ele, a INF 216 aparece **assim que o aluno passa na INF 213**, sem a
regra — com a mesma revelação. O A que fecha o código não escolhe a opção do
menu. O código vale para uma partida só: a atração do gabinete o esquece, e o
grupo seguinte não o herda. A matéria do atalho vem do `materias.json`
(`"atalho": "INF213"`), e a sequência mora em `Entrada/CodigoSecreto.h`.

A INF 216 tem **música própria**: a batalha dela toca o `secret_stage_bgmusic.ogg`
no lugar da música de sempre (o campo `"musica"` do `materias.json`).

**O dia em que ela aparece é uma surpresa.** A luta que cumpre a regra leva à
seleção de fases (as duas opções do resultado), e a seleção para tudo para a
**revelação** (`Curso/Revelacao.h`): a tela escurece e a câmera desliza até a ala
das optativas; quadradinhos dourados e ciano giram em espiral até o meio da
tela, cada vez mais rápido, a tela treme e um losango de contorno pisca; tudo
**estoura** — um clarão branco, três ondas em losango, uma chuva de faíscas — e
o losango da INF 216 nasce grande no meio da tela, com o reflexo girando e um
halo dourado pulsando. Desce o título **"MATÉRIA SECRETA DESBLOQUEADA!"**, com o
nome da matéria, o professor e os parabéns ("Você achou a 17ª matéria" — a que
faltava na conta). O Botão 1 manda o losango voar até o lugar dele na grade,
com o carimbo da festa da matrícula, e a faixa diz que ela está aberta. Tudo em
pixels, como o resto da seleção, e uma vez só: a ficha guarda
`revelada@INF216`. Para testá-la, quem desenvolve aperta **F10** na seleção de
fases: as secretas abrem para quem está jogando, com a revelação; o F9 as fecha
de novo, e a revelação volta a acontecer no próximo F10.

**Depois da revelação, o cartão dela é outro.** Com a INF 216 selecionada, o
painel de estatísticas da seleção vira um cartão de fliperama: a moldura em
néon troca de cor — magenta, ciano, amarelo — com três contornos de brilho, os
cantos viram colchetes brancos, linhas de varredura descem pelo fundo roxo, e
de tempos em tempos o cartão dá um *glitch*: fatias deslocadas e o título em
duas sombras, vermelha e ciano, que se separam. Um selo **FASE SECRETA** pisca
no canto, faíscas correm pela beirada, o professor vira **CHEFE SECRETO** e o
estado diz **NOVO DESAFIANTE!** — ou **HI-SCORE** e a nota, para quem já jogou.
As outras matérias mantêm o cartão de sempre (`StageSelect::AtualizarCartaoGamer`).

## O que fica gravado

Ao lado de `Assets/` o jogo cria uma pasta `Saves/`:

- **`<matrícula>.json`** — uma ficha por aluno: aparência do personagem, os
  recordes de cada matéria (sozinho e em dupla, no Normal e no Difícil), a
  última nota, com data, e quantas provas de cada matéria você terminou e
  quantas reprovou (o boletim; desde a versão 7 da ficha — uma ficha anterior
  abre com a contagem em zero), e quando cada matéria foi aprovada pela
  primeira vez (desde a versão 8; é a data do mural dos formados, e quem passou
  antes dela aparece no mural sem data), e quantos TCCs aprovados seus o
  professor de cada matéria orientou (desde a versão 9: o currículo de
  orientações), e as atividades complementares cumpridas (desde a versão 10), e
  as reprovações seguidas em cada matéria, de onde sai o ajuste de dificuldade
  (desde a versão 11), e a nota extra de cada recorde 100 (desde a versão 12).
  A nota vai para o disco **uma vez, no fim da batalha**, e não durante.
- **`prova_da_semana.csv`** — as notas da prova da semana: a semana (a data da
  segunda-feira), a matéria, o modo, a dificuldade, a matrícula, o parceiro, a
  nota e quando. Só acrescenta; o ranking da semana sai dele.
- **`opcoes.cfg`** — as opções da máquina (os volumes, a tela
  cheia, a hitbox e o daltonismo), em `chave=valor`. A tela de Opções o escreve na hora em
  que algo muda.
- **`notas.csv`** — a planilha do professor, com uma linha por aluno-matéria e
  os quatro recordes (as colunas do Difícil vêm por último).
  É regravada a cada batalha, então está sempre em dia e ninguém precisa lembrar
  de exportar. Ela é **derivada** das fichas: apagá-la não perde nada.
- **`tentativas.csv`**, **`tentativas_fases.csv`**, **`tentativas_resumo.csv`** e
  **`tentativas_toques.csv`** (os toca aqui da dupla aprovada) —
  os dados para pesquisa: uma linha a cada tentativa de batalha (quem jogou, em
  que dia, qual vez era, como terminou, tiros, acertos, Pontos Extras e, na
  dupla, coberturas, as chances de cobrir, o tempo com a mira presa e a
  distância entre os dois), uma a cada fase jogada, e o resumo de quantas vezes
  cada aluno jogou, passou e reprovou em cada matéria. Para comparar o jogo com
  e sem uma mecânica, o gabinete abre com `--condicao` (por exemplo,
  `--condicao sem-brilho`), e cada linha grava a condição em que foi jogada. As
  colunas, as condições, como analisar e o cuidado com a privacidade estão em
  `Documentacao/dados-das-tentativas.md`. O relatório pronto (onde a nota cai,
  em que tentativa se passa, quantos têm cada medalha) sai de
  `python3 Ferramentas/relatorio_tentativas.py`.

As chaves dos arquivos são sempre códigos, nunca posições. Reordenar as matérias
no JSON não reatribui a nota de ninguém.

## Os professores

Cada chefe tem três fases mais uma fase final, de 20 segundos cada (as etapas
do TCC duram 30), e uma identidade de ataque própria. A fase final acontece
quando a nota termina entre 40 e 59 — é o exame.

**Cada luta é outra.** Toda batalha sorteia uma semente, e cada professor tira
dela o que varia **dentro do conceito de cada fase**: a ordem das portas
lógicas do Ricardo, a temperatura de cada etapa do Júlio (escrita no placar),
o *planning poker* das sprints da Maria Lúcia, as regras que o Lucas
joga na `<div>`, a fita da máquina de Turing do Vladimir. O conceito é o mesmo
em toda luta; o que muda é o exemplo — como uma lista de exercícios em que cada
aluno pega outros números. Decorar o padrão não serve.

**O quadro diz só o que a parte da prova é.** O quadro-negro do canto de cima
mostra o título da fase ("Pilha: LIFO", "Tabela hash") ou o da etapa em curso,
quando ela é uma parte de verdade, de ao menos 6 s ("Programação dinâmica",
"temperatura = 0,8"). O que o professor anuncia a cada ataque — cada `insert`
do Salles, cada `SELECT` do Thiago, cada `{:ok, :chave}` do Lucas — mudava
rápido demais para alguém ler desviando, e não vai mais para o quadro: nas
descrições abaixo, "o placar diz" é esse anúncio do professor, que segue no
código (`Boss::AnuncioDaFase`) mas não é desenhado. O quadro lê
`Boss::TituloDaFase`.

**No Difícil**, cada professor sobe um degrau dentro da mesma ideia — mais
tokens, leques mais largos, relógios mais curtos —, medido para cobrar de quem
**só persegue o professor sem desviar**: esse reprova em parte das lutas, e
quem desvia ainda passa. O Normal continua sendo as fases como foram pensadas.

- **André — INF 110.** Programação 1, um conceito por fase, com o placar
  mostrando o código que ele está rodando — e os balões do BOCA. Na primeira,
  o fluxograma do `if`: balões numerados descem até o losango e seguem pelo
  ramo que a condição escolhe, e o confete cai na faixa daquele ramo; depois
  vêm o `else if`, o `switch` sem `break` caindo de case em case e a pegadinha
  `if (n = 0)`. Na segunda, o chão vira o vetor `v[0..11]` e de cada casa por
  onde o `i` do laço passa sobe um cacho de balões — o `i <= 12` estoura em
  *segmentation fault* e o `while (1)` só para no *Time limit exceeded*. Na
  terceira, funções: os argumentos voam até o cartão da função e o retorno
  volta, a passagem por valor ataca onde você estava e `segue(&aluno)` vai
  atrás de você. O exame é a prova no BOCA: um problema de cada fase, o balão
  do problema sobe no YES — e o último capota em *Runtime error*.
- **Salles — INF 213.** Estruturas de dados, uma por fase, com o placar
  escrevendo cada operação: uma pilha pendurada ao lado dele (push, pop e stack
  overflow), uma tabela hash que encadeia, busca e faz rehash na sua frente, e
  uma árvore binária de busca em que a chave desce comparando — e o seu tiro
  também é uma operação: tira o topo, derruba o nó e a subárvore junto. O
  exame é um bubble sort: os pares trocam na sua frente, e o vetor ordenado
  cai em rampa. Em qualquer fase pode atravessar uma capivara: embaixo dela os
  tiros soltos não te alcançam, e o seu não alcança o professor.
- **Ricardo — INF 250.** Uma matéria de hardware por fase, e o placar é a
  regra: palavras de bits atravessando portas lógicas (Sistemas Lógicos), o
  clock e os registradores que andam nele (Organização), o pipeline com a
  instrução no estágio de execução (Arquitetura) e, no exame, quatro Arduinos
  rodando o Blink.
- **Júlio — INF 420.** Inteligência artificial, e a batalha é um modelo de
  linguagem. Na primeira fase ele gera a frase "o mo de lo te pre diz" token a
  token, cada um nascendo na ponta da frase com um leque que mostra as chances
  do próximo: fria, a frase é uma curva lisa que vem na sua direção; quente,
  ela ziguezagueia e alucina, passando do fim. Na segunda
  convoca agentes que trabalham no ciclo ReAct — pensam,
  agem mandando a ferramenta em você e observam. Na terceira ganha guardrails
  que comem o seu tiro, e o modelo te prediz de verdade: mira onde você **vai
  estar**. No exame, o modelo degenerou em repetição e só gera "e".

- **Thiago — INF 220.** Banco de dados. A tabela `alunos` está escrita no
  campo e cada ataque é uma consulta sobre ela, com o SQL no placar: o `WHERE`
  varre as linhas que satisfazem a condição, a projeção varre a coluna e o
  `ORDER BY` troca as linhas de lugar. Em vez de desviar de projétil, você lê
  a consulta e sai da faixa que ela vai buscar. Na segunda fase a tabela muda
  na sua frente, e cada comando tem o seu gesto: o `INSERT` arremessa o
  registro novo em arco até a linha vazia, o `DELETE` risca a linha, que
  despenca e se espatifa no chão, e o `UPDATE` chuta o valor velho em você
  enquanto o novo voa até a casa. Na terceira, as transações: cada uma abre
  com um selo (T1, T2…) e prepara comandos das duas fases anteriores, que
  ficam na tabela como rascunho na cor dela — e no `COMMIT` tudo acontece de
  uma vez. Derrube o selo antes disso e é `ROLLBACK`: nada do que ela
  preparou acontece. O exame é o produto cartesiano, casa por casa.
- **Maria Lúcia — INF 221.** Engenharia de Software, um processo ou padrão por
  fase. Na **cascata**, cinco caixas descem em escada, e da caixa da etapa da
  vez cai, o tempo todo, o que ela produz — post-its, classes, código, bugs,
  dívida —, cada vez mais rápido. De tempos em tempos o cliente pede outra
  coisa, e na cascata não se volta atrás: o pedido vai para a primeira caixa e
  desce a escada inteira, virando o artefato de cada caixa e pagando em cada
  uma o custo de mudar ali — 1, 2, 3, 5 e 8 tiros, a curva de Boehm nos números
  do planning poker —, até estourar na etapa da vez ("Mudança nos Testes: custo
  ×5"). Derrubar o pedido no caminho sai mais barato quanto mais cedo. No
  **Scrum**, o quadro A FAZER · FAZENDO · FEITO: cada sprint planeja mais
  histórias (cada uma com os pontos que o poker deu), e a cada **daily** o
  cursor dela arrasta o quadro uma coluna — na FAZENDO a história trabalha e
  atira, a mais pesada mais; o que estava FEITO cai como incremento no seu
  campo e estoura. O tiro tira a história da sprint, e o burndown no canto mostra
  os pontos que faltam. Nos **padrões de projeto**, o Observer — você é o
  sujeito: os olhos se inscrevem um a um e orbitam acima de você, ligados por
  uma linha, e quando você vira (muda de direção) é `notifyAll()`: uma onda
  sai de você e todos atiram. Se você passa um tempo sem virar, eles fazem
  polling — a linha fica âmbar, cada um pergunta `getEstado()` e atira assim
  mesmo —, e o olho derrubado cancela a inscrição. Depois, o Decorator: a bala nasce ao lado
  dela, sai para fora e ganha camadas no caminho — Rápida (anel amarelo),
  Dividida (azul) e Teleguiada (vermelho), que persegue você por 2,2 s com a
  linha de mira à vista. Cada tiro seu tira o decorador de fora. No
  exame, a frase dela: **não há bala de prata**. O lobisomem de Brooks — o
  projeto de software — persegue você e uiva, blindado; ela atira as
  promessas (IA, UML, low-code...), e elas perseguem você, fazendo a curva. A
  que bate no lobisomem não o mata: se desfaz em bugs contra ele, e ele cresce.
  A que você derruba antes é o teste com usuário, da IHC que ela pesquisa.
  Nada disso depende do que está em campo: o Ponto Extra limpa a tela e o
  lobisomem volta — a complexidade essencial não some.

- **Vladimir — INF 331.** Teoria da computação: um autômato que lê a palavra
  e atira cada letra lida, um compilador (ele também dá Construção de
  Compiladores) que quebra uma linha de código em tokens, monta a árvore
  sintática no campo e a transforma em instruções mirando em você, uma máquina de
  Turing de verdade — o castor mais ocupado de 4 estados, que escreve, apaga e
  relê a fita por 107 passos até parar com 13 marcas — e, no exame, o problema da
  parada com o 3x + 1. O "a" vai reto e o "b" persegue, até o Programa de
  Intercâmbio trocar os dois — e ele vale a luta inteira.
- **Luizinho — INF 340.** Linguagens de Programação — e Teoria da Computação,
  que ele também dá —, um assunto da ementa por fase: cada uma abre com a
  palavra latina por trás dele, e depois o placar mostra o código que ele está
  rodando. Pouco se repete de uma luta para a outra: o programa da primeira
  fase, os laços da terceira, os horários das contas e as exceções são
  sorteados.

  Na primeira, as amarrações: o campo é um programa — o global, a função `f` com
  um bloco dentro e a função `g`, cada bloco com a sua declaração de `x` no
  canto. O professor roda `atira(x)` num bloco, e a busca do nome anda de canto
  em canto, do bloco de dentro para fora, até achar quem declara o `x` — e esse
  bloco responde com um leque de tantos tiros quanto o valor. No fim, `g()`
  chama `f()`: no escopo estático o `x` é o do global, onde `f` foi escrita; no
  dinâmico, o do LISP antigo, é o de `g`, quem chamou. Na segunda, a mesma conta
  em JavaScript, PHP, Python e Haskell: os operandos voam até em cima de você, o
  convertido troca de cor no meio do voo, e o resultado ataca do jeito do tipo
  dele — o número é um anel, o texto é a palavra, o `TypeError` estoura onde a
  conta roda e o erro de compilação, no professor. Na terceira, o programa
  Termina: o professor mostra um laço e a entrada dele, o Termina responde se
  ele para, e o laço roda — cada volta é um anel de tiros, e o laço que gira
  desenha uma espiral; o que não para só acaba no Ctrl+C. No fim vem o Paradoxo,
  que pergunta ao Termina sobre ele mesmo e faz o contrário da resposta: o
  Termina muda de ideia cada vez mais depressa, até se contradizer e estourar —
  não tem como fazer um programa que sabe se outro programa termina. O exame é
  uma exceção subindo pela pilha de chamadas: cada faixa que não a trata cai em
  cima de você — e a repescagem é um `catch`.
- **Arroyo — INF 332.** Projeto e Análise de Algoritmos, a ementa em quatro
  provas. Na **análise**, a árvore de recursão: o professor solta T(n), que se
  divide em `a` subproblemas de tamanho n/b, que se dividem de novo até as
  folhas, e cada nó, ao se dividir, paga o trabalho f(n) em tiros — o custo de
  cada nível fica na tela: no merge sort todo nível custa o mesmo, no Karatsuba
  as folhas dominam, na busca binária é um tiro por nível. O placar mostra a
  recorrência e, quando a árvore acaba, o Teorema Mestre (`T(n) = 2T(n/2) + n =
  Θ(n log n)`); são cinco recorrências sorteadas por luta, o merge sort sempre
  primeiro. O nó é derrubável, e o que cai leva a subárvore junto: dá para
  **podar a árvore**. Nos **paradigmas**, três problemas de sala: o troco
  **guloso** (as moedas saem da maior para a menor e perseguem você; nos
  sistemas ruins o guloso erra, e erra com moeda a mais — o troco de 31 sai
  25+1+1+1+1+1+1, e o ótimo são 4 moedas), a tabela da **programação dinâmica**
  (a maior subsequência comum de ALGORITMO e LOGARITMO, preenchida em ondas
  diagonais — cada casa calculada chove, a que casa letra com letra chove em
  leque) e o **backtracking** das seis rainhas (colocadas linha a linha e tiradas
  quando não há saída, cada uma atirando pela coluna e pelas diagonais de baixo,
  com o que ela ataca desenhado no tabuleiro; achada a solução, as seis atacam
  nas oito direções). Nos **limites**, a rede de ordenação — seis fios descem o
  campo, e em cada comparador os dois valores fora de ordem trocam de fio na
  diagonal; embaixo saem ordenados —, e depois o **caixeiro viajante**, com
  5, 6 e 7 cidades: o número de rotas explode (12, 60, 360), o caixeiro tenta
  rota atrás de rota, cada cidade em que ele passa atira, e a melhor rota fica
  desenhada em ouro. A final é a **aproximação**: a têmpera simulada. Um enxame
  de soluções procura o mínimo de uma energia cujo vale mais fundo é você — e
  dois rasos, os ótimos locais. Quente, cada solução aceita até passo para
  pior (o critério de Metropolis, de verdade: `exp(-Δ/T)`), e o enxame se
  espalha; esfriando, desce para os vales, e quem cai num ótimo local fica
  preso lá e estoura. No meio da fase a temperatura volta a subir. A paisagem
  fica na tela: os anéis dos ótimos locais, rasos, e os seus, mais fundos; um
  termômetro na borda; e um risco vermelho a cada passo para pior que o
  Metropolis aceita. O placar diz o estágio ("Quente, T = 820: aceita passo
  pior (72%)", "Fria: só aceita o que melhora") e avisa quando o frio prende
  soluções num vale raso. Toda prova
  se refaz sozinha: o que o Ponto Extra limpa volta na rodada seguinte, porque
  o que anda é o algoritmo, e não os projéteis (`Recorrencia.h`,
  `Paradigmas.h`, `Intratavel.h`, `Tempera.h`).
- **Vitor — INF 310.** Programação Concorrente e Distribuída — e Redes, que
  ele também dá. Na primeira, semáforos: cada thread é uma coluna de
  instruções descendo até a seção crítica, quem não tem o semáforo se empilha
  na porta (a fila do `P(s)`, que o placar mostra) e o `V(s)` solta a pilha
  seguinte em leque, com mutex, semáforo de 2, espera ocupada e uma condição
  de corrida em que o saldo dá errado. As correntes prendem: preso, você fica
  lento, e a coluna em cima de você fura a fila. Na segunda, as nuvens mandam
  janelas TCP ao roteador do meio do campo, que só dá conta de 10 por RTT e
  descarta o resto em cacos; a janela segue o dente de serra do controle de
  congestionamento, desenhado num gráfico, e o Ponto Extra vira um timeout. Na
  terceira ele se divide pela nuvem em cliente e servidor, que trocam mensagens por
  um canal em arco: a caixa postal que enche, o rendezvous, a RPC que devolve
  um leque e o impasse dos dois mandando ao mesmo tempo. O exame é o jantar
  dos filósofos — os garfos andam de mão em mão, e o deadlock vira um cerco
  até o `kill -9`.
- **Goulart — INF 451.** Sistemas Operacionais, com o sistema inteiro em
  campo — e cada prova muda o lugar para onde você olha. Nos **processos**,
  ele é a CPU, e os processos são cartões que andam entre a fila de PRONTOS, à
  esquerda, a CPU, embaixo dele, e a E/S, à direita: o escalonador é Round
  Robin de verdade (`Escalonador.h`). O campo é dividido em seis **faixas**,
  uma por processo, e chove instrução na faixa de quem está na CPU (o de três
  threads chove em três faixas); a faixa do primeiro da fila fica tracejada,
  então é a fila que diz para onde fugir no próximo quantum. O `fork()` avisa
  em que faixa o filho chove, um gráfico de Gantt cresce no alto com cada
  fatia de CPU na cor do processo, e o processo que espera na fila morre com
  tiros: `kill -9`. Na **memória**, a paginação (`Paginacao.h`), e **você é a
  referência**: o chão são as oito páginas, uma coluna cada, com a entrada da
  tabela de páginas no pé (válida ou não, com uma linha até a moldura), e a
  coluna em que você está é a página lida. O placar faz a conta da MMU
  (`0x3A7F = página 3 + 0xA7F`); a memória física é um relógio de molduras no
  alto do campo, e a falta de página faz o ponteiro varrer, dando a segunda
  chance a quem tem o bit R — a vítima pisca e a coluna dela desaba. O
  professor também usa a memória: lê as páginas dele pelo mesmo relógio, e a
  falta dele derruba colunas pelo campo (a sua, que tem o R aceso, quase
  sempre escapa), e um leque mirado tira você do lugar. A memória encolhe a
  cada etapa — localidade, a mudança de fase e o **thrashing**, três molduras
  para oito páginas —, e quem anda por páginas demais faz o chão inteiro cair.
  Na **entrada e saída**, ele é o braço do disco (`Disco.h`): os pedidos caem
  numa trilha de 200 cilindros no alto, e ele os atende em FCFS, SSTF e SCAN,
  o elevador. O bloco lido desce na **coluna do pedido**, e a linha do braço
  até o próximo pedido mostra onde vai cair; o pedido esquecido pelo SSTF
  passa fome, fica vermelho e, quando enfim é lido, cai largo — e um pedido
  derrubado a tiros é E/S cancelada. O exame é a **nuvem** (`Virtualizacao.h`): ele é o hipervisor, e as
  VMs são caixas que andam pelo campo com os tiros do kernel **presos dentro**,
  quicando nas paredes — a VM isola, e o que você evita são as caixas. Só a
  instrução privilegiada sai: vira um trap que voa até ele, e ele a emula
  atirando em você; na migração ao vivo uma VM escorrega de um host a outro, e
  na elasticidade a carga sobe e a nuvem sobe mais VMs — a que você derruba
  some com os tiros dela, e ela repõe. Tudo anda pelo relógio do sistema: o
  Ponto Extra limpa a tela, e o escalonador, a memória, o disco e a nuvem
  continuam.
- **Daniel — INF 425, optativa.** Ciência de Dados, a primeira optativa — e mais
  difícil que as obrigatórias. O campo é um laboratório de dados: um gráfico de
  dispersão (o x é o ataque, o y a defesa), e os dados são **monstrinhos** de
  fogo, água e planta. No começo, três esperam longe de onde você nasce: **fique
  em cima de um até o anel dele fechar e ele é o seu tipo até o fim** — o
  elemento explode, e o selo fica ao seu lado. O triângulo (fogo vence planta,
  planta vence água, água vence fogo) fica desenhado no canto, e vale nos dois
  sentidos: o tiro do seu tipo passa por você, o do tipo que você vence você
  **absorve** (vale um pouco de nota), o do que vence o seu machuca; e o **seu**
  tiro tira o dobro do que você vence e a metade do que te vence. Cada elemento
  tem o seu efeitinho — a fagulha que sobe, a gota que cai, a folha que gira —,
  e eles contam o que aconteceu sem uma palavra: ao escolher, ao absorver, ao
  atravessar um do seu tipo, no rastro do seu tiro, no acerto com vantagem (o
  elemento explode, com um anel branco) e na resistência (só um arco cinza). A
  **coleta**: os dados voam das fontes (o sensor, a planilha e a API) e pousam no
  gráfico, cada espécie na sua região, e as ondas ensinam o triângulo na ordem —
  primeiro só os que você absorve, depois só os do seu tipo, depois só os que
  te vencem, e por fim todos misturados; parte deles é "medida" em você e passa
  por onde você estava. Nas **k-médias**, os pontos da coleta viram três grupos:
  a cada iteração, a linha de cada ponto até o centróide mais perto e o
  centróide deslizando até a média — e cada grupo atira um anel no tipo da
  maioria dele, que sai devagar e acelera. Depois chegam os **outliers**, que
  pousam longe de tudo e puxam um centróide para fora (a linha vermelha mostra
  qual); derrubá-los conserta o grupo. No **overfitting**, o próprio professor
  treina um modelo com os seus passos: os pontos brancos são os dados de
  treino, e a curva passa exatamente por todos eles, cheia de voltas. Os três
  **núcleos** do modelo, um de cada tipo, giram em volta dele e atiram juntos
  para onde você estava indo — um fantasma branco mostra onde o modelo acha que
  você vai estar, e quando a rajada chega e você não está lá, aparece "errou!" —,
  e também no lugar por onde você mais passou (a mira "decorado" aparece antes):
  quem muda o caminho faz o modelo errar. Um núcleo abre por vez, com um alvo
  amarelo piscando em volta; o fechado só faz "tim". Na **validação**, o modelo não generaliza:
  chegam dados novos (os pontos verdes, longe da curva), e o tracejado mostra o
  erro do modelo até cada um. A culpa é dele, e não sua: "overfitting: o modelo
  decorou, não generalizou", e um brilho dourado sai de você. A curva se desfaz em pedaços, os tiros do modelo
  param e os três núcleos ficam abertos: quebrá-los vale muita nota, e o tipo
  certo quebra em metade do tempo. O exame é a **matriz de confusão**: o campo
  vira uma grade 3 × 3 — as linhas são o tipo de verdade, as colunas o que o
  modelo previu —, e cada monstrinho voa do professor para a casa em que o modelo
  o pôs, com a contagem de cada casa no canto. Na diagonal (acertou) ele fica
  quieto; fora dela (errou), a casa acende em vermelho e ele atira em você, no
  tipo de verdade dele. O seu tiro o corrige: ele desliza para a diagonal e a
  correção vale nota. Quem não é corrigido a tempo (o anel branco em volta é o
  prazo) vaza para a produção e estoura num anel. Em cima, a acurácia sobe a
  cada correção, e na segunda etapa o modelo classifica mais depressa.
- **Michel — INF 429, optativa.** Visão Computacional, do
  professor que lidera o MaVIlab — uma optativa que pede
  menos reflexo e mais pensar em como a máquina vê. Na **imagem**, o meio do
  campo é uma **câmera escura**: o que ele arremessa na cena (em cima) também
  machuca, mas o perigo maior é a **imagem** de cada objeto do outro lado do
  furo, de cabeça para baixo — o que cai na cena **sobe** na imagem, o que vai
  para a direita vai para a esquerda, e a imagem do próprio professor está
  embaixo, invertida: é de lá que os tiros nascem. Um raio de luz liga cada
  objeto à imagem dele. No **foco**, o aumento oscila e o furo anda — com o
  aumento pequeno, o chão fica a salvo —, e no **desfoque** o que está fora do
  plano de foco vira um anel (o círculo de confusão), e o foco automático
  persegue a sua altura: perto de você, a imagem é um ponto. Nos
  **descritores**, o campo é uma grade: no **gradiente**, cada célula tem uma
  seta (o histograma de gradientes, em oito direções) e os tiros andam pela
  seta da célula em que estão — todas apontam para você, até a imagem girar e
  o descritor feito à mão não girar junto: o fluxo vira redemoinho. Na
  **convolução**, **os seus tiros são a imagem**: cada célula que um tiro seu
  cruza acende, e um filtro 3×3 varre a grade linha por linha; onde a resposta
  passa do limiar (a ReLU), a célula pisca e dispara em você. Atirar é preciso,
  mas o que você acende é o que a rede lê. No Difícil são **dois filtros**: o
  gaussiano (a janela amarela) responde onde você atirou, e o **de borda** — o
  Sobel, a janela rosa e tracejada — varre de trás para a frente e responde
  **ao lado**, na fronteira entre o aceso e o apagado: quem não para de atirar
  acende as duas coisas. No **pooling**, o maior de cada bloco 2×2 dispara mais
  forte, e no fim tudo vira um vetor — o anel do tamanho de tudo o que você
  acendeu; no Difícil, dois anéis, um por mapa, o segundo no vão do primeiro.
  Na **rede**, as camadas de neurônios cobrem o campo inteiro — a entrada perto
  dele, a saída perto do chão. O neurônio que passa do limiar **dispara**: as
  ligações fortes dele acendem em três linhas que piscam cada vez mais rápido
  (o aviso), e um **pulso** — um trem de tiros — corre por cada uma, cruzando o
  campo; a última camada dispara em você. **Derrubar um neurônio é o
  dropout**, com um tiro ou encostando nele — ao contrário do resto do jogo,
  aqui encostar no inimigo é o que salva: ele sai da rede por um tempo, as
  ligações dele ficam apagadas e tracejadas, e os pulsos delas, no caminho ou
  por sair, **se perdem na hora**. Você escolhe que caminho cortar, e atravessa
  a rede para chegar lá. Na **retropropagação**, a rede aprende qual saída está
  em cima de você, e as ligações até ela engrossam e ficam vermelhas; derrubar
  essa saída faz a época falhar (o anel dela se parte). Na **residual**, a rede
  fica funda e os atalhos dourados pulam duas camadas levando o pulso inteiro —
  o dropout no meio não os corta: é preciso derrubar onde eles chegam. O exame
  é no **MaVIlab**, e cada etapa se lê sem texto: na **segmentação**, o
  encoder-decoder pinta a máscara de onde você está, da grade 2×2 à 16×16 — a
  célula marcada **enche** até disparar, e a borda pisca no fim: é a hora de
  sair dela —, e ela vira pixels de tiro, com a do passo anterior pelo atalho (a
  linha tracejada liga onde você estava a onde está); na **recorrente**, a rede
  lembra do seu caminho — os pontos do seu rastro são a memória — e atira onde
  você **vai** estar: o fantasma com a mira é a previsão, e as linhas de mira
  mostram de onde sai a rajada. A LSTM lembra também da curva: quem quebra o
  padrão escapa. Na **detecção**, os colegas do laboratório, de jaleco, andam
  pelo campo, e o detector procura você entre eles: cada um tem uma caixa com a
  barra de confiança (a sua é branca), que sobe com o movimento e com os tiros;
  a linha de varredura passa enquanto ele procura, e quando o NMS escolhe, a
  caixa é cercada — e, se era você, o rastreador o segue atirando dos cantos.
  Quem fica quieto como um colega na hora certa passa despercebido; no Difícil,
  o detector é mais sensível.
- **Sabrina — INF 491, optativa.** Tópicos Especiais, Bioinformática, da
  professora que lê sequências e gira moléculas em 3D — a mais pesada das
  optativas, e a única em que **você carrega um estado**. Na **dupla hélice**,
  a molécula é um modelo 3D que gira no campo, e **só a frente machuca**: a
  parte de trás é um contorno apagado, por onde se passa. De pé, a hélice anda
  de um lado ao outro e solta as bases dos pares que passam pela borda; na
  **torção**, ela deita e desce sobre você como uma rosca — as brechas da fita
  de trás andam de lado, e quem atravessa anda junto, cada vez mais torcida; na
  **desnaturação**, o calor sobe (o termômetro na beirada) e os pares se soltam
  na ordem das pontes de hidrogênio: A–T, com duas, antes de G–C, com três, e
  o vizinho ajuda a segurar. O par que solta arremessa as duas bases em você, e
  a hélice incha onde já abriu. No **código**, você **carrega uma base** (o
  selo ao seu lado, e o anel na cor dela): a base que pareia com a sua (A com
  T, C com G; no RNA, A com U) não machuca — encaixa em você pelas pontes de
  hidrogênio, tracejadas até os tiros que pareiam, e vale nota —, e as outras
  machucam. As **cápsulas** de nucleotídeo livre giram no quarto de baixo do campo, e
  encostar numa troca a sua base. No **pareamento**, a professora anuncia a
  base da próxima onda, e a onda é quase toda dela; na **transcrição**, a
  polimerase lê a fita molde no alto e solta o RNA — com U no lugar de T, e o
  seu selo de T vira U —, e quem lê o molde à frente dela sabe que base pegar
  (a do próprio molde); na **tradução**, o ribossomo lê o mensageiro de três
  em três, e a **família do aminoácido** decide como as três bases do códon
  voam: o hidrofóbico vem reto e rápido, o polar abre devagar, o positivo
  persegue e o negativo espalha em anel — e o códon de parada solta a cadeia
  que pendia do ribossomo. Na **proteína**, a **cadeia** persegue você e
  cresce, e **o seu tiro é a protease**: o resíduo atingido corta a cadeia, e o
  pedaço menor se desfaz. No **dobramento**, ela colapsa num glóbulo de bolas e
  varetas — os hidrofóbicos se escondem no núcleo — que rola atrás de você, e
  de novo só a frente machuca, enquanto os polares borrifam água. No
  **encaixe**, o **sítio ativo** abre: um anel com uma boca que gira. Dentro
  dele você é o ligante — a água em movimento browniano e os inibidores morrem
  na parede, e o ΔG cai —, mas o seu tiro também morre nela: só sai pela boca.
  E o sítio ocupado se ajeita a você: é o **encaixe induzido** — a boca gira e
  o sítio passeia mais devagar, e ele fica dourado —, a **dessolvatação** — a
  água que entra pela boca evapora, porque o ligante a expulsou — e a
  **competição**: os inibidores que miram o sítio ocupado vêm em menor número
  e mais lentos.
  O exame é o **sequenciamento**: na **PCR**, cada ciclo de temperatura (95,
  55 e 72 °C) dobra as cópias, e derrubar o primer impede a fita de se copiar;
  no **shotgun**, os reads em leque se montam no contig, que gira no meio do
  campo como um ponteiro e cresce — só as pontas se deixam aparar; no
  **CRISPR**, a fita do genoma desce como uma parede, o guia está no placar, e
  a Cas9 só corta onde o guia casa e logo depois vem o PAM (N G G, sublinhado):
  ache o alvo, atire nele, e a fita abre ali.
- **Lucas Ferreira — INF 216, a optativa secreta.** Projeto e Implementação de
  Jogos Digitais — a batalha mais difícil do jogo, e a mais longa:
  cada fase dura 40 s, o dobro das outras — a da interface, com a câmera e a
  música, 80 s; a das regras, 48 s; o lançamento, com os créditos, 70 s — (e cada acerto
  nele vale um pouco mais que a metade, para a nota andar no ritmo de sempre
  enquanto o perigo dura o dobro). Ele não ensina matéria: **mexe nos sistemas do próprio jogo**,
  nas peças que até ali eram só a interface e as regras de sempre.
  A prova começa com ele mostrando **quem manda no jogo**: antes de qualquer
  tiro, o número da sua nota treme na placa da HUD e sai dela — a placa fica
  vazia —, puxado por um fio até o professor; na frente dele, o número é
  **reescrito**, dígito a dígito, de 40 até **100**, com o cursor piscando, e
  volta para a placa — dourado, com a placa do TESTE FINAL acesa. Como a nota
  esteve em 100, a **prova final fica desbloqueada**: a INF 216 sempre termina
  nela, com a nota que for. Só então a luta começa. Na **interface**, ele
  **arranca a barra da nota da HUD**: a barra de verdade treme no rodapé, voa
  campo acima (o lugar dela fica vazio, só o contorno) e varre o campo cheia
  até a **sua** nota, com o número junto. Na primeira passada a nota é o 100 —
  a barra cheia de ponta a ponta, sem vão por onde passar —, e o primeiro
  acerto dela derruba o 100 para **15**, o número despencando na placa. Esse
  acerto não conta entre os dois que se pode tomar antes de perder o 100.
  Depois, ela continua sendo a nota — acertar o professor a enche, apanhar a
  esvazia —, e só o pedaço vazio deixa passar. Primeiro ela sobe e desce, deitada; depois gira,
  fica de pé e é jogada de um lado ao outro; a cada passada espelha — quem
  passou por um lado tem de passar pelo outro na volta —, e no fim ela volta
  para o rodapé. O pedaço vazio fica marcado em verde, e uma linha mostra onde
  o cheio acaba. *Cuidado com o Ponto Extra aqui:* a onda dele limpa tudo o
  que é golpe do professor — e a barra em campo é um golpe dele. Se a onda a
  alcança, a barra **se quebra** em cacos, a nota escorre até **0** e a luta
  acaba; a tela de tentar de novo avisa, em vermelho: *"Você destruiu a sua
  própria nota."* Depois ele **liga o manche na câmera**. O aviso é forte: as
  quinas de um visor de câmera piscam em vermelho em volta do campo, o REC
  acende, um ícone de câmera aparece no meio com uma contagem 3-2-1, e um pino
  dourado mostra onde você vai ficar — sem uma palavra sobre o que muda. No fim da
  contagem você desliza até lá e **fica fixo** (num tripé), e o manche passa a
  mover a **câmera**: o mundo inteiro — os tiros, as caixas e o próprio
  professor — anda ao contrário na tela, e a grade do fundo anda junto. Para
  desviar, mova a câmera; para pôr o professor na mira do seu tiro, traga-o com
  ela — ele não sai da tela, e a borda o segura. A câmera também não sai do
  mundo: na borda dela ela para, e a borda acende. Ele atira anéis e leques,
  caixas paradas aparecem pelo mundo (o contorno pisca antes de elas machucarem),
  e o **cenário rola**: paredes de caixas, presas no mundo, descem com um vão — e
  como você não sai do lugar, só passa levando o vão até você com a câmera (na
  dupla, cada parede tem dois vãos, um para cada um). E no meio disso ele
  **pausa o jogo**: abre a pausa da batalha — a de verdade, com uma linha a mais,
  *Opções da câmera* —, e o ponteiro dele entra nas opções e liga *Inverter
  eixos*. A câmera passa a ir ao contrário do manche. Na segunda pausa ele
  desinverte (no Difícil, não), põe a *Suavização* em 90% e liga o *Tremor de
  tela*: a câmera escorrega — demora a pegar velocidade e continua depois que
  você solta — e a tela treme, com um tranco a cada pisão dele, que solta um
  anel. O visor muda de cor a cada tomada (branco, magenta, ciano), e no fim
  pisca em âmbar, e o manche volta para você.
  Por fim vem o **primeiro inimigo do jogo**: um **fantasma de
  fliperama** grande (o dobro de você), feito de blocos de **textura que faltou** — o xadrez
  magenta e preto que o motor põe no lugar da arte que não carregou —: a cúpula,
  dois olhos que seguem você e, embaixo, a barra de quatro pés que ondula
  enquanto ele flutua. E a
  **IA dele aparece**, como no modo debug de quem faz o jogo: o estado fica
  escrito em cima dele, e cada troca tem o seu aviso. Ele nasce no canto mais
  longe de você e **patrulha** os cantos, com o raio de visão desenhado; quem
  entra no raio leva um **"!"** — ele treme, em **alerta** — e então ele
  **persegue**, cada vez mais rápido (sempre mais devagar que você). De longe
  por um tempo, ele desiste ("?") e volta a rondar; e depois de acertar você,
  recua para o canto mais longe, como todo inimigo justo. Os **olhos** são o
  **ponto fraco**: dois tiros num olho e ele fica **atordoado** (e vale nota).
  E um **power-up** — a estrela — aparece longe dele: pegue-o e os papéis se
  invertem, os blocos viram **moedas** e é **ele que foge**; cada bloco que
  você encosta é nota, e pegar todos o derrota (com bônus) até o respawn, no
  canto dele. No fim do power-up os blocos piscam: é a hora de se afastar. E
  no meio da etapa o professor **reescreve a IA com o jogo rodando** — o *hot
  reload*: um painel de código escreve, letra por letra, a diff do que mudou.
  Na primeira, o fantasma ganha a **investida**: quando você está perto, ele
  para, treme e **mira** — uma linha vermelha que segue você e trava no fim —, e
  então **avança em linha reta**, muito rápido; se bate na parede, fica
  **atordoado** ("PAREDE!"), e é a hora de atirar no olho. Na segunda, ganha a
  **previsão**: ele persegue (e mira) onde você **vai** estar, e a mira
  magenta mostra esse lugar, à sua frente — mudar de rumo é o que o engana. E
  ele não fica só aí: o fantasma **volta nas regras** (sem as recargas).
  A **física** é a prova inteira: o jogo vira **de plataforma**, e é ele quem
  escolhe para que lado a gravidade puxa. Uma seta avisa, e a virada arremessa
  você no chão novo — o desenho gira com os pés nele, o seu tiro sai para o
  lado oposto e o professor some e reaparece lá, no "céu". No chão você anda,
  e empurrar para longe dele **pula** (segurar pula mais alto, soltar corta o
  pulo). O primeiro lado é sempre o chão de sempre; os outros três, sorteados,
  e cada um tem o seu desafio: no **chão**, pilhas de caixas de colisão
  deslizam de um lado e do outro, de alturas diferentes — pule; na **parede
  esquerda**, lanças correm rente a ela em duas alturas, avisadas na ponta de
  onde vêm — pule a de baixo, fique para a de cima; no **teto**, chovem blocos
  (a sombra avisa onde) que estilhaçam no chão em fagulhas, uma para cada
  lado, e moedas, que pagam a quem as pega; na **parede direita**, o chão é uma
  **esteira** que leva você até o moedor, na ponta, e os buracos de espinhos
  vêm com ela — ande contra ela e pule.
  Nas **regras** — a fase mais longa — o fantasma da interface volta e passa
  pelas três primeiras etapas, e cada regra mexe nele também. A da nota: a
  **inversão** — acertar o professor passa a **tirar** nota, e os tiros dele
  viram **moedas**, que passam por você e dão nota (o professor fica vermelho
  com um "−", você ganha um anel dourado com um "+") —, e o fantasma também
  vira moedas e foge, até as regras voltarem e as moedas que sobraram piscarem
  de volta em tiros. A do campo: no **fogo amigo**, o seu tiro que **erra** o
  professor sai por cima e volta por baixo, no mesmo lugar — quem atira parado
  acerta a si mesmo —, e o tiro dele que sai por baixo reaparece em cima,
  enquanto o fantasma volta a caçar. A do tempo: o **FPS**. O jogo perde o
  limite de quadros, e um contador de FPS — em sete segmentos, como o de quem
  mede o jogo, com o gráfico dos últimos segundos — fica no canto, por cima de
  tudo. O professor atira de dois jeitos: o tiro **vermelho** foi programado
  **sem deltaTime** — anda tantos pixels por quadro —, então **corre com o
  FPS**, numa espiral de dois braços (a 144 FPS, duas vezes e meia mais rápido,
  e o rastro dele mostra o quanto); o **azul**, um relógio, usa o deltaTime e
  desce sempre na mesma velocidade, em paredes de ponta a ponta com um vão só,
  cada um longe do anterior. O FPS é **seu**: segurar o **foco** liga o modo
  economia e o jogo cai para **30 FPS** — o vermelho em câmera lenta, e você
  ganha o anel frio —, mas focado você anda devagar, e para chegar ao vão da
  parede azul é preciso soltar o foco e correr. Soltar tem um respiro: por 0,4 s
  o jogo segura a câmera lenta, e só então o FPS volta a subir — e quem soltou
  depois de segurar o foco um instante ganha um **impulso** (0,6 s a 1,7 vez a
  velocidade, com um rastro ciano) para atravessar o campo até o vão. O fantasma também foi feito sem
  deltaTime: a 144 FPS ele te alcança, a 30 você o despista. No Difícil, o
  teto é 240. Ao fim do FPS, o fantasma se desfaz em faíscas — por enquanto. A
  do estado: o **quick save** guarda a sua nota num disquete — e o disquete fica
  vivo no campo, com a nota dele em cima, comparando-a com a sua. Se a do save é
  **maior** (você perdeu nota desde então), ele vale mais e **foge** de você,
  verde e assustado; se é **menor** (você ganhou), ele fica vermelho e bravo e
  **te persegue** — quanto maior a diferença, mais rápido. Quando ele
  **encosta** em você, é o quick load: você volta para onde estava no save, com
  a **nota do save**, para o bem e para o mal. Pegue o save que vale mais; fuja
  do que vale menos. Fugindo, ele é alcançável: **encurralado num canto**, ele
  **trava** — numa gaiola dourada — antes de escorregar pela parede, e cada tiro
  seu o faz **engasgar** (o drive lendo, um arco que gira): atirar sem parar faz
  o save andar aos trancos. O tiro segura também o save que te persegue. Depois
  de cada load, um save novo.
  O exame é o **lançamento**, e o jogo sai com bugs — sem nenhum recado no
  quadro: cada etapa entra com um *glitch* na tela, e o que acontece se vê no
  campo. Primeiro o **Ctrl+D**: o jogo duplica você, e o **gêmeo** é o seu
  espelho na linha do meio do campo — você anda para um lado, ele para o outro.
  Só um dos dois tem a **hitbox** (o círculo do modo debug, com a caixa de
  seleção do editor em volta): o tiro machuca esse e atravessa o outro, apagado.
  Ela pula de um para o outro quatro vezes — um fio tracejado e o círculo
  piscando avisam antes — e termina com você. E chove, em vermelho, na metade de
  quem acabou de receber a hitbox: a cada troca, quem a tem cruza o meio, e o
  outro cruza junto, ao contrário. Depois o jogo **trava** ("não está
  respondendo"): a tela embranquece, todo tiro congela e a janela do sistema abre
  no campo — encostar nela machuca. Atire em ESPERAR (vale nota) e ele volta de
  onde parou; em FECHAR, cada tiro congelado estilhaça; sem escolha, ele volta
  acelerado. Da segunda vez, o ESPERAR troca de lado, e o ponteiro do professor
  pega a janela pela barra de título e a **arrasta** pelo campo — e ela deixa o
  rastro de quem não redesenha, cópias que também machucam e somem aos poucos.
  A escolha redesenha a tela. Depois o gênero muda: é **Space Invaders**. Você
  desce a um trilho no fundo e só anda para os lados; uma **frota de bugs**
  marcha de um lado ao outro, desce a cada batida na borda e atira, e quatro
  **barreiras** verdes seguram os tiros — os dela e os seus —, rachando e se
  desfazendo bloco a bloco. Cada bug cai com um tiro e vale nota, zerar a frota
  vale um bônus, e a onda seguinte chega mais baixa e mais rápida; a frota que
  alcança as barreiras **invade**: acerta você e volta para o alto. O **Ponto
  Extra** ajuda — a onda dele desfaz os bugs que alcança —, mas não é preciso.
  E o professor é o **disco voador** do fliperama: sai pelo lado e, de tempos em
  tempos, cruza o alto do campo por cima da frota soltando bombas — só aí o
  tiro nele conta, e vale o **dobro**. No fim, os **créditos** sobem de baixo,
  como no cinema — são enfeite, o tiro passa —, e param inteiros na tela, com o
  "OBRIGADO POR JOGAR" dourado e uma chuva de confete, uns 7 s antes do fim
  para ler tudo. São os créditos do próprio jogo: uma paródia da vida
  acadêmica, a programação de Nathan Lopes, a arte feita no Aseprite, o CLion,
  a INF 216 em que ele começou, os professores do DPI no elenco — e "BUGS
  CONHECIDOS · NENHUM". Os bugs conhecidos mergulham em você: primeiro um a um,
  do alto; depois, em **revoadas** que saem dali mesmo, das letras do NENHUM,
  abrindo em leque (no Difícil, de todas as seis, mais rápidos e com a curva
  mais fechada). Cada um vale um pouco de nota, e encostar machuca. O professor
  assiste do canto, sem levar tiro.
- **Lucas — INF 321.** Programação Web, na ordem da matéria, e tudo gira em
  torno de uma `<div>`, que nunca some e nunca é destruída. No CSS ele a
  invoca pequena e previsível, quicando pela parte de cima do campo, e ela já
  é perigo sozinha: o corpo machuca, e o conteúdo transborda (o `overflow`),
  gotas que caem da borda de baixo — a borda acende logo antes. Ele joga
  regras de CSS no campo, muitas, que entram pelas laterais; os primeiros
  lances vão todos na `<div>`, para a mecânica se mostrar. Cada regra é
  derrubável: no aluno, machuca e pesa nele por uns segundos; na `<div>`, a
  muda, sempre para pior, e as mudanças se acumulam — `width: 200%`,
  `display: grid` (vira quatro), `border-radius` (transborda em leque),
  `animation` (pulsa), `margin: 0 auto` (fica em cima do aluno),
  `overflow: scroll` (transborda mais), `z-index` (desce até o aluno, mas nunca entra no rodapé: lá embaixo sempre dá para escapar),
  `transition`. Boa parte das regras faz a curva atrás da `<div>`: derrubar a
  regra no caminho, ou deixá-la passar, ou atirar no professor, é escolha do
  aluno. No JavaScript (`document.querySelector`) é a **mesma** `<div>`, com
  tudo o que o CSS fez nela, e as regras mudam o comportamento dela: o
  `setInterval` a faz atirar, o `forEach` mira um leque no aluno, o
  `onclick` devolve o tiro que passa por ela, o `mousemove` a faz seguir o
  aluno (nunca mais rápida que ele, e depois de acertá-lo ela recua), o
  `onmouseover` despeja uma coluna em quem está embaixo, o `Math.random()` a
  teletransporta (o lugar novo pisca antes, e nunca é em cima de você), o `setTimeout` a faz estourar e o `cloneNode` a duplica. No
  aluno, a regra de JavaScript o trava um instante. O Elixir é uma sala de
  masmorra, uma homenagem aos jogos de aventura de que ele gosta: "É perigoso
  ir sozinho!". Uma fadinha de luz sai do aluno e voa até o inimigo mais perto,
  e uma mira amarela aparece em volta dele. A cada rodada aparecem um baú,
  gosmas e duas tochas apagadas.
  O aluno derrota as gosmas, pega a chave pequena e abre o baú: ergue o
  Elixir acima da cabeça e fica protegido, mais rápido e ganhando mais nota
  por uns segundos, com corações em volta. O bônus se vê: as dúvidas dele
  saem de duas em duas, lilases (cada uma vale 1,5 vez a de sempre no Normal
  e 1,25 no Difícil), e um rastro roxo fraco fica para trás quando ele anda
  (`Player::Reforcar`). O professor também quer o Elixir,
  mas o baú só abre para ele com as tochas acesas: ele vai até cada uma e a
  acende (o corpo dele a protege enquanto isso), e só então vai ao baú — o
  tracejado mostra para onde. O tiro do aluno apaga a tocha acesa, e ele tem
  de voltar. Se o professor chega primeiro, bebe o Elixir e entra em fúria —
  uma espiral e anéis que no Normal dá para atravessar e no Difícil quase
  não. A final é o Phoenix (`mix phx.server`): uma fênix voa em oito pelo
  alto e segue o aluno como o LiveView segue o estado, solta leques de penas
  e faz broadcast pelos sockets do PubSub, que atiram todos juntos.
  Derrubada, ela vira cinzas — e o aluno ganha nota; se as cinzas não forem
  apagadas a tempo, ela renasce num anel de penas, numa versão nova e mais
  rápida.

- **Hugo — TCC.** A última matéria e a batalha mais difícil do curso (só a
  secreta INF 216 é mais dura): quatro etapas de 30 s. Antes dela você escolhe um **orientador**
  entre os professores em que tirou as maiores notas, e ele luta do seu lado:
  o tiro dele tem a cara da matéria (o `for` do André, a pilha do Salles, o
  barramento do Ricardo, a transação do Thiago, o ponteiro do Luizinho, a
  gramática do Vladimir, o gradiente do Júlio, o Observer da Maria Lúcia, o
  `fetch` do Lucas, a janela do TCP do Vitor, a busca binária do Arroyo, que
  fecha os dois tiros no Hugo pela metade a cada rodada, e o Round Robin do
  Goulart, uma rajada curta de cada lado por vez, o comitê do Daniel, três
  tiros que saem abertos e miram de novo no Hugo, e o bloco 2×2 do pooling do
  Michel, quatro tiros em quadrado que voam juntos, a dupla hélice da
  Sabrina, dois tiros que saem juntos e se enroscam, e o código Konami do
  Lucas Ferreira, ↑↑↓↓←→←→ e o B e o A, que se dividem), e cada um traz um
  **poder**, que sai no **botão 3**. Ele carrega com o tempo de luta (sozinho,
  em 24 segundos) e mais depressa a cada acerto **seu** no Hugo — o tiro do
  orientador, o do golpe e o do próprio poder, não conta —, então dá para
  soltá-lo em toda fase, a primeira inclusive. Carregando, o anel em volta dele
  enche em azul; pronto, ele fica dourado e pulsa, ondas saem dele, um laço
  dourado corre até você e você ganha um halo: é o seu botão 3. O poder não
  escreve nada na tela — o que ele faz se vê no campo. O poder é um
  conceito da matéria dele, jogável:

  - **André — `for (i) for (j)`.** Laços aninhados: uma matriz de 5 linhas de
    8 tiros, centrada em você. Embaixo do Hugo, a matriz inteira acerta.
  - **Salles — `push()` e `pop()`.** A capivara anda embaixo de você e
    **empilha** os tiros que come; quando o poder acaba ela **desempilha**
    tudo no Hugo, o último primeiro. Cheia, é *stack overflow*: começa a
    devolver na hora.
  - **Ricardo — `HLT`.** O clock parou: o Hugo e os tiros dele congelam (a
    fase e o relógio param junto).
  - **Thiago — `BEGIN`.** Uma transação: a nota de agora fica salva. No fim, se
    ela caiu, é `ROLLBACK` — a nota volta, e os acertos sofridos deixam de
    contar; se subiu, `COMMIT`. Seis segundos para arriscar perto do Hugo.
  - **Luizinho — `try { } catch`.** Dentro do bloco, o acerto que você
    levaria é uma exceção capturada: não tira nota, e o `finally` responde
    com um leque no Hugo.
  - **Vladimir — o autômato rejeita.** Os tiros em volta de você viram seus.
  - **Júlio — agentes autônomos.** Os seus tiros e os do orientador caçam o
    alvo destrutível do objetivo (ou o Hugo).
  - **Maria Lúcia — a bala de prata.** Quebra o escudo do Hugo.
  - **Lucas — `Promise.all()`.** Doze promessas que vão até o Hugo e
    **voltam** douradas, desfazendo os tiros que tocam na ida e na volta.
  - **Vitor — `P(s)`.** O semáforo: uma porta de parede a parede, acima de
    você. Os tiros do Hugo fazem fila nela e passam um de cada vez; no `V(s)`
    quem ainda esperava morre de inanição.
  - **Arroyo — busca binária.** A cada passo some a metade dos tiros do Hugo —
    a mais perto de você —, de novo e de novo: n, n/2, n/4... A banca dele
    pergunta "Qual é a complexidade disso?".
  - **Goulart — Round Robin.** Os tiros do Hugo em quatro grupos, e só o da
    vez anda, um quantum de cada vez — os outros esperam parados: o campo
    inteiro anda a um quarto da rapidez, aos trancos. A banca dele pergunta
    "Quanto custa uma troca de contexto?".
  - **Daniel — k-médias.** Os tiros do Hugo em campo viram quatro grupos: eles
    param por um instante, uma linha na cor do grupo liga cada um ao centróide
    dele, e eles são puxados até lá — e cada grupo vira um tiro só, no
    centróide: dezenas de tiros viram quatro. E de novo: na hora e a cada 2
    segundos, quatro vezes — o campo vai se limpando aos poucos. Ele orienta quem passou na optativa dele, mas não senta na
    banca; o objetivo dele pergunta "Cadê o conjunto de teste?".
  - **Michel — câmera escura.** Uma parede com um furo vai com você, um pouco
    acima: o tiro do Hugo que a cruza sai do outro lado do furo, de cabeça para
    baixo, e volta subindo. Também orienta sem sentar na banca; o objetivo dele
    pergunta "Por que não uma rede pré-treinada?".
  - **Sabrina — dupla hélice.** Por quatro segundos, uma dupla hélice de tiros
    sobe de você: um par de bases a cada instante, um tiro em cada fita, as duas
    girando em volta do eixo — a ligação de cada par em duas cores (A-T, C-G) e o
    esqueleto de cada fita desenhados entre eles. A base da frente cresce e
    varre o tiro do Hugo que encosta nela; a de trás, menor, passa por trás. O
    eixo fica onde você estava quando o par saiu, então andar entorta a hélice:
    ela é o seu rastro, e serve de parede e de ataque ao mesmo tempo. Também
    orienta sem sentar na banca; o objetivo dela pergunta "Cadê o controle
    negativo?".
  - **Lucas Ferreira — modo deus.** Quem faz jogos conhece os códigos deles, e
    o TCC vira trapaça: você fica **invencível por 18 segundos**, deixa um
    **rastro de sombras suas em arco-íris** e as bordas do campo brilham, para
    não haver dúvida de que é o god mode. A cada 0,06 s sai de você um **raio**
    que apaga o tiro do Hugo mais perto — na dupla, um aluno de cada vez —, e
    **cada tiro apagado vale nota**: a chuva do Hugo é grossa, são 300 raios, e
    a nota vai lá para cima (no TCC medido, de 44 para 91 num modo deus só).
    Enquanto ele dura, acertar o Hugo não carrega o próximo. É o poder que
    trivializa o TCC: o prêmio de quem passou na optativa secreta.
    Também orienta sem sentar na banca; o objetivo dele pergunta "Cadê o
    playtest?".

  A tela em que se escolhe o orientador mostra o poder de cada um
  funcionando: um campo em miniatura, animado, com a legenda de cada passo.
  Na batalha, o poder não escreve nada: o que ele faz se vê no campo. Escolher
  o orientador é escolher o jeito de jogar.

  **O Hugo é blindado** — o TCC ainda não está pronto — e cada etapa tem
  objetivos que abrem uma janela em que ele toma dano. São duas maneiras por
  etapa, alternando, e a primeira é sorteada a cada luta. Uma é derrubar a
  tiro: na proposta, as assinaturas, enquanto as barras do cronograma de Gantt
  caem no prazo; no desenvolvimento (o tema é a área do orientador, com os
  ataques da matéria dele), os bugs; na defesa, a banca são dois outros
  professores, e você acerta a resposta certa (A, B ou C) da pergunta deles —
  "E se der deadlock?" —; nas correções, as marcas em vermelho. A outra é
  **andar**, no meio dos tiros: na proposta, a **reunião de orientação** — o
  orientador voa até um lugar marcado no chão, e o anel enche enquanto você
  fica com ele; no desenvolvimento, as **referências**, livros espalhados para
  pegar; na defesa, a **arguição**, em que cada pergunta que você **raspa** sem
  ser acertado conta uma; nas correções, a **entrega** da versão final, que
  você pega e leva até a secretaria — e deixa cair onde for acertado.

  **Dá para ler o escudo sem o placar.** Blindado, o Hugo fica escuro, com um
  cadeado no peito e um escudo de **placas**, uma por coisa a fazer, que caem
  à medida que você avança; um fio tracejado sai do escudo até cada coisa que
  ainda o segura, e o tiro que bate nele solta uma faísca. O que se pega fica
  num anel verde. Aberto, as placas estouram, ele volta às cores dele, e uma
  mira dourada o cerca com o arco do tempo que falta, que pisca no fim; cada
  acerto dá um clarão. Aberto, ele também perde as páginas da monografia
  embaixo dele.

## Como compilar

Precisa de **CMake 3.26+**, um compilador **C++17** e as quatro bibliotecas da
SDL2:

```
SDL2   SDL2_image   SDL2_mixer   SDL2_ttf
```

No Windows, o [tutorial de instalação da SDL2](https://github.com/sagedemage/SDL2_windows_setup)
cobre o essencial. Em Linux, os pacotes `libsdl2-dev`, `libsdl2-image-dev`,
`libsdl2-mixer-dev` e `libsdl2-ttf-dev` bastam.

```bash
cmake -S . -B build
cmake --build build
./build/DPIBulletHellRe
```

O executável acha a pasta `Assets/` subindo os diretórios a partir de onde ele
está, então rodar de dentro de `build/` ou da raiz dá na mesma.

### Executáveis para distribuir

Para mandar o jogo para quem não vai compilar nada, dois scripts montam um
pacote pronto, com o executável, as bibliotecas e a pasta `Assets/`:

```bash
bash Ferramentas/executavel-windows.sh   # dist/DPIBulletHellRe-windows.zip
bash Ferramentas/executavel-linux.sh     # dist/DPIBulletHellRe-linux.tar.gz
```

Os dois rodam numa máquina Linux (o do Windows pela compilação cruzada com o
MinGW-w64). O GitHub também gera os dois sozinho: crie uma tag que comece com
`v` (`git tag v1.0 && git push origin v1.0`) e os pacotes aparecem numa Release
com o nome da tag; ou rode o workflow **Executaveis** pela aba Actions. Os
detalhes estão em `Documentacao/build-e-testes.md`.

No gabinete do departamento ele abre com `--arcade`: tela cheia, sem cursor, sem
saída acidental e voltando ao menu sozinho quando fica parado. O que isso muda,
e **como sair da máquina**, está em `Documentacao/gabinete.md` — junto com o
pacote pronto para o Ubuntu 20.04 do gabinete, sem internet
(`Ferramentas/executavel-gabinete.sh`), que já abre assim e reabre o jogo se ele
cair.

## Os testes

```bash
./build/dpi_tests
```

São 1305 casos. Eles cobrem a parte do jogo que não depende de SDL nem de disco —
a aritmética da nota, as regras de desbloqueio, a navegação da seleção de fases,
a montagem dos personagens, a planilha, o objetivo e o poder do orientador no
TCC — e também **leem os arquivos de
`Assets/` de verdade**, quebrando ao primeiro erro de digitação num JSON. Um
chefe citado em `materias.json` sem fábrica registrada, um nome de fase que a
máquina de estados não conhece ou um projétil inexistente derrubam a suíte em vez
de virarem uma matéria que não abre.

Os testes foram na sua grande maioria gerados pelo Claude por enquanto, mas to confiando.

## Organização do código

```
Source/          o jogo
  Motor/           o laço do jogo (Game), a matemática, o sorteio, a fonte,
                   o som, o JSON, os caminhos, as opções e o modo gabinete
  Entrada/         o painel do gabinete, o teclado da matrícula, a navegação
  Aluno/           matrícula, sessão, progresso, ficha, ranking e a planilha
  Pesquisa/        o registro das tentativas (os dados do TCC)
  Curso/           as matérias e quem pode orientar o TCC
  Personagem/      o catálogo de peças e a montagem da personagem
  Regras/          as regras puras da batalha: nota, Ponto Extra, acertos,
                   dificuldade, variação, intercâmbio, golpe e poder
  Interface/       as contas da HUD, da barra da nota, do carregamento, da
                   pausa e do resultado, e o manual da tela Como Jogar
  Actors/          jogador, professores, orientador, projéteis
  Attacks/         as estratégias de ataque e os comportamentos de projétil
  Scenes/          menu, identificação, criação de personagem, seleção, batalha
  Components/      desenho, colisão, física, máquina de estados
  Movements/       o movimento dos professores
Assets/          sprites, fontes, sons e os JSON que descrevem o jogo
  Attacks/         regras.json e uma pasta por professor com as fases e
                   os projeteis dele
  materias.json    o curso inteiro
  como-jogar.json  o texto da tela Como Jogar, uma página por vez
  personagens.json o catálogo de peças do personagem
Documentacao/    receitas para quem for mexer no código
Ferramentas/     geradores de arte e de som provisórios, o do título do menu
                 (gerar_titulo.py, com a fonte Silkscreen em titulo/, de
                 licença OFL), e as medições: o jogo
                 rodando sozinho (medir-dificuldade.sh), o portão do aluno
                 parado (parado-reprova.sh), as 79 batalhas que uma
                 refatoração não pode mudar (linha-de-base.sh), os
                 sanitizers e o clang-tidy (qualidade.sh) e o relatório
                 das tentativas (relatorio_tentativas.py)

tests/           a suíte
```

Dentro de cada pasta, o par `X.cpp` / `XArquivo.cpp` separa a camada pura (sem
SDL nem disco) da ponte que lê arquivo e fala com SDL. Essa separação é o que
torna a suíte possível:
a metade pura entra nos testes, a metade que toca disco e SDL fica de fora.

### Padrões de projeto

| Padrão | Onde | O que resolve |
|---|---|---|
| **Component** | `Actor` + `Components/` | um ator é a soma do que ele tem (desenho, colisor, corpo, máquina de estados), e não uma hierarquia de tipos |
| **State** | `FSMComponent` / `FSMState` | as fases de cada professor: cada uma é um estado com a sua duração e os seus ataques |
| **Strategy** | `IAttackStrategy`, `IMovementStrategy` | o ataque e o movimento do professor são trocáveis por fase, e vêm do JSON |
| **Strategy** | `PoderEmCampo` | o poder do orientador do TCC: um objeto por poder, com o seu estado, criado por uma fábrica |
| **Factory Method + Template Method** | `IBossFactory::CreateBoss`, `FabricaDeChefe<T>` | a montagem de todo professor tem os mesmos passos, escritos uma vez; o que é de cada chefe — a classe, a pasta, o retrato — é uma linha em `Chefes.cpp` |
| **Object Pool** | `ProjectilePool` | os projéteis são reaproveitados, e não alocados no meio da luta |
| **Observer** | `OuvinteDaBatalha` | a batalha anuncia o que acontece; o registro da tentativa, os clarões da moldura e o relatório da simulação ouvem |
| **Inversão de dependência** | `Colisoes::Regras` | as colisões acham quem encostou em quem e não conhecem a batalha; o que cada contato vale (a nota, a devolutiva, a dupla) é a batalha que decide, pela interface |

### A batalha

`Battle` é a cena da luta: orquestra o quadro e guarda o estado da prova. O
resto mora em colaboradores, um por assunto:

| Classe | O que faz |
|---|---|
| `Nota::Conta` | a nota, os acertos sofridos e as fases limpas — pura, e testada |
| `FaixaDaNota` | a barra da nota, o número e os avisos na base da tela |
| `Colisoes` | quem encosta em quem, na ordem em que vale |
| `EfeitosDaBatalha` | as faíscas, a onda do Ponto Extra e as moedas |
| `DesenhoSobreOsAlunos` | o feixe e o escudo da dupla, o sinal, o valeu, a mira presa |
| `PausaDaBatalha` | o menu da pausa e a contagem 3-2-1 |
| `TelaDoResultado` | o resumo, a devolutiva e o toca aqui |
| `TelaDeCarregamento` | o véu enquanto os projéteis são preparados |

Uma refatoração nela tem de passar pela linha de base
(`Ferramentas/linha-de-base.sh`): as 79 batalhas idênticas, byte a byte.

## Os dados

Quase tudo que define uma batalha está em JSON, não em C++: as fases de cada
chefe, os ataques de cada fase, o comportamento de cada projétil, o catálogo de
projéteis, a grade de matérias e as peças de personagem. Mudar a dificuldade de
uma fase, trocar a ordem das matérias ou dar um ataque novo a um professor é
editar arquivo, não recompilar.

O que continua em C++ é só o que **não é dado**: a mira que depende de onde o
jogador está no instante do disparo.

Como esses arquivos são lidos campo a campo, e como adicionar um professor novo,
está em `Documentacao/`.

Ainda estou pensando se continuo com essa arquitetura de dados ou se volto tudo para ser editado no C++ mesmo.
