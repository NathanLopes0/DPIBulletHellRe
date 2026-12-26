"""
A musica da ultima prova do Modo Semestre: de si menor a si maior, 96 compassos.

Ela acompanha a luta, como a da INF 216 e a do TCC: seis partes de 20 s, uma para cada fase - as tres de sempre, as
duas que o professor ganha no semestre e a prova final. Qualquer das tres optativas pode cair nela, e as tres duram
o mesmo. O orgao e o cravo sao a prova; o metal e quem estuda.

  compasso   segundo   bpm   parte
        0         0    168   a tocata: o tema, todos em unissono, e o orgao em tres voltas sobre um baixo que desce de
                             meio em meio tom
       14        20    192   o tema, em fa sustenido menor: uma vez, e logo duas vezes mais depressa; depois o baixo sobe
                             uma oitava inteira, degrau por degrau
       30        40    192   o refrao, em la maior: o tema na metade da velocidade
       46        60    180   a valsa: aqui a prova de sempre acabava, e esta vira a pagina - fa menor, tres por quatro
       61        80    204   a fuga, em sol sustenido menor: cada voz entra com o tema atras da outra
       78       100    192   o refrao de novo, um tom acima, em si maior. O das batalhas de sempre toca junto com ele, e
                             depois toma a frente
       94       120          o ultimo acorde, com o fim da luta
"""

from . import instrumentos as som
from .fases import andamentos, duracoes
from .mesa import Musica, acabar
from .partitura import a_partir, arpejo, baixo, base, cifra, notas, raizes, segunda_voz, trecho, trechos

ARQUIVO = 'prova_final.ogg'

# Quantos compassos tem cada fase. Os dois do ultimo acorde vem depois da luta.
COMPASSOS = (14, 16, 16, 15, 17, 16)
DEPOIS = 2
VALSA = 12   # as semicolcheias de um compasso dela

# A equalizacao final: (Hz, oitavas, dB).
CORES = ((280.0, 0.7, -1.8), (3600.0, 0.8, 1.5), (10000.0, 1.0, 3.0))

# ---- A tocata ----

ENTRADA = 'Bm | A#dim7/F#'
UNISSONO = '>B1:3 >F#2:3 >E2:2 >D2:2 >E2:2 >C#2:4 |'
CASCATA = 'r:16 | D6:1 C#6:1 B5:1 A#5:1 G5:1 A#5:1 C#6:1 E6:1 G6:1 E6:1 C#6:1 E6:1 >F#6:4 |'

# O baixo do lamento: si, la sustenido, la, sol sustenido, sol e fa sustenido.
LAMENTO = 'Bm F#/A# | D/A E/G# | Em/G | F#7'
SOLO_DO_LAMENTO = '''
>B4:3 >F#5:3 E5:2 D5:2 E5:2 C#5:4 |
>A4:3 >D5:3 C#5:2 B4:4 D5:2 G#4:2 |
>G4:3 >B4:3 E5:2 D5:2 E5:2 G5:4 |
>F#5:3 >E5:3 C#5:2 A#4:2 C#5:2 F#5:4 |
'''
# Na ultima volta ele desce mais um: o mi sustenido, que pede o tom do tema. No ultimo tempo antes de cada troca de
# fase tudo se cala, menos quem canta: e o que faz a parte seguinte cair com peso.
LAMENTO_ATE_O_FIM = 'Bm F#/A# | D/A E/G# | G D/F# | C#7/E# C#7/E# C#7 -'
SOLO_ATE_O_FIM = '''
>B4:3 >F#5:3 E5:2 D5:2 E5:2 C#5:4 |
>D5:3 >A5:3 G#5:2 F#5:2 G#5:2 E5:4 |
>G5:3 >D6:3 C#6:2 B5:2 C#6:2 A5:4 |
>G#5:3 >C#6:3 B5:2 >E#6:4 r:4 |
'''
VIRTUOSO = '''
B5:1 C#6:1 D6:1 B5:1 F#5:1 B5:1 D6:1 F#6:1 E6:1 C#6:1 A#5:1 C#6:1 F#5:1 A#5:1 C#6:1 E6:1 |
D6:1 A5:1 F#5:1 A5:1 D5:1 F#5:1 A5:1 D6:1 B5:1 G#5:1 E5:1 G#5:1 B5:1 E6:1 G#6:1 E6:1 |
G6:1 D6:1 B5:1 D6:1 G5:1 B5:1 D6:1 G6:1 F#6:1 D6:1 A5:1 D6:1 F#5:1 A5:1 D6:1 F#6:1 |
E#6:1 C#6:1 G#5:1 C#6:1 E#5:1 G#5:1 B5:1 C#6:1 E#6:1 G#6:1 E#6:1 C#6:1 B5:1 C#6:1 E#6:1 G#6:1 |
'''

# ---- O tema ----

