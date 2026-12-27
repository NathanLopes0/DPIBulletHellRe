"""
A Fase Final da musica da prova final do semestre (musicas/fase_final.py): da queda do jogo ate o break.

O jogo caiu, e o que toca dai em diante e a maquina: nada de guitarra nem de cordas. Ela tem o canto dela, que desce de
degrau em degrau, e o que se copia e cola sobe uma terca menor de cada vez. O tema da INF 216, que e das outras musicas
do jogo, so aparece nos pontos-chave: corrompido, quando o motor diz quem e; no pedaco que o Ctrl+C copia; inteiro,
quando a camera desce e os cubos crescem; aos poucos, no "bool jogando"; e inteiro outra vez no break.

Cada trecho segue os segundos do ato dele (Source/Attacks/MotorDoJogo.h e TruquesDoMotor.h): quem muda um tempo la muda
o relogio do trecho aqui.
"""

import numpy as np

from . import instrumentos as som
from . import maquina, remix, secreta
from .instrumentos import TAXA
from .mesa import Musica
from .partitura import PASSOS, a_partir, alargar, arpejo, baixo, base, cifra, notas, segunda_voz, trechos

# ---- O que os atos dividem ----

DO_CORROMPIDO = 'Dm Dm Fm/Ab Eb | Cm Bdim7'
# O canto da maquina: desce de degrau em degrau, sem nunca saltar a quinta do tema.
CANTO = '''
>F5:2 E5:1 F5:1 r:1 >D5:3 >Ab5:3 G5:1 >G5:2 Eb5:2 |
>Eb5:2 D5:1 Eb5:1 r:1 >C5:3 >F5:3 D5:1 >B4:2 Ab4:2 |
'''
RIFE = '''
>D2:3 >D2:3 >Ab2:2 r:2 >Ab2:2 F2:2 Eb2:2 |
>C2:3 >C2:3 >Eb2:2 r:2 >B1:2 D2:2 F2:2 |
'''
# O tema inteiro, sobre o baixo que desce: re, do sustenido, do, si, si bemol, la.
DO_LAMENTO = 'Dm C#dim7 | Dm/C Bm7b5 | Bb A7'


def _relogio(marcas):
    """[(passos, ate que segundo)]: a duracao de cada semicolcheia, para o que acontece na luta cair numa casa."""
    saida, antes = [], 0.0
    for passos, ate in marcas:
        saida += [(ate - antes) / passos] * passos
        antes = ate
    return saida


def _musica(marcas):
    passos = _relogio(marcas)
    return Musica([(len(passos) / PASSOS, passos)])


def _em(passo):
    """O passo, em compassos: os trechos daqui comecam em qualquer casa."""
    return passo / PASSOS


def _ate(linha, passos):
    """So o que cabe em 'passos': o que passa deles e cortado. Serve para as notas e para os acordes."""
    return [(p, min(d, passos - p), *resto) for p, d, *resto in linha if p < passos]


def _casas(desenho, passos):
    """O desenho da bateria so ate 'passos'."""
    cheio = PASSOS * int(np.ceil(passos / PASSOS))
    return {peca: (casas.replace(' ', '') * passos)[:passos].ljust(cheio, '.') for peca, casas in desenho.items()}


def _fabrica():
    return {'K': (maquina.martelo(), 1.0, 0.0), 'k': (som.bumbo(0.0), 0.75, 0.0), 'S': (maquina.prensa(), 0.95, 0.0),
            's': (maquina.prensa(0.05), 0.50, 0.10), 'H': (maquina.bit(), 0.62, 0.25), 'A': (maquina.bit(True), 0.60,
                                                                                             -0.25),
            'M': (maquina.chapa(610.0), 0.36, -0.45), 'N': (maquina.chapa(1330.0, 0.05), 0.34, 0.45),
            'Z': (maquina.raio(3200.0, 260.0, 0.13), 0.55, -0.35), 'Y': (maquina.raio(2300.0, 150.0, 0.16), 0.62, 0.0),
            'X': (maquina.raio(1500.0, 80.0, 0.20), 0.72, 0.35), 'C': (som.prato(), 0.40, -0.20),
            'T': (som.timpano(55.0), 1.0, 0.0)}


# A batida pesada, na metade do andamento, e a que corre.
PESADA = dict(K='X..x..x...X..x..', S='........X.......', H='x.x.x.x.x.x.x.xx', M='....x.....x.....',
              N='.......x.....x..')
CORRE = dict(K='X..x......X..x..' 'X..x..x...X.....', S='....X.......X...' '....X.......X..o', H='x.xxx.xxx.xxx.xx' * 2,
             N='......x...x...x.' * 2)


def _golpe(m, passo, acorde, chao=50, forca=1.0):
    """A pancada de um ataque: o martelo, a chapa, o chao, e o acorde inteiro na boca dos robos."""
    m.soltar('golpes', passo, som.impacto(), 0.75 * forca)
    m.soltar('golpes', passo, maquina.martelo(), 0.80 * forca)
    m.soltar('golpes', passo, maquina.chapa(300.0, 0.16), 0.45 * forca)
    m.tocar('estala', _em(passo), [(0, 2, a, 1.0, False) for a in acorde.do_chao(chao, 5)], forca=forca, solta=0.90)


# ---- 9. A queda ----

# O motor do jogo mora a um tritono de re.
DO_MOTOR = -6
# Aos 0,6 s o terminal comeca a escrever, uma linha a cada 0,55 s, e aos 5 s o motor acende (MotorDoJogo.h).
NO_TERMINAL = '>D3:8 D3:8 | >Ab3:8 r:8 | >D3:8 D3:8 | >Eb3:8 C#3:8 |'
TEMA_CORROMPIDO = '>D2:3 >A2:3 >Ab2:2 >F2:2 >Ab2:2 >Eb2:3 r:1'
DIGITA = ('t.tut.tuuttut...', 'tututt.u' 't.uttut.', 'u.tutt.u' 'tut.uttu', 'ttut.u..' '........')


def queda():
    m = Musica([(1, 400.0), (4, 240.0 / 1.1), (2, 160.0)])
    pecas, tom = _fabrica(), DO_MOTOR
    m.faixa('fio', None, -25.0, sala=0.25)
    m.faixa('linhas', maquina.fala('uo', 0.12), -21.5, eco=0.30, sala=0.25, corte=(50.0, 2200.0))
    m.faixa('teclas', None, -26.0, sala=0.12)
    m.faixa('erro', remix.bipe, -23.0, eco=0.25, sala=0.20)
    m.faixa('longe', som.sino, -23.0, eco=0.50, sala=0.6)
    m.faixa('monta', maquina.sincrono, -20.0, eco=0.20, sala=0.25, corte=(120.0, 0.0))
    m.faixa('baixo', maquina.mordida(5.33), -14.5)
    m.faixa('enxame', maquina.enxame, -16.5, sala=0.25, corte=(90.0, 5000.0))
    m.faixa('orgao', maquina.tubos, -16.5, sala=0.35, corte=(70.0, 5000.0))
    m.faixa('robos', maquina.robo('uuuuoooaaa', 0.15), -18.5, sala=0.35, corte=(120.0, 0.0))
    m.faixa('bateria', None, -14.5, sala=0.15)
    m.faixa('efeitos', None, -18.0, sala=0.3)

    m.soltar('efeitos', 16, som.desligar(1.0), 0.5)
    m.soltar('fio', 8, maquina.zumbido(float(som.hertz(32)), 4.7))
    # Cada linha do terminal e uma nota do tema corrompido, la no fundo.
    m.tocar('linhas', 1, notas(NO_TERMINAL, tom), solta=0.50)
    teclas = {'t': (remix.tecla(1500.0), 1.0, -0.15), 'u': (remix.tecla(1150.0), 0.9, 0.15)}
    for compasso, linha in enumerate(DIGITA):
        casas = {peca: ''.join('x' if letra == peca else '.' for letra in linha) for peca in teclas}
        m.bater('teclas', 1 + compasso, casas, teclas)
    # Segmentation fault: a segunda linha.
    m.soltar('efeitos', 1 * 16 + 8, som.impacto(), 0.9)
    m.tocar('erro', 1, [(p, 2, a, 1.0, False) for p in (8, 11) for a in (62 + tom, 68 + tom)], solta=0.8)
    m.tocar('longe', 4, notas('>G#5:16'))

    # O motor se monta, de baixo para cima: uma peca de cada vez, pelo acorde que nao descansa em lugar nenhum.
    monta, (_, _, preso) = 5, cifra('Ddim7', tom)[0]
    m.soltar('efeitos', monta * 16, som.impacto(), 1.0)
    m.soltar('efeitos', monta * 16, maquina.ligar(1.5), 0.55)
    m.soltar('efeitos', monta * 16, som.ao_contrario(1.2), 0.8, ate=True)
    subindo = [(k, 1, a, 0.7 + 0.02 * k, False) for k, a in enumerate(preso.do_chao(38, 20)[:14])]
    m.tocar('monta', monta, subindo, solta=0.60)
    for k in range(14):
        m.soltar('efeitos', monta * 16 + k, maquina.chapa(280.0 * 2.0 ** (k / 7.0), 0.05), 0.22 + 0.02 * k)
    m.tocar('robos', monta, base(cifra('Dm', tom), 50, 4), solta=0.98)
    m.tocar('baixo', monta, notas('>D2:14 r:2', tom), solta=0.98)
    m.crescer('robos', monta, monta + 1, -9.0, 0.0)
    m.bater('bateria', monta, dict(K='X...x...x.x.xxxx', X='x...............', T='X.......x...x.x.'), pecas)
    # E diz quem ele e, todo mundo junto: o tema corrompido, com o la bemol e o mi bemol.
    junto = notas(TEMA_CORROMPIDO, tom)
    for faixa, oitava in (('baixo', 0), ('enxame', 12), ('orgao', 24), ('monta', 24)):
        m.tocar(faixa, monta + 1, junto, tom=oitava, solta=0.90)
    m.bater('bateria', monta + 1, dict(K='X..X..X.X.X.X...', S='X..X..X.X.X.X...', C='X...........X...',
                                       M='X..X..X.X.X.X...'),
            pecas)
    m.soltar('efeitos', (monta + 1) * 16, som.impacto(), 0.9)
    m.soltar('efeitos', 7 * 16, som.subida(0.9), 0.7, ate=True)
    return m, -13.0, None


