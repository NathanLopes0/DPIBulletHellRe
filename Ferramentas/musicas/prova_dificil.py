"""
A musica das provas mais dificeis do Modo Semestre: do menor, 192 batidas por minuto, 81 compassos.

A 192, dezesseis compassos duram 20 s, que e o que dura uma fase do professor. Depois do compasso de
abertura, que cabe na entrada dele, cada parte da musica comeca com uma fase: a guitarra e o tema, o tema com
o orgao, o refrao, a parada que volta a subir, e o refrao um tom acima.
"""

from . import instrumentos as som
from .mesa import Musica, acabar
from .partitura import arpejo, baixo, base, cifra, notas, raizes, segunda_voz, trecho

ARQUIVO = 'prova_dificil.ogg'
BPM = 192

# A equalizacao final: (Hz, oitavas, dB).
CORES = ((280.0, 0.7, -2.0), (3600.0, 0.8, 1.5), (10000.0, 1.0, 3.0))

# ---- A partitura ----

RIFE = 'Cm | Cm | Ab | G'
TEMA = 'Cm | Ab | Fm | G7 | Cm | Ab | Db | G7'
QUINTAS = 'Cm | Fm | Bb | Eb | Ab | Dm7b5 | G7 | Cm'
REFRAO = 'Ab | Bb | Cm | Cm | Ab | Bb | Eb | G | Ab | Bb | Gm | Cm | Fm | Ab | G | G7'
PARADA = 'Cm | Db | Cm | Eb | Fm | F#dim7 | G | G7'
# O fim do refrao de um tom acima, que volta para do menor.
CHEGADA = 'Fm | Ab | G7sus4 | G7'

CORDAS_DO_RIFE = '''
C2:2 C2:1 C2:1 r:2 C2:1 C2:1 r:2 C2:1 C2:1 r:4 |
C2:2 C2:1 C2:1 r:2 C2:1 C2:1 r:2 C2:1 C2:1 r:4 |
Ab1:2 Ab1:1 Ab1:1 r:2 Ab1:1 Ab1:1 r:2 Ab1:1 Ab1:1 r:4 |
G1:2 G1:1 G1:1 r:2 G1:1 G1:1 r:2 G1:1 G1:1 r:4 |
'''

ACENTOS_DO_RIFE = '''
r:4 >C3:2 r:2 >Db3:2 r:2 >B2:2 >C3:2 |
r:4 >Eb3:2 r:2 >D3:2 r:2 >Db3:2 >B2:2 |
r:4 >Ab2:2 r:2 >C3:2 r:2 >Bb2:2 >Ab2:2 |
r:4 >G2:2 r:2 >B2:2 r:2 >D3:2 >F3:2 |
'''

SOLO_DO_RIFE = '''
r:8 G5:2 Ab5:2 G5:2 F#5:2 |
>G5:14 r:2 |
r:8 Ab5:2 G5:2 F5:2 Eb5:2 |
D5:3 F5:3 Ab5:2 >B5:8 |
'''

SOLO_DO_TEMA = '''
>C5:3 >G5:3 F5:2 Eb5:2 F5:2 D5:2 B4:2 |
>C5:3 >Ab5:3 G5:2 Eb5:6 C5:1 D5:1 |
>F5:3 >C6:3 Bb5:2 Ab5:2 Bb5:2 G5:2 E5:2 |
>F5:3 >D6:3 C6:2 B5:6 G5:1 B5:1 |
>C6:3 >G6:3 F6:2 Eb6:2 F6:2 D6:2 B5:2 |
>C6:3 >Ab6:3 G6:2 Eb6:6 C6:1 D6:1 |
>F6:3 >Db6:3 Ab5:2 F6:2 Eb6:2 Db6:2 C6:2 |
>B5:2 D6:2 F6:2 Ab6:2 >G6:4 F6:2 D6:2 |
'''

