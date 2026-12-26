"""
A musica da fase secreta (INF 216, a dos jogos digitais): re menor, 142 compassos.

Ela acompanha a luta: uma parte para cada prova do Assets/Attacks/ferreira/fases.json, que dura o que ela dura. O
andamento sai dai, e fica entre 168 e 181 batidas por minuto.

  compasso   segundo   parte
        0       0,0    a abertura e a barra: o tema vem de longe, quatro vezes mais lento, depois duas, depois
                       na velocidade dele - e tudo para, meio compasso, antes do rife
       20      26,5    a camera: o rife pesado, na metade do andamento, e entao no andamento inteiro
       36      48,5    a fisica: um jogo de plataforma de 8 bits, que sobe uma terca menor a cada lado em que a
                       gravidade cai - fa, la bemol, si e re, as quatro pontas da volta
       66      88,5    o fogo amigo: duas cobras, uma atras da outra, que crescem a cada frase
       82     110,5    o FPS sem limite: a parte mais corrida, e o jogo trava no fim dela
       95     128,5    o save: um lugar seguro, com o tema no piano, e a subida
      107     144,5    os poderes: o tema grande, com o coro
      126     170,5    os creditos: o mesmo tema em re maior. O ultimo acorde cai com o fim da luta, aos 190,5
"""

from . import instrumentos as som
from .fases import andamentos, duracoes
from .mesa import Musica, acabar
from .partitura import a_partir, alargar, arpejo, baixo, base, cifra, notas, raizes, segunda_voz, trecho, trechos

ARQUIVO = 'secreta.ogg'

# Quantos compassos tem cada fase. Os dois do ultimo acorde vem depois da luta.
COMPASSOS = (20, 16, 30, 16, 13, 12, 19, 14)
DEPOIS = 2

# A equalizacao final: (Hz, oitavas, dB).
CORES = ((280.0, 0.7, -1.5), (3600.0, 0.8, 1.5), (10000.0, 1.0, 3.0))

# ---- A partitura ----

# A abertura: o tema a um quarto da velocidade (o sino), a metade (os metais) e inteiro.
LONGE = 'Dm | Dm | Bb | A | F | F | Bb | Gm'
PERTO = 'Dm | C | F | Bb | F | Gm | A7 | Dm/F'
CHEGA = 'Dm | Gm | A7 | A7'

TEMA = '''
D5:3 A5:3 G5:2 F5:2 G5:2 E5:4 |
C5:3 F5:3 E5:2 D5:8 |
'''
TEMA_MAIS_ALTO = '''
F5:3 C6:3 Bb5:2 A5:2 Bb5:2 G5:4 |
E5:3 A5:3 G5:2 F5:8 |
'''
SOLO_QUE_CHEGA = '''
>D5:3 >A5:3 G5:2 F5:2 G5:2 E5:4 |
>F5:3 >C6:3 Bb5:2 A5:2 Bb5:2 G5:4 |
>A5:3 >E6:3 D6:2 C#6:2 D6:2 Bb5:4 |
A5:1 C#6:1 E6:1 G6:1 >A6:4 r:8 |
'''

RIFE = 'Dm | Dm | Bb | A'
CORDAS_DO_RIFE = '''
>D2:3 >D2:3 D2:2 r:2 >F2:2 >G2:2 >Ab2:2 |
>D2:3 >D2:3 C2:2 r:2 >F2:2 >E2:2 >C2:2 |
>Bb1:3 >Bb1:3 Bb1:2 r:2 >D2:2 >F2:2 >G2:2 |
>A1:3 >A1:3 A1:2 r:2 >C#2:2 >E2:2 >G2:2 |
'''
SOLO_DO_RIFE = '''
>D5:6 >A5:6 G5:4 |
F5:4 G5:4 E5:8 |
>C5:6 >F5:6 E5:4 |
C#5:8 E5:8 |
>A5:6 >D6:6 C6:4 |
A5:4 C6:4 A5:8 |
>Bb5:6 >F6:6 E6:4 |
>C#6:6 E6:2 A6:8 |
'''
RIFE_CORRIDO = 'Dm | Dm | Bb | A | Dm | C | Gm | C7'
SOLO_CORRIDO = '''
>D6:3 >A5:3 F5:2 D6:2 E6:2 F6:4 |
>E6:3 >C6:3 A5:2 C6:2 D6:2 E6:4 |
>D6:3 >Bb5:3 F5:2 Bb5:2 D6:2 F6:4 |
>E6:3 >C#6:3 A5:2 G6:4 E6:4 |
>F6:3 >D6:3 A5:2 F6:2 G6:2 A6:4 |
>G6:3 >E6:3 C6:2 E6:2 F6:2 G6:4 |
D6:2 Bb5:2 G5:2 D5:2 G5:2 Bb5:2 D6:2 G6:2 |
>E6:3 >C6:3 G5:2 Bb5:1 C6:1 E6:1 G6:1 >Bb6:4 |
'''

