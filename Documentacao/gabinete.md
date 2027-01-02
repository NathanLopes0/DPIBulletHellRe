# O gabinete

O jogo foi feito para rodar num **gabinete de arcade** no departamento, com duas
posições de jogador. Lá não há teclado, não há mouse, a máquina fica ligada o dia
todo e ninguém fecha o jogo entre um aluno e o outro.

Este documento é para quem monta e mantém essa máquina. Quem só cuida dela no dia a dia,
sem programar, começa pelo [guia de uma página](guia-do-gabinete.md). Quem está desenvolvendo
não precisa de nada daqui: **o padrão é a janela**, do jeito que o CLion abre.

---

## O pacote do gabinete

O gabinete é um Ubuntu 20.04 **sem internet**. O pacote dele sai pronto de

```bash
bash Ferramentas/executavel-gabinete.sh   # dist/DPIBulletHellRe-gabinete.tar.gz
                                          # e dist/atualizacao-gabinete.zip, para o pendrive
```

e é compilado com `DPI_GABINETE` (no `CMakeLists.txt`). Esse executável **já abre no
modo gabinete**, sem precisar do `--arcade`, e não tem nada do que é para quem
desenvolve: o modo de simulação (a batalha direta, os pilotos, as fotos) é
ignorado, e as teclas F8, F9 e F10 (README, § "Para quem desenvolve") não existem. Ele
leva o SDL2 junto (em `lib/`) e não pede nada além do que o Ubuntu já tem.

**Rode o script num Ubuntu 20.04** — uma máquina, um container ou um chroot
(`debootstrap focal`): o executável funciona na glibc de quem compilou ou numa
mais nova, e o feito num Ubuntu mais novo não abre no gabinete. O cabeçalho do
script lista o que instalar antes.

No gabinete:

```bash
tar -xzf DPIBulletHellRe-gabinete.tar.gz
cd DPIBulletHellRe-gabinete
./jogar.sh                        # abre o jogo
./instalar.sh --abrir-ao-ligar    # o ícone, e o jogo abre sozinho no login
```

O `jogar.sh` **reabre o jogo se ele cair** (e anota a queda em
`Saves/quedas.log`); só a saída do operador (abaixo) e o desligamento da máquina o fecham de
vez. Depois de cinco quedas seguidas, cada uma com menos de um minuto de jogo, ele passa a
tentar uma vez por minuto; e desiste se o jogo não consegue nem abrir a tela cinco vezes
seguidas (o código de saída 3). Os dois logs, `jogo.log` e `quedas.log`, são trocados ao
passar de 5 MB.

**Para não reabrir**, `./jogar.sh --uma-vez`: é o que serve a outro programa que cuide disso,
como um menu de jogos. Para o jogo deixar de abrir no login,
`./instalar.sh --nao-abrir-ao-ligar`.

**Para atualizar**, o `atualizacao-gabinete.zip` leva o mesmo pacote e o `atualizar.sh`, que
troca a versão, mantém `Saves/` e `Assets/painel.json` e guarda a versão de antes ao lado,
com `-antigo-` no nome. Os scripts estão em `Ferramentas/pacote-gabinete/`.

Para o jogo
abrir quando a máquina liga, a sessão também precisa entrar sozinha:
Configurações › Usuários › Login automático. O progresso, o ranking e os
registros das tentativas ficam em `Saves/`, ao lado do jogo.

**Uma vez só, nas Configurações do Ubuntu:** em Energia, a tela apagada em "Nunca" e a
suspensão automática desligada; em Privacidade, o bloqueio de tela desligado; em
Notificações, "Não perturbe" ligado, porque um aviso na frente do jogo pode ficar com as
teclas do painel; e, em Data e hora, o relógio certo, porque a prova da semana, os enfeites
das datas e os registros dependem dele.

## Como abrir

```bash
./DPIBulletHellRe --arcade
```

É essa linha que vai no script de inicialização de uma máquina com o executável
comum — o do pacote do gabinete já abre assim.

| | |
|---|---|
| `--arcade` | liga o modo gabinete |
| `--ociosidade <segundos>` | quanto tempo parado volta ao menu. `0` desliga |
| `--condicao <nomes>` | a condição de um experimento: as mecânicas que esta sessão desliga (`sem-brilho`, `sem-papeis`...). Sem ela, tudo ligado. Ver `dados-das-tentativas.md` |

Sem `--arcade`, o jogo abre em janela, fecha no X e não volta ao menu sozinho.

`--ociosidade` vale **com ou sem** `--arcade` — é assim que se testa a volta ao
menu numa janela, sem esperar um minuto e sem perder a tela de quem desenvolve.

Argumento que o jogo não conhece é ignorado, e os seguintes continuam valendo.
Um erro de digitação no script não pode impedir o jogo de abrir numa máquina
onde ninguém vê o terminal.