SOLO_DAS_QUINTAS = '''
>G6:2 Eb6:1 C6:1 G5:1 C6:1 Eb6:1 G6:1 >F6:2 Eb6:1 D6:1 Eb6:1 F6:1 G6:1 Eb6:1 |
>Ab6:2 F6:1 C6:1 Ab5:1 C6:1 F6:1 Ab6:1 >G6:2 F6:1 Eb6:1 F6:1 G6:1 Ab6:1 F6:1 |
>F6:2 D6:1 Bb5:1 F5:1 Bb5:1 D6:1 F6:1 >Eb6:2 D6:1 C6:1 D6:1 Eb6:1 F6:1 D6:1 |
>G6:2 Eb6:1 Bb5:1 G5:1 Bb5:1 Eb6:1 G6:1 >F6:2 Eb6:1 D6:1 Eb6:1 F6:1 G6:1 Eb6:1 |
>Eb6:2 C6:1 Ab5:1 Eb5:1 Ab5:1 C6:1 Eb6:1 >D6:2 C6:1 Bb5:1 C6:1 D6:1 Eb6:1 C6:1 |
>F6:2 D6:1 Ab5:1 F5:1 Ab5:1 D6:1 F6:1 >Eb6:2 D6:1 C6:1 D6:1 Eb6:1 F6:1 D6:1 |
>D6:2 B5:1 G5:1 D5:1 G5:1 B5:1 D6:1 >C6:2 B5:1 A5:1 B5:1 C6:1 D6:1 B5:1 |
>Eb6:2 C6:1 G5:1 Eb5:1 G5:1 C6:1 Eb6:1 >G6:8 |
'''

# O mesmo caminho, com o solo em notas longas: quem corre e o orgao.
SOLO_DAS_QUINTAS_LARGO = '''
>Eb6:8 D6:4 C6:4 |
>F6:12 Eb6:2 F6:2 |
>D6:8 C6:4 Bb5:4 |
>Eb6:12 D6:2 Eb6:2 |
>C6:8 Bb5:4 Ab5:4 |
>D6:8 F6:4 Ab6:4 |
>G6:8 F6:4 D6:4 |
>B5:2 D6:2 F6:2 Ab6:2 >B6:8 |
'''

SOLO_DO_REFRAO = '''
>Eb6:6 C6:2 Eb6:4 G6:4 |
>F6:6 D6:2 Bb5:8 |
>G5:3 >C6:3 D6:2 >Eb6:8 |
r:2 D6:2 Eb6:2 F6:2 Eb6:2 D6:2 C6:2 Bb5:2 |
>C6:6 Bb5:2 Ab5:4 C6:4 |
>D6:6 C6:2 Bb5:4 D6:4 |
>Eb6:3 >F6:3 G6:10 |
r:2 F6:2 D6:2 B5:2 G5:2 B5:2 D6:2 F6:2 |
>Eb6:6 C6:2 Eb6:4 Ab6:4 |
>G6:2 F6:4 D6:2 >Bb5:8 |
>Bb5:3 >D6:3 G6:2 F6:4 D6:4 |
>Eb6:6 D6:2 >C6:8 |
>Ab5:4 C6:4 F6:4 Ab6:4 |
>G6:6 F6:2 Eb6:4 C6:4 |
>D6:6 Eb6:2 F6:4 G6:4 |
>B6:8 r:4 G5:1 A5:1 B5:1 D6:1 |
'''

SOLO_DA_CHEGADA = '''
>Ab5:4 C6:4 F6:4 Ab6:4 |
>G6:6 F6:2 Eb6:4 C6:4 |
>D6:8 >F6:8 |
>B5:1 D6:1 F6:1 Ab6:1 B5:1 D6:1 F6:1 Ab6:1 >G6:4 D6:2 B5:2 |
'''

SOLO_DA_PARADA = '''
>C5:6 >G5:6 F5:4 |
>Eb5:4 F5:4 Db5:8 |
>C5:6 >Eb5:6 D5:4 |
>G5:4 F5:4 Eb5:8 |
>F5:6 >C6:6 Bb5:4 |
>A5:4 C6:4 F#5:8 |
>G5:6 >D6:6 C6:4 |
>B5:4 >D6:4 >F6:4 >Ab6:4 |
'''


def _bateria():
    """(amostra, volume, lado) de cada peca."""
    return {
        'K': (som.bumbo(0.45), 1.0, 0.0), 'k': (som.bumbo(0.02), 0.95, 0.0),
        'S': (som.caixa(1.15), 0.95, 0.05), 'H': (som.chimbal(), 0.50, -0.25),
        'O': (som.chimbal(True), 0.50, -0.25), 'C': (som.prato(), 0.80, 0.2), 'R': (som.conducao(), 0.55, 0.3),
        '1': (som.tom(230.0), 0.8, -0.35), '2': (som.tom(165.0), 0.85, 0.0), '3': (som.tom(110.0), 0.9, 0.35),
        'T': (som.timpano(65.4), 1.0, 0.0),
    }