TEMA = 'F#m | F#m/E | D | C#7 | F#m | F#m/E | G | C#7'
SOLO_DO_TEMA = '''
>F#5:3 >C#6:3 B5:2 A5:2 B5:2 G#5:4 |
>F#5:2 C#6:1 B5:1 A5:1 B5:1 G#5:2 >A5:2 E6:1 D6:1 C#6:1 D6:1 B5:2 |
>D6:3 >A6:3 G#6:2 F#6:2 G#6:2 E6:4 |
>E#6:3 >C#6:3 B5:2 G#5:2 B5:2 C#6:2 E#6:2 |
>F#6:3 >C#6:3 A5:2 F#6:2 G#6:2 >A6:4 |
>A6:2 G#6:1 F#6:1 E6:2 C#6:2 >F#6:2 E6:1 C#6:1 A5:2 E6:2 |
>D6:2 B5:1 G5:1 D6:1 G6:1 D6:1 B5:1 >G6:4 F#6:2 D6:2 |
>E#6:3 >G#6:3 B6:2 A6:2 G#6:2 E#6:2 C#6:2 |
'''
# O baixo sobe do re ao re.
SUBIDA = 'D | E | F#m | E/G# | A | Bm | C#7 | A7/C# A7/C# A7/C# -'
SOLO_DA_SUBIDA = '''
>F#5:3 >D6:3 C#6:2 A5:2 C#6:2 D6:4 |
>G#5:3 >E6:3 D6:2 B5:2 D6:2 E6:4 |
>A5:3 >F#6:3 E6:2 C#6:2 E6:2 F#6:4 |
>B5:3 >G#6:3 F#6:2 E6:2 F#6:2 G#6:4 |
>C#6:2 A5:1 E6:1 C#6:1 A6:1 E6:1 C#6:1 >A6:4 G#6:2 E6:2 |
>D6:2 B5:1 F#6:1 D6:1 B6:1 F#6:1 D6:1 >B6:4 A6:2 F#6:2 |
>E#6:2 C#6:1 G#6:1 E#6:1 C#7:1 G#6:1 E#6:1 >C#7:4 B6:2 G#6:2 |
>A6:2 E6:1 C#6:1 G6:1 E6:1 C#6:1 A5:1 >E6:4 C#6:2 G5:2 |
'''

# ---- O refrao ----

# A segunda e a quarta frase pousam: a nota que espera, e depois a do acorde.
REFRAO = '''
D | Esus4 E | F#m F#m F#m D | A D E E | D | E | F#m | C#m7 |
D | Esus4 E | F#m F#m F#m D | A D E E | Bm7 | C#m7 | D | E7
'''
SOLO_DO_REFRAO = '''
>F#5:6 >C#6:6 B5:4 |
A5:4 B5:4 >G#5:8 |
>A5:6 >E6:6 D6:4 |
C#6:4 D6:4 >B5:8 |
>D6:6 C#6:2 B5:4 A5:4 |
>B5:6 A5:2 G#5:4 E5:4 |
>F#5:4 A5:4 >C#6:8 |
r:2 B5:2 C#6:2 E6:2 >B5:4 G#5:4 |
>F#5:6 >C#6:6 B5:4 |
A5:4 B5:4 >G#5:4 B5:4 |
>A5:6 >E6:6 D6:4 |
C#6:4 D6:4 >B5:4 E6:4 |
>F#6:6 E6:2 D6:4 B5:4 |
>E6:6 B5:2 C#6:4 G#5:4 |
>D6:4 C#6:4 D6:4 F#6:4 |
>G#6:6 F#6:2 >E6:8 |
'''
# Nas notas longas, o cravo responde com o tema, quatro vezes mais depressa que o refrao.
RESPOSTA_DO_REFRAO = '''
r:16 |
r:8 E5:2 B5:1 A5:1 G#5:1 A5:1 F#5:2 |
r:16 |
r:8 E5:2 B5:1 A5:1 G#5:1 A5:1 F#5:2 |
r:16 |
r:16 |
r:8 F#5:2 C#6:1 B5:1 A5:1 B5:1 G#5:2 |
r:16 |
'''

# ---- A valsa ----

VALSA_DE_ENTRADA = 'Fm | C7/G | Fm/Ab | C7'
CRAVO_DA_ENTRADA = '''
>F5:4 >C6:4 Bb5:2 Ab5:2 |
Bb5:4 >G5:8 |
>Ab5:4 >F6:4 Eb6:2 Db6:2 |
C6:4 >E6:8 |
'''
VOLTAS = 'Fm | C7/G | Fm/Ab | Bbm | Eb7 | Ab | Gm7b5 | C7'
SOLO_DAS_VOLTAS = '''
>F5:4 >C6:4 Bb5:2 Ab5:2 |
Bb5:4 >G5:8 |
>Ab5:4 >F6:4 Eb6:2 Db6:2 |
C6:4 >Db6:8 |
>Db6:4 >Bb5:4 C6:2 Db6:2 |
>C6:6 Bb5:2 Ab5:4 |
>Bb5:4 Db6:4 F6:4 |
>E6:6 Db6:2 C6:4 |
'''
VOLTAS_DO_FIM = 'Fm | C7/G | Fm/Ab | Bbm | Db | Bbm7b5 | Eb7sus4 | Eb7'
SOLO_DAS_VOLTAS_DO_FIM = '''
>F5:4 >C6:4 Bb5:2 Ab5:2 |
Bb5:4 >G5:8 |
>Ab5:4 >F6:4 Eb6:2 Db6:2 |
C6:4 >Db6:8 |
>F6:4 >Ab6:4 Gb6:2 F6:2 |
>Fb6:4 Db6:4 Bb5:4 |
>Ab5:4 >Bb5:4 >Eb6:4 |
>G6:8 >Bb6:4 |
'''

# ---- A fuga ----