# O jogo de plataforma, em fa; o ultimo compasso ja e a dominante do tom seguinte.
PLATAFORMA = 'F | Bb | C | F | Dm | Bb | C7 | Eb7'
SOLO_DA_PLATAFORMA = '''
C5:2 F5:2 A5:2 >C6:4 A5:2 F5:2 A5:2 |
>D6:4 C6:2 Bb5:2 A5:2 Bb5:2 >D6:4 |
C6:2 G5:2 E5:2 >G5:4 Bb5:2 A5:2 G5:2 |
>A5:6 F5:2 C5:4 r:4 |
>D5:3 >A5:3 G5:2 F5:2 G5:2 E5:4 |
>C5:3 >F5:3 E5:2 D5:4 F5:2 Bb5:2 |
A5:2 G5:2 E5:2 C5:2 E5:2 G5:2 Bb5:2 C6:2 |
G5:2 Bb5:2 Db6:2 >Eb6:6 Db6:2 Bb5:2 |
'''
# De re maior, o ultimo lado, para re menor.
QUEDA = 'A7 | A7'
SOLO_DA_QUEDA = '''
>A5:3 >C#6:3 E6:2 C#6:2 E6:2 G6:4 |
E6:1 C#6:1 A5:1 G5:1 E5:1 G5:1 A5:1 C#6:1 E6:1 G6:1 E6:1 C#6:1 >A5:4 |
'''

COBRAS = 'Dm | Dm | Eb | Eb | Dm | Dm | Bb | A7'
BAIXO_DAS_COBRAS = '''
>D2:2 D2:1 Eb2:1 D2:2 >F2:2 E2:2 D2:1 C#2:1 >D2:2 r:2 |
>D2:2 D2:1 Eb2:1 F2:2 >E2:2 Eb2:2 D2:1 C#2:1 >D2:2 D2:2 |
>Eb2:2 Eb2:1 F2:1 Eb2:2 >G2:2 F2:2 Eb2:1 D2:1 >Eb2:2 r:2 |
>Eb2:2 Eb2:1 F2:1 G2:2 >F2:2 E2:2 Eb2:1 D2:1 >C#2:2 C#2:2 |
'''
PRIMEIRA_COBRA = '''
D5:1 Eb5:1 F5:1 Eb5:1 >D5:4 r:8 |
D5:1 Eb5:1 F5:1 G5:1 F5:1 Eb5:1 D5:1 C#5:1 >D5:4 r:4 |
Eb5:1 F5:1 G5:1 Ab5:1 Bb5:1 Ab5:1 G5:1 F5:1 Eb5:1 F5:1 G5:1 Ab5:1 >Bb5:4 |
Bb5:1 C6:1 Db6:1 C6:1 Bb5:1 Ab5:1 G5:1 F5:1 Eb5:1 F5:1 G5:1 F5:1 Eb5:1 D5:1 C#5:1 D5:1 |
>A5:3 >D6:3 C6:2 A5:4 F5:4 |
>G5:3 >A5:3 F5:2 D5:8 |
>Bb5:3 >F6:3 E6:2 D6:4 Bb5:4 |
>A5:3 >C#6:3 E6:2 G6:4 E6:4 |
'''

SEM_LIMITE = 'Dm | Bb | Gm | A | Dm | Bb | C | F | Gm | Dm/F | Em7b5 | A7 | A7'
SOLO_SEM_LIMITE = '''
>D6:1 A5:1 F5:1 A5:1 D6:1 E6:1 F6:1 D6:1 >A6:4 F6:2 D6:2 |
>D6:1 Bb5:1 F5:1 Bb5:1 D6:1 E6:1 F6:1 D6:1 >Bb6:4 F6:2 D6:2 |
>D6:1 Bb5:1 G5:1 Bb5:1 D6:1 E6:1 F6:1 D6:1 >G6:4 D6:2 Bb5:2 |
>C#6:1 A5:1 E5:1 A5:1 C#6:1 D6:1 E6:1 C#6:1 >A6:4 G6:2 E6:2 |
>F6:2 E6:1 D6:1 A5:2 D6:2 F6:2 G6:2 >A6:4 |
>F6:2 E6:1 D6:1 Bb5:2 D6:2 F6:2 G6:2 >Bb6:4 |
>E6:2 D6:1 C6:1 G5:2 C6:2 E6:2 F6:2 >G6:4 |
>A6:2 G6:1 F6:1 C6:2 F6:2 A6:2 G6:2 >F6:4 |
>Bb6:6 A6:2 G6:4 D6:4 |
>A6:6 G6:2 F6:4 D6:4 |
>G6:6 F6:2 E6:4 Bb5:4 |
A5:1 C#6:1 E6:1 G6:1 C#6:1 E6:1 G6:1 A6:1 >A6:8 |
>A6:1 r:1 >A6:1 r:1 >A6:1 A6:1 A6:1 A6:1 r:8 |
'''