# ---- 10. processarEntrada() ----

# (passos, ate que segundo). O mouse solta as selecoes aos 2,1 e aos 3,7; o direcional mostra tres setas aos 4,4 e as
# aperta aos 5,92, uma parede a cada 0,82; o mouse pega quem joga aos 9,6, copia aos 10,5 e cola aos 11,0, 11,35 e 11,7;
# as selecoes soltam aos 13,7, 15,4, 15,82, 17,3 e 17,72; mais duas colas aos 18,6 e 18,95; e as selecoes aos 21,3,
# 21,72 e 23,3. Aos 24,4 as copias somem; dos 24,8 em diante sao doze colas, uma a cada 0,07; e a fila marcha dos 26,34
# ate o fim, um passo a cada 0,4 (MotorDoJogo::kEventos, TruquesDoMotor::kColadas, kMontaAFila).
DA_ENTRADA = ((20, 2.1), (16, 3.7), (8, 4.4), (18, 5.92), (36, 9.6), (8, 10.5), (4, 11.0), (12, 12.05), (16, 13.7),
              (16, 15.4), (18, 17.3), (4, 17.72), (10, 18.6), (8, 19.3), (20, 21.3), (4, 21.72), (16, 23.3),
              (12, 24.4), (4, 24.8), (12, 25.64), (8, 26.34), (157, 42.0))
MOSTRA, PAREDES, PEGA, COPIA, COLA, IMITAM, COLA_MAIS, MAIS_COPIAS, SOMEM, DOZE, MARCHA = (
    44, 62, 98, 106, 110, 122, 186, 194, 246, 250, 270)
# As copias repetem o que ele acabou de fazer.
O_QUE_ELAS_IMITAM = '''
>D5:1 E5:1 >F5:1 D5:1 >Ab5:2 F5:2 r:8 |
>Bb4:1 C5:1 >Db5:1 Bb4:1 >E5:2 Db5:2 r:8 |
>G5:1 A5:1 >Bb5:1 G5:1 >Db6:2 Bb5:2 r:8 |
>E5:1 F5:1 >G5:1 E5:1 >Bb5:2 G5:2 r:8 |
'''
IMITADO = 'Dm | Bbm | Gm | C#dim7/A'
RIFE_DAS_COPIAS = '''
>D2:3 >D2:3 >Ab2:2 r:2 >Ab2:2 F2:2 Eb2:2 |
>Bb1:3 >Bb1:3 >E2:2 r:2 >E2:2 Db2:2 B1:2 |
>G2:3 >G2:3 >Db3:2 r:2 >Db3:2 Bb2:2 Ab2:2 |
>A2:3 >A2:3 >Bb2:2 r:2 >C#3:2 >E3:2 >G3:2 |
'''
# Com cinco copias, elas ja nao esperam: a mesma frase, uma atras da outra, a cada tempo.
EM_CANONE = '''
>F5:1 G5:1 >Ab5:1 F5:1 >B5:2 Ab5:2 >F5:2 >Ab5:1 G5:1 >F5:2 C5:2 |
>Db5:1 Eb5:1 >E5:1 Db5:1 >G5:2 E5:2 >Db5:2 >E5:1 Eb5:1 >Db5:2 Ab4:2 |
>G5:1 A5:1 >Bb5:1 G5:1 >C#6:2 Bb5:2 >G5:2 >Bb5:1 A5:1 >G5:2 E5:2 |
'''
DO_CANONE = 'Fm | C#m | C#dim7/A'
RIFE_DO_CANONE = '''
>F2:3 >F2:3 >B2:2 r:2 >B2:2 Ab2:2 Gb2:2 |
>Db2:3 >Db2:3 >G2:2 r:2 >G2:2 E2:2 D2:2 |
>A2:3 >A2:3 >Bb2:2 r:2 >C#3:2 >E3:2 >G3:2 |
'''
# A fila marcha como uma procissao: um acorde por passo, o baixo desce de meio em meio tom, e o coro canta uma nota por
# acorde. A cada dois compassos tudo sobe uma terca menor, como o que se copia e cola; a quarta volta chega de novo ao
# comeco, uma oitava acima.
PROCISSAO = 'Dm C#dim7 Dm/C Bm7b5 | Gm/Bb A7 G#dim7 A7sus4'
CORO_DA_FILA = '>F5:4 E5:4 F5:4 D5:4 | >D5:4 E5:4 F5:4 G5:4 |'
SOLOS_DA_FILA = (None, '''
>F5:3 G5:1 >E5:3 F5:1 >F5:3 E5:1 >D5:4 |
>D5:3 E5:1 >E5:3 F5:1 >F5:3 G5:1 >G5:4 |
''', '''
>A5:6 >G5:4 F5:2 >D5:4 |
>F5:6 >E5:4 F5:2 >G5:4 |
''', '''
>F5:2 E5:2 >E5:2 G5:2 >F5:2 D5:2 >D5:2 B4:2 |
>Bb4:2 D5:2 >C#5:2 E5:2 >D5:2 F5:2 >G5:2 A5:2 |
''')


def _colar(m, passo, k, nota, pecas):
    """O Ctrl+V de numero 'k': o mesmo pedaco do tema, na altura dele, com uma voz a mais a cada vez."""
    for faixa in ('aluno', 'copia', 'copia2')[:k + 1]:
        m.tocar(faixa, _em(passo), [(0, 2, nota, 1.0, False), (2, 2, nota + 7, 1.0, False)], solta=0.75)
    m.tocar('enxame', _em(passo), [(0, 4, nota - 12, 1.0, False)], solta=0.80)
    m.tocar('baixo', _em(passo), [(0, 3, nota - 36, 1.0, False)])
    m.soltar('efeitos', passo, maquina.tranca(1500.0), 1.2)
    m.soltar('golpes', passo, maquina.martelo(), 0.9)
    m.soltar('golpes', passo, maquina.chapa(420.0 * 2.0 ** (k / 4.0)), 0.5)