# O sujeito, que leva a dominante, e a resposta, uma quinta acima, que traz de volta. O contrassujeito de cada um e o
# que faz a voz que acabou de entrar enquanto a outra entra.
SUJEITO = '''
>G#4:3 >D#5:3 C#5:2 B4:2 C#5:2 A#4:4 |
B4:1 A#4:1 G#4:1 A#4:1 B4:1 C#5:1 D#5:1 B4:1 >E5:2 D#5:1 C#5:1 B4:2 A#4:2 |
'''
RESPOSTA = '''
>D#5:3 >A#5:3 G#5:2 F#5:2 G#5:2 E#5:4 |
F#5:1 E#5:1 D#5:1 E#5:1 F#5:1 G#5:1 A#5:1 F#5:1 >B5:2 A#5:1 G#5:1 F#5:2 F##5:2 |
'''
CONTRA_O_SUJEITO = '''
B4:4 G#4:2 A#4:2 G#4:2 E4:2 F##4:2 D#4:2 |
G#4:4 B4:4 C#5:2 A#4:2 G#4:2 C##5:2 |
'''
CONTRA_A_RESPOSTA = '''
F#4:4 D#4:2 E#4:2 D#4:2 B3:2 C##4:2 A#3:2 |
D#4:4 F#4:4 G#4:2 E#4:2 D#4:2 C#4:2 |
'''
DO_SUJEITO = 'G#m G#m C#m D#7 | G#m G#m C#m A#7'
DA_RESPOSTA = 'D#m D#m G#m A#7 | D#m D#m G#m D#7'

# As vozes se atropelam: uma entrada a cada meio compasso, numa volta de quintas.
APERTADAS = 'G#m C#m | F#7 B | E A#m7b5 | D#7 G#m'
ENTRADAS = (
    ('solo', 0, '>G#5:3 >D#6:3 C#6:2 B5:2 C#6:2 A#5:4 |'),
    ('orgao', 8, '>C#5:3 >G#5:3 F#5:2 E5:2 F#5:2 D#5:4 |'),
    ('resposta', 16, '>F#5:3 >C#6:3 B5:2 A#5:2 B5:2 G#5:4 |'),
    ('metais', 24, '>B3:3 >F#4:3 E4:2 D#4:2 E4:2 C#4:4 |'),
    ('solo', 32, '>E6:3 >B6:3 A6:2 G#6:2 A#6:2 E6:4 |'),
    ('orgao', 40, '>A#4:3 >E5:3 D#5:2 C#5:2 D#5:2 A#4:4 |'),
    ('resposta', 48, '>D#5:3 >A#5:3 G#5:2 F#5:2 G#5:2 D#5:4 |'),
    ('metais', 56, '>G#3:3 >D#4:3 C#4:2 B3:2 C#4:2 F#3:4 |'),
)

# O fa sustenido no pe do orgao, e tudo sobe em cima dele.
PEDAL = 'C#m/F# | D#m/F# | E/F# | F#7 | F#7'
SOLO_DO_PEDAL = '''
>C#6:2 G#6:1 F#6:1 E6:1 F#6:1 D#6:2 >C#6:2 G#6:1 F#6:1 E6:1 F#6:1 D#6:2 |
>D#6:2 A#6:1 G#6:1 F#6:1 G#6:1 E#6:2 >D#6:2 A#6:1 G#6:1 F#6:1 G#6:1 E#6:2 |
>E6:2 B6:1 A#6:1 G#6:1 A#6:1 F#6:2 >E6:2 B6:1 A#6:1 G#6:1 A#6:1 F#6:2 |
>F#6:1 C#6:1 A#5:1 C#6:1 F#6:1 A#6:1 F#6:1 A#6:1 >C#7:4 A#6:4 |
>F#6:2 r:2 >F#6:2 r:2 F#5:1 G#5:1 A#5:1 B5:1 C#6:1 D#6:1 E6:1 F#6:1 |
'''

# ---- A prova final ----

FINAL = 'E | F#sus4 F# | G#m G#m G#m E | B E F# F# | E | F# | G#m | D#m7'
FINAL_DAS_BATALHAS = 'E | F#sus4 F# | D#m7 | G#m | C#m7 | B/D# E | F#7sus4 | F#7'
# O refrao das batalhas de sempre (batalha.py), embaixo do novo: os dois andam nos mesmos acordes.
REFRAO_DAS_BATALHAS = '''
>D#5:6 E5:2 D#5:4 B4:4 |
>C#5:6 D#5:2 C#5:4 A#4:4 |
>B4:4 A#4:2 G#4:2 >D#5:4 B4:4 |
>F#5:6 E5:2 D#5:4 C#5:4 |
>B4:6 C#5:2 D#5:4 G#5:4 |
>A#5:6 G#5:2 F#5:4 C#5:4 |
>D#5:3 >F#5:3 G#5:10 |
r:4 G#4:2 A#4:2 B4:2 C#5:2 D#5:2 F#5:2 |
'''
# E a segunda metade dele, em cima.
SOLO_DO_FINAL = '''
>G#6:6 A#6:2 G#6:4 E6:4 |
>F#6:6 G#6:2 F#6:4 C#6:4 |
>D#6:4 C#6:2 A#5:2 >F#6:8 |
>G#6:6 F#6:2 D#6:4 B5:4 |
>E6:4 G#6:4 B6:4 G#6:4 |
>F#6:4 B6:4 >G#6:4 B6:4 |
>B6:8 >C#7:8 |
>A#6:6 C#7:2 >A#6:4 F#6:4 |
'''
TEMA_EMBAIXO = '''
>G#4:6 >D#5:6 C#5:4 |
B4:4 C#5:4 >A#4:8 |
>D#5:6 >A#5:6 G#5:4 |
F#5:4 G#5:4 >D#5:8 |
>E5:8 G#5:8 |
>F#5:8 E5:8 |
>F#5:8 >E5:8 |
>C#5:6 E5:2 >F#5:8 |
'''
SINO_DO_FIM = '''
r:8 B5:3 F#6:3 (E6:2 |
(D#6:16 |
'''


TIMPANOS = {'si': 61.7, 'do': 65.4, 'dos': 69.3, 're': 73.4, 'res': 77.8, 'mi': 82.4, 'fa': 87.3, 'fas': 92.5,
            'sols': 103.8, 'la': 110.0}