SAVE = 'Bbmaj7 | C | F/A | Dm7 | Gm7 | C7 | F | A7sus4'
PIANO_DO_SAVE = '''
D5:6 A5:6 G5:4 |
F5:4 G5:4 E5:8 |
C5:6 F5:6 E5:4 |
D5:12 (F5:2 (A5:2 |
G5:6 D6:6 C6:4 |
Bb5:4 C6:4 G5:8 |
A5:6 C6:6 Bb5:4 |
A5:16 |
'''
SINO_DO_SAVE = '''
r:16 | r:8 (G6:4 (E6:4 | r:16 | r:4 (A6:4 (F6:4 (D6:4 |
r:16 | r:8 (E6:4 (G6:4 | r:16 | (D6:4 (E6:4 (A6:8 |
'''
SUBIDA = 'Bb | C | Dm | A7'
SOLO_DA_SUBIDA = '''
D5:3 F5:3 Bb5:2 D5:3 F5:3 Bb5:2 |
E5:3 G5:3 C6:2 E5:3 G5:3 C6:2 |
F5:3 A5:3 D6:2 F5:3 A5:3 D6:2 |
A5:1 C#6:1 E6:1 G6:1 >A6:4 r:4 A5:2 C#6:2 |
'''

PODERES = 'Dm | C | F | Bb | F | Gm | A7 | Dm | Bb | C | Dm | F | Gm | A7 | Bb | C | Gm | A7sus4 | A7'
SOLO_DOS_PODERES = '''
>D5:6 >A5:6 G5:4 |
>F5:4 G5:4 E5:8 |
>C5:6 >F5:6 E5:4 |
>D5:12 E5:2 F5:2 |
>F5:6 >C6:6 Bb5:4 |
>A5:4 Bb5:4 G5:8 |
>E5:6 >A5:6 G5:4 |
>F5:8 A5:4 C6:4 |
>D6:6 Bb5:2 D6:4 F6:4 |
>E6:6 D6:2 C6:4 G5:4 |
>F6:6 E6:2 D6:4 A5:4 |
>A5:3 >C6:3 F6:2 >A6:8 |
>Bb6:6 A6:2 G6:4 D6:4 |
>A6:6 G6:2 E6:4 C#6:4 |
>D6:4 F6:4 Bb6:4 A6:4 |
>G6:6 E6:2 C6:4 E6:4 |
>D6:4 >G6:4 >Bb6:8 |
>A6:16 |
G6:2 E6:2 C#6:2 A5:2 C#6:2 E6:2 G6:2 A6:2 |
'''

CREDITOS = 'D | A/C# | Bm | G | G | A | Bm | A7sus4 | D | A/C# | Bm | G | Em | A7 | D | D'
SOLO_DOS_CREDITOS = '''
>D5:6 >A5:6 G5:4 |
>F#5:4 G5:4 E5:8 |
>D5:6 >F#5:6 E5:4 |
>D5:12 E5:2 F#5:2 |
>G5:6 >D6:6 C#6:4 |
>B5:4 C#6:4 A5:8 |
>B5:6 >F#6:6 E6:4 |
>D6:4 E6:4 A5:8 |
>F#6:6 E6:2 D6:4 A5:4 |
>E6:6 D6:2 C#6:4 A5:4 |
>D6:6 C#6:2 B5:4 F#5:4 |
>B5:4 D6:4 G6:8 |
>G6:6 F#6:2 E6:4 B5:4 |
>E6:4 F#6:4 G6:4 A6:4 |
>D6:16 |
r:16 |
'''


def _bateria():
    """(amostra, volume, lado) de cada peca."""
    return {
        'K': (som.bumbo(0.7), 1.0, 0.0), 'k': (som.bumbo(0.02), 0.95, 0.0),
        'S': (som.caixa(1.15), 0.95, 0.05), 'H': (som.chimbal(), 0.50, -0.25),
        'O': (som.chimbal(True), 0.50, -0.25), 'C': (som.prato(), 0.80, 0.2), 'T': (som.timpano(73.4), 1.0, 0.0),
        '1': (som.tom(220.0), 0.8, -0.35), '2': (som.tom(155.0), 0.85, 0.0), '3': (som.tom(105.0), 0.9, 0.35),
    }


def _bateria_de_8_bits():
    return {
        'K': (som.bumbo_chip(), 0.9, 0.0), 'S': (som.chiado(0.16, 5, 0.045), 0.8, 0.0),
        'H': (som.chiado(0.04, 2, 0.012), 0.42, 0.0), 'O': (som.chiado(0.12, 2, 0.045), 0.40, 0.0),
    }


