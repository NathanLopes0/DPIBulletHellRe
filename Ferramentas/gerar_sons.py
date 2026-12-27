#!/usr/bin/env python3
"""
Gera os sons sinteticos do jogo, no formato dos outros (mono, 22050 Hz, 16 bits):

- Assets/Sounds/sinal.wav: o sinal que um aluno da ao parceiro na dupla (Botao 3). Dois toques
  curtos subindo, "plim-plim". Curto e baixo de proposito: toca no meio da batalha, por cima da
  musica e dos tiros, e tem de se ouvir sem assustar.
- Assets/Sounds/toque.wav: o toca aqui do resultado da dupla aprovada. Uma palma: tres estalos de
  ruido em 15 ms, como as maos que se encontram, e uma cauda curta.
- Assets/Sounds/branco.wav: o aluno deu branco na dupla (requisitos-coop-2.md, D19). Dois toques
  graves descendo, "hm-hm?", mais longos e baixos que o sinal: e um aviso, nao um castigo.
- Assets/Sounds/explicou.wav: o parceiro explicou a materia, e o branco acabou. Tres toques subindo
  depressa, do-mi-sol: o "ah, entendi!".
- Assets/Sounds/cadeado.wav: o professor fechou o cadeado duplo (requisitos-coop-2.md, 2.6). Dois
  toques curtos e secos descendo, "tric-trac": a tranca.
- Assets/Sounds/destrancou.wav: o cadeado abriu a tempo. Quatro toques subindo, do-mi-sol-do: o
  explicou com mais um degrau, porque foram os dois.
- Assets/Sounds/dano.wav: um tiro acertou o aluno, e a nota caiu. Um baque abafado que desce, com um
  estalo no comeco: mais grave que tudo o que toca na luta, para se ouvir sem subir o volume.
- Assets/Sounds/tiro1.wav a tiro4.wav: o tiro do aluno. Um sopro curto e macio, com um "tup" que cai.
- Assets/Sounds/disparo1.wav a disparo4.wav: o disparo do professor. O mesmo sopro, mais grave e mais longo.
- Assets/Sounds/ponto_extra.wav: o aluno pegou um Ponto Extra. Um "pop" de bolha e quatro notas subindo,
  re-sol-si-re, com a ultima acesa num acorde e um eco: a recompensa.
- Assets/Sounds/powerup.wav: algo ficou mais forte (o poder do orientador, a compra, a carta escolhida, a
  materia que abre). Tres assobios curtos, cada um saindo de mais alto, e um trinado que brilha e some.
- Assets/Sounds/peca.wav: um estalo so, mais curto que a palma. Era o da peca do cerco da prova oral,
  que saiu do jogo; o porte do SNES (snes/tools/spc.py) o usa no projetil derrubado.
- Assets/Sounds/menu_mudar.wav: o cursor de um menu mudou de opcao. Um bip curto de onda quadrada,
  como nos consoles de 8 bits, baixo: toca a cada passo.
- Assets/Sounds/menu_confirmar.wav: a opcao foi escolhida. Dois bips da mesma onda, subindo.
- Assets/Sounds/carimbo.wav: o "MATRICULADE" batendo na selecao de fases (Source/Interface/Carimbo.h). Uma
  pancada grave e curta na mesa, com o estalo da borracha no papel.
- Assets/Sounds/prova1.wav a prova8.wav: as provas do Modo Semestre pousando, no dia em que ele
  aparece (Source/Interface/SemestreAparece.h). Um baque e um bip, cada um uma nota acima do anterior.
- Assets/Sounds/semestre.wav: a faixa do modo se abre. A fanfarra: a mesma escala, ate o acorde.
- Assets/Sounds/formatura.wav: a cena de quem passa no TCC (Source/Interface/NasPilastras.h). O comeco do
  tema de Pompa e Circunstancia (Elgar, 1901, em dominio publico), no dobro da pressa e em 8 bits, com a
  caixa da marcha, uma nota por palavra que acende, a do capelo e, no fim, o acorde e as palmas. As batidas
  sao as da cena: quem muda a BATIDA_DA_MARCHA muda a kBatida de la.
- Assets/Sounds/gamer_*.wav: a prova final do semestre abrindo (Source/Interface/ProvaGamerAbre.h), que tem a
  musica dela (Ferramentas/musicas/abertura_gamer.py). gamer_falha: a tela falha, um pedaco de dado corrompido
  que gagueja e despenca. gamer_racha: o cartao de uma prova trinca, com uma faisca. gamer_quebra1 a 3: ele
  quebra, um baque e os cacos caindo, cada um mais agudo que o anterior. gamer_tecla: uma letra no terminal.
  gamer_start: a prova aceita, o "PRESS START" de um fliperama.

Uso:  python3 Ferramentas/gerar_sons.py [pasta de destino]
"""

import math
import os
import random
import struct
import sys
import wave

TAXA = 22050

# ---- O sinal ----