def entrada():
    m, tom = _musica(DA_ENTRADA), DO_MOTOR
    pecas = _fabrica()
    m.faixa('baixo', maquina.mordida(4.9), -14.5, cede=0.25)
    m.faixa('grave', remix.grave, -17.5, cede=0.35)
    m.faixa('fala', maquina.fala('uao', 0.09), -19.0, sala=0.06, cede=0.25, corte=(120.0, 0.0))
    m.faixa('solo', maquina.sincrono, -14.2, eco=0.18, sala=0.12, corte=(150.0, 0.0))
    m.faixa('enxame', maquina.enxame, -19.0, sala=0.20, cede=0.20, corte=(110.0, 4600.0))
    m.faixa('aluno', som.solo_pulso, -15.5, eco=0.20, sala=0.10, corte=(180.0, 0.0))
    m.faixa('copia', som.solo_pulso, -17.0, lado=-0.60, eco=0.10, corte=(260.0, 3800.0))
    m.faixa('copia2', som.solo_pulso, -18.5, lado=0.60, eco=0.10, corte=(260.0, 3800.0))
    m.faixa('bipe', remix.bipe, -17.0, eco=0.35, sala=0.20)
    m.faixa('orgao', maquina.tubos, -17.5, sala=0.25, cede=0.25, corte=(80.0, 5000.0))
    m.faixa('robos', maquina.robo('oeaeaa', 0.205), -18.5, sala=0.25, cede=0.40, corte=(150.0, 0.0))
    m.faixa('estala', maquina.robo('a'), -16.5, sala=0.25, corte=(120.0, 0.0))
    m.faixa('dados', maquina.dado, -20.5, lado=-0.35, eco=0.25, cede=0.20, corte=(300.0, 0.0))
    m.faixa('golpes', None, -15.0, sala=0.25)
    m.faixa('bateria', None, -14.0, sala=0.08)
    m.faixa('efeitos', None, -20.0, sala=0.20)

    # O rife do motor e o tema corrompido. O mouse arrasta, e solta no segundo tempo do compasso.
    c, rife, canto = cifra(DO_CORROMPIDO, tom), notas(RIFE, tom), notas(CANTO, tom)
    corta = notas('>F2:3 >F2:3 >B2:2 r:2 >B2:1 >B2:1', tom, 12)
    pergunta = notas('>Ab5:2 G5:1 Ab5:1 r:1 >F5:3 r:4', tom, 12)
    m.soltar('golpes', 0, som.impacto(), 1.0)
    for faixa in ('baixo', 'grave', 'fala'):
        m.tocar(faixa, 0, rife)
        m.tocar(faixa, 2, corta)
    m.tocar('solo', 0, canto)
    m.tocar('enxame', 0, canto, tom=-12)
    m.tocar('solo', 2, pergunta)
    m.tocar('enxame', 2, pergunta, tom=-12)
    m.tocar('robos', 0, base(c, 52, 4), solta=0.98)
    m.bater('bateria', 0, PESADA, pecas, 2)
    m.bater('bateria', 2, dict(K='X..x..x.........', S='........x.xx....', H='x.x.x.x.........', C='X...............'),
            pecas)
    for solta, acorde in ((20, 'Cm'), (36, 'Fm')):
        m.soltar('efeitos', solta, maquina.arrasta(0.9), 0.9, ate=True)
        _golpe(m, solta, cifra(acorde, tom)[0][2], forca=0.8)

    # O direcional mostra tres setas; respira; e as aperta: uma parede para cada uma, uma terca menor acima da outra.
    for k, nota in enumerate((74, 77, 80)):
        m.tocar('bipe', _em(MOSTRA + 4 * k), [(0, 3, nota + tom, 1.0, False), (0, 2, nota + tom + 12, 0.5, False)],
                solta=0.6)
        m.tocar('grave', _em(MOSTRA + 4 * k), [(0, 2, nota + tom - 36, 1.0, False)], solta=0.8)
    m.soltar('efeitos', PAREDES, som.ao_contrario(0.80), 1.0, ate=True)
    m.soltar('efeitos', MOSTRA + 9, maquina.alarme(62 + tom, 68 + tom, 0.38, 2), 0.35)
    for k, acorde in enumerate(('Dm', 'Fm', 'Abm')):
        passo, (_, _, a) = PAREDES + 8 * k, cifra(acorde, tom)[0]
        _golpe(m, passo, a, 50 + 3 * k)
        m.tocar('baixo', _em(passo), [(0, 6, a.grave(32), 1.0, False)], solta=0.95)
        m.tocar('grave', _em(passo), [(0, 6, a.grave(32), 1.0, False)], solta=0.95)
        m.tocar('orgao', _em(passo), [(0, 6, n, 1.0, False) for n in a.do_chao(44, 4)], solta=0.95)
        m.tocar('solo', _em(passo), [(0, 7, 74 + 3 * k + tom, 1.0, False)])
        m.tocar('dados', _em(passo), [(2 + q, 1, n, 0.9, False) for q, n in enumerate(a.do_chao(62, 6))])
    m.bater('bateria', _em(PAREDES), dict(K='X.....x.X.....x.' 'X.....x.X..x..x.',
                                          S='X...o.o.X...o.o.' 'X...o.o.....X...',
                                          C='X.......X.......' 'X...............',
                                           M='X.....x.X.....x.' 'X.....x.........'), pecas)
    corre = PAREDES + 24
    for faixa in ('baixo', 'grave', 'fala'):
        m.tocar(faixa, _em(corre), notas('>A2:3 >A2:3 >Bb2:2 >C#3:2 >E3:2', tom, 12))
    m.tocar('solo', _em(corre), notas('>Bb5:2 A5:1 G5:1 >E5:2 C#5:2 >Bb4:2 >A4:2', tom, 12))
    m.tocar('robos', _em(corre), base(_ate(cifra('C#dim7/A', tom), 12), 52, 4), solta=0.98)
    m.bater('bateria', _em(PEGA - 4), dict(S='x.xx............', K='x.x.............'), pecas)

    # O mouse pega quem joga: so o tema, limpo, na voz dele. Ctrl+C. E tres Ctrl+V, cada um uma terca menor acima.
    m.soltar('golpes', PEGA, som.impacto(), 0.5)
    m.soltar('efeitos', COPIA, maquina.arrasta(0.9, 20), 1.0, ate=True)
    m.tocar('aluno', _em(PEGA), notas('>D5:3 >A5:3 G5:2', tom, 8))
    m.soltar('efeitos', COPIA, maquina.tranca(), 1.6)
    m.soltar('golpes', COPIA, maquina.martelo(), 0.7)
    m.tocar('bipe', _em(COPIA), [(0, 1, 86 + tom, 0.9, False), (2, 1, 86 + tom, 0.6, False)], solta=0.5)
    m.soltar('golpes', COLA, som.ao_contrario(0.45), 0.6, ate=True)
    for k in range(3):
        _colar(m, COLA + 4 * k, k, 74 + 3 * k + tom, pecas)
    m.bater('bateria', _em(COLA + 8), dict(s='x.xx............'), pecas)

    # As copias refazem o caminho de quem joga: a frase dele, e elas atras, uma de cada lado.
    c, frase = cifra(IMITADO, tom), notas(O_QUE_ELAS_IMITAM, tom)
    m.tocar('solo', _em(IMITAM), frase)
    m.tocar('enxame', _em(IMITAM), frase, tom=-12)
    m.tocar('copia', _em(IMITAM + 8), frase)
    m.tocar('copia2', _em(IMITAM + 12), [(p, d, a, f, l) for p, d, a, f, l in frase if p % PASSOS < 4], solta=0.6)
    for faixa in ('baixo', 'grave', 'fala'):
        m.tocar(faixa, _em(IMITAM), notas(RIFE_DAS_COPIAS, tom))
    m.tocar('robos', _em(IMITAM), base(c, 52, 4, 'x-----x---x-x---'), solta=0.90)
    m.tocar('orgao', _em(IMITAM), base(c, 44, 3, '....x.......x...'), solta=0.60)
    m.tocar('dados', _em(IMITAM), arpejo(c, '0.2.4.1.3.5.2.4.', 62))
    m.bater('bateria', _em(IMITAM), CORRE, pecas, 2)
    m.bater('bateria', _em(IMITAM), dict(C='X...............' '................'), pecas, 2)
    for solta, acorde in ((138, 'Bbm'), (154, 'Gm'), (158, 'Gm'), (172, 'A7'), (176, 'A7')):
        m.soltar('efeitos', solta, maquina.arrasta(0.42 if solta in (158, 176) else 0.9), 0.8, ate=True)
        _golpe(m, solta, cifra(acorde, tom)[0][2], forca=0.7)

    # Mais dois Ctrl+V, do mesmo pedaco; e as cinco copias atras dele, uma a cada tempo, cada uma num canto.
    for k in range(3, 5):
        _colar(m, COLA_MAIS + 4 * (k - 3), k, 74 + 3 * k + tom, pecas)
    c, frase = cifra(DO_CANONE, tom), notas(EM_CANONE, tom)
    for faixa, atraso in (('solo', 0), ('copia', 4), ('copia2', 8), ('aluno', 12)):
        m.tocar(faixa, _em(MAIS_COPIAS + atraso), _ate(frase, 48 - atraso), solta=0.80)
    m.tocar('enxame', _em(MAIS_COPIAS), frase, tom=-12)
    for faixa in ('baixo', 'grave', 'fala'):
        m.tocar(faixa, _em(MAIS_COPIAS), notas(RIFE_DO_CANONE, tom))
    m.tocar('robos', _em(MAIS_COPIAS), base(c, 52, 4, 'x-----x---x-x---'), solta=0.90)
    m.tocar('dados', _em(MAIS_COPIAS), arpejo(c, '0213243524354657', 62))
    m.bater('bateria', _em(MAIS_COPIAS), dict(K='X..x..x...X..x..', S='....X.......X..o', H='xxxxxxxxxxxxxxxx',
                                             C='X...............', N='......x...x...x.'), pecas, 3)
    for solta, acorde in ((214, 'C#m'), (218, 'C#m'), (234, 'A7')):
        m.soltar('efeitos', solta, maquina.arrasta(0.42 if solta == 218 else 0.9), 0.8, ate=True)
        _golpe(m, solta, cifra(acorde, tom)[0][2], forca=0.7)
    m.bater('bateria', _em(SOMEM - 4), dict(S='xxXX............', K='x.x.............'), pecas)
    # As copias somem, e sobra um buraco.
    m.soltar('golpes', SOMEM, som.impacto(), 0.8)
    m.soltar('efeitos', SOMEM, som.desligar(0.45), 0.9)

    # Ctrl+V doze vezes: doze semitons, um para cada copia da fila.
    doze = [(k, 1, 62 + k + tom, 0.75 + 0.02 * k, False) for k in range(12)]
    m.tocar('solo', _em(DOZE), doze, solta=0.80)
    m.tocar('copia', _em(DOZE), doze, tom=12, solta=0.70)
    m.tocar('enxame', _em(DOZE), doze, tom=-12, solta=0.80)
    m.bater('bateria', _em(DOZE), dict(k='xxxxxxxxxxxx....', s='ooooxxxxXXXX....', N='xxxxxxxxxxxx....'), pecas)
    _golpe(m, DOZE + 12, cifra('Dm', tom)[0][2])
    m.soltar('efeitos', MARCHA, som.ao_contrario(0.65), 1.0, ate=True)

    # A procissao, quatro vezes: so o coro; o solo; as copias que respondem; e a ultima correndo, com o passo dobrado.
    dobrada = dict(K='X.x.X.x.X.x.X.x.', S='....X.......X..x', M='x.x.x.x.x.x.x.x.', H='xxxxxxxxxxxxxxxx',
                   C='X...............')
    for vez, solo in enumerate(SOLOS_DA_FILA):
        aqui, acima = _em(MARCHA + 32 * vez), tom + 3 * vez
        c, coro = cifra(PROCISSAO, acima), notas(CORO_DA_FILA, acima)
        corre = vez == 3
        m.soltar('golpes', MARCHA + 32 * vez, som.impacto(), 1.0 if vez in (0, 3) else 0.7)
        m.tocar('enxame', aqui, coro, tom=-12, solta=0.90)
        m.tocar('robos', aqui, base(c, 56 if vez < 2 else 50, 4), solta=0.95)
        m.tocar('orgao', aqui, base(c, 50 if vez < 2 else 44, 4, 'X.x.' if corre else 'X--.'), solta=0.90)
        for faixa in ('baixo', 'grave', 'fala'):
            m.tocar(faixa, aqui, baixo(c, 'X.x.' if corre else 'X--.', 32), solta=0.90)
        if solo:
            m.tocar('solo', aqui, notas(solo, acima), solta=0.95)
        if vez == 2:
            # As copias repetem o coro meio tempo depois, uma de cada lado.
            for faixa, atraso in (('copia', 2), ('copia2', 3)):
                m.tocar(faixa, _em(MARCHA + 32 * vez + atraso), _ate(coro, 32 - atraso), solta=0.40)
        if vez:
            m.tocar('dados', aqui, arpejo(c, '0213' if vez > 1 else '0.2.', 62))
        if corre:
            m.bater('bateria', aqui, dobrada, pecas)
            m.bater('bateria', aqui + 1, dict(dobrada, S='....X...X.x.xxXX', X='........x...x...',
                                              Y='..........x...x.'), pecas)
        else:
            m.bater('bateria', aqui, dict(K='X...X...X...X...', S='....o.......X...', M='x...x...x...x...',
                                          H='..x...x...x...x.' if vez < 2 else 'x.x.x.x.x.x.x.x.',
                                          Z='......o.......o.', C='X...............' if vez else '................'),
                    pecas, 2)
    # Quem ainda esta de pe atira tudo o que tem: o acorde que so descansa no ato seguinte.
    fim = MARCHA + 128
    c = _ate(cifra('Dm Bb | C7', tom), 29)
    m.soltar('golpes', fim, som.impacto(), 1.0)
    _golpe(m, fim, c[0][2])
    _golpe(m, fim + 8, c[1][2])
    escada = (0, 4, 7, 10, 12, 10, 7, 4, 7, 10)
    corrida = [(16 + k, 1, 72 + tom + a, 0.8 + 0.02 * k, False) for k, a in enumerate(escada)]
    m.tocar('solo', _em(fim), notas('>D6:3 >A5:3 F5:2 >Bb5:3 >F5:3 D5:2', tom) + corrida, solta=0.92)
    m.tocar('orgao', _em(fim), base(c, 45, 5), solta=0.95)
    m.tocar('robos', _em(fim), base(c, 52, 5), solta=0.95)
    m.tocar('baixo', _em(fim), baixo(c, 'X--x--x-', 32))
    m.tocar('grave', _em(fim), baixo(c, 'X-------', 32), solta=0.95)
    m.bater('bateria', _em(fim), dict(K='X..x..x.X..x..x.', S='....X.......X...', H='xxxxxxxxxxxxxxxx',
                                      C='X.......X.......'), pecas)
    m.bater('bateria', _em(fim + 16), dict(K='X...x...x.x.x...', S='....x.x.xxxxX...', H='xxxxxxxxxxxxx...',
                                           C='X...............'), pecas)
    m.soltar('efeitos', fim + 29, som.ao_contrario(0.60), 1.0, ate=True)

    def defeitos(x):
        # O rife engasga antes das setas; as copias, no fim de alguns compassos; e a fila, antes de correr.
        maquina.gaguejar(x, m, 40, 42, 1)
        maquina.gaguejar(x, m, 42, 44, 0.5)
        maquina.fatiar(x, m, IMITAM + 16, '-----------b89ab')
        maquina.fatiar(x, m, IMITAM + 32, '------------cc.c')
        maquina.gaguejar(x, m, IMITAM + 60, IMITAM + 64, 0.5)
        maquina.fatiar(x, m, MAIS_COPIAS + 32, '-----------b89ab')
        maquina.fatiar(x, m, MARCHA + 80, '------------ccde', '..............<.')
    return m, -10.6, defeitos