def compor():
    fases = andamentos(COMPASSOS, duracoes('ferreira'))
    m = Musica(fases + [(DEPOIS, fases[-1][1])])
    # A abertura e o save tem as faixas deles, mais baixas: e a diferenca que faz o resto ser grande.
    m.faixa('fundo', som.cordas(700.0, 0.9, 1.2), -22.5, sala=0.4)
    m.faixa('longe', som.sino, -20.0, lado=0.1, eco=0.55, sala=0.6)
    m.faixa('metais', som.solo_fm, -19.0, eco=0.25, sala=0.45, corte=(120.0, 4200.0))
    m.faixa('relogio', som.arpejo(0.125), -26.0, lado=-0.3, eco=0.40, sala=0.2, corte=(300.0, 0.0))
    m.faixa('percussao', None, -20.5, sala=0.30)
    m.faixa('piano', som.piano_fm, -19.0, eco=0.30, sala=0.45)
    m.faixa('almofada', som.cordas(1500.0, 0.4, 0.8), -23.0, sala=0.4, corte=(180.0, 0.0))
    # E o resto da musica.
    m.faixa('bateria', None, -13.8, sala=0.06)
    m.faixa('bateria8', None, -15.5)
    m.faixa('baixo', som.baixo_fm, -16.8, cede=0.30)
    m.faixa('baixo8', som.baixo_triangulo, -17.0)
    m.faixa('guitarra', som.guitarra(False), -18.5, cede=0.20)
    m.faixa('solo', som.solo_fm, -13.6, eco=0.22, sala=0.08, corte=(200.0, 0.0))
    m.faixa('solo8', som.solo_pulso, -14.5, eco=0.12, corte=(200.0, 0.0))
    m.faixa('dobra', som.solo_pulso, -19.5, lado=0.35, eco=0.20, corte=(250.0, 0.0))
    m.faixa('arpejo', som.arpejo(0.125), -20.5, lado=-0.45, eco=0.18, cede=0.20, corte=(350.0, 0.0))
    m.faixa('arpejo2', som.arpejo(0.25), -21.5, lado=0.50, eco=0.18, cede=0.20, corte=(350.0, 0.0))
    m.faixa('coro', som.coro, -19.0, sala=0.35, cede=0.30, corte=(180.0, 0.0))
    m.faixa('efeitos', None, -20.0, sala=0.25)

    m.partes = [sum(COMPASSOS[:k]) for k in range(len(COMPASSOS) + 1)]
    _, camera, fisica, cobras, fps, save, poderes, creditos, _ = m.partes
    pecas, chip = _bateria(), _bateria_de_8_bits()
    abafada = som.guitarra(True)

    _abertura(m, pecas)
    _camera(m, camera, pecas, abafada)
    _fisica(m, fisica, pecas, chip)
    _cobras(m, cobras, pecas)
    _fps(m, fps, pecas, abafada)
    _save(m, save, pecas)
    _poderes(m, poderes, pecas)
    _creditos(m, creditos, pecas)

    m.soltar('efeitos', 0, som.impacto(), 0.8)
    for parte in (camera, cobras, fps, poderes, creditos):
        m.soltar('efeitos', parte * 16, som.impacto(), 1.0)
    m.soltar('efeitos', (camera - 1) * 16 + 8, som.subida(5.2), 0.55, ate=True)
    m.soltar('efeitos', camera * 16, som.ao_contrario(0.68), 0.9, ate=True)
    m.soltar('efeitos', cobras * 16, som.subida(2.6), 0.5, ate=True)
    m.soltar('efeitos', fps * 16, som.subida(1.3), 0.5, ate=True)
    m.soltar('efeitos', (save - 1) * 16 + 8, som.desligar(0.68), 0.7)
    m.soltar('efeitos', poderes * 16, som.subida(5.2), 0.6, ate=True)
    return m