VOLUME_DO_SINAL = 0.32           # da escala inteira de 16 bits
TOQUES_DO_SINAL = [              # (frequencia em Hz, inicio em s, duracao em s)
    (1046.5, 0.00, 0.09),        # do
    (1568.0, 0.07, 0.12),        # sol
]
DURACAO_DO_SINAL = 0.20


def amostra_do_sinal(t, toques=TOQUES_DO_SINAL, volume=VOLUME_DO_SINAL, queda=28.0):
    total = 0.0
    for freq, inicio, dur in toques:
        u = t - inicio
        if u < 0.0 or u > dur:
            continue
        # Ataque rapido e queda exponencial: um toque de sino, sem estalo no comeco.
        envelope = min(1.0, u / 0.006) * math.exp(-u * queda)
        # Um harmonico leve dobra a frequencia e deixa o som mais "plim" que "bip".
        onda = math.sin(2 * math.pi * freq * u) + 0.25 * math.sin(4 * math.pi * freq * u)
        total += envelope * onda
    return total * volume / 1.25


# ---- O branco e o explicou ----

TOQUES_DO_BRANCO = [             # sol e mi, mais graves e mais lentos que o sinal
    (392.0, 0.00, 0.16),
    (329.6, 0.14, 0.24),
]
DURACAO_DO_BRANCO = 0.40
VOLUME_DO_BRANCO = 0.30

TOQUES_DO_EXPLICOU = [           # do-mi-sol, depressa
    (1046.5, 0.00, 0.08),
    (1318.5, 0.05, 0.08),
    (1568.0, 0.10, 0.14),
]
DURACAO_DO_EXPLICOU = 0.26
VOLUME_DO_EXPLICOU = 0.28


# ---- O cadeado ----

TOQUES_DO_CADEADO = [            # do e sol, curtos e secos
    (523.3, 0.00, 0.06),
    (392.0, 0.07, 0.09),
]
DURACAO_DO_CADEADO = 0.18
VOLUME_DO_CADEADO = 0.30

TOQUES_DO_DESTRANCOU = [         # do-mi-sol-do
    (1046.5, 0.00, 0.07),
    (1318.5, 0.05, 0.07),
    (1568.0, 0.10, 0.07),
    (2093.0, 0.15, 0.16),
]
DURACAO_DO_DESTRANCOU = 0.33
VOLUME_DO_DESTRANCOU = 0.28

VOLUME_DO_DANO = 0.55
DURACAO_DO_DANO = 0.24

# ---- O carimbo ----

VOLUME_DO_CARIMBO = 0.8
DURACAO_DO_CARIMBO = 0.26

# ---- O Ponto Extra ----

SUBIDA_DO_PONTO_EXTRA = [        # re-sol-si, depressa, e o re de cima
    (1174.7, 0.03, 0.055),
    (1568.0, 0.085, 0.055),
    (1975.5, 0.14, 0.055),
    (2349.3, 0.195, 0.24),
]
SINOS_DO_PONTO_EXTRA = [         # o acorde de sol embaixo da ultima nota
    (784.0, 0.03, 0.20),
    (1174.7, 0.195, 0.40),
    (1568.0, 0.195, 0.40),
    (2349.3, 0.195, 0.40),
]
ECO_DO_PONTO_EXTRA = 0.11
DURACAO_DO_PONTO_EXTRA = 0.62
VOLUME_DO_PONTO_EXTRA = 0.15

VOLUME_DA_PECA = 0.40
DURACAO_DA_PECA = 0.07


# ---- Os tiros ----
# O tiro do aluno e o disparo do professor tocam varias vezes por segundo, a luta inteira. Por isso sao um
# sopro, e nao uma nota, que brigaria com a musica: a entrada e macia, sem estalo, quase tudo fica abaixo de
# 5 kHz, onde a repeticao nao cansa, e a cauda de um encosta no comeco do seguinte. Cada um tem quatro
# variacoes quase iguais, que o jogo sorteia (LimiteDeSom::Rodizio): a mesma amostra repetida soa como uma
# maquina. Um valor que cai se escreve (de, ate, em quantos segundos).

TONS_DAS_VARIACOES = [1.00, 1.06, 0.95, 1.02]

TIRO = {
    'duracao': 0.16, 'entrada': 0.003,
    'graves': 700.0, 'agudos': (5200.0, 2600.0, 0.020),   # a faixa do sopro, em Hz
    'some': (0.016, 0.060), 'cauda': 0.60,                # a pancada, a cauda, e quanto dela e cauda
    'corpo': 0.15, 'tom': (900.0, 420.0, 0.014), 'some_o_corpo': 0.016,
    'volume': 1.6,
}
DISPARO = {
    'duracao': 0.24, 'entrada': 0.005,
    'graves': 380.0, 'agudos': (2600.0, 700.0, 0.050),
    'some': (0.045, 0.100), 'cauda': 0.30,
    'corpo': 0.15, 'tom': (420.0, 190.0, 0.035), 'some_o_corpo': 0.050,
    'volume': 1.6,
}

# ---- O powerup ----