# ---- 11. atualizar(dt) ----

# Os passos do motor (MotorDoJogo.h: EntrePassos, kPicos, kTravado): nada na tela anda entre um e o outro, e a musica
# tambem nao. Cada passo e uma colcheia, e eles vao de 79 a 120 batidas por minuto.
PASSO_LENTO, PASSO_RAPIDO, PICOS, TRAVADO, DURA_O_ATO = 0.38, 0.25, (6.5, 18.0, 29.5), 1.05, 42.0
PRIMEIRO_PASSO = 0.5
ENTRA_O_PROFESSOR = 0.9   # TruquesDoMotor::kEntraOProfessor: arrastado, desde o pico
SI_MENOR = -3


def passos_do_motor():
    """Os instantes dos passos, em segundos desde o comeco do ato: uma lista para cada trecho entre dois picos."""
    trechos_dele, agora, picos = [[]], PRIMEIRO_PASSO, list(PICOS)
    while agora < DURA_O_ATO - 0.05:
        if picos and agora >= picos[0]:
            agora = picos.pop(0) + TRAVADO
            trechos_dele.append([])
        trechos_dele[-1].append(agora)
        agora += PASSO_LENTO + (PASSO_RAPIDO - PASSO_LENTO) * agora / DURA_O_ATO
    return trechos_dele


def _com_a_trava(instantes):
    """Quantos compassos leva um trecho, dois passos por tempo: o pico corta o ultimo, e o que falta dele e a trava."""
    return 2 * len(instantes) // PASSOS + 1


def _semicolcheias(trechos_dele):
    """A duracao de cada semicolcheia do ato: duas por passo, e as da trava."""
    saida = [PRIMEIRO_PASSO / PASSOS] * PASSOS
    fins = list(PICOS) + [DURA_O_ATO]
    for k, instantes in enumerate(trechos_dele):
        for de, ate in zip(instantes, instantes[1:] + [fins[k]]):
            saida += [(ate - de) / 2.0] * 2
        if k < len(PICOS):
            faltam = PASSOS * _com_a_trava(instantes) - 2 * len(instantes)
            saida += [TRAVADO / faltam] * faltam
    return saida


# (os acordes, o que canta quem chega, o que canta a maquina), de pico a pico. No primeiro so ha a maquina, e ela so
# sabe contar: um pendulo de duas notas. Cada professor que o mouse traz chega com uma frase dele: o primeiro canta
# sozinho, o segundo pergunta e a maquina responde, e o terceiro segura as notas longas em cima da corrida dela.
EM_PASSOS = (
    ('Dm Dm Fm/Ab Eb | Cm Bdim7 | Dm', '', '''
>D4:2 F4:2 >D4:2 F4:2 >F4:2 Ab4:2 >Eb4:2 G4:2 |
>C4:2 Eb4:2 >C4:2 Eb4:2 >B3:2 D4:2 >F4:2 Ab4:2 |
>D5:2 r:14 |
'''),
    ('Dm C#dim7 | Dm/C Bm7b5 | Bb Gm | A7sus4 A7', '''
>A5:4 >F5:2 D5:2 >E5:4 >G5:2 E5:2 |
>F5:4 >E5:2 F5:2 >D5:6 A4:2 |
>D5:2 F5:2 >Bb5:4 >G5:2 Bb5:2 >D6:4 |
>D6:4 >E6:2 D6:2 >C#6:4 >A5:2 r:2 |
''', ''),
    ('Fm Bbm/Db | Ebm Edim7 | Fm/Ab Abm/Eb | Bbm C7 | Fm', '''
>F5:2 G5:2 >Ab5:4 r:8 |
>Gb5:2 Ab5:2 >Bb5:4 r:8 |
>Ab5:2 Bb5:2 >C6:4 r:8 |
>Db6:2 C6:2 >Ab5:4 r:8 |
>F5:6 r:10 |
''', '''
r:8 >Ab5:2 F5:2 >Db5:4 |
r:8 >Bb5:2 G5:2 >E5:4 |
r:8 >B5:2 Ab5:2 >Eb5:4 |
r:8 >C6:2 Bb5:2 >G5:2 E5:2 |
>F5:6 r:10 |
'''),
    ('Dm Bbm | Gm A7 | Dm/F Abdim7 | Gm/Bb A7 | Bb Bdim7 | Eb7', '''
>D6:8 >Db6:8 |
>Bb5:8 >A5:8 |
>A5:8 >Ab5:8 |
>G5:8 >C#6:8 |
>D6:8 >D6:4 >F6:4 |
>Eb6:16 |
''', '''
>D4:2 F4:2 >A4:2 F4:2 >Bb4:2 F4:2 >Db5:2 Bb4:2 |
>D5:2 Bb4:2 >G4:2 Bb4:2 >C#5:2 A4:2 >E4:2 A4:2 |
>F4:2 A4:2 >D5:2 A4:2 >B4:2 Ab4:2 >F4:2 Ab4:2 |
>G4:2 Bb4:2 >D5:2 Bb4:2 >C#5:2 E5:2 >C#5:2 A4:2 |
>F4:2 Bb4:2 >D5:2 Bb4:2 >F5:2 D5:2 >B4:2 Ab4:2 |
>Bb4:2 Db5:2 >Eb5:2 r:10 |
'''))