Os parâmetros do **modo de simulação** (`--batalha`, `--piloto`, `--passo`...)
**não vão neste script**: com eles o jogo pula o menu, joga sozinho e pode até
fechar no fim da luta. Servem para medir o jogo sem tela, e estão em
`build-e-testes.md`.

---

## O que `--arcade` muda

**Tela cheia.** A janela nasce do tamanho do monitor. O jogo inteiro é
posicionado em 1200×800 — inclusive as telas que usam frações da altura — e quem
reconcilia os dois é a escala lógica do renderizador, que amplia e centraliza
sem nenhuma coordenada do jogo mudar. Monitor de proporção diferente ganha tarja
preta em cima e embaixo, não corte.

**Sem cursor.** Não há mouse no painel; sem isso o ponteiro ficaria parado no
meio da tela o dia inteiro.

**Sem saída acidental.** Fechar a janela deixa de existir: um Alt+F4 de aluno
curioso mostraria a área de trabalho. Ver **Como sair**, abaixo.

**Volta ao menu sozinha.** Passado o tempo de `--ociosidade` sem ninguém mexer,
a tela volta ao menu principal **e o perfil do aluno é solto**. Sem isso, quem
chegasse depois encontraria a sessão de outra pessoa e jogaria no nome dela.
Um semestre em andamento é trancado antes disso, e fica na ficha do aluno com as
provas que ele fez. "Mexer" é apertar ou soltar alguma coisa (`Gabinete::Mexidas`): um
botão emperrado, que fica apertado o dia inteiro, não segura a tela.

A **batalha não volta sozinha**: ficar parado é uma forma legítima de desviar, e
ela já termina por tempo. A exceção é a batalha **pausada**, que ninguém retomou
(ver a pausa, abaixo).

**A escolha da carta do Modo Semestre segue sozinha.** Ela tem 90 segundos, com a
contagem no canto de cima da tela (`QuadroDoSemestre::kTempoDaEscolha`). Quando o tempo
acaba, quem ainda não confirmou fica com a carta do cursor, e o jogo vai para a tela do
semestre, onde a ociosidade de sempre assume.

**Do menu a ociosidade leva para a frente**, não de volta: passado o mesmo tempo
parado no menu principal, entra a **tela de atração** — o título com a chamada,
os melhores do curso (no Normal, no Difícil e as duplas de cada um, com a personagem de cada aluno) e o mural dos formados (quem passou no TCC, de capelo, dos
mais recentes), alternando a cada seis segundos. Um cartaz sem ninguém para
mostrar não entra. Qualquer tecla volta ao menu; não há o que escolher ali,
então não há botão certo.

A tela de atração também não volta sozinha: ela já é a tela de quem não está
jogando.

O cartaz dos melhores só aparece se houver ficha gravada. Numa máquina
recém-instalada a atração mostra só o título.

---

## O painel

**Duas posições**, cada uma com manche e **três botões**. É tudo o que existe
lá, e é por isso que nenhuma tela pode exigir outra tecla.

| | Jogador 1 | Jogador 2 | |
|---|---|---|---|
| **Manche** | setas | `W A S D` | andar, escolher |
| **Botão 1** | `Espaço` | `F` | confirmar, atirar, digitar |
| **Botão 2** | `B` | `E` | voltar, apagar, sobrecarga |
| **Botão 3** | `N` | `H` | o extra de cada tela (hoje, o ranking da matéria) |
| **Start** | `P` | `T` | pausa a batalha (abaixo) |
| **Select** | `O` | `R` | abre as opções, de qualquer tela (abaixo) |
| **Foco** | `Shift` esquerdo | `Q` | segurado, o aluno anda devagar e vê a hitbox |

São essas as teclas que o encoder do painel manda quando ele se apresenta como
**teclado** — **vinte, e não dez**, e nenhuma repetida entre as duas posições.
O painel tem sete botões ao lado de cada manche; o jogo usa quatro — os três de
jogo e o **foco** —, e os outros três ficam livres. O foco é, de preferência, o
mais perto do manche: segurado, o aluno anda na metade da velocidade
(`Player::kFatorDoFoco`) e vê a própria hitbox. No encoder de joystick, ele é o
`"foco"` do `Assets/painel.json` (no padrão, o botão 3). Uma tecla repetida faria os
dois manches moverem o mesmo aluno, que era o estado do código antes de a
segunda posição existir: o `W A S D` era atalho das setas.

As teclas moram numa tabela só, em `Source/Entrada/Painel.cpp`. É ela que muda no dia
em que o encoder mandar outras teclas; nenhuma cena e nenhum jogador guarda tecla
própria.

### O encoder que é joystick