ASSOBIOS_DO_POWERUP = [          # sol, si, re: de onde cada um sai, e quando; todos sobem uma quinta
    (392.0, 0.00),
    (493.9, 0.075),
    (587.3, 0.150),
]
DURACAO_DO_ASSOBIO = 0.07
TRINADO_DO_POWERUP = (1174.7, 1568.0)   # re e sol, trocando a cada quadro de um console
DURACAO_DO_POWERUP = 0.52
VOLUME_DO_POWERUP = 0.30


# ---- Os menus ----

TOQUES_DE_MUDAR = [              # mi, um so
    (659.3, 0.00, 0.045),
]
DURACAO_DE_MUDAR = 0.05
VOLUME_DE_MUDAR = 0.13

TOQUES_DE_CONFIRMAR = [          # si e mi, o "moeda!" dos fliperamas
    (987.8, 0.00, 0.06),
    (1318.5, 0.06, 0.16),
]
DURACAO_DE_CONFIRMAR = 0.22
VOLUME_DE_CONFIRMAR = 0.15


def amostra_quadrada(t, toques, volume):
    for freq, inicio, dur in toques:
        u = t - inicio
        if u < 0.0 or u >= dur:
            continue
        # Um quarto do ciclo em cima, o timbre dos canais de pulso. O volume cai em oito degraus, e o
        # ultimo e o silencio: nao estala no fim.
        onda = 1.0 if (freq * u) % 1.0 < 0.25 else -1.0
        degrau = 1.0 - math.floor(8.0 * u / dur) / 7.0
        return onda * degrau * volume
    return 0.0


# ---- O Modo Semestre aparece ----

NOTAS_DAS_PROVAS = [523.3, 587.3, 659.3, 784.0, 880.0, 1046.5, 1174.7, 1318.5]   # do, re, mi, sol, la, do, re, mi
DURACAO_DA_PROVA = 0.17
VOLUME_DA_PROVA = 0.17
VOLUME_DO_BAQUE = 0.22

FANFARRA = [                     # sol-do-mi-sol, mi, e o do de cima
    (784.0, 0.00, 0.09),
    (1046.5, 0.09, 0.09),
    (1318.5, 0.18, 0.09),
    (1568.0, 0.27, 0.20),
    (1318.5, 0.47, 0.10),
    (1568.0, 0.57, 0.12),
    (2093.0, 0.69, 0.70),
]
# A segunda voz, uma terca ou uma quarta abaixo, e o baixo, em onda triangular.
SEGUNDA_VOZ = [
    (523.3, 0.00, 0.09),
    (784.0, 0.09, 0.09),
    (1046.5, 0.18, 0.09),
    (1318.5, 0.27, 0.20),
    (1046.5, 0.47, 0.10),
    (1318.5, 0.57, 0.12),
    (1568.0, 0.69, 0.70),
]
BAIXO = [
    (130.8, 0.00, 0.25),
    (196.0, 0.27, 0.20),
    (174.6, 0.47, 0.20),
    (261.6, 0.69, 0.70),
]
DURACAO_DA_FANFARRA = 1.40
VOLUME_DA_FANFARRA = 0.12


def amostra_triangular(t, toques, volume):
    for freq, inicio, dur in toques:
        u = t - inicio
        if u < 0.0 or u >= dur:
            continue
        # O canal do baixo dos 8 bits: um triangulo em dezesseis degraus, sem envelope, so com o fim suave.
        fase = (freq * u) % 1.0
        onda = round((4.0 * abs(fase - 0.5) - 1.0) * 8.0) / 8.0
        return onda * min(1.0, (dur - u) / 0.02) * volume
    return 0.0


def amostra_da_prova(t, nota):
    # O baque: um grave que cai depressa. O bip entra junto, por cima.
    baque = 0.0
    if t < 0.08:
        fase = (180.0 * t - 700.0 * t * t) % 1.0
        baque = (1.0 if fase < 0.5 else -1.0) * (1.0 - math.floor(8.0 * t / 0.08) / 7.0) * VOLUME_DO_BAQUE
    return baque + amostra_quadrada(t, [(nota, 0.01, DURACAO_DA_PROVA - 0.01)], VOLUME_DA_PROVA)


def amostra_da_fanfarra(t):
    return (amostra_quadrada(t, FANFARRA, VOLUME_DA_FANFARRA) + amostra_quadrada(t, SEGUNDA_VOZ, 0.6 * VOLUME_DA_FANFARRA)
            + amostra_triangular(t, BAIXO, 1.6 * VOLUME_DA_FANFARRA))


# ---- A formatura ----

BATIDA_DA_MARCHA = 0.275         # NasPilastras::kBatida
CAPELO_POUSA = 10                # em batidas, como NasPilastras::kCapelo e kDiploma, da marcha em diante
DIPLOMA_CHEGA = 12
DURACAO_DAS_PALMAS = 2.6
DURACAO_DA_MARCHA = DIPLOMA_CHEGA * BATIDA_DA_MARCHA + DURACAO_DAS_PALMAS
VOLUME_DA_MARCHA = 0.12