def atualizacao():
    trechos_dele, tom = passos_do_motor(), SI_MENOR
    semis = _semicolcheias(trechos_dele)
    m = Musica([(len(semis) / PASSOS, semis)])
    pecas = _fabrica()
    m.faixa('passos', None, -20.0, sala=0.10)
    m.faixa('chip', som.solo_pulso, -15.5, eco=0.10, corte=(150.0, 0.0))
    m.faixa('solo', maquina.sincrono, -15.0, eco=0.12, sala=0.10, corte=(150.0, 0.0))
    m.faixa('professor', som.solo_fm, -13.8, eco=0.15, sala=0.15, corte=(150.0, 0.0))
    m.faixa('enxame', maquina.enxame, -18.5, sala=0.20, corte=(100.0, 4600.0))
    m.faixa('baixo', maquina.mordida(7.0), -15.5, cede=0.20)
    m.faixa('grave', remix.grave, -17.5, cede=0.30)
    m.faixa('orgao', maquina.tubos, -18.0, sala=0.25, cede=0.20, corte=(80.0, 5000.0))
    m.faixa('robos', maquina.robo('auaia', 0.15), -18.0, sala=0.25, cede=0.30, corte=(150.0, 0.0))
    m.faixa('estala', maquina.robo('a'), -17.0, sala=0.25, corte=(120.0, 0.0))
    m.faixa('dados', maquina.dado, -20.0, lado=-0.40, eco=0.15, corte=(300.0, 0.0))
    m.faixa('golpes', None, -15.0, sala=0.25)
    m.faixa('bateria', None, -14.0, sala=0.08)
    m.faixa('efeitos', None, -19.0, sala=0.25)

    m.soltar('golpes', 0, som.impacto(), 1.0)
    m.tocar('grave', 0, [(0, 14, 38 + tom, 1.0, False)], solta=0.9)
    ponteiro = {'t': (som.relogio(1450.0), 1.0, -0.15), 'u': (som.relogio(1080.0), 1.0, 0.15)}
    partes = [1]
    for instantes in trechos_dele:
        partes.append(partes[-1] + _com_a_trava(instantes))
    for k, (acordes, de_quem_chega, da_maquina) in enumerate(EM_PASSOS):
        parte, quantos = partes[k], 2 * len(trechos_dele[k])
        # So ate a trava: o que ela corta nao soa.
        inteiro = cifra(acordes, tom)
        c = _ate(inteiro, quantos)
        chega, conta = (_ate(notas(texto, tom), quantos) if texto else [] for texto in (de_quem_chega, da_maquina))

        def bate(faixa, desenho, amostras):
            m.bater(faixa, parte, _casas(desenho, quantos), amostras)

        # Um passo, uma prensada: o ponteiro, a chapa e o bumbo.
        bate('passos', dict(t='x...x...x...x...', u='..x...x...x...x.'), ponteiro)
        bate('bateria', dict(K='X...X...X...X...', M='o.o.o.o.o.o.o.o.'), pecas)
        m.tocar('baixo', parte, baixo(c, 'X.o.X.o.X.o.X.o.', 31), solta=0.70)
        if k == 0:
            m.tocar('chip', parte, conta, solta=0.55)
            m.tocar('enxame', parte, conta, tom=-12, solta=0.55)
            m.tocar('grave', parte, baixo(c, 'X---X---X---X---', 31), solta=0.60)
            m.tocar('robos', parte, base(c, 50, 4, 'x...x...x...x...'), solta=0.45, forca=0.8)
            continue
        m.tocar('grave', parte, baixo(c, 'X-------X-------', 31), solta=0.95)
        m.tocar('orgao', parte, base(c, 50, 4, 'X.x.X.x.X.x.X.x.'), solta=0.70)
        m.tocar('professor', parte, chega, solta=0.80)
        if k == 1:
            m.tocar('enxame', parte, segunda_voz(chega, inteiro), solta=0.65)
            m.tocar('chip', parte, arpejo(c, '0.1.0.1.0.2.1.2.', 57), solta=0.45, forca=0.7)
            bate('bateria', dict(S='....X.......X...', H='..x...x...x...x.'), pecas)
        if k >= 2:
            m.tocar('solo', parte, conta, solta=0.66)
            m.tocar('chip', parte, conta, tom=-12 if k == 2 else 12, solta=0.55, forca=1.0 if k == 2 else 0.6)
            m.tocar('enxame', parte, sorted(segunda_voz(chega, inteiro) + (conta if k == 2 else [])), solta=0.65)
            m.tocar('robos', parte, base(c, 53, 4), solta=0.95)
            m.tocar('dados', parte, arpejo(c, '0213243524354657', 58), solta=0.85)
            bate('bateria', dict(S='....X.......X...', H='x.x.x.x.x.x.x.x.', N='......x.......x.'), pecas)
        if k == 3:
            m.bater('bateria', parte + 4, dict(S='........x.x.xxXX', X='........x...x...', Y='..........x...x.'), pecas)
        # O passo que vale tres: a pancada de quando o jogo destrava, com o professor ja no campo.
        m.soltar('golpes', parte * 16, som.impacto(), 1.0)
        _golpe(m, parte * 16, c[0][2])
        for compasso in range(0, _com_a_trava(trechos_dele[k]), 2):
            m.bater('bateria', parte + compasso, dict(C='X...............'), pecas)

    # O mouse arrasta o professor para dentro, e o solta.
    for k, pico in enumerate(PICOS):
        trava = partes[k] + _em(2 * len(trechos_dele[k]))
        cabem = PASSOS * (partes[k + 1] - partes[k]) - 2 * len(trechos_dele[k])
        chega = trava * PASSOS + cabem * ENTRA_O_PROFESSOR / TRAVADO
        m.soltar('efeitos', chega, maquina.arrasta(ENTRA_O_PROFESSOR, 24, 380.0, 2100.0), 1.1, ate=True)
        m.soltar('efeitos', chega, maquina.tranca(900.0), 1.5)

    def defeitos(x):
        # O pico: o ultimo passo se repete, cada vez mais curto, ate o jogo destravar; no terceiro, subindo. No do meio
        # o tempo anda para tras, e a fita volta. E o mouse, que nao trava com o jogo, segue tocando por cima.
        for k, (pico, instantes) in enumerate(zip(PICOS, trechos_dele)):
            passo = instantes[-1] - instantes[-2]
            onde, pedacos = instantes[-2], [passo / 2] * 2 + [passo / 4] * 4 + [passo / 8]
            preso = (remix.presa(x, onde, ENTRA_O_PROFESSOR, pedacos) if k == 0 else
                     maquina.rebobinar(x, pico, ENTRA_O_PROFESSOR, 3.5) if k == 1 else
                     maquina.presa_que_sobe(x, onde, ENTRA_O_PROFESSOR, pedacos, 7.0))
            preso = preso * np.linspace(0.70, 0.95, len(preso), dtype=np.float32)[:, None]
            mouse = maquina.so_a_faixa(m, 'efeitos', pico, len(preso), 0.55 * remix._forca(preso))
            silencio = np.zeros((int((TRAVADO - ENTRA_O_PROFESSOR) * TAXA), 2), dtype=np.float32)
            remix.colar(x, int(round(pico * TAXA)), np.concatenate([preso + mouse, silencio]))
    return m, -11.0, defeitos


# ---- 12. desenhar() ----

# (passos, ate que segundo). No escuro, um compasso por varredura da tela (kVarredura, 2,3 s); aos 9,2 a luz volta, e o
# campo fica vazio; a tela tomba dos 10,0 aos 11,1, e dai vem uma parede de cubos a cada 1,25 s, meio compasso; aos 17,0
# a camera desce, e na parede seguinte o tema entra; a tela se levanta dos 24,0 aos 25,1; ele a pega aos 25,0, e a
# inclina dos 26,3, dos 29,6 e dos 32,4 em diante; a volta inteira vai dos 35,2 aos 39,4, com a tela de lado aos 36,6,
# de cabeca para baixo aos 37,35 e do outro lado aos 38,0; e ele a devolve dos 40,4 aos 41,2 (TruquesDoMotor.h).
VARREDURA = 2.3
DO_DESENHO = ((64, 4 * VARREDURA), (6, 10.0), (12, 11.1), (80, 23.6), (3, 24.0), (10, 25.0), (7, 25.9), (4, 26.3),
              (24, 29.6), (24, 32.4), (24, 35.2), (14, 36.6), (8, 37.35), (7, 38.0), (14, 39.4), (10, 40.4), (8, 41.2),
              (8, 42.0))
TOMBA, CUBOS, CRESCEM, SEGURA, LEVANTA, NAS_MAOS, ESPERA, INCLINA, GIRA, PARA, DEVOLVE, SOLTA = (
    70, 82, 122, 162, 165, 175, 182, 186, 258, 301, 311, 319)
FA_MENOR = 3
DO_ESCURO = 'Dm C#dim7 | Dm/C Bm7b5 | Bb Gm | A7sus4 A7'
SINOS_DO_ESCURO = '>F5:8 >E5:8 | >D5:8 >F5:8 | >D5:8 >Bb4:8 | >E5:8 >C#5:8 |'
# As paredes: o baixo parado no re, os acordes subindo, e o solo que responde a cada uma, sempre mais alto. Quando a
# camera desce, o la chama o tema.
DAS_PAREDES = 'Dm Eb/D | Gm/D C#dim7/D | A7'
RESPOSTA_AS_PAREDES = '''
r:3 >F5:1 >E5:2 >F5:2 r:3 >G5:1 >F5:2 >G5:2 |
r:3 >Bb5:1 >A5:2 >Bb5:2 r:3 >C#6:1 >Bb5:2 >C#6:2 |
>E6:2 >C#6:2 >A5:1 G5:1 E5:1 C#5:1 r:8 |
'''
FIM_DAS_PAREDES = '>F5:3 >D5:1 >E5:2 >C#5:2'
# O que o gigante diz com a tela nas maos, a cada lado para que ela pende.
NAS_MAOS_DELE = (('Dm', '>D3:4 >Eb3:2 >D3:6'), ('Bbm', '>Bb2:4 >B2:2 >Bb2:6'), ('F#m', '>F#3:4 >G3:2 >F#3:6'))


