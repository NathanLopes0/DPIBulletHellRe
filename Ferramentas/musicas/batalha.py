"""
A musica das batalhas: mi menor, 164 batidas por minuto, 68 compassos.

O tema do jogo e o do comeco da parte A, "mi si la sol la fa# | re sol fa# mi": o salto de quinta e a volta
de lado. As quatro musicas o usam, cada uma do seu jeito. Uma prova dura uns 61 s, em tres fases de 20 s, e o
refrao entra em 41 s, com a ultima.
"""

from . import instrumentos as som
from .mesa import Musica, acabar
from .partitura import arpejo, baixo, base, cifra, notas, raizes, segunda_voz, trecho, trechos

ARQUIVO = 'batalha.ogg'
BPM = 164

# A equalizacao final: (Hz, oitavas, dB).
CORES = ((280.0, 0.7, -1.5), (3600.0, 0.8, 1.5), (10000.0, 1.0, 3.5))

# ---- A partitura ----

ABERTURA = 'Em | Em | C | B7'
TEMA = 'Em | C | G | D/F# | Em | C | Am | B7'
TEMA_DE_NOVO = 'Em | C | G | D/F# | C | D | Em | Em'
PONTE = 'Am | Am | Em | Em | F | F | B7 | B7'
REFRAO = 'C | D | Em | G | C | D | Em | Em | C | D | Bm | Em | C | D | B | B7'
RESPIRO = 'Em | Em/D | Am/C | C | Am | Bm | C | C#7'
# O refrao volta um tom acima, e os quatro ultimos compassos o trazem para casa.
VOLTA = 'Am | C | B7sus4 | B7'

SOLO_DA_ABERTURA = '''
r:16 | r:16 | r:16 |
r:8 B4:1 D#5:1 F#5:1 A5:1 B5:1 A5:1 F#5:1 D#5:1 |
'''

SOLO_DO_TEMA = '''
>E5:3 >B5:3 A5:2 G5:2 A5:2 F#5:4 |
>D5:3 >G5:3 F#5:2 E5:8 |
>G5:3 >D6:3 C6:2 B5:2 C6:2 A5:4 |
>F#5:3 >B5:3 A5:2 F#5:4 D5:2 F#5:2 |
>E5:3 >B5:3 A5:2 G5:2 A5:2 F#5:4 |
>D5:3 >G5:3 F#5:2 E5:4 G5:2 B5:2 |
>C6:3 >E6:3 D6:2 C6:2 D6:2 B5:4 |
>A5:3 >D#6:3 C6:2 B5:4 D5:2 D#5:2 |
'''

SOLO_DO_TEMA_DE_NOVO = '''
>E5:3 >B5:3 A5:2 G5:2 A5:2 F#5:2 G5:1 F#5:1 |
>D5:3 >G5:3 F#5:2 E5:4 G5:1 A5:1 B5:1 D6:1 |
>G5:3 >D6:3 C6:2 B5:2 C6:2 A5:2 B5:1 A5:1 |
>F#5:3 >B5:3 A5:2 D6:4 A5:1 B5:1 C6:1 D6:1 |
>E6:3 >B5:3 G5:2 C6:2 B5:2 G5:4 |
>F#6:3 >D6:3 A5:2 D6:2 C6:2 A5:4 |
>G6:3 F#6:3 D6:2 >E6:8 |
r:2 B5:1 D6:1 E6:2 D6:1 B5:1 A5:2 G5:1 E5:1 D5:2 E5:2 |
'''

SOLO_DA_PONTE = '''
A4:1 C5:1 E5:1 >A5:3 G5:2 E5:2 r:2 D5:1 E5:1 G5:2 |
E5:2 D5:1 >C5:3 D5:2 E5:6 r:2 |
G4:1 B4:1 E5:1 >G5:3 F#5:2 D5:2 r:2 B4:1 D5:1 F#5:2 |
D5:2 B4:1 >A4:3 B4:2 E5:6 r:2 |
F5:1 A5:1 C6:1 >F6:3 E6:2 C6:2 r:2 A5:1 C6:1 E6:2 |
D6:2 C6:1 >A5:3 B5:2 C6:6 r:2 |
>D#6:2 C6:1 A5:3 C6:2 D#6:2 F#6:2 A6:4 |
B5:1 C6:1 D#6:1 E6:1 F#6:1 E6:1 D#6:1 C6:1 B5:1 D#6:1 F#6:1 A6:1 >B6:4 |
'''