def em_batidas(notas):
    # (frequencia, batida em que entra, quantas dura) -> (frequencia, inicio em s, duracao em s)
    return [(f, b * BATIDA_DA_MARCHA, d * BATIDA_DA_MARCHA) for f, b, d in notas]


MARCHA = em_batidas([            # do, si-do-re, la, sol, fa, mi-fa-sol, e o arpejo ate o do de cima
    (1046.5, 0, 2), (987.8, 2, 0.5), (1046.5, 2.5, 0.5), (1174.7, 3, 1),
    (880.0, 4, 2), (784.0, 6, 2),
    (698.5, 8, 2), (659.3, 10, 0.5), (698.5, 10.5, 0.5), (784.0, 11, 1),
    (1046.5, 12, 0.35), (1318.5, 12.35, 0.35), (1568.0, 12.7, 0.35), (2093.0, 13.05, 4.0),
])
SEGUNDA_VOZ_DA_MARCHA = em_batidas([
    (659.3, 0, 2), (587.3, 2, 0.5), (659.3, 2.5, 0.5), (698.5, 3, 1),
    (698.5, 4, 2), (659.3, 6, 2),
    (587.3, 8, 2), (523.3, 10, 0.5), (587.3, 10.5, 0.5), (493.9, 11, 1),
    (659.3, 12, 0.35), (784.0, 12.35, 0.35), (1046.5, 12.7, 0.35), (1318.5, 13.05, 4.0),
])
BAIXO_DA_MARCHA = em_batidas(
    [(f, b, 0.7) for b, f in enumerate([130.8, 196.0, 130.8, 196.0, 174.6, 130.8, 164.8, 196.0, 146.8, 220.0, 196.0, 196.0])]
    + [(130.8, 12, 1.0), (130.8, 13.05, 4.0)])
PALAVRAS = em_batidas([(1568.0, 0, 1), (1760.0, 2, 1), (2093.0, 4, 1), (2349.3, 6, 1)])
CAPELO = em_batidas([(2093.0, CAPELO_POUSA, 1.5)])


def amostras_da_marcha():
    sorteio = random.Random(20261224)
    n = int(TAXA * DURACAO_DA_MARCHA)
    # A caixa: uma por batida, e o rufo na batida antes do diploma.
    caixa = [b * BATIDA_DA_MARCHA for b in range(DIPLOMA_CHEGA - 1)]
    caixa += [(DIPLOMA_CHEGA - 1 + k / 6) * BATIDA_DA_MARCHA for k in range(7)]
    ruido = [0.0] * n
    for inicio in caixa:
        for i in range(int(TAXA * 0.05)):
            onde = int(inicio * TAXA) + i
            if onde < n:
                ruido[onde] += 0.10 * sorteio.uniform(-1.0, 1.0) * math.exp(-i / TAXA * 90.0)
    # As palmas: muita gente, cada uma com o estalo dela; enchem depressa e vao embora aos poucos.
    comeca = DIPLOMA_CHEGA * BATIDA_DA_MARCHA
    for _ in range(700):
        u = sorteio.random()
        forca = min(1.0, u / 0.08) * (1.0 - u) ** 0.8 * sorteio.uniform(0.4, 1.0)
        onde = int((comeca + u * DURACAO_DAS_PALMAS) * TAXA)
        for i in range(int(TAXA * 0.02)):
            if onde + i < n:
                ruido[onde + i] += 0.20 * forca * sorteio.uniform(-1.0, 1.0) * math.exp(-i / TAXA * 260.0)
    saida = []
    for i in range(n):
        t = i / TAXA
        saida.append(amostra_quadrada(t, MARCHA, VOLUME_DA_MARCHA)
                     + amostra_quadrada(t, SEGUNDA_VOZ_DA_MARCHA, 0.55 * VOLUME_DA_MARCHA)
                     + amostra_triangular(t, BAIXO_DA_MARCHA, 1.6 * VOLUME_DA_MARCHA)
                     + amostra_do_sinal(t, PALAVRAS, 0.10, 14.0) + amostra_do_sinal(t, CAPELO, 0.20, 10.0)
                     + ruido[i])
    return saida


# ---- O toque ----

VOLUME_DO_TOQUE = 0.55
ESTALOS = [0.000, 0.006, 0.013]  # os inicios dos estalos, em s
DURACAO_DO_TOQUE = 0.16


def amostras_do_toque():
    # A semente fixa: o mesmo arquivo a cada geracao.
    sorteio = random.Random(20261110)
    n = int(TAXA * DURACAO_DO_TOQUE)
    saida = []
    anterior_entrada = 0.0
    anterior_saida = 0.0
    for i in range(n):
        t = i / TAXA
        envelope = 0.0
        for inicio in ESTALOS:
            u = t - inicio
            if u >= 0.0:
                envelope += math.exp(-u * 380.0)
        envelope = 0.6 * envelope + 0.4 * math.exp(-t * 32.0)
        ruido = sorteio.uniform(-1.0, 1.0) * envelope
        # Um passa-altas de um polo: tira o grave, e a palma fica estalada, nao abafada.
        filtrado = 0.86 * (anterior_saida + ruido - anterior_entrada)
        anterior_entrada, anterior_saida = ruido, filtrado
        saida.append(filtrado * VOLUME_DO_TOQUE)
    return saida