def _bateria():
    """(amostra, volume, lado) de cada peca."""
    return {
        'K': (som.bumbo(0.5), 1.0, 0.0), 'k': (som.bumbo(0.02), 0.95, 0.0),
        'S': (som.caixa(1.15), 0.95, 0.05), 'H': (som.chimbal(), 0.50, -0.25),
        'O': (som.chimbal(True), 0.50, -0.25), 'C': (som.prato(), 0.80, 0.2), 'R': (som.conducao(), 0.5, 0.3),
        '1': (som.tom(220.0), 0.8, -0.35), '2': (som.tom(155.0), 0.85, 0.0), '3': (som.tom(105.0), 0.9, 0.35),
        **{nota: (som.timpano(hz), 1.0, 0.0) for nota, hz in TIMPANOS.items()},
    }


PRATO = dict(C='X...............')
CORRE = dict(K='x.x...x.x.x...x.', S='....X..o....X.o.', H='x.o.x.o.x.o.x.o.', O='..x...x...x...x.')
GALOPA = dict(K='x.xxx.xxx.xxx.xx', S='....X.......X...', R='x...x...x...x...', H='..x...x...x...x.')
METRALHA = dict(k='xoxoxoxoxoxoxoxo', S='....X.......X...', O='..x...x...x...x.', H='x...x...x...x...')
VIRA = dict(K='x.......x.......', S='x.xx..xx..xxxxxX',
            **{'1': '....x...........', '2': '........xx......', '3': '..........x.....'})
ROLA = dict(K='x...x...x...x...', S='xoxoxoxoxxxxXXXX')


def compor():
    # A INF 281, a INF 429 e a INF 491 tem as mesmas fases (tests/test_arquivos_de_dados.cpp).
    fases = andamentos(COMPASSOS, duracoes('sabrina', extras=2))
    m = Musica(fases + [(DEPOIS, fases[-1][1])])
    m.partes = [sum(COMPASSOS[:k]) for k in range(len(COMPASSOS) + 1)]
    m.faixa('bateria', None, -13.8, sala=0.06)
    m.faixa('percussao', None, -19.0, sala=0.30)
    m.faixa('baixo', som.baixo_fm, -16.8, cede=0.30)
    m.faixa('guitarra', som.guitarra(False), -18.3, cede=0.20)
    m.faixa('solo', som.solo_fm, -13.6, eco=0.20, sala=0.08, corte=(200.0, 0.0))
    m.faixa('dobra', som.solo_pulso, -19.0, lado=0.35, eco=0.18, corte=(250.0, 0.0))
    m.faixa('resposta', som.solo_pulso, -15.5, lado=-0.35, eco=0.20, corte=(250.0, 0.0))
    m.faixa('metais', som.solo_fm, -17.0, eco=0.12, sala=0.35, corte=(110.0, 4200.0))
    m.faixa('orgao', som.orgao, -14.8, sala=0.30, corte=(90.0, 0.0))
    m.faixa('registros', som.orgao, -19.5, sala=0.25, cede=0.20, corte=(110.0, 0.0))
    m.faixa('cravo', som.cravo, -18.5, lado=-0.30, eco=0.12, sala=0.18, corte=(250.0, 0.0))
    m.faixa('arpejo', som.arpejo(0.125), -21.0, lado=0.45, eco=0.15, cede=0.20, corte=(350.0, 0.0))
    m.faixa('cordas', som.cordas(2300.0, 0.05, 0.25), -20.5, sala=0.22, cede=0.25, corte=(220.0, 0.0))
    m.faixa('coro', som.coro, -19.0, sala=0.35, cede=0.30, corte=(180.0, 0.0))
    m.faixa('sino', som.sino, -21.0, eco=0.35, sala=0.40)
    m.faixa('efeitos', None, -20.0, sala=0.25)

    pecas, abafada = _bateria(), som.guitarra(True)
    tocata, tema, refrao, valsa, fuga, final, fim = m.partes
    _tocata(m, tocata, pecas, abafada)
    _tema(m, tema, pecas, abafada)
    _refrao(m, refrao, pecas)
    _valsa(m, valsa, pecas, abafada)
    _fuga(m, fuga, pecas, abafada)
    _final(m, final, pecas)
    _ultimo_acorde(m, fim, pecas)

    for parte in m.partes:
        m.soltar('efeitos', parte * 16, som.impacto(), 1.0)
    m.soltar('efeitos', tema * 16, som.subida(2.6), 0.5, ate=True)
    m.soltar('efeitos', refrao * 16, som.subida(4.0), 0.55, ate=True)
    m.soltar('efeitos', valsa * 16, som.ao_contrario(0.9), 0.8, ate=True)
    m.soltar('efeitos', fuga * 16, som.ao_contrario(0.9), 0.7, ate=True)
    m.soltar('efeitos', final * 16, som.subida(5.8), 0.65, ate=True)
    return m