SOLO_DO_REFRAO = '''
>B5:6 C6:2 B5:4 G5:4 |
>A5:6 B5:2 A5:4 F#5:4 |
>G5:4 F#5:2 E5:2 >B5:8 |
>D6:6 C6:2 B5:4 A5:4 |
>G5:6 A5:2 B5:4 E6:4 |
>F#6:6 E6:2 D6:4 A5:4 |
>B5:3 >D6:3 E6:10 |
r:4 E5:2 F#5:2 G5:2 A5:2 B5:2 D6:2 |
>E6:6 F#6:2 E6:4 C6:4 |
>D6:6 E6:2 D6:4 A5:4 |
>B5:4 A5:2 F#5:2 >D6:8 |
>E6:6 D6:2 B5:4 G5:4 |
>G5:4 B5:4 E6:4 G6:4 |
>F#6:6 E6:2 D6:4 F#6:4 |
>D#6:6 F#6:2 >B6:8 |
A6:2 F#6:2 D#6:2 C6:2 B5:2 A5:2 F#5:2 D#5:2 |
'''

SOLO_DA_VOLTA = '''
>A5:4 C6:4 E6:4 G6:4 |
>G6:6 F#6:2 E6:4 D6:4 |
>E6:8 >F#6:8 |
>D#6:4 >F#6:4 >A6:4 >B6:4 |
'''

# O sino toca o tema na metade da velocidade.
SINO_DO_RESPIRO = '''
E5:6 B5:6 A5:4 |
G5:4 A5:4 F#5:8 |
E5:6 A5:6 G5:4 |
F#5:4 G5:4 E5:8 |
'''

SOLO_DO_RESPIRO = '''
C5:2 E5:2 A5:2 C6:2 B5:2 A5:2 E5:2 A5:2 |
D5:2 F#5:2 B5:2 D6:2 C#6:2 B5:2 F#5:2 B5:2 |
E5:2 G5:2 C6:2 E6:2 D6:2 C6:2 G5:2 C6:2 |
G#5:1 B5:1 C#6:1 E#6:1 C#6:1 E#6:1 G#6:1 E#6:1 >B6:8 |
'''

# As respostas do segundo solo, nas notas longas do refrao.
RESPOSTA_DO_REFRAO = '''
r:16 |
r:16 |
r:8 E5:1 G5:1 B5:1 E6:1 B5:1 G5:1 E5:1 G5:1 |
r:16 |
r:16 |
r:16 |
r:6 G5:1 B5:1 E6:1 B5:1 G5:1 B5:1 E6:1 G6:1 E6:1 B5:1 |
G5:1 B5:1 E5:1 G5:1 r:12 |
r:16 |
r:16 |
r:8 F#5:1 B5:1 D6:1 F#6:1 D6:1 B5:1 F#5:1 B5:1 |
r:16 |
r:16 |
r:16 |
r:8 D#5:1 F#5:1 B5:1 D#6:1 B5:1 D#6:1 F#6:1 D#6:1 |
r:16 |
'''


def _bateria():
    """(amostra, volume, lado) de cada peca."""
    return {
        'K': (som.bumbo(0.7), 1.0, 0.0), 'S': (som.caixa(), 0.85, 0.05), 'H': (som.chimbal(), 0.55, -0.25),
        'O': (som.chimbal(True), 0.50, -0.25), 'C': (som.prato(), 0.75, 0.2), 'R': (som.conducao(), 0.5, 0.3),
        '1': (som.tom(210.0), 0.75, -0.3), '2': (som.tom(150.0), 0.8, 0.0), '3': (som.tom(105.0), 0.85, 0.3),
    }