def amostras_do_dano():
    sorteio = random.Random(20261224)
    saida = []
    fase = 0.0
    for i in range(int(TAXA * DURACAO_DO_DANO)):
        t = i / TAXA
        # O tom cai de 330 a 110 Hz, com um harmonico para se ouvir em alto-falante pequeno.
        fase += (110.0 + 220.0 * math.exp(-t * 22.0)) / TAXA
        corpo = math.sin(2 * math.pi * fase) + 0.35 * math.sin(4 * math.pi * fase)
        corpo *= min(1.0, t / 0.002) * math.exp(-t * 15.0) / 1.35
        estalo = sorteio.uniform(-1.0, 1.0) * math.exp(-t * 160.0)
        fim = min(1.0, (DURACAO_DO_DANO - t) / 0.02)
        saida.append((corpo + 0.35 * estalo) * fim * VOLUME_DO_DANO)
    return saida


def amostras_do_carimbo():
    sorteio = random.Random(20261110)
    saida = []
    fase = 0.0
    anterior = 0.0
    for i in range(int(TAXA * DURACAO_DO_CARIMBO)):
        t = i / TAXA
        # A mesa: um tom que cai de 210 a 70 Hz, com um harmonico para se ouvir em alto-falante pequeno.
        fase += (70.0 + 140.0 * math.exp(-t * 40.0)) / TAXA
        mesa = math.sin(2 * math.pi * fase) + 0.4 * math.sin(6 * math.pi * fase)
        mesa *= min(1.0, t / 0.001) * math.exp(-t * 20.0) / 1.4
        # A borracha no papel: um ruido abafado, que some bem antes.
        anterior += 0.45 * (sorteio.uniform(-1.0, 1.0) - anterior)
        borracha = anterior * math.exp(-t * 70.0)
        fim = min(1.0, (DURACAO_DO_CARIMBO - t) / 0.02)
        saida.append((0.75 * mesa + 0.6 * borracha) * fim * VOLUME_DO_CARIMBO)
    return saida


def amostras_do_ponto_extra():
    n = int(TAXA * DURACAO_DO_PONTO_EXTRA)
    seco = []
    fase = 0.0
    for i in range(n):
        t = i / TAXA
        # O pop da bolha: um tom curto que sobe de 300 a 900 Hz.
        fase += (300.0 + 600.0 * min(1.0, t / 0.045)) / TAXA
        pop = math.sin(2 * math.pi * fase) * min(1.0, t / 0.003) * max(0.0, 1.0 - t / 0.05)
        seco.append(0.28 * pop + amostra_quadrada(t, SUBIDA_DO_PONTO_EXTRA, VOLUME_DO_PONTO_EXTRA)
                    + amostra_do_sinal(t, SINOS_DO_PONTO_EXTRA, 0.22, 9.0))
    atraso = int(TAXA * ECO_DO_PONTO_EXTRA)
    saida = []
    for i, v in enumerate(seco):
        eco = 0.28 * seco[i - atraso] if i >= atraso else 0.0
        saida.append((v + eco) * min(1.0, (n - i) / (0.08 * TAXA)))
    return saida


def amostras_da_peca():
    # O mesmo estalo da palma, um so e mais curto.
    sorteio = random.Random(20261201)
    n = int(TAXA * DURACAO_DA_PECA)
    saida = []
    anterior_entrada = 0.0
    anterior_saida = 0.0
    for i in range(n):
        t = i / TAXA
        ruido = sorteio.uniform(-1.0, 1.0) * (0.7 * math.exp(-t * 420.0) + 0.3 * math.exp(-t * 60.0))
        filtrado = 0.80 * (anterior_saida + ruido - anterior_entrada)
        anterior_entrada, anterior_saida = ruido, filtrado
        saida.append(filtrado * VOLUME_DA_PECA)
    return saida


def cai(t, de, ate, segundos):
    return ate + (de - ate) * math.exp(-t / segundos)


def amostras_do_sopro(som, vez):
    # A semente fixa, uma para cada variacao.
    sorteio = random.Random(20261225 + vez)
    n = int(TAXA * som['duracao'])
    vez_do_tom = TONS_DAS_VARIACOES[vez]
    pancada, cauda = som['some']
    saida = []
    fase = 0.0
    a = b = c = 0.0
    for i in range(n):
        t = i / TAXA
        # O chiado passa por dois filtros que tiram o agudo e um que tira o grave; o corte do agudo cai.
        agudo = 1.0 - math.exp(-2 * math.pi * vez_do_tom * cai(t, *som['agudos']) / TAXA)
        grave = 1.0 - math.exp(-2 * math.pi * vez_do_tom * som['graves'] / TAXA)
        a += agudo * (sorteio.uniform(-1.0, 1.0) - a)
        b += agudo * (a - b)
        c += grave * (b - c)
        sopro = (b - c) * ((1.0 - som['cauda']) * math.exp(-t / pancada) + som['cauda'] * math.exp(-t / cauda))
        # O corpo: um tom que cai tao depressa que nao chega a ser nota.
        fase += vez_do_tom * cai(t, *som['tom']) / TAXA
        corpo = som['corpo'] * math.sin(2 * math.pi * fase) * math.exp(-t / som['some_o_corpo'])
        entrada = 0.5 - 0.5 * math.cos(math.pi * min(1.0, t / som['entrada']))
        fim = min(1.0, (n - i) / (0.02 * TAXA))
        saida.append((sopro + corpo) * entrada * fim * som['volume'])
    return saida