def _tocata(m, onde, pecas, abafada):
    unissono = notas(UNISSONO)
    m.tocar('guitarra', onde, unissono, solta=0.90)
    m.tocar('baixo', onde, unissono, solta=0.90)
    for tom, forca in ((24, 0.8), (36, 1.0), (48, 0.8)):
        m.tocar('orgao', onde, unissono, tom=tom, forca=forca, solta=0.90)
    m.tocar('metais', onde, unissono, tom=24, solta=0.90)
    ataque = 'X..X..X.X.X.X...'
    m.bater('bateria', onde, dict(K=ataque, S=ataque, C='X..X........X...'), pecas)
    m.bater('percussao', onde, dict(si='X...............', fas='...X........X...'), pecas)
    # O orgao sozinho, com o cravo.
    c, cascata = cifra(ENTRADA), notas(CASCATA)
    m.tocar('orgao', onde, cascata)
    m.tocar('orgao', onde, cascata, tom=-12, forca=0.8)
    m.tocar('cravo', onde, cascata)
    m.tocar('coro', onde + 1, base(a_partir(c, 1), 54, 5), solta=0.95)
    m.tocar('baixo', onde + 1, baixo(a_partir(c, 1), 'X---------------', 28), solta=0.95)
    m.bater('percussao', onde + 1, dict(fas='x.x.x.x.xxxxxxxX'), pecas)
    m.bater('bateria', onde + 1, dict(S='........o.oxxxxX', K='............x...'), pecas)

    # A primeira volta: o rife, e o orgao so nos acentos.
    voltas = ((onde + 2, cifra(LAMENTO)), (onde + 6, cifra(LAMENTO)), (onde + 10, cifra(LAMENTO_ATE_O_FIM)))
    for daqui, c in voltas:
        m.tocar('guitarra', daqui, raizes(c, 'X-.X-.X.X-.X-.X.', 33), solta=0.90)
        m.tocar('guitarra', daqui, raizes(c, '..x..x.x..x..x.x', 33), solta=0.95, instrumento=abafada)
        m.tocar('baixo', daqui, baixo(c, 'X.xX.xXxX.xX.xXx', 28), solta=0.80)
        m.tocar('coro', daqui, base(c, 57, 4), solta=0.98)
    m.crescer('coro', onde + 2, onde + 10, -4.0, 0.0)
    daqui, c = voltas[0]
    m.crescer('guitarra', daqui, daqui + 4, 2.5, 2.5)
    m.crescer('registros', daqui, daqui + 4, 3.0, 3.0)
    m.tocar('registros', daqui, base(c, 59, 4, 'X-.X-.X.X-.X-.X.'), solta=0.90)
    m.tocar('cravo', daqui, arpejo(c, '0213243524354657', 62), solta=0.95, forca=0.8)

    # A segunda: ele canta.
    daqui, c = voltas[1]
    solo = notas(SOLO_DO_LAMENTO)
    m.tocar('orgao', daqui, solo)
    m.tocar('orgao', daqui, solo, tom=12, forca=0.8)
    m.tocar('dobra', daqui, segunda_voz(solo, c), tom=12)
    m.tocar('cravo', daqui, arpejo(c, '7.5.6.4.5.3.4.2.', 62), solta=0.95, forca=0.8)

    # A terceira: ele corre, com o cravo, e os metais cantam.
    daqui, c = voltas[2]
    solo, corre = notas(SOLO_ATE_O_FIM), notas(VIRTUOSO)
    m.tocar('metais', daqui, solo)
    m.crescer('metais', daqui, daqui + 4, -2.5, -2.5)
    m.tocar('metais', daqui, segunda_voz(solo, c), forca=0.7)
    m.tocar('orgao', daqui, corre, forca=0.9)
    m.tocar('cravo', daqui, corre)
    m.tocar('registros', daqui, base(c, 54, 4), solta=0.98)

    # Na metade do andamento: pesa aqui, e o tema corre quando chega.
    pesa = dict(K='X.xX.xX.o.xX.xX.', S='........X.......', O='....x.......x...', H='x.x...x.x.x...x.')
    m.bater('bateria', onde + 2, pesa, pecas, 7)
    m.bater('bateria', onde + 9, dict(K='x...x...x...x...', S='....X...x.x.xxxX', H='x.x.x.x.........'), pecas)
    m.bater('bateria', onde + 10, pesa, pecas, 3)
    m.bater('bateria', onde + 13, dict(K='x.......x.......', S='x.xx..xx..xX....', **{
        '1': '....x...........', '2': '........xx......'}), pecas)
    for daqui, _ in voltas:
        m.bater('bateria', daqui, PRATO, pecas)
        m.bater('percussao', daqui, dict(si='X...............'), pecas)
    m.bater('percussao', onde + 13, dict(dos='....x.x.xxxX....'), pecas)


def _tema(m, onde, pecas, abafada):
    c, solo = cifra(TEMA), notas(SOLO_DO_TEMA)
    m.tocar('solo', onde, solo)
    m.crescer('solo', onde, onde + 16, 2.0, 2.0)
    m.tocar('dobra', onde, segunda_voz(solo, c))
    m.tocar('guitarra', onde, raizes(c, 'X.xxX.xxX.xxX.xx', 33), solta=0.95, instrumento=abafada)
    m.tocar('baixo', onde, baixo(c, 'X.xxo.xxX.xxo.x5', 36), solta=0.80)
    m.tocar('arpejo', onde, arpejo(c, '0213243524354657', 61), solta=0.9)
    m.tocar('cordas', onde, base(c, 57, 3), solta=0.98)
    m.tocar('coro', onde + 4, base(a_partir(c, 4), 57, 4), solta=0.98)
    m.bater('bateria', onde, GALOPA, pecas, 7)
    m.bater('bateria', onde + 7, VIRA, pecas)

    # O baixo sobe do re ao re, e a bateria aperta com ele.
    daqui, c, solo = onde + 8, cifra(SUBIDA), notas(SOLO_DA_SUBIDA)
    m.tocar('solo', daqui, solo)
    m.tocar('dobra', daqui, segunda_voz(solo, c))
    m.tocar('guitarra', daqui, raizes(c, 'X-----X-----X---', 33), solta=0.95)
    m.tocar('baixo', daqui, baixo(c, 'X.xxo.xxX.xxo.xx', 38), solta=0.80)
    m.tocar('registros', daqui, base(c, 57, 4), solta=0.98)
    m.tocar('coro', daqui, base(c, 57, 4), solta=0.98)
    m.tocar('cravo', daqui, arpejo(c, '0213243524354657', 62), solta=0.95)
    m.crescer('registros', daqui, daqui + 8, -6.0, 0.0)
    m.crescer('coro', daqui, daqui + 8, -4.0, 0.0)
    aperta = dict(K='x...x...x...x...', S='o.o.X.o.o.o.X.oo', H='xoxoxoxoxoxoxoxo')
    m.bater('bateria', daqui, GALOPA, pecas, 4)
    m.bater('bateria', daqui + 4, aperta, pecas, 2)
    m.bater('bateria', daqui + 6, dict(K='x...x...x...x...', S='x.x.x.x.x.x.x.x.', H='x.x.x.x.x.x.x.x.'), pecas)
    m.bater('bateria', daqui + 7, dict(K='x...x...x.......', S='xoxoxxxxXXXX....'), pecas)
    for compasso in (0, 4, 8, 10, 12, 14):
        m.bater('bateria', onde + compasso, PRATO, pecas)
    m.bater('percussao', onde, dict(fas='X...............'), pecas)
    m.bater('percussao', daqui + 6, dict(dos='X...x...x...x...' 'X.x.x.x.xxxX....'), pecas)


