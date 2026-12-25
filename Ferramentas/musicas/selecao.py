"""
A musica da selecao de fases: sol maior, 84 batidas por minuto, 32 compassos.

O corredor do departamento fora do horario de aula. O tema do jogo aparece calmo, na metade da velocidade, por
cima de acordes que mudam a cor dele; a bateria so entra na segunda vez, e a ultima parte e quase so o sino,
para a volta ao comeco ser um respiro.
"""

from . import instrumentos as som
from .mesa import Musica, acabar
from .partitura import arpejo, baixo, base, cifra, notas

ARQUIVO = 'selecao.ogg'
BPM = 84

# A equalizacao final: (Hz, oitavas, dB).
CORES = ((620.0, 0.8, -2.5), (3200.0, 1.0, 3.0), (9000.0, 1.2, 5.0))

# ---- A partitura ----

TEMA = 'Cmaj7 | D/F# | Em7 | Am9 | Cmaj7 | Bm7 | Am9 | D9sus4'
TEMA_DE_NOVO = 'Cmaj7 | D/F# | Em7 | Am9 | Fmaj7 | Em7 | Am9 | D9sus4'
MEIO = 'Gmaj7 | F#m7b5 B7 | Em9 | Dm7 G7 | Cmaj7 | Cm6 | Bm7 E7 | Am7 D7'
RESPIRO = 'Cmaj7 | D/F# | Em7 | Am9 | Cmaj7 | Bm7 | Am9 | D9sus4'

SOLO = '''
E5:6 B5:6 A5:4 |
G5:4 A5:4 F#5:8 |
D5:6 G5:6 F#5:4 |
E5:12 r:4 |
E5:6 B5:6 ~D6:4 |
A5:4 B5:4 ~F#5:8 |
E5:4 G5:4 C6:4 ~B5:4 |
A5:8 r:2 (D5:2 (E5:2 G5:2 |
E5:6 B5:4 C6:2 ~B5:2 A5:2 |
G5:4 A5:4 F#5:6 E5:2 |
D5:6 G5:4 A5:2 ~F#5:4 |
E5:10 r:2 G5:2 A5:2 |
C6:6 A5:2 E5:4 ~G5:4 |
B5:6 G5:2 D5:8 |
C6:4 B5:4 A5:4 G5:4 |
A5:12 r:4 |
D6:6 B5:2 F#5:4 A5:4 |
C6:6 A5:2 B5:4 D#6:4 |
E6:6 ~D6:2 B5:4 F#5:4 |
A5:4 C6:4 B5:4 ~F5:4 |
E5:4 G5:4 B5:6 A5:2 |
G5:4 A5:4 Eb6:6 ~D6:2 |
D6:4 B5:4 G#5:4 B5:4 |
C6:4 A5:4 F#5:4 A5:2 C6:2 |
'''

SINO = '''
r:4 B5:4 E6:8 |
r:4 A5:4 D6:8 |
r:4 G5:4 B5:4 D6:4 |
C6:8 B5:8 |
r:4 B5:4 E6:4 G6:4 |
F#6:8 D6:8 |
E6:4 C6:4 B5:4 G5:4 |
A5:8 r:8 |
'''


def compor():
    m = Musica([(32, BPM)], suingue=0.16)
    m.faixa('piano', som.piano_fm, -22.5, lado=-0.10, eco=0.12, sala=0.25, corte=(140.0, 0.0))
    m.faixa('baixo', som.baixo_macio, -23.0)
    m.faixa('dedilhado', som.corda_solta, -23.5, lado=0.40, eco=0.35, sala=0.25, corte=(250.0, 0.0))
    m.faixa('solo', som.solo_macio, -18.5, lado=0.05, eco=0.30, sala=0.30, corte=(200.0, 0.0))
    m.faixa('sino', som.sino, -23.0, lado=-0.30, eco=0.45, sala=0.35)
    m.faixa('cordas', som.cordas(1700.0, 0.5, 0.9), -25.0, sala=0.35, corte=(200.0, 0.0))
    m.faixa('chip', som.arpejo(0.25), -30.0, lado=-0.55, eco=0.50, sala=0.20, corte=(400.0, 5000.0))
    m.faixa('bateria', None, -23.5, sala=0.12)

    tema, tema2, meio, respiro = 0, 8, 16, 24
    partes = ((tema, TEMA), (tema2, TEMA_DE_NOVO), (meio, MEIO), (respiro, RESPIRO))
    for comeco, texto in partes:
        c = cifra(texto)
        no_respiro = comeco == respiro
        m.tocar('piano', comeco, base(c, 55, 4, 'x---------------' if no_respiro else 'X-----x---x-----'), solta=0.98,
                forca=0.7)
        m.tocar('baixo', comeco, baixo(c, 'x---------------' if no_respiro else 'X-----x---x---5-', 31), solta=0.95)
        m.tocar('dedilhado', comeco, arpejo(c, '0.2.3.4.5.4.3.2.', 60), solta=2.0)
        if comeco != tema:
            m.tocar('cordas', comeco, base(c, 59, 3), solta=1.0)
    # O arpejo do chip, bem ao fundo: e ele que diz que isto e um videogame.
    m.tocar('chip', tema2, arpejo(cifra(TEMA_DE_NOVO), '0213243524354657', 67), solta=0.8)
    m.tocar('chip', meio, arpejo(cifra(MEIO), '0213243524354657', 67), solta=0.8)
    m.tocar('solo', tema, notas(SOLO), solta=0.97)
    m.tocar('sino', respiro, notas(SINO))
    m.tocar('sino', tema, notas('r:16 | r:16 | r:16 | r:8 (B5:2 (E6:2 (G6:4 | r:16 | r:16 | r:16 | r:16'))
    m.tocar('sino', tema2, notas('r:16 | r:16 | r:16 | r:16 | r:16 | r:16 | r:16 | r:4 (E6:2 (G6:2 (A6:2 (D7:6'))

    pecas = {
        'K': (som.bumbo(0.6), 0.85, 0.0), 'A': (som.aro(), 0.55, 0.15), 'H': (som.chimbal(), 0.42, -0.30),
        'O': (som.chimbal(True), 0.22, -0.30), 'C': (som.prato(2.2), 0.28, 0.25),
    }
    anda = dict(K='x.....x...x.....', A='....x.......x...', H='o.x.o.x.o.x.o.xo')
    m.bater('bateria', tema + 4, dict(H='o...x...o...x...'), pecas, 4)
    for comeco in (tema2, meio):
        m.bater('bateria', comeco, dict(C='x...............'), pecas)
        m.bater('bateria', comeco, anda, pecas, 7)
        m.bater('bateria', comeco + 7, dict(K='x.....x...x.....', A='....x.....o.x.oo', H='o.x.o.x.o.x.....',
                                            O='............x...'), pecas)
    m.bater('bateria', respiro, dict(C='x...............', K='x...............'), pecas)
    m.bater('bateria', respiro + 4, dict(K='x...............', H='o...x...o...x...'), pecas, 4)
    return m


def acabamento(m, relato=None):
    return acabar(m.mixar(eco=(3, 0.42, 2600.0), sala=1.9, relato=relato), m.fim, -17.0, CORES, 1.25)