def pulso_macio(fase, freq):
    # O pulso de um quarto de ciclo, so com os harmonicos que cabem e com os de cima abafados.
    total = 0.0
    k = 1
    while k <= 12 and k * freq < 9000.0:
        total += math.sin(math.pi * k / 4) / k * math.cos(2 * math.pi * k * fase) / (1.0 + (k * freq / 4500.0) ** 2)
        k += 1
    return total


def amostras_do_powerup():
    n = int(TAXA * DURACAO_DO_POWERUP)
    saida = []
    fase = 0.0
    trinado = ASSOBIOS_DO_POWERUP[-1][1] + DURACAO_DO_ASSOBIO
    for i in range(n):
        t = i / TAXA
        if t < trinado:
            de, inicio = [a for a in ASSOBIOS_DO_POWERUP if t >= a[1]][-1]
            u = min(1.0, (t - inicio) / DURACAO_DO_ASSOBIO)
            freq = de * 1.5 ** u
            forca = min(1.0, (t - inicio) / 0.004) * min(1.0, max(0.0, inicio + DURACAO_DO_ASSOBIO - t) / 0.012)
        else:
            u = t - trinado
            freq = TRINADO_DO_POWERUP[int(u * 30.0) % 2]
            forca = min(1.0, u / 0.004) * math.exp(-u * 9.0) * min(1.0, (n - i) / (0.03 * TAXA))
        fase += freq / TAXA
        saida.append(pulso_macio(fase, freq) * forca * VOLUME_DO_POWERUP)
    return saida


# ---- A prova final do semestre abrindo ----

DURACAO_DA_FALHA = 0.42
VOLUME_DA_FALHA = 0.42
ALTURAS_DA_FALHA = [82.4, 164.8, 349.2, 698.5, 1108.7, 1975.5, 3136.0]
PEDACO_DA_FALHA = 0.014          # quanto dura cada pedaco do dado, em s

DURACAO_DA_RACHADURA = 0.24      # ProvaGamerAbre::kAntesDeQuebrar: quando ela acaba, ele quebra
VOLUME_DA_RACHADURA = 0.62
TRINCOS = [(0.000, 1.0), (0.021, 0.5), (0.034, 0.7), (0.090, 0.6), (0.101, 0.9), (0.160, 0.7), (0.171, 0.5), (0.196, 1.0)]

DURACAO_DA_QUEBRA = 0.62
VOLUME_DA_QUEBRA = 0.62
TONS_DA_QUEBRA = [1.00, 1.19, 1.41]   # uma terca menor de um para o outro
CACOS_DA_QUEBRA = 11

DURACAO_DA_TECLA = 0.035
VOLUME_DA_TECLA = 0.15

PRESS_START = [                  # re, la, re, fa, la e o re de cima, que fica
    (587.3, 0.00, 0.06),
    (880.0, 0.05, 0.06),
    (1174.7, 0.10, 0.06),
    (1396.9, 0.15, 0.06),
    (1760.0, 0.20, 0.06),
    (2349.3, 0.25, 0.50),
]
START_EMBAIXO = [
    (293.7, 0.00, 0.12),
    (440.0, 0.10, 0.12),
    (587.3, 0.25, 0.50),
]
ECO_DO_START = 0.12
DURACAO_DO_START = 0.95
VOLUME_DO_START = 0.15


def em_degraus(v, niveis):
    """O som em poucos bits, com o grao de um chip."""
    return round(v * niveis) / niveis


def amostras_da_falha():
    sorteio = random.Random(20261227)
    n = int(TAXA * DURACAO_DA_FALHA)
    cada = int(TAXA * PEDACO_DA_FALHA)
    saida = []
    fase = 0.0
    chiado = 0.0
    for i in range(n):
        t = i / TAXA
        if i % cada == 0:
            # Um pedaco novo: um tom, um chiado grosso ou um buraco. No fim, tudo despenca.
            tipo = sorteio.choices(('tom', 'chiado', 'nada'), (0.6, 0.25, 0.15))[0]
            freq = sorteio.choice(ALTURAS_DA_FALHA) * (1.0 if t < 0.25 else 2.0 ** (-(t - 0.25) * 14.0))
        if i % 5 == 0:
            chiado = sorteio.uniform(-1.0, 1.0)
        fase = (fase + freq / TAXA) % 1.0
        valor = {'tom': 1.0 if fase < 0.5 else -1.0, 'chiado': chiado, 'nada': 0.0}[tipo]
        zumbido = 1.0 if (55.0 * t) % 1.0 < 0.25 else -0.33
        fim = min(1.0, (n - i) / (0.03 * TAXA)) * (1.0 - 0.5 * t / DURACAO_DA_FALHA)
        saida.append(em_degraus(0.65 * valor + 0.35 * zumbido, 6) * min(1.0, t / 0.001) * fim * VOLUME_DA_FALHA)
    return saida