def _refrao(m, onde, pecas):
    c, solo = cifra(REFRAO), notas(SOLO_DO_REFRAO)
    m.tocar('solo', onde, solo)
    m.tocar('solo', onde, solo, tom=12, forca=0.35)
    m.tocar('dobra', onde, segunda_voz(solo, c))
    m.tocar('cravo', onde, notas(RESPOSTA_DO_REFRAO), tom=12)
    m.tocar('cravo', onde + 8, notas(RESPOSTA_DO_REFRAO), tom=12)
    m.tocar('registros', onde, base(c, 52, 5), solta=0.98)
    m.tocar('coro', onde, base(c, 57, 4), solta=0.98)
    m.tocar('guitarra', onde, raizes(c, 'X-------x-------', 33), solta=0.95)
    m.tocar('baixo', onde, baixo(c, 'x.o.x.ox.xo.x.o5', 28), solta=0.80)
    m.tocar('arpejo', onde, arpejo(c, '0213243524354657', 61), solta=0.9)
    m.bater('bateria', onde, CORRE, pecas, 15)
    m.bater('bateria', onde + 7, dict(S='..........x.xxxX'), pecas)
    m.bater('bateria', onde + 15, dict(K='x...x...x...x...', S='x..x..x.x.x.xxxX', C='X..X..X.........'), pecas)
    for compasso in (0, 4, 8, 12):
        m.bater('bateria', onde + compasso, PRATO, pecas)
        m.bater('percussao', onde + compasso, dict(re='X...............'), pecas)
    m.bater('percussao', onde + 15, dict(mi='X..X..X.x.x.xxxX'), pecas)


def _valsa(m, onde, pecas, abafada):
    """Vinte compassos de tres por quatro, em grupos de quatro, que somam tres dos outros."""
    def tres(**desenho):
        return {peca: casas * 4 for peca, casas in desenho.items()}

    # O cravo quase sozinho, como uma caixa de musica.
    c, solo = cifra(VALSA_DE_ENTRADA, passos=VALSA), notas(CRAVO_DA_ENTRADA, passos=VALSA)
    m.tocar('cravo', onde, solo, solta=1.0)
    m.tocar('cravo', onde, solo, tom=-12, solta=1.0, forca=0.8)
    m.tocar('cravo', onde, base(c, 53, 3, '....x...x...'), solta=0.60, forca=0.7)
    m.tocar('sino', onde, solo)
    m.tocar('baixo', onde, baixo(c, 'X---........', 29), solta=0.90)
    m.tocar('coro', onde, base(c, 57, 3), solta=0.98)
    m.bater('percussao', onde, dict(fa='X.......................X...............x.x.x.xx',
                                    do='............X.......................X...........'), pecas)
    m.bater('bateria', onde, tres(K='x...........', H='....x...x...'), pecas)
    m.bater('bateria', onde + 2, dict(S='........x.x.xxxX'), pecas)

    # O orgao da as voltas, e na segunda vez o metal vem com ele.
    for vez, (texto, linha) in enumerate(((VOLTAS, SOLO_DAS_VOLTAS), (VOLTAS_DO_FIM, SOLO_DAS_VOLTAS_DO_FIM))):
        daqui = onde + 3 + 6 * vez
        c, solo = cifra(texto, passos=VALSA), notas(linha, passos=VALSA)
        m.tocar('orgao', daqui, solo, solta=0.95)
        m.tocar('orgao', daqui, solo, tom=-12, solta=0.95, forca=0.8)
        m.tocar('cordas', daqui, segunda_voz(solo, c), solta=0.98)
        m.tocar('cravo', daqui, arpejo(c, '021324354231', 60), solta=0.95, forca=0.8)
        m.tocar('registros', daqui, base(c, 53, 4, '....X-..x-..'), solta=0.80)
        m.tocar('guitarra', daqui, raizes(c, 'X---........', 33), solta=0.95)
        m.tocar('guitarra', daqui, raizes(c, '....x.xxx.xx', 33), solta=0.95, instrumento=abafada)
        m.tocar('baixo', daqui, baixo(c, 'X.xxo.x5o.xx', 29), solta=0.80)
        m.tocar('coro', daqui, base(c, 57, 4), solta=0.98)
        if vez:
            m.tocar('solo', daqui, solo)
            m.tocar('dobra', daqui, segunda_voz(solo, c))
        gira = tres(K='X..x..x.x..x', S='....X...X...', H='x.x.x.x.x.x.')
        m.bater('bateria', daqui, gira, pecas)
        # Nos quatro ultimos, o bumbo e os pratos contam de dois em dois tempos, por cima do tres.
        m.bater('bateria', daqui + 3, gira if not vez else dict(
            K='X...x...' * 6, S='....X...' * 4 + 'x.x.x.x.xxxxxxxX', C='X.......' * 5 + '........', H='x.x.x.x.' * 4 + '.' * 16),
            pecas)
        m.bater('bateria', daqui, PRATO, pecas)
        m.bater('bateria', daqui + 3, PRATO, pecas)
        m.bater('percussao', daqui, dict(fa='X.......................X.......................',
                                         do='............X...................................'), pecas)
        if not vez:
            m.bater('percussao', daqui + 5, dict(do='X...x...X.x.xxxX'), pecas)
            m.bater('bateria', daqui + 5, dict(S='........x.x.xxxX'), pecas)
        else:
            m.bater('percussao', daqui + 3, dict(res='................' 'X.......X.......' 'X.x.x.x.xxxxxxxX'), pecas)