def _abertura(m, pecas):
    longe, perto, chega = cifra(LONGE), cifra(PERTO), cifra(CHEGA)
    m.tocar('fundo', 0, [(0, 16 * 8, 38, 1.0, False), (0, 16 * 8, 45, 0.8, False)])
    m.tocar('fundo', 8, baixo(perto, 'x---------------', 38) + base(perto, 45, 2), solta=1.0)
    m.tocar('almofada', 0, base(longe, 57, 3), solta=1.0)
    m.crescer('almofada', 0, 8, -10.0, 0.0)
    m.tocar('longe', 0, alargar(notas(TEMA), 4), tom=12)
    m.tocar('relogio', 4, arpejo(trechos(longe, 4, 8), '0.2.1.3.2.4.3.2.', 62), solta=0.9)
    m.tocar('relogio', 8, arpejo(perto, '0213243524354657', 62), solta=0.9)
    m.tocar('relogio', 16, arpejo(trechos(chega, 0, 3), '0213243524354657', 74), solta=0.9)
    m.crescer('relogio', 4, 16, -14.0, 0.0)
    # Os metais, uma oitava abaixo, e o coro atras deles.
    m.tocar('metais', 8, alargar(notas(TEMA), 2), tom=-12)
    m.tocar('metais', 12, alargar(notas(TEMA_MAIS_ALTO), 2), tom=-12)
    m.tocar('metais', 12, segunda_voz(alargar(notas(TEMA_MAIS_ALTO), 2), a_partir(perto, 4)), tom=-12, forca=0.7)
    m.tocar('coro', 8, base(perto, 50, 4), solta=1.0)
    m.tocar('coro', 16, base(trechos(chega, 0, 3), 53, 4), solta=1.0)
    m.crescer('coro', 8, 16, -11.0, -4.0)
    m.crescer('coro', 16, 20, -4.0, 0.0)
    m.tocar('solo', 16, notas(SOLO_QUE_CHEGA))
    m.crescer('solo', 16, 20, -5.0, 0.0)
    m.tocar('dobra', 16, segunda_voz(notas(SOLO_QUE_CHEGA), chega))
    m.crescer('dobra', 16, 20, -5.0, 0.0)
    m.tocar('baixo', 12, baixo(a_partir(perto, 4), 'X-------x-------', 28))
    m.tocar('baixo', 16, baixo(trechos(chega, 0, 3), 'X.x.x.x.x.x.x.x.', 28), solta=0.8)
    m.crescer('baixo', 12, 20, -9.0, 0.0)

    # O coracao, os timpanos e a caixa de marcha.
    m.bater('percussao', 0, dict(T='X...............................' 'o.....x.........................'), pecas)
    m.bater('percussao', 4, dict(T='x.....o.........' 'o.....o.........'), pecas, 2)
    m.bater('percussao', 8, dict(T='X.....x...x.....', K='x.......x.......'), pecas, 4)
    m.bater('percussao', 12, dict(T='X...x.x...x.x...', K='x...x...x...x...', S='o..oo.o.o..oo.oo'), pecas, 3)
    m.bater('percussao', 15, dict(T='X...x.x.x.x.x.x.', K='x...x...x...x...', S='o..oo.o.oxoxxxxx'), pecas)
    m.crescer('percussao', 0, 8, -6.0, -3.0)
    m.crescer('percussao', 8, 16, -3.0, 0.0)
    m.bater('bateria', 16, dict(K='x...x...x...x...', S='x..xx.x.x..xx.xx', C='x...............'), pecas)
    m.bater('bateria', 17, dict(K='x...x...x...x...', S='x..xx.x.x..xx.xx'), pecas)
    m.bater('bateria', 18, dict(K='x.x.x.x.x.x.x.x.', S='x.x.x.x.xxxxxxxx'), pecas)
    m.bater('bateria', 19, dict(K='x...x...........', S='xxxxX...........', C='....X...........'), pecas)
    m.crescer('bateria', 16, 19, -6.0, 0.0)


def _camera(m, onde, pecas, abafada):
    c = cifra(RIFE)
    for vez in range(2):
        m.tocar('guitarra', onde + 4 * vez, notas(CORDAS_DO_RIFE), solta=0.92)
        m.tocar('baixo', onde + 4 * vez, notas(CORDAS_DO_RIFE), solta=0.92)
        m.tocar('coro', onde + 4 * vez, base(c, 57, 4), solta=0.98)
        m.tocar('arpejo', onde + 4 * vez, arpejo(c, '0.3.2.4.3.5.4.2.', 62), solta=0.9)
    m.tocar('solo', onde, notas(SOLO_DO_RIFE))
    m.tocar('dobra', onde + 4, trecho(notas(SOLO_DO_RIFE), 4, 8), tom=-12)
    meio = dict(K='X.....x..x......', S='........X.......', O='....x.......x...', H='x.x...x.x.x...x.', T='X...............')
    m.bater('bateria', onde, dict(C='X...............'), pecas)
    m.bater('bateria', onde, meio, pecas, 7)
    m.bater('bateria', onde + 4, dict(C='X...............'), pecas)
    m.bater('bateria', onde + 7, dict(K='x...x...x...x...', S='x...x...x.x.xxxX', C='X...............'), pecas)

    c, daqui = cifra(RIFE_CORRIDO), onde + 8
    m.tocar('guitarra', daqui, raizes(c, 'X.xxX.xxX.xxX.xx', 34), solta=0.95, instrumento=abafada)
    m.tocar('baixo', daqui, baixo(c, 'X.xxo.xxX.xxo.x5', 33), solta=0.8)
    m.tocar('coro', daqui, base(c, 57, 3), solta=0.98)
    m.tocar('arpejo', daqui, arpejo(c, '0213243524354657', 62), solta=0.9)
    m.tocar('solo', daqui, notas(SOLO_CORRIDO))
    m.tocar('dobra', daqui, segunda_voz(notas(SOLO_CORRIDO), c))
    corre = dict(K='x.xx..x.x.xx..x.', S='....X.......X..o', H='x.x.x.x.x.x.x.x.', O='..x...x...x...x.')
    m.bater('bateria', daqui, corre, pecas, 7)
    m.bater('bateria', daqui, dict(C='X...............'), pecas)
    m.bater('bateria', daqui + 4, dict(C='X...............'), pecas)
    m.bater('bateria', daqui + 7, dict(K='x...x...........', S='x.xxX...........', **{
        '1': '......xx........', '2': '........xx......', '3': '..........xx....'}), pecas)


