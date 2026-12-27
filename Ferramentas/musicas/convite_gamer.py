"""
A musica do convite da prova final do semestre, a INF 216: re menor, 125 batidas por minuto, 24 compassos.

Ela toma conta da tela dois compassos depois do impacto (abertura_gamer.py), no mesmo andamento, e segue ate a prova
comecar: o convite e a escolha do ultimo aprendizado. E a sala antes do chefe: o baixo que nao para, o tema da prova
(fase_final.py) aos pedacos, como quem espera, e no fim inteiro, ate o la com setima que volta ao comeco.
"""

from . import instrumentos as som
from .mesa import Musica, acabar
from .partitura import arpejo, baixo, base, cifra, notas, raizes

ARQUIVO = 'convite_gamer.ogg'
BPM = 125

CORES = ((300.0, 0.8, -2.0), (3400.0, 0.9, 1.5), (9500.0, 1.1, 3.0))

ESPERA = 'Dm | Dm | Bb | C | Dm | Dm | Eb | A7'
SOBE = 'Dm | F | Bb | C | Gm | Dm | Eb | A7'
INTEIRO = 'Dm | Bb | F | C | Gm | Bb | Eb | A7'

# O tema aos pedacos, com o eco enchendo o que falta.
PEDACOS = '''
>D5:3 >A5:3 G5:2 r:8 |
r:16 |
>D5:3 >Bb5:3 A5:2 r:8 |
r:8 (G5:2 (E5:2 (C5:4 |
>D5:3 >A5:3 G5:2 F5:2 G5:2 E5:4 |
r:16 |
>Eb5:3 >Bb5:3 G5:2 r:8 |
r:4 C#5:2 E5:2 G5:2 ~A5:6 |
'''
SOLO = '''
>D5:3 >A5:3 G5:2 F5:2 G5:2 E5:4 |
>D5:3 >Bb5:3 A5:2 F5:2 A5:2 D5:4 |
>F5:3 >C6:3 Bb5:2 A5:2 Bb5:2 G5:4 |
>E5:3 >C6:3 Bb5:2 G5:4 ~A5:4 |
>G5:3 >D6:3 C6:2 Bb5:2 C6:2 A5:4 |
>F5:3 >D6:3 C6:2 Bb5:4 ~F6:4 |
>Eb6:4 D6:2 Bb5:2 G5:4 Eb5:4 |
E5:2 G5:2 A5:2 C#6:2 >E6:4 (A5:4 |
'''


def compor():
    m = Musica([(24, BPM)])
    m.faixa('baixo', som.baixo_fm, -19.5, cede=0.45)
    m.faixa('chip', som.arpejo(0.125), -27.0, lado=-0.45, eco=0.45, sala=0.15, corte=(350.0, 7000.0), cede=0.2)
    m.faixa('chip2', som.arpejo(0.25), -28.5, lado=0.50, eco=0.40, sala=0.15, corte=(350.0, 6000.0), cede=0.2)
    m.faixa('tema', som.solo_pulso, -20.5, lado=0.05, eco=0.42, sala=0.25, corte=(220.0, 0.0))
    m.faixa('segunda', som.solo_fm, -25.5, lado=-0.20, eco=0.30, sala=0.25, corte=(220.0, 0.0))
    m.faixa('cordas', som.cordas(2000.0, 0.3, 0.7), -26.0, sala=0.35, corte=(180.0, 0.0), cede=0.35)
    m.faixa('coro', som.coro, -26.5, sala=0.45, corte=(200.0, 0.0), cede=0.2)
    m.faixa('guitarra', som.guitarra(True), -25.0, lado=0.25, sala=0.08, corte=(100.0, 0.0))
    m.faixa('bateria', None, -19.5, sala=0.10)
    m.faixa('viradas', None, -27.0, sala=0.25)

    espera, sobe, inteiro = 0, 8, 16
    for comeco, texto in ((espera, ESPERA), (sobe, SOBE), (inteiro, INTEIRO)):
        c = cifra(texto)
        # A mesma levada o tempo todo: e o coracao da sala.
        m.tocar('baixo', comeco, baixo(c, 'X.xxX.xxX.xxX.ox', 26), solta=0.80)
        m.tocar('cordas', comeco, base(c, 55, 3), solta=1.0)
        if comeco != espera:
            m.tocar('chip', comeco, arpejo(c, '0123210301232103', 62), solta=0.7)
            m.tocar('guitarra', comeco, raizes(c, 'X..x..x.X..x..x.', 38), solta=0.55)
        if comeco == inteiro:
            m.tocar('coro', comeco, base(c, 60, 3), solta=1.0)
            m.tocar('chip2', comeco, arpejo(c, '4.3.2.3.4.3.2.1.', 67), solta=0.7)
    m.tocar('chip', espera + 4, arpejo(cifra('Dm | Dm | Eb | A7'), '0.2.3.2.0.2.3.2.', 62), forca=0.7, solta=0.7)
    m.tocar('tema', espera, notas(PEDACOS), solta=0.92)
    m.tocar('tema', sobe, notas(PEDACOS), solta=0.92, forca=0.75)
    m.tocar('tema', inteiro, notas(SOLO), solta=0.95)
    m.tocar('segunda', inteiro, notas(SOLO), tom=-12, solta=0.95)

    pecas = {
        'K': (som.bumbo(0.7), 1.0, 0.0), 'S': (som.caixa(0.9), 0.62, 0.05), 'H': (som.chimbal(), 0.32, -0.30),
        'O': (som.chimbal(True), 0.26, 0.30), 'C': (som.prato(2.0), 0.32, 0.25), 'R': (som.aro(), 0.42, 0.20),
        'T': (som.tom(150.0), 0.6, -0.20), 'U': (som.tom(98.0), 0.7, 0.25),
    }
    m.bater('bateria', espera, dict(C='o...............'), pecas)
    m.bater('bateria', espera, dict(K='x.......x.......', H='..o...o...o...o.', R='....x.......x..o'), pecas, 7)
    m.bater('bateria', espera + 7, dict(K='x.......x...x.x.', H='..o...o...o.....', S='........o.o.xxxx'), pecas)
    levada = dict(K='x...x...x...x...', S='....x.......x...', H='o.o.o.o.o.o.o.oo', O='..x...x...x...x.')
    for comeco in (sobe, inteiro):
        m.bater('bateria', comeco, dict(C='x...............'), pecas)
        m.bater('bateria', comeco, levada, pecas, 7)
    m.bater('bateria', sobe + 7, dict(K='x...x...x...x...', S='....x...x.x.xxxx', T='..........x.....', U='...........x....',
                                      H='o.o.o.o.........'), pecas)
    m.bater('bateria', inteiro + 7, dict(K='x...x...x.......', S='....x...x.xx....', T='............xx..', U='..............xx',
                                         H='o.o.o.o.........'), pecas)
    for compasso in (sobe, inteiro):
        m.soltar('viradas', compasso * 16, som.subida(1.8), 1.0, ate=True)
        m.soltar('viradas', compasso * 16, som.impacto(), 0.8)
    m.soltar('viradas', 24 * 16, som.ao_contrario(0.9), 0.7, ate=True)
    return m


def acabamento(m, relato=None):
    return acabar(m.mixar(eco=(3, 0.40, 3200.0), sala=1.3, relato=relato), m.fim, -16.5, CORES, 1.25)