def compor():
    m = Musica([(68, BPM)])
    m.faixa('bateria', None, -14.0, sala=0.05)
    m.faixa('baixo', som.baixo_fm, -16.8, cede=0.35)
    m.faixa('solo', som.solo_fm, -13.8, eco=0.22, sala=0.06, corte=(200.0, 0.0))
    m.faixa('dobra', som.solo_pulso, -19.5, lado=0.35, eco=0.20, corte=(250.0, 0.0))
    m.faixa('resposta', som.solo_pulso, -18.0, lado=-0.40, eco=0.30, corte=(300.0, 0.0))
    m.faixa('arpejo', som.arpejo(0.125), -20.5, lado=-0.45, eco=0.18, cede=0.20, corte=(350.0, 0.0))
    m.faixa('arpejo2', som.arpejo(0.25), -21.5, lado=0.50, eco=0.18, cede=0.20, corte=(350.0, 0.0))
    m.faixa('cordas', som.cordas(2300.0, 0.05, 0.25), -21.5, sala=0.18, cede=0.40, corte=(220.0, 0.0))
    m.faixa('guitarra', som.guitarra(False), -20.0, cede=0.25)
    m.faixa('sino', som.sino, -18.0, eco=0.40, sala=0.25)
    m.faixa('efeitos', None, -21.0, sala=0.20)

    pecas = _bateria()
    abertura, tema, tema2, ponte = 0, 4, 12, 20
    refrao, respiro, refrao2, volta = 28, 44, 52, 64

    # ---- A bateria ----
    anda = dict(K='x..x..x.x..x..x.', S='....X..o.o..X..o', H='xoxoxoxoxoxoxoxo')
    corre = dict(K='x.x...x.x.x...x.', S='....X..o....X.o.', H='x.o.x.o.x.o.x.o.', O='..x...x...x...x.')
    vira = dict(K='x.......x.......', S='x.xx..xx..xxxxxX',
                **{'1': '....x...........', '2': '........xx......', '3': '..........x.....'})
    rola = dict(K='x...x...x...x...', S='oooooooxoxxxxxxX')
    m.bater('bateria', abertura, dict(K='x...x...x...x...', H='..x...x...x...x.', C='X...............'), pecas)
    m.bater('bateria', abertura + 1, dict(K='x...x...x...x...', H='..x...x...x...x.'), pecas)
    m.bater('bateria', abertura + 2, dict(K='x...x...x...x...', H='xoxoxoxoxoxoxoxo', S='........o...o.o.'), pecas)
    m.bater('bateria', abertura + 3, rola, pecas)
    for parte in (tema, tema2):
        m.bater('bateria', parte, dict(C='X...............'), pecas)
        m.bater('bateria', parte, anda, pecas, 7)
        m.bater('bateria', parte + 7, vira, pecas)
        m.bater('bateria', parte + 4, dict(C='x...............'), pecas)
    meio = dict(K='x..x......x.....', S='........X.......', R='x.x.x.x.x.x.x.x.')
    m.bater('bateria', ponte, dict(C='X...............'), pecas)
    m.bater('bateria', ponte, meio, pecas, 3)
    m.bater('bateria', ponte + 3, dict(K='x..x......x.....', S='........X..x.xxX', R='x.x.x.x.x.......'), pecas)
    m.bater('bateria', ponte + 4, anda, pecas, 2)
    m.bater('bateria', ponte + 4, dict(C='x...............'), pecas)
    m.bater('bateria', ponte + 6, dict(K='x...x...x...x...', S='o.o.o.o.o.o.o.o.', H='x.x.x.x.x.x.x.x.'), pecas)
    m.bater('bateria', ponte + 7, rola, pecas)
    for parte, quantos in ((refrao, 16), (refrao2, 12)):
        for c in range(quantos):
            m.bater('bateria', parte + c, vira if c % 8 == 7 else corre, pecas)
            if c % 4 == 0:
                m.bater('bateria', parte + c, dict(C='X...............'), pecas)
    m.bater('bateria', respiro, dict(C='X...............', K='x...............'), pecas)
    m.bater('bateria', respiro + 1, dict(K='x.........x.....', R='x...x...x...x...'), pecas, 3)
    m.bater('bateria', respiro + 4, dict(K='x...x...x...x...', R='x.x.x.x.x.x.x.x.'), pecas, 2)
    m.bater('bateria', respiro + 6, dict(K='x...x...x...x...', S='x...x...x.x.x.x.', H='xoxoxoxoxoxoxoxo'), pecas)
    m.bater('bateria', respiro + 7, rola, pecas)
    m.bater('bateria', volta, dict(C='X...............'), pecas)
    m.bater('bateria', volta, corre, pecas, 2)
    m.bater('bateria', volta + 2, dict(K='x...x...x...x...', S='x..x..x.x..x..x.', C='x.......x.......'), pecas)
    m.bater('bateria', volta + 3, dict(K='x...x...x...x...', S='x...x...x.x.xxxX', **{
        '1': '..xx............', '2': '......xx........', '3': '.........x.x....'}), pecas)

    # ---- O acompanhamento ----
    trota, salta = 'X.xxo.xxx.xxo.x5', 'x.o.x.ox.xo.x.on'
    sobe, corre_arpejo = '0123412351234256', '0213243524354657'

    def acompanhar(compasso, texto, desenho, tom=0, denso=True):
        c = cifra(texto, tom)
        m.tocar('baixo', compasso, baixo(c, desenho, 28), solta=0.80)
        m.tocar('arpejo', compasso, arpejo(c, corre_arpejo if denso else sobe, 64), solta=0.9)
        m.tocar('arpejo2', compasso, arpejo(c, '7.5.6.4.5.3.4.2.', 60), solta=0.9)
        m.tocar('cordas', compasso, base(c, 57, 3), solta=0.98)
        return c

    acompanhar(abertura, ABERTURA, 'X.xxo.xxX.xxo.xn', denso=False)
    m.crescer('arpejo', abertura, abertura + 4, -9.0, 0.0)
    m.tocar('guitarra', abertura, raizes(cifra(ABERTURA), 'X-----X-----X---', 40), solta=0.9)
    m.tocar('solo', abertura, notas(SOLO_DA_ABERTURA))
    acompanhar(tema, TEMA, trota)
    m.tocar('solo', tema, notas(SOLO_DO_TEMA))
    c = acompanhar(tema2, TEMA_DE_NOVO, trota)
    m.tocar('solo', tema2, notas(SOLO_DO_TEMA_DE_NOVO))
    m.tocar('dobra', tema2, segunda_voz(notas(SOLO_DO_TEMA_DE_NOVO), c))
    m.tocar('guitarra', tema2, raizes(c, 'X-----X-----X---', 40), solta=0.9)

    c = cifra(PONTE)
    m.tocar('baixo', ponte, baixo(c, 'X--x--x-..x-x-o-', 28), solta=0.85)
    m.tocar('guitarra', ponte, raizes(c, 'X--x--x---------', 40), solta=0.95)
    m.tocar('cordas', ponte, base(c, 57, 3), solta=0.98)
    m.tocar('arpejo', ponte, arpejo(trechos(c, 4, 8), '0123412351234256', 64), solta=0.9)
    m.tocar('solo', ponte, notas(SOLO_DA_PONTE))
    m.tocar('resposta', ponte, [(p + 3, d, a, 0.6, l) for p, d, a, f, l in trecho(notas(SOLO_DA_PONTE), 0, 4) if d < 6])

    c = acompanhar(refrao, REFRAO, salta)
    m.tocar('solo', refrao, notas(SOLO_DO_REFRAO))
    m.tocar('dobra', refrao, segunda_voz(notas(SOLO_DO_REFRAO), c))
    m.tocar('resposta', refrao, notas(RESPOSTA_DO_REFRAO))
    m.tocar('guitarra', refrao, raizes(c, 'X-------x-------', 40), solta=0.95)

    c = cifra(RESPIRO)
    m.tocar('baixo', respiro, baixo(trechos(c, 0, 4), 'X-------------x-', 28), solta=0.95)
    m.tocar('baixo', respiro, baixo(trechos(c, 4, 8), 'X.x.x.x.x.x.x.x.', 28), solta=0.85)
    m.crescer('baixo', respiro, respiro + 4, -4.5, -4.5)
    m.tocar('cordas', respiro, base(c, 57, 4), solta=0.98)
    m.tocar('arpejo', respiro, arpejo(c, '0.2.4.3.5.4.2.3.', 64), solta=0.95)
    m.tocar('arpejo2', respiro, arpejo(trechos(c, 4, 8), '0213243524354657', 60), solta=0.9)
    m.crescer('arpejo2', respiro + 4, respiro + 8, -8.0, 0.0)
    m.tocar('sino', respiro, notas(SINO_DO_RESPIRO))
    m.tocar('solo', respiro + 4, notas(SOLO_DO_RESPIRO))
    m.crescer('solo', respiro + 4, respiro + 8, -5.0, 0.0)

    # Um tom acima, com o solo dobrado na oitava de baixo.
    c = acompanhar(refrao2, '|'.join(REFRAO.split('|')[:12]), salta, tom=2)
    doze = trecho(notas(SOLO_DO_REFRAO, 2), 0, 12)
    m.tocar('solo', refrao2, doze)
    m.tocar('solo', refrao2, doze, tom=-12, forca=0.55)
    m.tocar('dobra', refrao2, segunda_voz(doze, c))
    m.tocar('resposta', refrao2, trecho(notas(RESPOSTA_DO_REFRAO, 2), 0, 12))
    m.tocar('guitarra', refrao2, raizes(c, 'X-------x-------', 40), solta=0.95)
    c = acompanhar(volta, VOLTA, trota)
    m.tocar('solo', volta, notas(SOLO_DA_VOLTA))
    m.tocar('dobra', volta, segunda_voz(notas(SOLO_DA_VOLTA), c))
    m.tocar('guitarra', volta, raizes(c, 'X-------x-------', 40), solta=0.95)

    # ---- Os efeitos ----
    m.soltar('efeitos', 0, som.impacto(), 0.8)
    for parte in (refrao, refrao2):
        m.soltar('efeitos', parte * 16, som.subida(2.6), 0.55, ate=True)
        m.soltar('efeitos', parte * 16, som.impacto(), 0.9)
    m.soltar('efeitos', respiro * 16, som.impacto(), 1.0)
    m.soltar('efeitos', tema * 16, som.ao_contrario(1.2), 0.6, ate=True)
    return m


def acabamento(m, relato=None):
    return acabar(m.mixar(relato=relato), m.fim, -11.0, CORES, 1.35)