def _fisica(m, onde, pecas, chip):
    anda = dict(K='x.....x.x.......', S='....x.......x...', H='x.x.x.x.x.x.x.xx')
    corre = dict(K='x..x..x.x..x..x.', S='....x..x....x...', H='x.xxx.xxx.xxx.xx', O='..........x.....')
    vira = dict(K='x...x...x.......', S='....x...x.x.xxxx', H='x.x.x.x.........')
    # Cada lado da gravidade, num tom: uma terca menor acima do anterior (as oitavas o poem no alcance).
    for lado, tom in enumerate((0, 3, -6, -3)):
        parte, quantos = onde + 8 * lado, 8 if lado < 3 else 4
        c = trechos(cifra(PLATAFORMA, tom), 0, quantos)
        solo = trecho(notas(SOLO_DA_PLATAFORMA, tom), 0, quantos)
        m.tocar('solo8', parte, solo, solta=0.85)
        m.tocar('baixo8', parte, baixo(c, 'x.o.5.o.x.o.5.o.', 40), solta=0.85)
        if lado:
            m.tocar('arpejo', parte, arpejo(c, '0121324312132431', 60), solta=0.85)
            m.tocar('dobra', parte, segunda_voz(solo, c), solta=0.85)
        else:
            m.tocar('arpejo', parte, arpejo(c, '0.1.2.1.3.2.1.2.', 60), solta=0.7)
        m.bater('bateria8', parte, anda if lado < 2 else corre, chip, quantos - 1)
        m.bater('bateria8', parte + quantos - 1, vira if lado < 3 else corre, chip)
        if lado >= 2:
            # O console de 16 bits entra por baixo do de 8.
            m.tocar('baixo', parte, baixo(c, 'X.xxo.xxX.xxo.xx', 28), solta=0.8)
            m.tocar('arpejo2', parte, arpejo(c, '7.5.6.4.5.3.4.2.', 60), solta=0.9)
            m.bater('bateria', parte, dict(K='x...x...x...x...', C='X...............'), pecas)
            m.bater('bateria', parte + 1, dict(K='x...x...x...x...'), pecas, quantos - 1)
        if lado == 3:
            m.tocar('coro', parte, base(c, 57, 3), solta=0.98)
    m.crescer('bateria', onde + 16, onde + 28, -5.0, -2.0)

    queda, c = onde + 28, cifra(QUEDA)
    m.tocar('solo8', queda, notas(SOLO_DA_QUEDA))
    m.tocar('dobra', queda, segunda_voz(notas(SOLO_DA_QUEDA), c))
    m.tocar('baixo', queda, baixo(c, 'X.x.X.x.X.x.X.x.', 28), solta=0.85)
    m.tocar('coro', queda, base(c, 57, 4), solta=0.98)
    m.tocar('arpejo', queda, arpejo(c, '0213243524354657', 62), solta=0.9)
    m.bater('bateria', queda, dict(K='x...x...x...x...', S='x...x...x.x.x.x.', C='X...............'), pecas)
    m.bater('bateria', queda + 1, dict(K='x...x...x...x...', S='xoxoxoxoxxxxxxXX'), pecas)


def _cobras(m, onde, pecas):
    c, cobra = cifra(COBRAS), notas(PRIMEIRA_COBRA)
    quebra = dict(K='x..x..x...x.x...', S='....X..o.o..X..o', H='x.xxx.xxx.xxx.xx')
    for vez in range(2):
        parte = onde + 8 * vez
        m.tocar('baixo', parte, notas(BAIXO_DAS_COBRAS), solta=0.88)
        m.tocar('baixo', parte + 4, trecho(notas(BAIXO_DAS_COBRAS), 0, 2), solta=0.88)
        m.tocar('baixo', parte + 6, baixo(cifra('Bb | A7'), 'X.xxo.xxX.xxo.xx', 33), solta=0.8)
        m.tocar('solo8', parte, trecho(cobra, 0, 4))
        m.tocar('solo', parte + 4, trecho(cobra, 4, 8))
        # A segunda cobra segue a primeira, meio compasso atras.
        m.tocar('dobra', parte, [(p + 8, d, a, f, l) for p, d, a, f, l in trecho(cobra, 0, 3)],
                tom=-12 if not vez else 0)
        m.tocar('dobra', parte + 4, segunda_voz(trecho(cobra, 4, 8), a_partir(c, 4)))
        m.tocar('coro', parte, base(c, 57, 3), solta=0.98)
        m.tocar('arpejo', parte, arpejo(c, '0.2.1.0.3.1.2.0.' if not vez else '0213021324130213', 62), solta=0.85)
        m.bater('bateria', parte, dict(C='X...............'), pecas)
        m.bater('bateria', parte, quebra, pecas, 7)
        m.bater('bateria', parte + 7, dict(K='x...x...x...x...', S='x.xx....x.......', **{
            '1': '....xx.x........', '2': '.........xx.....', '3': '............xxxx'}), pecas)
        m.tocar('guitarra', parte, raizes(c, 'X--x--x---------', 33), solta=0.95, forca=0.8)