Muitos encoders de arcade (os USB "zero delay", por exemplo) não se apresentam
como teclado, e sim como **joystick**: o manche vira eixos ou um direcional, e
os botões viram botões de joystick. O jogo lê os dois. Cada joystick que o
sistema mostra é aberto, inclusive o que é ligado com o jogo aberto
(`Source/Entrada/Manches.h`), e a cada quadro o que ele aperta vira **as mesmas
teclas da tabela acima** (`Source/Entrada/MapaDoManche.h`). Por isso nenhuma tela
precisou mudar: elas continuam lendo só o teclado.

Qual joystick é de qual posição, e quais eixos e botões são o manche e os Botões
1, 2 e 3, está em **`Assets/painel.json`**. Ele pode ser editado no gabinete, sem
compilar. O padrão: o primeiro joystick é o jogador 1, o segundo é o jogador 2,
o manche é o eixo 0/1 ou o direcional 0, e os Botões 1, 2 e 3 são os botões 0, 1
e 2. O arquivo também cobre o encoder único para as duas posições (o mesmo
`dispositivo` nas duas, com eixos e botões diferentes) e o que manda o manche
como botões (`direcoes`).

Para acertar um encoder novo:
1. Abra o jogo pelo `jogar.sh`.
2. Mexa cada manche para os quatro lados e aperte cada botão.
3. Saia com Ctrl + Esc.
4. Leia `Saves/jogo.log`. As linhas `MANCHE:` dizem cada joystick ligado (nome,
   eixos, direcionais, botões) e cada coisa que se mexeu, por exemplo
   `MANCHE: joystick 0, botao 3`, `MANCHE: joystick 0, eixo 1 -` ou
   `MANCHE: joystick 0, direcional 0 = cima`. Esses números são os do
   `painel.json`.

Um erro no arquivo não impede o jogo de abrir: o que não se lê fica no padrão, e
o log diz o que foi.

**As duas posições são usadas** no Modo Dupla; no Modo Solo, só a do jogador 1.

**Toda tela é inteiramente operável com os três.** Nenhuma ação fica só no
teclado, e nenhum rodapé anuncia tecla que o painel não tem — a imagem sai do próprio
botão que a cena escuta (`Painel::Acao`), então as duas coisas não têm como
divergir. `ENTER` e `ESC` continuam valendo para quem desenvolve,
mas **não aparecem escritos em lugar nenhum**.

**Cada posição tem um Start e um Select** (`Painel::Sistema`), fora dos botões
de jogo. Pelo encoder de teclado são as teclas da tabela; pelo de joystick, os
botões `"start"` e `"select"` do `Assets/painel.json` (no padrão, o 9 e o 8, a
numeração comum dos encoders "zero delay"; o nome antigo `"pausa"` ainda vale
como o Start).

**O Start pausa a batalha**, de qualquer jogador: abre o mesmo menu do
computador — continuar, opções, recomeçar a fase, sair dela —, o rodapé mostra
o START com "continuar", e apertá-lo de novo também continua, com a contagem 3, 2, 1.
No computador o `ESC` faz o mesmo, sem aparecer escrito.

**O Select abre as opções**, de qualquer jogador e em qualquer tela. Elas abrem por
cima (`Game::AbrirOpcoes`): a tela de baixo fica parada, com a música tocando, e
voltar (o Botão 2, ou o Select de novo) segue dela como estava, até no meio de uma
escolha — a matrícula sendo digitada, a personagem sendo montada, o orientador
sendo votado. Na luta ele pausa antes de abrir; voltar leva ao menu da pausa, e
continuar conta 3, 2, 1. Esquecidas abertas, as opções fecham sozinhas depois do tempo
de `--ociosidade`, e a tela de baixo volta a contar o dela. No gabinete as opções
não têm a linha da tela cheia: o jogo está sempre em tela cheia.

Uma batalha congelada no corredor seria uma tela morta para quem chega depois,
então **a pausa esquecida conta como ociosidade**: passado o tempo de
`--ociosidade` com o menu da pausa aberto e ninguém mexendo, o jogo volta ao
menu principal, solta o perfil e registra a tentativa como abandonada
(`Scene::Pausada`, `ParaOndeAOciosidadeLeva`). A luta em andamento continua
sem ser interrompida. Perder o foco da janela não pausa no gabinete: lá ninguém
troca de janela. O `Ctrl + Esc` de quem mantém a máquina continua sendo o de
sempre.

**A tela de resultado volta sozinha.** A ociosidade do gabinete não vale dentro
da batalha — uma luta em andamento não pode ser interrompida —, e a tela de
resultado é parte da batalha. Para a máquina não ficar parada no resumo de quem
foi embora sem escolher, ela volta para as matérias depois de 20 segundos
(`Resultado::kEsperaNoGabinete`), e dali a ociosidade de sempre assume.

