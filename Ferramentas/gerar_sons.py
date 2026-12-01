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
- Assets/Sounds/cerco.wav: o professor chamou para a prova oral (2.7). Dois toques iguais e graves e
  um mais alto, "tum-tum-tam": o chamado.
- Assets/Sounds/peca.wav: uma peca do cerco quebrou. Um estalo so, mais curto que a palma.
- Assets/Sounds/oral.wav: o aluno saiu do cerco - passou na oral. Tres toques subindo, sol-do-mi, mais
  agudos que o explicou.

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


# ---- O cadeado e o cerco ----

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

TOQUES_DO_CERCO = [              # re, re e la, graves
    (293.7, 0.00, 0.11),
    (293.7, 0.13, 0.11),
    (440.0, 0.26, 0.20),
]
DURACAO_DO_CERCO = 0.48
VOLUME_DO_CERCO = 0.32

TOQUES_DA_ORAL = [               # sol-do-mi, agudos
    (1568.0, 0.00, 0.08),
    (2093.0, 0.05, 0.08),
    (2637.0, 0.10, 0.16),
]
DURACAO_DA_ORAL = 0.28
VOLUME_DA_ORAL = 0.24

VOLUME_DA_PECA = 0.40
DURACAO_DA_PECA = 0.07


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


def amostras_da_peca():
    # O mesmo estalo da palma, um so e mais curto: a peca que racha.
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
    cerco = [amostra_do_sinal(i / TAXA, TOQUES_DO_CERCO, VOLUME_DO_CERCO, 14.0)
             for i in range(int(TAXA * DURACAO_DO_CERCO))]
    gravar(os.path.join(pasta, 'cerco.wav'), cerco)
    gravar(os.path.join(pasta, 'peca.wav'), amostras_da_peca())
    oral = [amostra_do_sinal(i / TAXA, TOQUES_DA_ORAL, VOLUME_DA_ORAL)
            for i in range(int(TAXA * DURACAO_DA_ORAL))]
    gravar(os.path.join(pasta, 'oral.wav'), oral)


if __name__ == '__main__':
    raiz = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    main(sys.argv[1] if len(sys.argv) > 1 else os.path.join(raiz, 'Assets', 'Sounds'))