def _fps(m, onde, pecas, abafada):
    c = cifra(SEM_LIMITE)
    corre = trechos(c, 0, 12)
    m.tocar('solo', onde, notas(SOLO_SEM_LIMITE))
    m.tocar('dobra', onde, segunda_voz(notas(SOLO_SEM_LIMITE), c))
    m.tocar('guitarra', onde, raizes(corre, 'X.xxX.xxX.xxX.xx', 33), solta=0.95, instrumento=abafada)
    m.tocar('baixo', onde, baixo(corre, 'XxxxoxxxXxxxoxxx', 28), solta=0.75)
    m.tocar('arpejo', onde, arpejo(corre, '0213243524354657', 62), solta=0.85)
    m.tocar('arpejo2', onde, arpejo(corre, '7654654354324321', 62), solta=0.85)
    m.tocar('coro', onde, base(trechos(c, 8, 12), 57, 4), solta=0.98)
    metralha = dict(k='xoxoxoxoxoxoxoxo', S='..X...X...X...X.', H='x...x...x...x...')
    for c4 in (0, 4, 8):
        m.bater('bateria', onde + c4, dict(C='X...............'), pecas)
    m.bater('bateria', onde, metralha, pecas, 11)
    m.bater('bateria', onde + 11, dict(K='x...x...x...x...', S='xxxxxxxxxxxxxxxX'), pecas)
    # O jogo trava.
    trava = 'X.X.XXXX........'
    m.bater('bateria', onde + 12, dict(K=trava, S=trava, H=trava), pecas)
    m.tocar('baixo', onde + 12, baixo(trechos(cifra('A7'), 0, 1), trava, 33), solta=0.7)
    m.tocar('guitarra', onde + 12, raizes(cifra('A7'), trava, 33), solta=0.7, instrumento=abafada)


def _save(m, onde, pecas):
    c = cifra(SAVE)
    m.tocar('longe', onde, notas('D6:1 F6:1 A6:1 D7:5 r:8'))
    m.tocar('longe', onde, notas(SINO_DO_SAVE))
    m.tocar('piano', onde, notas(PIANO_DO_SAVE), solta=1.0)
    m.tocar('piano', onde, base(c, 50, 4, 'x-------x-------'), solta=1.0, forca=0.45)
    m.tocar('almofada', onde, base(c, 57, 3), solta=1.0)
    m.tocar('fundo', onde, baixo(c, 'x---------------', 38), solta=1.0)
    m.tocar('relogio', onde, arpejo(trechos(c, 4, 8), '0.2.3.4.5.4.3.2.', 62), solta=0.9)
    m.bater('percussao', onde + 4, dict(K='x.......x.......', H='..o...o...o...o.'), pecas, 4)

    daqui, c = onde + 8, cifra(SUBIDA)
    m.tocar('solo', daqui, notas(SOLO_DA_SUBIDA))
    m.tocar('arpejo', daqui, arpejo(c, '0213243524354657', 62), solta=0.9)
    m.tocar('coro', daqui, base(c, 55, 4), solta=1.0)
    m.tocar('baixo', daqui, baixo(trechos(c, 0, 3), 'X.x.x.x.x.x.x.x.', 33), solta=0.85)
    m.tocar('baixo', daqui, baixo(trechos(c, 3, 4), 'X.x.X...........', 33), solta=0.85)
    for faixa in ('solo', 'arpejo', 'coro', 'baixo', 'bateria'):
        m.crescer(faixa, daqui, daqui + 4, -8.0, 0.0)
    m.bater('bateria', daqui, dict(K='x...x...x...x...', S='o...o...o...o...'), pecas)
    m.bater('bateria', daqui + 1, dict(K='x...x...x...x...', S='x.x.x.x.x.x.x.x.'), pecas)
    m.bater('bateria', daqui + 2, dict(K='x.x.x.x.x.x.x.x.', S='xoxoxoxoxxxxxxxx'), pecas)
    m.bater('bateria', daqui + 3, dict(K='x...X...........', S='xxxxX.......x.x.', C='....X...........',
                                       **{'2': '............xx..', '3': '..............xx'}), pecas)