def _fuga(m, onde, pecas, abafada):
    sujeito, resposta = notas(SUJEITO), notas(RESPOSTA)
    contra_o_sujeito, contra_a_resposta = notas(CONTRA_O_SUJEITO), notas(CONTRA_A_RESPOSTA)
    do_sujeito, da_resposta = cifra(DO_SUJEITO), cifra(DA_RESPOSTA)

    # As quatro entradas: o cravo, o orgao, o baixo com a guitarra, e o metal.
    m.tocar('resposta', onde, sujeito)
    m.tocar('cravo', onde, sujeito)
    m.tocar('cravo', onde, sujeito, tom=-12)
    m.tocar('orgao', onde + 2, resposta)
    m.tocar('orgao', onde + 2, resposta, tom=12, forca=0.8)
    m.tocar('resposta', onde + 2, contra_a_resposta)
    m.tocar('cravo', onde + 2, contra_a_resposta)
    for faixa, tom in (('baixo', -24), ('guitarra', -24), ('metais', -12)):
        m.tocar(faixa, onde + 4, sujeito, tom=tom, solta=0.90)
    m.tocar('orgao', onde + 4, contra_o_sujeito, tom=12)
    m.tocar('cravo', onde + 4, arpejo(do_sujeito, '0213243524354657', 62), solta=0.95, forca=0.8)
    m.tocar('solo', onde + 6, resposta, tom=12)
    m.tocar('orgao', onde + 6, contra_a_resposta, tom=12)
    m.tocar('metais', onde + 6, contra_a_resposta)
    m.tocar('baixo', onde + 6, baixo(da_resposta, 'X.xxo.x5X.xxo.x5', 28), solta=0.80)
    m.tocar('guitarra', onde + 6, raizes(da_resposta, 'X.xxX.xxX.xxX.xx', 33), solta=0.95, instrumento=abafada)
    m.tocar('cravo', onde + 6, arpejo(da_resposta, '0213243524354657', 62), solta=0.95, forca=0.8)
    m.tocar('coro', onde + 6, base(da_resposta, 57, 4), solta=0.98)

    m.bater('bateria', onde, dict(C='X...............', K='X...X...X...X...', H='x.x.x.x.x.x.x.x.'), pecas)
    m.bater('bateria', onde + 1, dict(K='X...X...X...X...', H='x.x.x.x.x.x.x.x.', S='............x.xx'), pecas)
    m.bater('bateria', onde + 2, dict(K='x...x...x...x...', S='....X.......X...', H='xoxoxoxoxoxoxoxo'), pecas, 2)
    m.bater('bateria', onde + 4, GALOPA, pecas, 2)
    m.bater('bateria', onde + 6, METRALHA, pecas)
    m.bater('bateria', onde + 7, dict(k='xoxoxoxoxoxoxoxo', S='....X...x.x.xxxX', H='x...x...........'), pecas)
    for compasso in (2, 4, 6):
        m.bater('bateria', onde + compasso, PRATO, pecas)

    # As vozes se atropelam.
    daqui, c = onde + 8, cifra(APERTADAS)
    for faixa, passo, linha in ENTRADAS:
        entrada = [(passo + p, d, a, f, l) for p, d, a, f, l in notas(linha)]
        m.tocar(faixa, daqui, entrada)
        m.tocar(faixa, daqui, entrada, tom=-12 if faixa == 'solo' else 12, forca=0.8)
    m.tocar('baixo', daqui, baixo(c, 'X.xxo.xxX.xxo.xx', 28), solta=0.80)
    m.tocar('guitarra', daqui, raizes(c, 'X.xxX.xxX.xxX.xx', 33), solta=0.95, instrumento=abafada)
    m.tocar('guitarra', daqui, raizes(c, 'X.xxX.xxX.xxX.xx', 33, firmes=False), solta=0.95,
            instrumento=som.guitarra(True, ((0, 1.0), (6, 0.8), (12, 0.55))))
    m.tocar('coro', daqui, base(c, 57, 4), solta=0.98)
    m.tocar('cravo', daqui, arpejo(c, '0213243524354657', 62), solta=0.95, forca=0.8)
    m.bater('bateria', daqui, METRALHA, pecas, 3)
    m.bater('bateria', daqui + 3, dict(k='xoxoxoxoxoxoxoxo', S='....X...x.x.xxxX', H='x...x...........'), pecas)
    m.bater('bateria', daqui, dict(C='X.......x.......'), pecas, 4)

    # O pedal: o fa sustenido embaixo, e o resto sobe.
    daqui, c, solo = onde + 12, cifra(PEDAL), notas(SOLO_DO_PEDAL)
    sobe = trechos(c, 0, 4)
    m.tocar('solo', daqui, solo)
    m.tocar('dobra', daqui, segunda_voz(solo, c))
    m.tocar('baixo', daqui, baixo(sobe, 'X.xxX.xxX.xxX.xx', 28), solta=0.80)
    m.tocar('guitarra', daqui, raizes(sobe, 'X-------X-------', 33), solta=0.95)
    m.tocar('registros', daqui, base(sobe, 54, 5), solta=0.98)
    m.tocar('coro', daqui, base(sobe, 57, 4), solta=0.98)
    m.tocar('cravo', daqui, arpejo(sobe, '0213243524354657', 62), solta=0.95)
    m.crescer('coro', daqui, daqui + 4, -5.0, 1.0)
    m.crescer('registros', daqui, daqui + 4, -5.0, 1.0)
    m.bater('bateria', daqui, dict(K='x...x...x...x...', S='x...x...x...x...', H='x.x.x.x.x.x.x.x.'), pecas, 2)
    m.bater('bateria', daqui + 2, dict(K='x...x...x...x...', S='x.x.x.x.x.x.x.x.'), pecas)
    m.bater('bateria', daqui + 3, ROLA, pecas)
    m.bater('bateria', daqui, PRATO, pecas)
    m.bater('percussao', daqui, dict(fas='X...............' 'X.......X.......' 'X...X...X...X...' 'x.x.x.x.xxxxxxxX'), pecas)
    # Tudo para, duas pancadas, e a escala que cai no refrao.
    batida = 'X...X...........'
    m.bater('bateria', daqui + 4, dict(K=batida, S='X...X.....x.xxxX', C=batida), pecas)
    m.bater('percussao', daqui + 4, dict(fas=batida), pecas)
    ultimo = trechos(cifra('F#7'), 0, 1)
    m.tocar('guitarra', daqui + 4, raizes(ultimo, 'X-..X-..........', 33), solta=0.90)
    m.tocar('baixo', daqui + 4, baixo(ultimo, 'X-..X-..........', 28), solta=0.90)
    m.tocar('registros', daqui + 4, base(ultimo, 54, 5, 'X-..X-..........'), solta=0.90)