def amostras_da_rachadura():
    sorteio = random.Random(20261228)
    n = int(TAXA * DURACAO_DA_RACHADURA)
    saida = [0.0] * n
    for inicio, forca in TRINCOS:
        # Cada trinco: um estalo seco, e o vidro que responde numa altura so dele.
        vidro = sorteio.uniform(2300.0, 4600.0)
        for i in range(int(inicio * TAXA), n):
            u = i / TAXA - inicio
            estalo = sorteio.uniform(-1.0, 1.0) * math.exp(-u * 700.0)
            saida[i] += forca * (0.8 * estalo + 0.35 * math.sin(2 * math.pi * vidro * u) * math.exp(-u * 160.0))
    for i in range(n):
        t = i / TAXA
        # A faisca que corre pela trinca: um zumbido que sobe e abre.
        freq = 90.0 + 500.0 * (t / DURACAO_DA_RACHADURA) ** 2
        faisca = (1.0 if (freq * t) % 1.0 < 0.2 else -0.25) * sorteio.uniform(0.2, 1.0) * t / DURACAO_DA_RACHADURA
        saida[i] = (saida[i] + 0.35 * faisca) * min(1.0, (n - i) / (0.004 * TAXA)) * VOLUME_DA_RACHADURA
    return saida


def amostras_da_quebra(vez):
    sorteio = random.Random(20261229 + vez)
    tom = TONS_DA_QUEBRA[vez]
    n = int(TAXA * DURACAO_DA_QUEBRA)
    # Os cacos: cada um bate no chao na hora dele, um pulso curto e agudo.
    cacos = [(sorteio.uniform(0.05, 0.46), tom * sorteio.choice((1046.5, 1396.9, 1760.0, 2093.0, 2793.8)),
              sorteio.uniform(0.3, 1.0)) for _ in range(CACOS_DA_QUEBRA)]
    saida = []
    fase = 0.0
    ruido = 0.0
    for i in range(n):
        t = i / TAXA
        # O baque: um tom que despenca, com um harmonico para se ouvir em alto-falante pequeno.
        fase += tom * (58.0 + 260.0 * math.exp(-t * 34.0)) / TAXA
        baque = (math.sin(2 * math.pi * fase) + 0.4 * math.sin(4 * math.pi * fase)) * math.exp(-t * 13.0) / 1.4
        # O estilhaco: o chiado de um chip, com cada valor durando mais conforme ele morre.
        if i % (2 + int(t * 22.0)) == 0:
            ruido = sorteio.uniform(-1.0, 1.0)
        estilhaco = ruido * (0.75 * math.exp(-t * 26.0) + 0.25 * math.exp(-t * 7.0))
        tinir = 0.0
        for inicio, freq, forca in cacos:
            u = t - inicio
            if 0.0 <= u < 0.05:
                tinir += forca * (1.0 if (freq * u) % 1.0 < 0.25 else -0.33) * math.exp(-u * 90.0)
        fim = min(1.0, (n - i) / (0.04 * TAXA))
        saida.append((0.75 * baque + 0.60 * estilhaco + 0.27 * tinir) * min(1.0, t / 0.001) * fim * VOLUME_DA_QUEBRA)
    return saida


def amostras_da_tecla():
    sorteio = random.Random(20261230)
    n = int(TAXA * DURACAO_DA_TECLA)
    return [(0.6 * (1.0 if (1318.5 * i / TAXA) % 1.0 < 0.5 else -1.0) + 0.6 * sorteio.uniform(-1.0, 1.0) * math.exp(-i / TAXA * 500.0))
            * math.exp(-i / TAXA * 75.0) * min(1.0, (n - i) / (0.005 * TAXA)) * VOLUME_DA_TECLA for i in range(n)]


def amostras_do_start():
    sorteio = random.Random(20261231)
    n = int(TAXA * DURACAO_DO_START)
    seco = []
    fase = 0.0
    for i in range(n):
        t = i / TAXA
        # A pancada de quem aceitou, e um brilho que sobe por tras das notas.
        fase += (65.0 + 180.0 * math.exp(-t * 30.0)) / TAXA
        pancada = math.sin(2 * math.pi * fase) * math.exp(-t * 11.0)
        brilho = sorteio.uniform(-1.0, 1.0) * max(0.0, 1.0 - abs(t - 0.25) / 0.25) ** 2
        seco.append(amostra_quadrada(t, PRESS_START, VOLUME_DO_START) + 0.8 * amostra_triangular(t, START_EMBAIXO, VOLUME_DO_START)
                    + 0.38 * pancada + 0.06 * brilho)
    atraso = int(TAXA * ECO_DO_START)
    return [(v + (0.32 * seco[i - atraso] if i >= atraso else 0.0)) * min(1.0, (n - i) / (0.12 * TAXA)) for i, v in enumerate(seco)]