def desenho():
    m, tom = _musica(DO_DESENHO), FA_MENOR
    pecas = _fabrica()
    m.faixa('fio', None, -26.0, sala=0.4)
    m.faixa('longe', som.sino, -17.5, eco=0.45, sala=0.6)
    m.faixa('varre', None, -23.0, sala=0.3)
    m.faixa('fundo', maquina.tubos, -20.0, sala=0.5, corte=(60.0, 1400.0))
    m.faixa('solo', maquina.sincrono, -16.2, eco=0.15, sala=0.25, corte=(150.0, 0.0))
    m.faixa('enxame', maquina.enxame, -15.0, sala=0.30, corte=(100.0, 4600.0))
    m.faixa('orgao', maquina.tubos, -16.5, sala=0.40, cede=0.20, corte=(80.0, 5200.0))
    m.faixa('toca', maquina.tubos, -18.5, lado=-0.25, sala=0.35, cede=0.20, corte=(200.0, 5200.0))
    m.faixa('robos', maquina.robo('eea', 0.42), -17.5, sala=0.45, cede=0.25, corte=(130.0, 0.0))
    m.faixa('estala', maquina.robo('a'), -17.5, sala=0.35, corte=(120.0, 0.0))
    m.faixa('baixo', maquina.mordida(3.2), -15.0, cede=0.25)
    m.faixa('grave', remix.grave, -16.5, cede=0.30)
    m.faixa('gigante', maquina.fala('uoau', 0.14), -15.0, sala=0.20, corte=(45.0, 0.0))
    m.faixa('jogo', som.solo_pulso, -17.0, corte=(420.0, 3600.0))
    m.faixa('jogo2', som.arpejo(0.25), -20.0, corte=(420.0, 3600.0))
    m.faixa('dados', maquina.dado, -22.0, lado=0.40, eco=0.30, sala=0.30, corte=(300.0, 0.0))
    m.faixa('golpes', None, -14.5, sala=0.35)
    m.faixa('bateria', None, -14.5, sala=0.20)
    m.faixa('percussao', None, -19.0, sala=0.35)
    m.faixa('efeitos', None, -20.0, sala=0.3)

    # A tela por desenhar: uns sinos longe, o baixo que desce, e a varredura que passa, uma por compasso.
    c = cifra(DO_ESCURO, tom)
    m.soltar('golpes', 0, som.impacto(), 0.9)
    m.soltar('efeitos', 0, som.desligar(0.8), 0.5)
    m.soltar('fio', 0, maquina.zumbido(float(som.hertz(41)), 9.2))
    desce = som.subida(2.0, 400.0, 6000.0)[::-1]
    for compasso in range(4):
        m.soltar('varre', compasso * 16, desce, 0.8 + 0.1 * compasso)
    m.tocar('longe', 0, notas(SINOS_DO_ESCURO, tom))
    m.tocar('fundo', 0, base(c, 46, 3), solta=1.0)
    m.tocar('grave', 0, baixo(c, 'X-------X-------', 29), solta=0.95)
    m.crescer('fundo', 0, 4, -7.0, 0.0)
    m.tocar('gigante', 1, baixo(trechos(a_partir(c, 1), 0, 3), 'X-------........', 41), solta=0.95)
    m.tocar('dados', 1, arpejo(trechos(a_partir(c, 1), 0, 3), '..7...5.....6...', 62), forca=0.8)
    m.bater('percussao', 0, dict(T='X..x............'), {'T': (som.timpano(43.65), 1.0, 0.0)}, 4)
    # A luz volta, e nao ha nada no campo: so o que vem vindo.
    m.soltar('efeitos', TOMBA, som.ao_contrario(0.75), 1.0, ate=True)

    # Ela tomba: a nota de cima, e tudo escorrega para o fundo.
    a7 = cifra('C#dim7/A', tom)
    m.soltar('golpes', TOMBA, som.impacto(), 0.8)
    for faixa, linha in (('robos', base(a7, 52, 5)), ('orgao', base(a7, 50, 4)), ('solo', notas('>A5:16', tom)),
                         ('gigante', baixo(a7, 'X---------------', 41))):
        m.tocar(faixa, _em(TOMBA), _ate(linha, CUBOS - TOMBA), solta=1.0)
    m.bater('percussao', _em(TOMBA), dict(T='X..x..x.xxXX....'), pecas)
    m.bater('bateria', _em(TOMBA), dict(Z='...x............', Y='......x.........', X='.........x......'), pecas)
    m.soltar('efeitos', CUBOS, som.ao_contrario(0.8), 0.9, ate=True)

    # As paredes de cubos, uma pancada para cada uma. Ate a quinta, o acorde sobe em cima do mesmo baixo.
    corrido = '0123432101234321'

    def paredes(passo, linha, toque):
        for faixa, chao, quantas in (('orgao', 45, 5), ('robos', 52, 5)):
            m.tocar(faixa, _em(passo), base(linha, chao, quantas), solta=0.98)
        dobro = [(2 * p, 2 * d, a) for p, d, a in linha]
        m.tocar('toca', _em(passo), alargar(arpejo(dobro, corrido, 62), 0.5), solta=0.85)
        m.tocar('baixo', _em(passo), baixo(linha, toque, 29))
        m.tocar('grave', _em(passo), baixo(linha, 'X-------X-------', 29), solta=0.95)

    sobem = _ate(cifra(DAS_PAREDES, tom), CRESCEM - CUBOS)
    paredes(CUBOS, sobem, 'X--x--x-X--x--x-')
    resposta = notas(RESPOSTA_AS_PAREDES, tom)
    m.tocar('solo', _em(CUBOS), resposta, solta=0.90)
    m.tocar('enxame', _em(CUBOS), resposta, tom=-12, solta=0.90)
    for k, (passo, _, acorde) in enumerate(sobem):
        _golpe(m, CUBOS + passo, acorde, forca=0.85 + 0.05 * k)
    m.bater('bateria', _em(CUBOS), dict(K='X.....x.X.....x.', S='....X.......X...', H='x.x.x.x.x.x.x.x.',
                                        M='x.......x.......'), pecas, 2)
    m.bater('bateria', _em(CUBOS + 32), dict(K='X.x.X.xx........', S='....X.xX........', H='xxxxxxxx........'), pecas)
    m.soltar('efeitos', CRESCEM, som.ao_contrario(0.9), 1.0, ate=True)

    # A camera desce, os cubos crescem: e aqui que o tema volta inteiro, com o baixo que desce de meio em meio tom.
    c, tema = trechos(cifra(DO_LAMENTO, tom), 0, 2), notas(secreta.TEMA, tom)
    c += [(32 + 4 * k, 4, a) for k, (_, _, a) in enumerate(cifra('Bb A7', tom))]
    tema += [(32 + p, d, *resto) for p, d, *resto in notas(FIM_DAS_PAREDES, tom, 8)]
    paredes(CRESCEM, c, 'X--x--x-X--x--x-')
    m.tocar('solo', _em(CRESCEM), tema, solta=0.95)
    m.tocar('enxame', _em(CRESCEM), tema, tom=-12, solta=0.95)
    m.tocar('longe', _em(CRESCEM), tema, tom=12, forca=0.6)
    for k in range(5):
        _golpe(m, CRESCEM + 8 * k, c[min(k, len(c) - 1)][2])
    m.bater('bateria', _em(CRESCEM), dict(K='X..x..x.X.x...x.', S='....X.......X...', H='xxxxxxxxxxxxxxxx',
                                          C='X...............', M='x.......x.......'), pecas, 2)
    m.bater('bateria', _em(CRESCEM + 32), dict(K='X..xX.x.........', S='....X.xx........', H='xxxxxxxx........',
                                               C='X...............'), pecas)
    _golpe(m, SEGURA, a7[0][2])

    # Ela se levanta: o som volta para cima junto. E ele a pega: tudo o que tocava cabe numa caixinha.
    sobe = _ate(a7 + [(16, 1, a7[0][2])], ESPERA - LEVANTA)
    m.tocar('orgao', _em(LEVANTA), base(sobe, 45, 5), solta=1.0)
    m.tocar('robos', _em(LEVANTA), base(sobe, 52, 5), solta=1.0)
    m.tocar('solo', _em(LEVANTA), notas('>E4:2 >G4:2 >Bb4:2 >C#5:2 >E5:2 >G5:7', tom, 17), solta=0.95)
    m.tocar('baixo', _em(LEVANTA), baixo(_ate(sobe, 10), 'X.x.X.x.xx', 29))
    m.bater('bateria', _em(LEVANTA), dict(K='X...X...x.......', S='x.x.x.xxXX......', C='..........X.....'), pecas)
    m.soltar('efeitos', NAS_MAOS, som.subida(0.95), 0.6, ate=True)
    m.bater('bateria', _em(ESPERA), dict(s='x.xx............'), pecas)

    # Nas maos dele: o jogo, pequeno, escorre para o lado de baixo, e o gigante fala. Tres vezes, cada uma em outro tom.
    for vez, (nome, diz) in enumerate(NAS_MAOS_DELE):
        passo, (_, _, acorde) = INCLINA + 24 * vez, cifra(nome, tom)[0]
        cai = acorde.do_chao(56, 9)[::-1]
        m.tocar('jogo', _em(passo), [(k, 1, cai[k % 8], 0.75 if k % 8 else 0.95, False) for k in range(24)], solta=0.75)
        m.tocar('jogo2', _em(passo), [(k, 1, cai[(k + 2) % 8] + 12, 0.7, False) for k in range(24)], solta=0.75)
        m.tocar('gigante', _em(passo), notas(diz, tom, 12), solta=0.95)
        m.tocar('grave', _em(passo), [(8 * k, 7, acorde.grave(29), 1.0 - 0.1 * (k % 2), False) for k in range(3)])
        _golpe(m, passo, acorde, forca=0.8 + 0.1 * vez)
        m.bater('bateria', _em(passo), _casas(dict(K='X.......X..x....', S='........X.......', H='..x...x...x...x.',
                                                   N='....x.......x...'), 24), pecas)
        m.bater('percussao', _em(passo), _casas(dict(T='X.....x.X.......'), 24), pecas)
        if vez == 2:
            m.tocar('robos', _em(passo), [(0, 24, n, 0.9, False) for n in acorde.do_chao(52, 4)], solta=0.98)
            m.bater('bateria', _em(passo + 16), dict(S='....x.xx........', M='x.x.x.x.........'), pecas)

    # A volta inteira, um acorde para cada quarto dela: ele cai sem nunca chegar ao chao - a escada desce, e uma oitava
    # entra em cima enquanto outra some.
    passo = GIRA
    for quarto, (nome, dura) in enumerate((('C#dim7', 14), ('Cdim7', 8), ('Bdim7', 7), ('C#dim7/A', 14))):
        (_, _, acorde), some = cifra(nome, tom)[0], passo - GIRA
        cai = [n for n in acorde.do_chao(49, 24) if n < 49 + 24][::-1]
        for oitava, forca in ((24, 0.25 + 0.20 * quarto), (12, 0.95), (0, 0.90 - 0.20 * quarto)):
            escada = [(k, 1, cai[k % 7] + oitava - 6, forca, False) for k in range(dura)]
            m.tocar('jogo', _em(passo), escada, solta=0.80)
        m.tocar('robos', _em(passo), [(0, dura, n, 1.0, False) for n in acorde.do_chao(52, 4)], solta=0.98)
        m.tocar('gigante', _em(passo), [(0, dura, acorde.grave(41), 1.0, False)], solta=0.98)
        m.tocar('grave', _em(passo), [(0, dura, acorde.grave(29), 1.0, False)], solta=0.95)
        m.bater('bateria', _em(passo), _casas(dict(K='X..x............', S='....x..x...x....', H='xxxxxxxxxxxxxxxx',
                                                   C='X...............'), dura), pecas)
        m.soltar('golpes', passo, som.impacto(), 0.6 + 0.1 * (some > 0))
        passo += dura
    # Ele para, devolve a tela, e o silencio de antes do laco. O acorde fica; o baixo e que vai buscar o tom do motor.
    _golpe(m, PARA, a7[0][2])
    m.tocar('gigante', _em(PARA), [(0, 10, 45 + tom, 1.0, False), (10, 8, 45 + DO_MOTOR, 1.0, False)], solta=0.98)
    m.tocar('grave', _em(DEVOLVE), [(0, 8, 33 + DO_MOTOR, 1.0, False)], solta=0.95)
    m.tocar('robos', _em(PARA), base(a7 + [(16, 2, a7[0][2])], 52, 5), solta=1.0)
    m.tocar('orgao', _em(DEVOLVE), base(_ate(a7, 8), 45, 5), solta=1.0)
    m.bater('bateria', _em(DEVOLVE), dict(K='X.x.x.xx........', S='x.x.xxXX........'), pecas)
    m.soltar('efeitos', DEVOLVE, maquina.ligar(0.8), 0.8)
    _golpe(m, SOLTA, a7[0][2])
    m.tocar('grave', _em(SOLTA), [(0, 3, 33 + DO_MOTOR, 1.0, False)])
    m.soltar('efeitos', SOLTA + 8, som.ao_contrario(0.60), 1.0, ate=True)

    def defeitos(x):
        maquina.gaguejar(x, m, CRESCEM - 2, CRESCEM, 0.5)
        maquina.derrubar(x, 10.0, 11.08, 11.0)
        maquina.levantar(x, 24.0, 24.95, 9.0)
        maquina.na_caixinha(x, 25.0, 25.9, 0.45, 0.05)
        maquina.pender(x, ((26.3, 0.0), (27.3, -0.85), (29.6, -0.85), (30.9, 0.90), (32.4, 0.90), (33.6, -1.0),
                           (34.6, -1.0), (35.2, -0.40), (35.6, 0.0), (36.6, 0.95), (37.35, 0.0), (38.0, -0.95),
                           (39.4, 0.0)))
    return m, -11.8, defeitos


