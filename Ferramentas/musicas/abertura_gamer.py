"""
A abertura da prova final do semestre, a INF 216 (Source/Interface/ProvaGamerAbre.h): re menor, uma vez so.

Ela comeca quando os cacos dos cartoes saem do chao (kSobe) e segue a tela: um compasso apertado em 1,3 s, que sobe ate o
impacto (kImpacto), e dois a 125 batidas por minuto, com uma nota para cada coisa que chega. Quem muda um tempo de la
muda o passo daqui.

  semicolcheia   depois do impacto
        0        o quadro abre
        2        o nome da materia: o tema comeca, com a primeira nota
     6, 8, 10    o nome inteiro, o professor e a recompensa: as outras notas do tema
       12        a silhueta do professor acende
   16 a 24       as nove estrelas: cinco que cabem no quadro, e quatro que passam dele
       28        o ultimo acorde. No compasso seguinte entra a musica da tela (convite_gamer.py)
"""

import numpy as np

from . import instrumentos as som
from .instrumentos import TAXA
from .mesa import Musica, acabar
from .partitura import notas

ARQUIVO = 'abertura_gamer.ogg'
BPM = 125
# De kSobe a kImpacto, em segundos: um compasso.
SUBIDA = 1.30
# O que fica soando depois dos dois compassos, em segundos.
CAUDA = 2.6

CORES = ((90.0, 0.8, 0.5), (3600.0, 0.9, 3.0), (9500.0, 1.0, 4.0))

# Os cacos no ar: a escala que sobe, e aperta.
CACOS = 'D3:1 F3:1 A3:1 D4:1 E4:1 G4:1 Bb4:1 C#5:1 D5:1 F5:1 A5:1 C#6:1 D6:1 F6:1 A6:1 C#7:1'

TEMA = 'r:2 >D5:4 >A5:2 >G5:2 >F5:2 >Bb5:4 | r:16'
TEMA_EMBAIXO = 'r:2 >F4:4 >D5:2 >Bb4:2 >A4:2 >F5:4 | r:16'
# As estrelas: o acorde de la com setima, degrau por degrau.
DOURADAS = '>A5:1 >C#6:1 >E6:1 >G6:1 >A6:1 r:11'
VERMELHAS = 'r:5 >Bb5:1 >C#6:1 >E6:1 >G6:3 r:5'
BAIXO = '>D2:2 >D2:2 D2:2 >D2:2 >Bb1:2 >A1:2 >G1:4 | >A1:1 A1:1 >A1:1 A1:1 >A1:1 A1:1 >A1:1 A1:1 >A1:1 r:3 >D1:4'
GUITARRA = '>D2:6 >D2:2 >Bb1:2 >F2:2 >G1:4 | >A1:9 r:3 >D2:4'
CORO = '''
D4:12 >Bb4:4 | >A4:9 r:3 >D5:4
'''
CORO_EMBAIXO = '''
A3:12 >G4:4 | >C#4:9 r:3 >A4:4
'''


