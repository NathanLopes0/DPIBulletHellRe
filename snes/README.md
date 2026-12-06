# DPI Bullet Hell — versão Super Nintendo (em desenvolvimento)

> **Status: em desenvolvimento.** Esta é uma versão experimental do DPI Bullet Hell para o Super
> Nintendo. Por enquanto ela tem uma única prova, jogável do começo ao resultado. Ainda faltam
> professores, telas e recursos do jogo de PC (ver [O que falta](#o-que-falta)), e ela ainda não
> foi testada num console de verdade. Regras, balanceamento e organização do código podem mudar.

Uma fatia vertical do [DPI Bullet Hell](../README.md) rodando num Super Nintendo: a prova de
**INF 321 · Programação Web** contra o **professor Lucas**, do começo ao resultado, em modo solo
ou em dupla. A ROM pronta fica em [`rom/DPI-Bullet-Hell-SNES.sfc`](rom/DPI-Bullet-Hell-SNES.sfc)
e roda em emulador (snes9x, bsnes, Mesen) ou em flash card (Super EverDrive, FXPAK Pro/SD2SNES):
basta copiar o `.sfc` para o cartão SD.

Não é uma conversão do código C++: o jogo foi reescrito para o hardware do SNES, com as regras da
versão de PC (`Source/Regras/Nota.h`, `PontoExtra.h`, `Assets/Attacks/lucas/fases.json`) e com a
arte e os sons convertidos dos PNGs e WAVs de `Assets/`.

## Como jogar

| Botão (SNES) | Ação |
|---|---|
| Direcional | mover o aluno; escolher no menu |
| **B** | lançar Dúvidas (segurar) e confirmar |
| **L** ou **R** | foco: metade da velocidade, mostra a hitbox |
| **A** | Ponto Extra |
| **Y** (ou X) | sinal para o parceiro (dupla) |
| **Start** | pausa (Select na pausa sai da prova) |

O modo dupla usa os dois controles.

## O que veio do original

- **A Nota no lugar das vidas**: cada Dúvida que acerta o professor sobe a nota, com ganho menor
  acima de 60 (a curva `((110 − n)/50)^1,5`). Cada acerto sofrido tira 6 pontos. Com 3 acertos
  sofridos, a nota cheia (100) deixa de ser possível.
- **Pergunta de perto vale mais**: até 1,5× o ganho. Perto o bastante, o "!" vira "!!".
- **Bônus de fase limpa** (+12) e o **desfecho da terceira fase**: abaixo de 40 reprova, 60 ou mais
  aprova, entre 40 e 60 (ou com nota cheia) vai para o **exame final do Phoenix**.
- **As quatro fases do Lucas, 20 s cada**:
  1. *CSS*: leque de tags mirado, regras de CSS destrutíveis (contorno vermelho) e as gotas do overflow.
  2. *JavaScript*: o `forEach` mirado, o anel de promessas que para e depois parte no aluno
     (`then`), a coluna do `onmouseover` e a explosão do `setTimeout`.
  3. *Elixir*: a espiral de pipes `|>` e os anéis de mensagens.
  4. *Phoenix*: as penas, o broadcast do PubSub e o anel do renascimento.
- **Ponto Extra**: cai uma estrela a cada 80 acertos (máximo 3). Sozinho, solta a onda dourada que
  desfaz os tiros e deixa o aluno 1,5 s sem atirar, em troca da nota desses tiros. Em dupla, o Ponto
  Extra vira um escudo para o parceiro, e gastos juntos (até 0,5 s) dão a **sincronia**.
- **Dupla**: a nota é uma só. Ganhos e perdas são repartidos, e a perda é aliviada em 0,8. O professor
  mira em quem mais acerta (um "v" vermelho mostra quem). Derrubar um projétil que ia no parceiro é
  uma **cobertura**, que vale inteira e faz subir um coração.
- **Recorde** (melhor nota solo e dupla) gravado na SRAM do cartucho (`.srm` nos emuladores).

## Por dentro

- **CPU**: lógica do jogo em C (compilado com cc65). O que precisa ser rápido está em assembly
  65816 de 16 bits (`src/crt0.s`): movimento e colisão de até 72 projéteis e 12 Dúvidas, montagem da
  OAM com rodízio de prioridade (para piscar em vez de sumir no limite de 32 sprites por linha),
  disparo com o multiplicador do hardware, mira com o divisor, DMA, vblank e SRAM.
- **Vídeo**: modo 1. BG1 é a foto do corredor do DPI (830 tiles, 5 paletas) ou o "editor de código"
  da batalha. BG2 é o logo. BG3 é o texto (fonte 5×7 com os acentos do português). Os sprites são o
  aluno e o Lucas reduzidos a 1/3 dos originais, mais os projéteis 8×8.
- **Som**: um driver próprio para o SPC700 (`tools/spc.py` traz um mini-assembler) que toca os efeitos
  originais convertidos para BRR e uma música original em lá menor, com três vozes. A música de
  fundo do jogo original (um .ogg de 4,7 MB) não cabe nos 64 KB de RAM de áudio do SNES.
- **Cartucho**: LoROM, FastROM, 256 KB, 2 KB de SRAM com bateria.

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
  build.sh         monta a ROM (Python -> cc65 -> ca65 -> ld65)
  rom/             a ROM pronta
  src/
    main.c         o jogo em C: título, batalha, fases do Lucas, nota, resultado
    crt0.s         assembly 65816: partida, vblank, DMA, OAM, SRAM, som e o motor de projéteis
    snes.h         o que o assembly oferece ao C
    assets.s       os gráficos e o som, um banco da ROM para cada
    snes.cfg       o mapa de memória do cartucho (LoROM, FastROM, 256 KB)
  tools/
    gfx.py         converte os PNGs de Assets/ para tiles, mapas e paletas do SNES
    font.py        a fonte 5x7 com os acentos do português
    spc.py         o driver do SPC700, os efeitos em BRR e a música
    data.py        tabelas (seno, arco-tangente, curva da nota) e os textos
    checksum.py    corrige a soma de verificação do cabeçalho
    retro.py       frontend libretro sem janela, para os testes
    bot.py         um jogador automático que desvia lendo a RAM
```

## Testes

`tools/retro.py` é um frontend libretro sem janela. `tools/bot.py` joga sozinho, lendo os
projéteis na RAM e desviando, para testar a prova do começo ao fim. Testado nos núcleos
**snes9x** e **bsnes-mercury (accuracy)**: título, as quatro fases, aprovação, reprovação, exame
final, pausa, dupla, Ponto Extra, sincronia, coberturas, música e efeitos. Num jogo completo do bot
solo, menos de 0,5% dos quadros atrasaram. Em dupla, com mais de 50 projéteis na tela, cerca de
2,4% atrasam (lentidão de leve, como nos jogos da época).

## O que falta

- **Os outros professores**: só a prova do Lucas foi feita até agora. A estrutura (fases com
  cronômetros, padrões de tiro em C e o motor em assembly) foi pensada para receber os próximos.
- **As fases do Lucas completas**: a `<div>` que as regras mudam, a masmorra do Elixir (chave, baú,
  tochas) e a fênix como personagem ficaram de fora. Os padrões de tiro e a ideia de cada fase
  ficaram.
- **O resto do jogo de PC**: a grade de matérias, o boletim, a personagem montável, a matrícula e o
  ranking do gabinete.
- **Hardware real**: ainda não foi testada num console. É uma LoROM simples, sem chips extras, o tipo
  de ROM que o Super EverDrive e o FXPAK Pro rodam.
- **Desempenho**: em dupla, com mais de 50 projéteis na tela, há um pouco de lentidão.