def gravar(destino, amostras):
    quadros = bytearray()
    for v in amostras:
        v = max(-1.0, min(1.0, v))
        quadros += struct.pack('<h', int(v * 32767))
    os.makedirs(os.path.dirname(destino) or '.', exist_ok=True)
    with wave.open(destino, 'wb') as saida:
        saida.setnchannels(1)
        saida.setsampwidth(2)
        saida.setframerate(TAXA)
        saida.writeframes(bytes(quadros))
    print(f'{destino}: {len(amostras)} amostras, {len(amostras) / TAXA:.2f} s')


def main(pasta):
    sinal = [amostra_do_sinal(i / TAXA) for i in range(int(TAXA * DURACAO_DO_SINAL))]
    gravar(os.path.join(pasta, 'sinal.wav'), sinal)
    gravar(os.path.join(pasta, 'toque.wav'), amostras_do_toque())
    branco = [amostra_do_sinal(i / TAXA, TOQUES_DO_BRANCO, VOLUME_DO_BRANCO, 12.0)
              for i in range(int(TAXA * DURACAO_DO_BRANCO))]
    gravar(os.path.join(pasta, 'branco.wav'), branco)
    explicou = [amostra_do_sinal(i / TAXA, TOQUES_DO_EXPLICOU, VOLUME_DO_EXPLICOU)
                for i in range(int(TAXA * DURACAO_DO_EXPLICOU))]
    gravar(os.path.join(pasta, 'explicou.wav'), explicou)
    cadeado = [amostra_do_sinal(i / TAXA, TOQUES_DO_CADEADO, VOLUME_DO_CADEADO, 45.0)
               for i in range(int(TAXA * DURACAO_DO_CADEADO))]
    gravar(os.path.join(pasta, 'cadeado.wav'), cadeado)
    destrancou = [amostra_do_sinal(i / TAXA, TOQUES_DO_DESTRANCOU, VOLUME_DO_DESTRANCOU)
                  for i in range(int(TAXA * DURACAO_DO_DESTRANCOU))]
    gravar(os.path.join(pasta, 'destrancou.wav'), destrancou)
    gravar(os.path.join(pasta, 'dano.wav'), amostras_do_dano())
    for vez in range(len(TONS_DAS_VARIACOES)):
        gravar(os.path.join(pasta, f'tiro{vez + 1}.wav'), amostras_do_sopro(TIRO, vez))
        gravar(os.path.join(pasta, f'disparo{vez + 1}.wav'), amostras_do_sopro(DISPARO, vez))
    gravar(os.path.join(pasta, 'carimbo.wav'), amostras_do_carimbo())
    gravar(os.path.join(pasta, 'peca.wav'), amostras_da_peca())
    gravar(os.path.join(pasta, 'ponto_extra.wav'), amostras_do_ponto_extra())
    gravar(os.path.join(pasta, 'powerup.wav'), amostras_do_powerup())
    mudar = [amostra_quadrada(i / TAXA, TOQUES_DE_MUDAR, VOLUME_DE_MUDAR)
             for i in range(int(TAXA * DURACAO_DE_MUDAR))]
    gravar(os.path.join(pasta, 'menu_mudar.wav'), mudar)
    confirmar = [amostra_quadrada(i / TAXA, TOQUES_DE_CONFIRMAR, VOLUME_DE_CONFIRMAR)
                 for i in range(int(TAXA * DURACAO_DE_CONFIRMAR))]
    gravar(os.path.join(pasta, 'menu_confirmar.wav'), confirmar)
    for k, nota in enumerate(NOTAS_DAS_PROVAS):
        prova = [amostra_da_prova(i / TAXA, nota) for i in range(int(TAXA * DURACAO_DA_PROVA))]
        gravar(os.path.join(pasta, f'prova{k + 1}.wav'), prova)
    fanfarra = [amostra_da_fanfarra(i / TAXA) for i in range(int(TAXA * DURACAO_DA_FANFARRA))]
    gravar(os.path.join(pasta, 'semestre.wav'), fanfarra)
    gravar(os.path.join(pasta, 'formatura.wav'), amostras_da_marcha())
    gravar(os.path.join(pasta, 'gamer_falha.wav'), amostras_da_falha())
    gravar(os.path.join(pasta, 'gamer_racha.wav'), amostras_da_rachadura())
    for vez in range(len(TONS_DA_QUEBRA)):
        gravar(os.path.join(pasta, f'gamer_quebra{vez + 1}.wav'), amostras_da_quebra(vez))
    gravar(os.path.join(pasta, 'gamer_tecla.wav'), amostras_da_tecla())
    gravar(os.path.join(pasta, 'gamer_start.wav'), amostras_do_start())


if __name__ == '__main__':
    raiz = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    main(sys.argv[1] if len(sys.argv) > 1 else os.path.join(raiz, 'Assets', 'Sounds'))