Cada tela dá o significado dos botões no rodapé. O Botão 2 é quase sempre
"voltar" — na seleção de fases, voltar é trocar de aluno, e o rodapé diz isso
com todas as letras, porque a sessão do aluno acaba ali.

**O rodapé mostra a imagem do botão, a da máquina em que se joga.** No gabinete
(`--arcade`), um disco com o número, o START e o SELECT com o nome e o manche com
uma seta em cada lado que vale. No computador, a tecla: o mesmo "voltar" é um disco
**2** lá e uma tecla **B** aqui. Nunca os dois juntos. Quem decide é o `Game`, num
lugar só (`JeitoDosBotoes`) — não cada tela. A regra vale para tudo que fala de um
botão: os avisos (`Painel::NoTexto`), o "Como Jogar" (`"{botao 2}"` no
`como-jogar.json`), o tutorial e os convites da dupla (`Painel::Simbolo`).

**No computador, quem joga com um controle vê os botões dele.** O jogo reconhece os da
PlayStation (3, 4 e 5), os do Xbox (360 e do One em diante) e os da Nintendo, e troca as
teclas pelos símbolos ou letras impressos no controle, com o START e o SELECT pelo nome de
cada um (OPTIONS e SHARE, por exemplo). Cada jogador vê o aparelho em que mexeu por último
(`Manches::JeitoDe`): ligar o controle já mostra os botões dele, e apertar uma tecla do jogo
traz as teclas de volta. O controle sem marca conhecida mostra os discos com número, também ao
ser ligado; o joystick que nem o SDL conhece, depois do primeiro toque. O tipo vem do SDL e, no que ele não sabe, de
`Source/Entrada/Controles.h`; um controle que se apresenta como o de Xbox 360 (os que passam
por um programa de emulação, por exemplo) aparece como tal. O reconhecido não usa os números
do `painel.json`, só o `dispositivo`: o SDL sabe onde cada botão fica, e o Botão 1 é a cruz ou o A, o
2 o círculo ou o B, o 3 o quadrado ou o X, e o 4 o triângulo ou o Y
(`MapaDoManche::DoControle`). O **foco** é o gatilho esquerdo (L2, LT ou ZL), e o Botão 4 também
foca. O aluno e os menus andam pelo direcional e pelo analógico esquerdo.

**No gabinete nada disso vale** (`--arcade`): todo joystick é o encoder do painel, mesmo o que se
apresenta como um controle de marca, e valem só os números do `painel.json` e as imagens do painel.

**O rodapé tem o espaço dele**: uma faixa de 48 px (`Rodape::kAltura`) no pé da tela,
ou no pé da placa, nos menus por cima da cena. Nada mais entra nela: numa tela nova, o
conteúdo acaba em y = 752. As telas a criam com `CriarRodape` (`TextoDeCena.h`), e em
dupla cada aluno tem a sua metade, na cor dele (`CriarRodapeDoAluno`). As contas estão
em `Interface/Rodape.h`, e o desenho em `DrawRodapeComponent`.

---

## Como sair

```
Ctrl + Esc, segurado por 2 segundos
```

Nenhuma das duas teclas existe no painel: para sair é preciso ligar um teclado
de propósito. E são dois segundos inteiros, não um toque — um encostão não
derruba o jogo no meio do corredor.

**Se esta combinação mudar, mude aqui também.** É a única saída para quem está na frente da
máquina. O outro jeito é o sistema pedir: no gabinete, o `SIGTERM` (a máquina desligando, ou um
programa que abriu o jogo) o fecha em ordem, com o código 0.

---

## Onde isso está no código

`Source/Motor/Gabinete.h` tem a camada pura: a leitura da linha de comando e a
contagem de tempo. As duas esperas do gabinete — "ninguém mexeu" e "o operador
está segurando" — são a **mesma** classe com a condição trocada, e um limite
zero desliga a contagem. É por isso que não há `if (arcade)` espalhado:
fora do gabinete as duas nascem desligadas.

`Game::AtualizarGabinete` é quem roda isso a cada quadro, e
`Game::Initialize` é quem abre a janela em tela cheia. Para onde a ociosidade
leva em cada tela está numa tabela só, em `ParaOndeAOciosidadeLeva`.

`Source/Scenes/Atracao.h` é a tela de atração. Os cartazes se alternam com o
**mesmo** `Gabinete::Contagem` das duas esperas — terceiro uso da classe, com a
condição sempre verdadeira.

`Source/Entrada/Painel.h` tem os botões: a tecla de cada um, o nome com que cada um
aparece escrito, e a imagem dele em cada máquina. Nenhuma cena escreve `SDL_SCANCODE_`
para os botões do painel.

Os testes estão em `tests/test_gabinete.cpp`, `tests/test_painel.cpp`,
`tests/test_rodape.cpp` e `tests/test_mapa_do_manche.cpp`.