def compor():
    m = Musica([(81, BPM)])
    m.faixa('bateria', None, -13.8, sala=0.06)
    m.faixa('baixo', som.baixo_fm, -17.5, cede=0.30)
    m.faixa('guitarra', som.guitarra(True), -18.0, cede=0.15)
    m.faixa('solo', som.solo_fm, -13.8, eco=0.18, sala=0.06, corte=(200.0, 0.0))
    m.faixa('dobra', som.solo_pulso, -19.5, lado=0.35, eco=0.18, corte=(250.0, 0.0))
    m.faixa('orgao', som.orgao, -19.5, lado=-0.20, sala=0.22, cede=0.15, corte=(180.0, 0.0))
    m.faixa('arpejo', som.arpejo(0.125), -21.5, lado=0.45, eco=0.15, cede=0.20, corte=(350.0, 0.0))
    m.faixa('coro', som.coro, -20.5, sala=0.30, cede=0.35, corte=(200.0, 0.0))
    m.faixa('efeitos', None, -20.0, sala=0.25)

    pecas = _bateria()
    abertura, rife, tema, tema2, quintas = 0, 1, 9, 17, 25
    refrao, parada, largo, refrao2, chegada = 33, 49, 57, 65, 77
    mudo, aceso, uma_corda = som.guitarra(True), som.guitarra(False), som.guitarra(False, ((0, 1.0), (12, 0.8)))

    # ---- A bateria ----
    pesa = dict(K='x.xx..x.x.xx..x.', S='....X.......X...', H='x.x.x.x.x.x.x.x.')
    galopa = dict(K='x.xxx.xxx.xxx.xx', S='....X.......X...', R='x...x...x...x...')
    corre = dict(K='x.x.x.x.x.x.x.x.', S='....X.......X..o', O='..x...x...x...x.', H='x...x...x...x...')
    metralha = dict(k='xoxoxoxoxoxoxoxo', S='....X.......X...', O='..x...x...x...x.')
    vira = dict(K='x...x...x...x...', S='x.xx....x.......',
                **{'1': '....xx.x........', '2': '.........xx.....', '3': '............xxxx'})
    rola = dict(K='x...x...x...x...', S='xoxoxoxoxxxxXXXX')

    def bater(comeco, quantos, desenho, pratos=4):
        for c in range(quantos):
            m.bater('bateria', comeco + c, vira if c % 8 == 7 else desenho, pecas)
            if c % pratos == 0:
                m.bater('bateria', comeco + c, dict(C='X...............'), pecas)

    m.bater('bateria', abertura, dict(K='X.......x.x.x.x.', C='X...............', S='........x.xxxxxX',
                                      T='X...............'), pecas)
    bater(rife, 8, pesa)
    bater(tema, 8, galopa)
    bater(tema2, 8, galopa)
    bater(quintas, 8, corre)
    bater(refrao, 16, corre)
    m.bater('bateria', parada, dict(K='X.....x.....x...', S='........X.......', T='X.......x.......', C='X...............',
                                    R='x...x...x...x...'), pecas, 6)
    m.bater('bateria', parada + 6, dict(K='x...x...x...x...', S='x...x...x...x...', T='X...............'), pecas)
    m.bater('bateria', parada + 7, rola, pecas)
    bater(largo, 6, galopa)
    m.bater('bateria', largo + 6, dict(K='x...x...x...x...', S='x...x...x.x.x.x.', C='X.......x.......'), pecas)
    m.bater('bateria', largo + 7, rola, pecas)
    bater(refrao2, 12, metralha)
    bater(chegada, 2, corre)
    m.bater('bateria', chegada + 2, dict(K='x...x...x...x...', S='x..x..x.x..x..x.', C='X.......x.......'), pecas)
    m.bater('bateria', chegada + 3, rola, pecas)

    # ---- O acompanhamento ----
    def guitarras(compasso, acordes, desenho, longas=False):
        m.tocar('guitarra', compasso, raizes(acordes, desenho, 31), solta=0.95, instrumento=aceso if longas else mudo)
        # O acorde diminuto nao tem a quinta justa da guitarra: nele, so a nota e a oitava.
        m.tocar('guitarra', compasso, raizes(acordes, desenho, 31, firmes=False), solta=0.95, instrumento=uma_corda)

    m.tocar('guitarra', abertura, raizes(cifra('G5'), 'X---------------', 31), solta=1.0, instrumento=aceso)
    m.tocar('orgao', abertura, base(cifra('G7b9'), 59, 5, 'X---------------'), solta=1.0)
    m.tocar('solo', abertura, notas('r:8 G5:1 Ab5:1 B5:1 D6:1 F6:1 D6:1 B5:1 Ab5:1'))

    for vez in range(2):
        m.tocar('guitarra', rife + 4 * vez, notas(CORDAS_DO_RIFE), solta=0.85, instrumento=mudo)
        m.tocar('guitarra', rife + 4 * vez, notas(ACENTOS_DO_RIFE), solta=0.95, instrumento=uma_corda, forca=0.9)
        m.tocar('baixo', rife + 4 * vez, notas(CORDAS_DO_RIFE), solta=0.85)
        m.tocar('baixo', rife + 4 * vez, notas(ACENTOS_DO_RIFE), tom=-12, solta=0.9)
    c = cifra(RIFE)
    m.tocar('orgao', rife + 4, arpejo(c, '0213021302130213', 60), solta=0.85)
    m.tocar('coro', rife + 4, base(c, 55, 3), solta=0.98)
    m.tocar('solo', rife + 4, notas(SOLO_DO_RIFE))

    c = cifra(TEMA)
    for parte in (tema, tema2):
        guitarras(parte, c, 'X.xxx.xxX.xxx.xx')
        m.tocar('baixo', parte, baixo(c, 'X.xxo.xxX.xxo.x5', 31), solta=0.80)
        m.tocar('arpejo', parte, arpejo(c, '0213243524354657', 60), solta=0.9)
        m.tocar('solo', parte, notas(SOLO_DO_TEMA))
    m.tocar('coro', tema, base(c, 55, 3), solta=0.98)
    m.tocar('orgao', tema2, arpejo(c, '0324130213241352', 60), solta=0.85)
    m.tocar('dobra', tema2, segunda_voz(notas(SOLO_DO_TEMA), c))

    c = cifra(QUINTAS)
    guitarras(quintas, c, 'X-----x-x-----x-', longas=True)
    m.tocar('baixo', quintas, baixo(c, 'x.o.x.o.x.o.x.o.', 31), solta=0.80)
    m.tocar('orgao', quintas, base(c, 60, 3, 'X-----X-----X---'), solta=0.92)
    m.tocar('solo', quintas, notas(SOLO_DAS_QUINTAS))
    m.tocar('dobra', quintas, segunda_voz(notas(SOLO_DAS_QUINTAS), c))

    def refrao_inteiro(compasso, texto, solo, tom=0):
        acordes = cifra(texto, tom)
        guitarras(compasso, acordes, 'X-------x-------', longas=True)
        m.tocar('baixo', compasso, baixo(acordes, 'x.o.x.ox.xo.x.o5', 31), solta=0.80)
        m.tocar('arpejo', compasso, arpejo(acordes, '0213243524354657', 60), solta=0.9)
        m.tocar('orgao', compasso, arpejo(acordes, '0.2.1.3.2.4.3.5.', 60), solta=1.6)
        m.tocar('coro', compasso, base(acordes, 55, 4), solta=0.98)
        m.tocar('solo', compasso, solo)
        m.tocar('dobra', compasso, segunda_voz(solo, acordes))

    refrao_inteiro(refrao, REFRAO, notas(SOLO_DO_REFRAO))

    c = cifra(PARADA)
    guitarras(parada, c, 'X-----X-----X---', longas=True)
    m.tocar('baixo', parada, baixo(c, 'X-----X-----X---', 31), solta=0.95)
    m.tocar('coro', parada, base(c, 55, 4), solta=0.98)
    m.tocar('orgao', parada, arpejo(c, '012012012012', 60), solta=0.85)
    m.tocar('solo', parada, notas(SOLO_DA_PARADA))
    m.crescer('solo', parada, parada + 8, -4.0, 0.0)

    c = cifra('|'.join(QUINTAS.split('|')[:7] + ['G7b9']))
    guitarras(largo, c, 'X.xxx.xxX.xxx.xx')
    m.tocar('baixo', largo, baixo(c, 'X.xxo.xxX.xxo.x5', 31), solta=0.80)
    m.tocar('orgao', largo, arpejo(c, '5432123454321234', 60), solta=0.85)
    m.tocar('coro', largo, base(c, 55, 3), solta=0.98)
    m.tocar('solo', largo, notas(SOLO_DAS_QUINTAS_LARGO))
    m.tocar('dobra', largo, segunda_voz(notas(SOLO_DAS_QUINTAS_LARGO), c))

    refrao_inteiro(refrao2, '|'.join(REFRAO.split('|')[:12]), trecho(notas(SOLO_DO_REFRAO, 2), 0, 12), tom=2)
    refrao_inteiro(chegada, CHEGADA, notas(SOLO_DA_CHEGADA))

    # ---- Os efeitos ----
    for parte in (rife, tema2, refrao, parada, refrao2):
        m.soltar('efeitos', parte * 16, som.impacto(), 0.9)
    for parte in (refrao, refrao2):
        m.soltar('efeitos', parte * 16, som.subida(2.4), 0.6, ate=True)
    m.soltar('efeitos', parada * 16, som.ao_contrario(1.2), 0.6, ate=True)
    return m


def acabamento(m, relato=None):
    return acabar(m.mixar(relato=relato), m.fim, -10.5, CORES, 1.35)