# ---- 13. while (jogando) ----

# As voltas (MotorDoJogo::kVoltas): cada uma reparte o tempo entre as tres funcoes, e perde um tempo de cada uma. No
# atualizar(dt) o primeiro passo do motor vem meio segundo depois, e dai em diante sao quatro casas para cada um. Aos
# 32,4 a variavel do laco fica ao alcance de quem joga, e o break vem quando ela vira "false", ate os 37,6. Quem ainda
# nao tem a nota ouve ate o fim.
VOLTAS = ((12.6, (44, 48, 44), -6), (10.8, (40, 45, 40), -4), (9.0, (36, 42, 36), -2))
MEIO_SEGUNDO, DURA_O_LACO, NO_FIM = 6, 40.0, 80
CANTO_NA_VOLTA = CANTO + '>Ab5:2 G5:1 Ab5:1 r:1 >F5:3 >D5:4 r:4 |'
RIFE_NA_VOLTA = RIFE + '>D2:3 >D2:3 >Ab2:2 >D3:2 >Ab2:2 r:4 |'
# O pendulo do segundo ato, que abre cada vez mais.
PENDULO_NA_VOLTA = '>D5:4 F5:4 >D5:4 A5:4 | >E5:4 G5:4 >C#5:4 Bb5:4 | >F5:4 D5:4 >F5:4 >C6:4 |'
ACORDES_NA_VOLTA = 'Dm | C#dim7 | Dm/C'
# O que ele desenha: o acorde do fim chama o tom da volta seguinte, e e quem perde tempo.
DESENHO_NA_VOLTA = (('Dm/C', 8), ('Bm7b5', 8), ('Bb', 8), ('Gm', 8), ('B7', 12))
SOLO_NA_VOLTA = '>F5:6 E5:2 >D5:8 | >D5:6 F5:2 >Bb5:8 | >A5:4 >F#5:4 >D#5:4 r:4 |'
# O tema se escreve de novo, uma nota a mais a cada tentativa. Ele so sai inteiro no break.
TENTATIVAS = '''
>D5:3 r:13 |
>D5:3 >A5:3 r:10 |
>D5:3 >A5:3 G5:2 r:8 |
>D5:3 >A5:3 G5:2 F5:2 r:6 |
>D5:3 >A5:3 G5:2 F5:2 G5:2 r:4 |
'''


def _do_laco():
    marcas, agora = [], 0.0
    for dura, (entra, anda, desenha), _ in VOLTAS:
        cada = dura / 3.0
        marcas += [(entra, agora + cada), (MEIO_SEGUNDO, agora + cada + 0.5), (anda, agora + 2.0 * cada),
                   (desenha, agora + 3.0 * cada)]
        agora += dura
    return marcas + [(NO_FIM, DURA_O_LACO)]