def _poderes(m, onde, pecas):
    c, solo = cifra(PODERES), notas(SOLO_DOS_PODERES)
    m.tocar('solo', onde, solo)
    m.tocar('solo', onde, trecho(solo, 0, 8), tom=12, forca=0.5)
    m.tocar('dobra', onde, segunda_voz(solo, c))
    m.tocar('guitarra', onde, raizes(c, 'X-------x-------', 33), solta=0.95)
    m.tocar('baixo', onde, baixo(trechos(c, 0, 16), 'x.o.x.ox.xo.x.o5', 28), solta=0.8)
    m.tocar('baixo', onde, baixo(trechos(c, 16, 19), 'X.xxX.xxX.xxX.xx', 28), solta=0.8)
    m.tocar('arpejo', onde, arpejo(c, '0213243524354657', 62), solta=0.9)
    m.tocar('arpejo2', onde, arpejo(c, '7.5.6.4.5.3.4.2.', 62), solta=0.9)
    m.tocar('coro', onde, base(c, 53, 5), solta=0.98)
    corre = dict(K='x.x...x.x.x...x.', S='....X..o....X.o.', H='x.o.x.o.x.o.x.o.', O='..x...x...x...x.')
    metralha = dict(k='xoxoxoxoxoxoxoxo', S='....X.......X...', O='..x...x...x...x.', H='x...x...x...x...')
    vira = dict(K='x.......x.......', S='x.xx..xx..xxxxxX',
                **{'1': '....x...........', '2': '........xx......', '3': '..........x.....'})
    for i in range(16):
        m.bater('bateria', onde + i, vira if i % 8 == 7 else (corre if i < 8 else metralha), pecas)
        if i % 4 == 0:
            m.bater('bateria', onde + i, dict(C='X...............', T='X...............'), pecas)
    m.bater('bateria', onde + 16, dict(K='x...x...x...x...', S='x..x..x.x..x..x.', C='X.......x.......'), pecas)
    m.bater('bateria', onde + 17, dict(K='x...x...x...x...', S='x.x.x.x.x.x.x.x.', C='X...............',
                                       T='X...x...x...x...'), pecas)
    m.bater('bateria', onde + 18, dict(K='x...x...x...x...', S='xoxoxxxxxxxxXXXX', T='X...x...x...x...'), pecas)


def _creditos(m, onde, pecas):
    c, solo = cifra(CREDITOS), notas(SOLO_DOS_CREDITOS)
    m.tocar('solo', onde, solo)
    m.tocar('solo', onde, trecho(solo, 0, 8), tom=12, forca=0.5)
    m.tocar('dobra', onde, segunda_voz(solo, c))
    m.tocar('coro', onde, base(trechos(c, 0, 14), 53, 5), solta=0.98)
    m.tocar('guitarra', onde, raizes(trechos(c, 0, 14), 'X-------x-------', 33), solta=0.95)
    m.tocar('baixo', onde, baixo(trechos(c, 0, 14), 'X--x--x-x--x--x-', 28), solta=0.85)
    m.tocar('arpejo', onde, arpejo(trechos(c, 0, 15), '0213243524354657', 62), solta=0.9)
    m.tocar('arpejo2', onde, arpejo(trechos(c, 0, 14), '7.5.6.4.5.3.4.2.', 62), solta=0.9)
    # O ultimo acorde, segurado, e o silencio de onde a musica recomeca.
    for faixa, linha in (('coro', base(cifra('D'), 53, 5)), ('guitarra', raizes(cifra('D'), 'X---------------', 33)),
                         ('baixo', baixo(cifra('D'), 'X---------------', 28))):
        m.tocar(faixa, onde + 14, [(p, 20, a, 1.0, l) for p, d, a, f, l in linha])
    m.crescer('arpejo', onde + 14, onde + 15, 0.0, -14.0)
    m.crescer('baixo', onde, onde + 16, -3.5, -3.5)
    anda = dict(K='X.....x...x.....', S='........X.......', O='....x.......x...', H='x.x.x.x.x.x.x.x.', T='x...............')
    corre = dict(K='x..x..x.x..x..x.', S='....X.......X..o', O='..x...x...x...x.', H='x...x...x...x...')
    for i in range(14):
        if i not in (7, 13):
            m.bater('bateria', onde + i, anda if i < 7 else corre, pecas)
        if i % 4 == 0:
            m.bater('bateria', onde + i, dict(C='X...............'), pecas)
    m.bater('bateria', onde + 7, dict(K='x...x...x...x...', S='x...x...x.x.xxxX'), pecas)
    m.bater('bateria', onde + 13, dict(K='x...x...x...x...', S='x.x.x.x.xxxxxxXX', T='X...x...x...x...'), pecas)
    m.bater('bateria', onde + 14, dict(K='X...............', S='X...............', C='X...............',
                                       T='X.....x...x.....'), pecas)


def acabamento(m, relato=None):
    return acabar(m.mixar(sala=1.6, relato=relato), m.fim, -11.5, CORES, 1.3)