def _falha(dur, semente):
    """O barulho de um dado corrompido: pulsos de alturas sorteadas, cada um por poucos milissegundos."""
    n = int(dur * TAXA)
    sorte = np.random.default_rng(semente)
    cada = int(0.011 * TAXA)
    alturas = np.repeat(sorte.choice((110.0, 220.0, 466.0, 880.0, 1397.0, 2489.0), n // cada + 1), cada)[:n]
    abertos = np.repeat(sorte.random(n // cada + 1) < 0.7, cada)[:n]
    s = np.sign(np.sin(2 * np.pi * np.cumsum(alturas) / TAXA)) * abertos
    return som.filtrar(s * np.linspace(1.0, 0.2, n), som.passa(150.0, 7000.0, 1))


def compor():
    m = Musica([(1, 16 * 15.0 / SUBIDA), (2, BPM)], sobra=CAUDA)
    m.faixa('cacos', som.arpejo(0.25), -18.0, lado=0.15, eco=0.30, sala=0.25, corte=(180.0, 9000.0))
    m.faixa('sobe', None, -15.5, sala=0.20)
    m.faixa('tema', som.solo_pulso, -15.5, lado=0.06, eco=0.28, sala=0.22, corte=(220.0, 0.0))
    m.faixa('fundo', som.solo_fm, -21.5, lado=-0.25, eco=0.20, sala=0.22, corte=(200.0, 0.0))
    m.faixa('estrelas', som.sino, -14.5, lado=0.20, eco=0.40, sala=0.30, corte=(400.0, 0.0))
    m.faixa('vermelhas', som.solo_pulso, -15.0, lado=0.35, eco=0.30, sala=0.20, corte=(300.0, 0.0))
    m.faixa('guitarra', som.guitarra(False), -19.0, lado=-0.30, sala=0.12, corte=(90.0, 0.0))
    m.faixa('guitarra2', som.guitarra(False), -19.0, lado=0.30, sala=0.12, corte=(90.0, 0.0))
    m.faixa('baixo', som.baixo_fm, -18.0, cede=0.25)
    m.faixa('coro', som.coro, -20.5, sala=0.45, corte=(180.0, 0.0))
    m.faixa('bateria', None, -15.5, sala=0.14)
    m.faixa('pancada', None, -14.5, sala=0.25)
    m.faixa('falhas', None, -24.0, lado=-0.15, eco=0.25)

    # A subida: os cacos, o chiado, o prato ao contrario e o rufo, tudo cortado no impacto.
    m.tocar('cacos', 0, notas(CACOS), solta=0.8)
    m.tocar('cacos', 0, notas(CACOS), tom=12, forca=0.5, solta=0.6)
    m.crescer('cacos', 0, 1, -5.0, 2.0)
    m.soltar('sobe', 16, som.subida(SUBIDA, 300.0, 10000.0), 0.9, ate=True)
    m.soltar('sobe', 16, som.ao_contrario(1.1), 0.8, ate=True)
    pecas = {
        'K': (som.bumbo(0.9), 1.0, 0.0), 'S': (som.caixa(1.1), 0.85, 0.05), 'C': (som.prato(2.4), 0.85, -0.20),
        'D': (som.prato(1.6), 0.65, 0.25), 'T': (som.tom(170.0), 0.8, -0.20), 'U': (som.tom(120.0), 0.8, 0.10),
        'V': (som.tom(82.0), 0.9, 0.30), 'H': (som.chimbal(), 0.35, -0.30),
    }
    m.bater('bateria', 0, dict(S='....o.o.ooxxxxXX', K='........x...x.x.'), pecas, forca=0.8)

    # O impacto e o tema: um golpe para cada coisa que chega.
    m.bater('bateria', 1, dict(K='X.X...X.X.X.X...', S='............X...', C='X...........x...', D='..x.............',
                               H='....o.o.o.o...oo', V='......x.........', U='........x.......', T='..........x.....'), pecas)
    m.bater('bateria', 2, dict(K='X.x.x.x.X...X...', S='oooooxxXX...X...', C='............X...', D='........x.......',
                               V='............X...'), pecas)
    for passo, hz, ganho in ((16, 36.7 * 2, 1.0), (28, 49.0 * 2, 0.7), (44, 36.7 * 2, 1.0)):
        m.soltar('pancada', passo, som.impacto(), ganho)
        m.soltar('pancada', passo, som.timpano(hz), 0.7 * ganho)
    m.tocar('tema', 1, notas(TEMA), solta=0.95)
    m.tocar('fundo', 1, notas(TEMA_EMBAIXO), solta=0.95)
    m.tocar('estrelas', 2, notas(DOURADAS))
    m.tocar('vermelhas', 2, notas(VERMELHAS), solta=0.9)
    m.tocar('baixo', 1, notas(BAIXO))
    m.tocar('guitarra', 1, notas(GUITARRA), solta=0.96)
    m.tocar('guitarra2', 1, notas(GUITARRA), solta=0.90)
    m.tocar('coro', 1, notas(CORO), solta=1.0)
    m.tocar('coro', 1, notas(CORO_EMBAIXO), solta=1.0)
    # O ultimo acorde fica: quem canta e quem toca seguram ate a musica da tela tomar conta.
    m.tocar('tema', 2, notas('r:12 >D6:4'), solta=2.6)
    m.tocar('fundo', 2, notas('r:12 >A5:4'), solta=2.6)
    m.tocar('coro', 2, notas('r:12 D4:4'), solta=3.4)
    m.tocar('guitarra', 2, notas('r:12 >D2:4'), solta=3.4)

    # As falhas: com o nome, com cada estrela que nao cabe, e a que trava tudo antes do ultimo acorde.
    m.soltar('falhas', 18, _falha(0.20, 21))
    for vez in range(4):
        m.soltar('falhas', 37 + vez, _falha(0.09, 30 + vez), 0.8)
    m.soltar('falhas', 41, som.desligar(0.36), 1.0)
    return m


def acabamento(m, relato=None):
    # Uma vez so: a cauda fica no fim, e some.
    pronta = acabar(m.mixar(eco=(3, 0.36, 3600.0), sala=1.7, relato=relato), m.total, -13.5, CORES, 1.15)
    some = int(1.2 * TAXA)
    pronta[-some:] *= np.linspace(1.0, 0.0, some, dtype=np.float32)[:, None] ** 2
    return pronta