def laco():
    m = _musica(_do_laco())
    pecas = _fabrica()
    m.faixa('solo', maquina.sincrono, -14.0, eco=0.15, sala=0.12, corte=(150.0, 0.0))
    m.faixa('professor', som.solo_fm, -14.8, eco=0.12, sala=0.12, corte=(150.0, 0.0))
    m.faixa('chip', som.solo_pulso, -18.0, eco=0.10, corte=(180.0, 0.0))
    m.faixa('enxame', maquina.enxame, -18.0, sala=0.20, cede=0.15, corte=(100.0, 4600.0))
    m.faixa('baixo', maquina.mordida(5.6), -14.8, cede=0.30)
    m.faixa('fala', maquina.fala('uao', 0.08), -19.5, cede=0.25, corte=(120.0, 0.0))
    m.faixa('grave', remix.grave, -17.0, cede=0.30)
    m.faixa('orgao', maquina.tubos, -16.5, sala=0.30, cede=0.30, corte=(80.0, 5200.0))
    m.faixa('robos', maquina.robo('oao', 0.18), -18.0, sala=0.30, cede=0.30, corte=(140.0, 0.0))
    m.faixa('estala', maquina.robo('a'), -18.0, sala=0.25, corte=(120.0, 0.0))
    m.faixa('dados', maquina.dado, -20.5, lado=-0.40, eco=0.15, cede=0.20, corte=(300.0, 0.0))
    m.faixa('longe', som.sino, -20.0, eco=0.30, sala=0.45)
    m.faixa('golpes', None, -15.5, sala=0.25)
    m.faixa('bateria', None, -13.8, sala=0.08)
    m.faixa('efeitos', None, -20.0, sala=0.25)

    passo, giros, engasgos = 0, [], []
    for volta, (dura, (entra, anda, desenha), tom) in enumerate(VOLTAS):
        # processarEntrada(): o rife e o canto da maquina; e o mouse solta uma selecao a mais em cada volta.
        cada = dura / 3.0 / entra
        c = _ate(cifra(DO_CORROMPIDO + ' | Dm', tom), entra)
        rife, canto = _ate(notas(RIFE_NA_VOLTA, tom), entra), _ate(notas(CANTO_NA_VOLTA, tom), entra)
        aqui = _em(passo)
        m.soltar('golpes', passo, som.impacto(), 1.0)
        _golpe(m, passo, c[0][2])
        for faixa in ('baixo', 'grave', 'fala'):
            m.tocar(faixa, aqui, rife)
        m.tocar('solo', aqui, canto)
        m.tocar('enxame', aqui, canto, tom=-12)
        m.tocar('robos', aqui, base(c, 52, 4, 'x-----x---x-x---'), solta=0.90)
        m.bater('bateria', aqui, _casas(dict(CORRE, C='X...............' '................'), entra), pecas)
        for k in range(volta + 1):
            m.soltar('efeitos', passo + (0.95 + 0.42 * k) / cada, maquina.tranca(1200.0 + 200.0 * k), 1.3)
        if volta:
            m.tocar('dados', aqui, arpejo(c, '0213243524354657', 58))
        engasgos.append((passo + entra - 2, passo + entra))
        passo += entra

        # atualizar(dt): o mouse traz um professor; uma prensada por passo do motor, e o pendulo na voz de quem chegou.
        m.soltar('golpes', passo, som.impacto(), 0.8)
        m.soltar('efeitos', passo + MEIO_SEGUNDO, maquina.arrasta(0.5, 14, 380.0, 2100.0), 1.0, ate=True)
        m.tocar('grave', _em(passo), [(0, 5, 38 + tom, 1.0, False)], solta=0.9)
        m.bater('bateria', _em(passo), dict(S='x.xxxX..........', K='x..x............'), pecas)
        passo += MEIO_SEGUNDO
        aqui = _em(passo)
        c, pendulo = _ate(cifra(ACORDES_NA_VOLTA, tom), anda), _ate(notas(PENDULO_NA_VOLTA, tom), anda)
        _golpe(m, passo, c[0][2], forca=0.8)
        repete = _ate([(p + q, 2, a, f, False) for p, _, a, f, _ in pendulo for q in (0, 2)], anda)
        m.tocar('professor', aqui, repete, solta=0.70)
        m.tocar('chip', aqui, repete, tom=-12, solta=0.60)
        m.tocar('orgao', aqui, base(c, 50, 4, 'X.x.'), solta=0.70)
        m.tocar('baixo', aqui, baixo(c, 'X.o.', 32), solta=0.75)
        m.tocar('grave', aqui, baixo(c, 'X---', 32), solta=0.80)
        m.bater('bateria', aqui, _casas(dict(K='X...', A='..x.', M='x...', S='....X...'), anda), pecas)
        passo += anda

        # desenhar(): as notas longas, com o orgao inteiro, ate o tom de cima.
        aqui, c, onde = _em(passo), [], 0
        for nome, quanto in DESENHO_NA_VOLTA:
            c.append((onde, quanto, cifra(nome, tom)[0][2]))
            onde += quanto
        c, solo = _ate(c, desenha), _ate(notas(SOLO_NA_VOLTA, tom), desenha)
        _golpe(m, passo, c[0][2])
        m.tocar('solo', aqui, solo, solta=0.95)
        m.tocar('enxame', aqui, solo, tom=-12, solta=0.95)
        m.tocar('orgao', aqui, base(c, 45, 5), solta=0.98)
        m.tocar('robos', aqui, base(c, 52, 5), solta=0.98)
        m.tocar('baixo', aqui, baixo(c, 'X--x--x-', 32))
        m.tocar('grave', aqui, baixo(c, 'X-------', 32), solta=0.95)
        m.tocar('dados', aqui, arpejo(c, '7654321076543210', 60))
        m.bater('bateria', aqui, _casas(dict(K='X.....x...x.....', S='........X.......', H='x.x.x.x.x.x.x.x.',
                                             C='X...............', X='x...............'), desenha), pecas)
        giros.append((m.segundos(passo), dura / 3.0))
        passo += desenha
        m.bater('bateria', _em(passo - 4), dict(S='x.xX............', K='x.x.............'), pecas)
        m.soltar('efeitos', passo, som.ao_contrario(0.5), 0.9, ate=True)

    # bool jogando = true: tudo some, e fica um coracao, cada vez mais depressa, e o tema que tenta se escrever.
    aqui = _em(passo)
    m.soltar('golpes', passo, som.impacto(), 1.0)
    m.soltar('efeitos', passo, som.desligar(0.5), 0.6)
    for quando in (*range(0, 32, 8), *range(32, 64, 4), *range(64, 72, 2), *range(72, 80)):
        m.soltar('golpes', passo + quando, maquina.martelo(), 0.55 + 0.005 * quando)
    m.tocar('grave', aqui, [(p, 7 if p < 32 else 4, 38, 0.9, False) for p in (*range(0, 32, 8), *range(32, 80, 4))],
            solta=0.80)
    m.tocar('baixo', aqui, [(p, 4, 38, 0.8, False) for p in range(32, 80, 4)], solta=0.90)
    tentativas = notas(TENTATIVAS)
    m.tocar('longe', aqui, tentativas)
    m.tocar('chip', aqui, tentativas, tom=-12, solta=0.70, forca=0.8)
    m.tocar('robos', aqui, base(cifra('Dm | Dm | Gm/D | Bb/D | C#dim7/D'), 50, 4), solta=0.98)
    m.tocar('orgao', aqui + 2, base(cifra('Gm/D | Bb/D | C#dim7/D'), 45, 5), solta=0.98)
    m.tocar('dados', aqui + 1, arpejo(cifra('Dm | Gm/D | Bb/D | C#dim7/D'), '0.1.2.3.4.3.2.1.', 62))
    m.bater('bateria', aqui + 2, dict(H='..x...x...x...x.'), pecas, 2)
    m.bater('bateria', aqui + 4, dict(S='x.x.x.x.xxxxXXXX'), pecas)
    m.soltar('efeitos', passo + NO_FIM, som.subida(7.0), 0.9, ate=True)

    def defeitos(x):
        # A segunda volta inclina a tela para um lado e para o outro; a terceira da a volta inteira.
        for (a, dura), curva in zip(giros[1:], (((0.0, 0.0), (0.25, 0.8), (0.5, 0.0), (0.75, -0.8), (1.0, 0.0)),
                                                ((0.0, 0.0), (0.33, 0.9), (0.5, 0.0), (0.67, -0.9), (1.0, 0.0)))):
            maquina.pender(x, [(a + 0.3 + (dura - 0.8) * u, lado) for u, lado in curva])
        # E cada volta engasga onde perde o tempo dela.
        for de, ate in engasgos:
            maquina.gaguejar(x, m, de, ate, 0.5)
    return m, -10.4, defeitos


# ---- O break ----

# O motor para, racha por 1,7 s (MotorDoJogo::kRacha) e estoura: o tema inteiro, na metade da velocidade, uma vez so. E
# o acorde do fim nao tem terca: nem alegre, nem triste.
DO_BREAK = 'Dm Dm Dm C#dim7 | Dm/C Gm/Bb A7 A7 | Bb Bb A7 A7'
TEMA_NO_BREAK = '''
>D5:6 >A5:6 >G5:4 |
>F5:4 >G5:4 >E5:8 |
>C5:3 >F5:3 E5:2 >C#5:8 |
'''


def quebra():
    m = _musica(((16, 1.7), (48, 5.6), (32, 8.2)))
    pecas = _fabrica()
    m.faixa('solo', maquina.sincrono, -14.2, eco=0.20, sala=0.25, corte=(150.0, 0.0))
    m.faixa('enxame', maquina.enxame, -16.5, sala=0.30, corte=(100.0, 4600.0))
    m.faixa('orgao', maquina.tubos, -15.5, sala=0.45, cede=0.20, corte=(70.0, 5200.0))
    m.faixa('robos', maquina.robo('aaao', 0.33), -16.5, sala=0.45, cede=0.20, corte=(130.0, 0.0))
    m.faixa('baixo', maquina.mordida(3.0), -15.5, cede=0.25)
    m.faixa('grave', remix.grave, -16.5, cede=0.25)
    m.faixa('dados', maquina.dado, -20.5, lado=-0.40, eco=0.20, cede=0.20, corte=(300.0, 0.0))
    m.faixa('longe', som.sino, -19.0, eco=0.35, sala=0.55)
    m.faixa('torre', som.sino_grande, -20.0, sala=0.45)
    m.faixa('golpes', None, -14.0, sala=0.35)
    m.faixa('bateria', None, -14.5, sala=0.20)
    m.faixa('efeitos', None, -17.5, sala=0.3)

    m.soltar('golpes', 0, som.impacto(), 1.0)
    m.soltar('golpes', 0, maquina.martelo(), 1.0)
    m.soltar('efeitos', 0, som.desligar(1.1), 0.9)
    m.soltar('efeitos', 16, maquina.racha(1.6, 26), 0.7, ate=True)
    m.soltar('efeitos', 16, som.ao_contrario(1.1), 0.9, ate=True)

    c, solo = cifra(DO_BREAK), notas(TEMA_NO_BREAK)
    m.soltar('golpes', 16, maquina.estouro(), 1.3)
    m.tocar('solo', 1, solo, solta=0.97)
    m.tocar('enxame', 1, solo, tom=-12, solta=0.97)
    m.tocar('orgao', 1, base(c, 45, 5), solta=0.98)
    m.tocar('robos', 1, base(c, 52, 5), solta=0.98)
    m.tocar('baixo', 1, baixo(c, 'X--x--x-', 31))
    m.tocar('grave', 1, baixo(c, 'X-------', 31), solta=0.95)
    m.tocar('dados', 1, arpejo(c, '7654321076543210', 62))
    m.bater('bateria', 1, dict(K='X.....x...x.....', S='........X.......', H='x.x.x.x.x.x.x.x.', C='X...............',
                               M='X.......x.......'), pecas, 2)
    m.bater('bateria', 3, dict(K='X...X...X...X...', S='x...x...x.x.xxXX', T='X...x...X...x...'), pecas)

    fim = 4
    m.soltar('golpes', fim * 16, maquina.estouro(), 1.0)
    vazio = cifra('D5')[0][2]
    for faixa, linha in (('orgao', vazio.do_chao(38, 6)), ('robos', vazio.do_chao(50, 4)), ('enxame', (62, 69)),
                         ('solo', (74,)),
                         ('baixo', (38,)), ('grave', (38,))):
        m.tocar(faixa, fim, [(0, 20, a, 1.0, False) for a in linha])
    m.tocar('torre', fim, notas('D3:16'))
    m.tocar('longe', fim, notas('r:4 D6:4 A5:4 D5:4 | r:16'))
    m.bater('bateria', fim, dict(K='X...............', S='X...............', C='X...............',
                                 T='X.....x...x.....'), pecas)

    def defeitos(x):
        # A maquina se apaga: o ultimo acorde perde a rotacao.
        maquina.apagar(x, 6.7, 8.15)
    return m, -11.0, defeitos


TRECHOS = (queda, entrada, atualizacao, desenho, laco, quebra)