def _final(m, onde, pecas):
    c, solo = cifra(FINAL), notas(SOLO_DO_REFRAO, 2)
    solo = trecho(solo, 0, 8)
    m.tocar('solo', onde, solo)
    m.tocar('solo', onde, solo, tom=12, forca=0.5)
    m.tocar('resposta', onde, notas(REFRAO_DAS_BATALHAS))
    m.tocar('metais', onde, notas(REFRAO_DAS_BATALHAS), forca=0.8)

    metade, c2, solo = onde + 8, cifra(FINAL_DAS_BATALHAS), notas(SOLO_DO_FINAL)
    m.tocar('solo', metade, solo)
    m.tocar('solo', metade, solo, tom=-12, forca=0.6)
    m.tocar('dobra', metade + 1, segunda_voz(trecho(solo, 1, 8), a_partir(c2, 1)))
    m.tocar('resposta', metade, notas(TEMA_EMBAIXO))
    m.tocar('metais', metade, notas(TEMA_EMBAIXO), forca=0.8)

    for daqui, acordes in ((onde, c), (metade, c2)):
        m.tocar('registros', daqui, base(acordes, 52, 5), solta=0.98)
        m.tocar('coro', daqui, base(acordes, 54, 5), solta=0.98)
        m.tocar('guitarra', daqui, raizes(acordes, 'X-------x-------', 33), solta=0.95)
        m.tocar('baixo', daqui, baixo(acordes, 'X.xxo.xxX.xxo.x5', 28), solta=0.80)
        m.tocar('arpejo', daqui, arpejo(acordes, '0213243524354657', 62), solta=0.9)
        m.tocar('cravo', daqui, arpejo(acordes, '7.5.6.4.5.3.4.2.', 62), solta=0.95, forca=0.8)
    m.bater('bateria', onde, METRALHA, pecas, 7)
    m.bater('bateria', onde + 7, VIRA, pecas)
    m.bater('bateria', metade, METRALHA, pecas, 6)
    m.bater('bateria', metade + 6, dict(K='x...x...x...x...', S='x..x..x.x..x..x.', C='X.......x.......'), pecas)
    m.bater('bateria', metade + 7, dict(K='x...x...x...x...', S='x.x.x.x.xxxxxxXX', C='X...............'), pecas)
    for compasso in (0, 4, 8, 12):
        m.bater('bateria', onde + compasso, PRATO, pecas)
        m.bater('percussao', onde + compasso, dict(mi='X...............'), pecas)
    m.bater('percussao', metade + 6, dict(fas='X..x..x.X..x..x.' 'X...X...x.x.xxxX'), pecas)


def _ultimo_acorde(m, fim, pecas):
    """Segurado, com o tema no sino, ate a musica recomecar."""
    c = cifra('B')
    for faixa, linha in (('coro', base(c, 54, 5)), ('registros', base(c, 47, 6)), ('cordas', base(c, 59, 4)),
                         ('guitarra', raizes(c, 'X---------------', 33)), ('baixo', baixo(c, 'X---------------', 28)),
                         ('solo', notas('>B6:16')), ('dobra', notas('>F#6:16')), ('resposta', notas('>D#6:16'))):
        m.tocar(faixa, fim, [(p, 18, a, 1.0, l) for p, d, a, f, l in linha])
    m.crescer('baixo', fim, fim + 2, -4.0, -4.0)
    m.tocar('sino', fim, notas(SINO_DO_FIM))
    m.bater('bateria', fim, dict(K='X...............', S='X...............', C='X...............'), pecas)
    m.bater('percussao', fim, dict(si='X.....x...x.....'), pecas)


def acabamento(m, relato=None):
    return acabar(m.mixar(sala=1.5, relato=relato), m.fim, -10.6, CORES, 1.3)
