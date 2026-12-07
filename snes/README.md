# DPI Bullet Hell — versão Super Nintendo (em desenvolvimento)

> **Status: em desenvolvimento.** Esta é uma versão experimental do DPI Bullet Hell para o Super
> Nintendo. Ela tem a grade do curso e duas provas jogáveis do começo ao resultado: **INF 110**
> (André) e **INF 321** (Lucas). As outras matérias aparecem trancadas na grade. Ainda faltam
> professores e recursos do jogo de PC (ver [O que falta](#o-que-falta)), e a ROM ainda não foi
> testada num console de verdade. Regras, balanceamento e organização do código podem mudar.

O [DPI Bullet Hell](../README.md) rodando num Super Nintendo, em modo solo ou em dupla. A ROM pronta
fica em [`rom/DPI-Bullet-Hell-SNES.sfc`](rom/DPI-Bullet-Hell-SNES.sfc) e roda em emulador (snes9x,
bsnes, Mesen) ou em flash card (Super EverDrive, FXPAK Pro/SD2SNES): basta copiar o `.sfc` para o
cartão SD.

Não é uma conversão do código C++: o jogo foi reescrito para o hardware do SNES. As regras vêm da
versão de PC (`Source/Regras/`, `Source/Attacks/Dom.h`, `Masmorra.h`, `Fenix.h`, `Condicional.h`,
`Laco.h`, `Funcao.h`, `Prova.h`, `Assets/materias.json`), e a arte e os sons são convertidos dos
PNGs e WAVs de `Assets/`.

## Capturas

Tiradas do emulador (snes9x), com o bot jogando.

| | |
|:---:|:---:|
| ![Tela de título](docs/prints/01-titulo.png) | ![A grade do curso](docs/prints/02-grade.png) |
| Título | A grade do curso, com o foco em INF 321 |
| ![André: condicionais](docs/prints/03-andre-condicionais.png) | ![André: laços](docs/prints/04-andre-lacos.png) |
| André, condicionais: o `switch` sem `break`, o confete em cascata | André, laços: o `while (1)` morto pelo juiz |
| ![André: funções](docs/prints/05-andre-funcoes.png) | ![André: maratona](docs/prints/06-andre-maratona.png) |
| André, funções: `dobro(2)` avaliado no placar | André, maratona: o problema E dá *Runtime error* |
| ![Lucas: CSS](docs/prints/07-lucas-css.png) | ![Lucas: JavaScript](docs/prints/08-lucas-javascript.png) |
| Lucas, CSS: a `<div>` com `display: grid` e cantos redondos | Lucas, JavaScript: a mesma `<div>`, agora atirando |
| ![Lucas: Elixir](docs/prints/09-lucas-elixir.png) | ![Lucas: Phoenix](docs/prints/10-lucas-phoenix.png) |
| Lucas, Elixir: a masmorra, com a tocha acesa, o baú e a fadinha | Lucas, Phoenix: a fênix e o aviso do broadcast |
| ![Modo dupla](docs/prints/11-dupla.png) | ![Resultado](docs/prints/12-resultado.png) |
| Dupla: os Pontos Extras gastos juntos (sincronia) e os escudos | O resultado, com a nota cheia |

## Como jogar

| Botão (SNES) | Ação |
|---|---|
| Direcional | mover o aluno; andar pela grade |
| **B** | lançar Dúvidas (segurar); confirmar |
| **L** ou **R** | foco: metade da velocidade, mostra a hitbox |
| **A** | Ponto Extra |
| **Y** (ou X) | sinal para o parceiro (dupla); na grade, volta ao título |
| **Start** | pausa (Select na pausa sai da prova) |

O modo dupla usa os dois controles.

## A grade do curso

Os losangos do original (`Icons/DPIBHLosango.png`) nas cinco colunas obrigatórias, com as ligações
entre elas, e as optativas numa segunda página (à direita do TCC). O losango em foco faz o reflexo
de luz; a matéria aprovada fica verde; a que ainda não tem prova nesta versão fica trancada
("Em breve na versão SNES"). O cartão embaixo mostra o nome, o professor e a melhor nota da matéria
no solo e na dupla. As notas ficam gravadas na SRAM do cartucho (`.srm` nos emuladores).

As regras de desbloqueio do original ainda não valem: as duas provas feitas ficam sempre abertas.

## As provas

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
3. **Funções.** `baloes(a, b)`, `leque(n)`, as funções de dentro avaliadas no placar
   (`dobro(3) = 6 -> baloes(6, 11)`, `meio`), e a passagem por valor (`segue(aluno)` fica na casa
   da cópia) e por referência (`segue(&aluno)` vai atrás dele).
4. **Maratona: o BOCA.** Cinco problemas, um de cada fase. O aceito ganha o balão com a letra; o
   último dá *NO - Runtime error*.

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
   (salta, piscando antes), `setTimeout` (estoura em 3 s) e `requestAnimationFrame` (acelera). A
   regra de JavaScript que acerta o aluno o trava por um instante (o `alert()`). O professor ainda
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

## As regras que valem nas duas provas

- **A Nota no lugar das vidas**: cada Dúvida que acerta o professor sobe a nota, com ganho menor
  acima de 60 (a curva `((110 − n)/50)^1,5`). Cada acerto sofrido tira 6 pontos. Com 3 acertos
  sofridos, a nota cheia (100) deixa de ser possível.
- **Pergunta de perto vale mais**: até 1,5× o ganho. Perto o bastante, o "!" vira "!!".
- **Bônus de fase limpa** (+12) e o **desfecho da terceira fase**: abaixo de 40 reprova, 60 ou mais
  aprova, entre 40 e 60 (ou com nota cheia) vai para o **exame final**.
- **Ponto Extra**: cai uma estrela a cada 80 acertos (máximo 3). Sozinho, solta a onda dourada que
  desfaz os tiros e deixa o aluno 1,5 s sem atirar, em troca da nota desses tiros. Em dupla, o Ponto
  Extra vira um escudo para o parceiro, e gastos juntos (até 0,5 s) dão a **sincronia**.
- **Dupla**: a nota é uma só. Ganhos e perdas são repartidos, e a perda é aliviada em 0,8. O professor
  mira em quem mais acerta (um "v" vermelho mostra quem). Derrubar um projétil que ia no parceiro é
  uma **cobertura**, que vale inteira e faz subir um coração.

## Por dentro

- **Cartucho**: LoROM, FastROM, 512 KB, 2 KB de SRAM com bateria.
- **Código em bancos**: o cc65 só gera código para uma janela de 32 KB, e as duas provas não cabem
  nela. Então o começo de cada banco de código (`$8000-$A7FF`) é o mesmo: o código compartilhado
  (o runtime do cc65, `crt0.s` e `core.c`), ligado no banco 0 e copiado nos outros depois do link
  (`tools/bancos.py`). O resto de cada banco (`$A800-$FFFF`) é de cada um: banco 0 com as telas e o
  laço da batalha (`main.c`), banco 1 com o Lucas (`lucas.c`), banco 2 com o André (`andre.c`). O
  código compartilhado entra num chefe por `jsl` (`far.s`), e as constantes do C ficam num banco
  fixo, sempre no DB (banco 3).
- **CPU**: a lógica do jogo em C. O que precisa ser rápido está em assembly 65816 de 16 bits
  (`src/crt0.s`): movimento e colisão de até 72 projéteis e 12 Dúvidas, montagem da OAM com rodízio
  de prioridade (para piscar em vez de sumir no limite de 32 sprites por linha), projéteis 16×16,
  sólidos (que a onda não desfaz) e inofensivos (as tochas), um segundo alvo para as Dúvidas (a
  fênix e as cinzas), disparo com o multiplicador do hardware, mira com o divisor, DMA, vblank e
  SRAM.
- **Vídeo**: modo 1. BG1 é a foto do corredor do DPI (830 tiles, 5 paletas) ou o "editor de código"
  de cada prova (Elixir no Lucas, C no André; a paleta muda na masmorra e no Phoenix). BG2 é o logo,
  as ligações da grade, a `<div>` (redesenhada no vblank quando muda, e posta no lugar pela rolagem)
  ou o vetor do chão. BG3 é o texto (fonte 5×7 com minúsculas e os acentos do português). Cada tela
  tem a sua folha de sprites: o aluno, o professor reduzidos a 1/3 dos originais, os projéteis, e o
  que é dela (a fênix, as peças da web, os balões, os losangos).
- **Som**: um driver próprio para o SPC700 (`tools/spc.py` traz um mini-assembler) que toca os efeitos
  originais convertidos para BRR e uma música original em lá menor, com três vozes. A música de
  fundo do jogo original (um .ogg de 4,7 MB) não cabe nos 64 KB de RAM de áudio do SNES.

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
    main.c         banco 0: título, grade, resultado e o laço da batalha
    lucas.c        banco 1: a prova do Lucas (a <div>, a masmorra, a fênix)
    andre.c        banco 2: a prova do André (fluxograma, vetor, funções, BOCA)
    core.c         compartilhado: o estado da batalha, a nota, os disparos, o texto
    game.h         o que os três bancos dividem
    crt0.s         assembly 65816: partida, vblank, DMA, OAM, SRAM, som e o motor de projéteis
    far.s          as entradas de cada chefe, de um banco para o outro
    snes.h         o que o assembly oferece ao C
    snes.cfg       o mapa de memória do cartucho
  tools/
    gfx.py         converte os PNGs de Assets/ para tiles, mapas e paletas do SNES
    curso.py       a grade do curso: as matérias e onde fica cada losango
    font.py        a fonte 5x7 com minúsculas e os acentos do português
    spc.py         o driver do SPC700, os efeitos em BRR e a música
    data.py        tabelas (seno, arco-tangente, curva da nota), os textos e a tabela das matérias
    assets.py      põe cada gráfico num banco da ROM
    bancos.py      copia o código compartilhado para os bancos de código
    checksum.py    corrige a soma de verificação do cabeçalho
    prints.py      tira capturas da ROM rodando (o bot joga)
    retro.py       frontend libretro sem janela, para os testes
    bot.py         um jogador automático que desvia lendo a RAM
```

## Testes

`tools/retro.py` é um frontend libretro sem janela. `tools/bot.py` joga sozinho, lendo os
projéteis na RAM e desviando, para testar as provas do começo ao fim. Testado nos núcleos
**snes9x** e **bsnes-mercury (accuracy)**: título, grade (as duas páginas), as duas provas inteiras,
aprovação, reprovação, exame final, pausa, dupla, Ponto Extra, sincronia, coberturas, a volta à
grade com a nota gravada, música e efeitos.

Desempenho medido com o bot: na prova do André e no Phoenix (a fênix, os sockets e as penas), cerca
de 2% a 3% dos quadros atrasam; no resto da prova do Lucas, menos de 1% (lentidão de leve, como nos
jogos da época).

## O que falta

- **Os outros professores**: só o André e o Lucas por enquanto. Um chefe novo é um banco de código
  novo com as seis entradas (`*_begin`, `*_phase`, `*_update`, `*_draw`, `*_event`, `*_end`) e uma
  folha de sprites em `tools/gfx.py`.
- **O desbloqueio da grade**: as regras de `materias.json` (aprovações por coluna, menções, horas)
  ainda não valem.
- **Simplificações nas provas**: o `cloneNode` da `<div>` ficou de fora, e o placar do André não
  mostra os cartões das funções nem os valores voando até eles.
- **Balanceamento**: o bot, que vê todos os projéteis, passa fácil, principalmente no André. Falta
  calibrar com gente jogando.
- **O resto do jogo de PC**: o boletim, as menções, a personagem montável, a matrícula e o ranking
  do gabinete.
- **Hardware real**: ainda não foi testada num console. É uma LoROM simples, sem chips extras, o tipo
  de ROM que o Super EverDrive e o FXPAK Pro rodam.
