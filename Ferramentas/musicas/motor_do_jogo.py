"""
A Fase Final da musica da prova final do semestre (musicas/fase_final.py): da queda do jogo ate o break.

O jogo caiu, e o que toca dai em diante e a maquina: nada de guitarra nem de cordas. O tema da INF 216 volta corrompido
- "re la la bemol fa la bemol mi bemol", com o tritono e o segundo grau abaixado no lugar das notas de sempre -, e o que
se copia e cola sobe uma terca menor de cada vez. Quando ele volta inteiro, e por cima do baixo que desce de meio em
meio tom.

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

# O tema corrompido: o de secreta.TEMA, com o la bemol e o mi bemol.
TEMA_CORROMPIDO = '''
>D5:3 >A5:3 Ab5:2 F5:2 Ab5:2 >Eb5:4 |
>C5:3 >F5:3 Eb5:2 >D5:8 |
'''
DO_CORROMPIDO = 'Dm Dm Fm/Ab Eb | Cm Bdim7'
RIFE = '''
>D2:3 >D2:3 >Ab2:2 r:2 >Ab2:2 F2:2 Eb2:2 |
>C2:3 >C2:3 >Eb2:2 r:2 >B1:2 D2:2 F2:2 |
'''
# O tema inteiro, sobre o baixo que desce: re, do sustenido, do, si, si bemol, la.
DO_LAMENTO = 'Dm C#dim7 | Dm/C Bm7b5 | Bb A7'
FIM_DO_LAMENTO = '>F5:3 >C6:3 Bb5:2 A5:2 Bb5:2 G5:4 |'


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
NO_TERMINAL = '>D3:8 A3:8 | Ab3:8 F3:8 | Ab3:8 Eb3:8 | C3:8 C#3:8 |'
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
    # E diz o tema dele, todo mundo junto.
    junto = notas('>D2:3 >A2:3 >Ab2:2 >F2:2 >Ab2:2 >Eb2:3 r:1', tom)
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
# as outras selecoes soltam aos 13,7, 15,4, 15,82, 17,3 e 17,72; dos 18,6 em diante sao doze colas, uma a cada 0,07; e a
# fila marcha dos 20,1 ate o fim, um passo a cada 0,4 (MotorDoJogo::kEventos, TruquesDoMotor::kColadas, kMontaAFila).
DA_ENTRADA = ((20, 2.1), (16, 3.7), (8, 4.4), (18, 5.92), (36, 9.6), (8, 10.5), (4, 11.0), (12, 12.05), (16, 13.7),
              (16, 15.4), (18, 17.3), (4, 17.72), (10, 18.6), (12, 19.44), (6, 20.1), (69, 27.0))
MOSTRA, PAREDES, PEGA, COPIA, COLA, IMITAM, DOZE, MARCHA = 44, 62, 98, 106, 110, 122, 186, 204
# As copias repetem o que ele acabou de fazer.
O_QUE_ELAS_IMITAM = '''
>D5:3 >A5:3 Ab5:2 r:8 |
>Bb4:3 >F5:3 E5:2 r:8 |
>G5:3 >D6:3 C#6:2 r:8 |
>A5:3 >E6:3 Eb6:2 r:8 |
'''
IMITADO = 'Dm | Bbm | Gm | C#dim7/A'
RIFE_DAS_COPIAS = '''
>D2:3 >D2:3 >Ab2:2 r:2 >Ab2:2 F2:2 Eb2:2 |
>Bb1:3 >Bb1:3 >E2:2 r:2 >E2:2 Db2:2 B1:2 |
>G2:3 >G2:3 >Db3:2 r:2 >Db3:2 Bb2:2 Ab2:2 |
>A2:3 >A2:3 >Bb2:2 r:2 >C#3:2 >E3:2 >G3:2 |
'''
A_FILA = 'Dm A7/C# Dm/C E7/B | Bb A7 G#dim7 A7sus4 | Fm C7/E Fm/Eb G7/D | Db C7 Bdim7 C7sus4'
SOLO_DA_FILA = '''
>D5:3 >A5:3 G5:2 F5:2 G5:2 >E5:4 |
>C5:3 >F5:3 E5:2 >D5:8 |
>F5:3 >C6:3 Bb5:2 Ab5:2 Bb5:2 >G5:4 |
>Eb5:3 >Ab5:3 G5:2 >F5:8 |
'''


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
    c, rife, tema = cifra(DO_CORROMPIDO, tom), notas(RIFE, tom), notas(TEMA_CORROMPIDO, tom)
    corta = notas('>F2:3 >F2:3 >B2:2 r:2 >B2:1 >B2:1', tom, 12)
    pergunta = notas('>F5:3 >C6:3 >B5:2 r:4', tom, 12)
    m.soltar('golpes', 0, som.impacto(), 1.0)
    for faixa in ('baixo', 'grave', 'fala'):
        m.tocar(faixa, 0, rife)
        m.tocar(faixa, 2, corta)
    m.tocar('solo', 0, tema)
    m.tocar('enxame', 0, tema, tom=-12)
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
        passo, nota = COLA + 4 * k, 74 + 3 * k + tom
        for faixa in ('aluno', 'copia', 'copia2')[:k + 1]:
            m.tocar(faixa, _em(passo), [(0, 2, nota, 1.0, False), (2, 2, nota + 7, 1.0, False)], solta=0.75)
        m.tocar('enxame', _em(passo), [(0, 4, nota - 12, 1.0, False)], solta=0.80)
        m.tocar('baixo', _em(passo), [(0, 3, nota - 36, 1.0, False)])
        m.soltar('efeitos', passo, maquina.tranca(1500.0), 1.2)
        m.soltar('golpes', passo, maquina.martelo(), 0.9)
        m.soltar('golpes', passo, maquina.chapa(420.0 * 2.0 ** (k / 4.0)), 0.5)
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
    m.soltar('efeitos', 181, som.desligar(0.4), 0.6)

    # Ctrl+V doze vezes: doze semitons, um para cada copia da fila.
    doze = [(k, 1, 62 + k + tom, 0.75 + 0.02 * k, False) for k in range(12)]
    m.tocar('solo', _em(DOZE), doze, solta=0.80)
    m.tocar('copia', _em(DOZE), doze, tom=12, solta=0.70)
    m.tocar('enxame', _em(DOZE), doze, tom=-12, solta=0.80)
    m.bater('bateria', _em(DOZE), dict(k='xxxxxxxxxxxx....', s='ooooxxxxXXXX....', N='xxxxxxxxxxxx....'), pecas)
    _golpe(m, DOZE + 12, cifra('Dm', tom)[0][2])
    m.soltar('efeitos', MARCHA, som.ao_contrario(0.60), 1.0, ate=True)

    # A fila marcha: um acorde por passo, o baixo desce de meio em meio tom, e o tema inteiro por cima. Quando restam
    # poucas copias ela corre: os dois ultimos compassos sao uma terca menor acima, com o passo dobrado.
    c, solo = cifra(A_FILA, tom), notas(SOLO_DA_FILA, tom)
    m.soltar('golpes', MARCHA, som.impacto(), 1.0)
    m.tocar('solo', _em(MARCHA), solo)
    m.tocar('enxame', _em(MARCHA), solo, tom=-12)
    m.tocar('orgao', _em(MARCHA), base(trechos(c, 0, 2), 50, 4, 'X--.'), solta=0.90)
    m.tocar('orgao', _em(MARCHA) + 2, base(trechos(a_partir(c, 2), 0, 2), 50, 4, 'X.x.'), solta=0.90)
    m.tocar('robos', _em(MARCHA), base(c, 56, 4), solta=0.95)
    for faixa in ('baixo', 'grave', 'fala'):
        m.tocar(faixa, _em(MARCHA), baixo(trechos(c, 0, 2), 'X--.', 32), solta=0.90)
        m.tocar(faixa, _em(MARCHA) + 2, baixo(trechos(a_partir(c, 2), 0, 2), 'X.x.', 32), solta=0.90)
    m.tocar('dados', _em(MARCHA) + 2, arpejo(trechos(a_partir(c, 2), 0, 2), '0213', 62))
    m.bater('bateria', _em(MARCHA), dict(K='X...X...X...X...', S='....o.......X...', M='x...x...x...x...',
                                         H='..x...x...x...x.',
                                         Z='......o.......o.'), pecas, 2)
    m.bater('bateria', _em(MARCHA) + 2, dict(K='X.x.X.x.X.x.X.x.', S='....X.......X..x', M='x.x.x.x.x.x.x.x.',
                                             H='xxxxxxxxxxxxxxxx',
                                             C='X...............'), pecas)
    m.bater('bateria', _em(MARCHA) + 3, dict(K='X.x.X.x.X.x.X.x.', S='....X...X.x.xxXX', M='x.x.x.x.x.x.x.x.',
                                             H='xxxxxxxxxxxxxxxx',
                                             X='........x...x...', Y='..........x...x.'), pecas)
    fim = MARCHA + 64
    _golpe(m, fim, cifra('Dm', tom)[0][2])
    m.tocar('baixo', _em(fim), [(0, 2, 38 + tom, 1.0, False)])
    m.soltar('efeitos', fim + 5, som.ao_contrario(0.38), 1.0, ate=True)

    def defeitos(x):
        # O rife engasga antes das setas; as copias, no fim do segundo e do quarto compasso; e a fila, antes de correr.
        maquina.gaguejar(x, m, 40, 42, 1)
        maquina.gaguejar(x, m, 42, 44, 0.5)
        maquina.fatiar(x, m, IMITAM + 16, '-----------b89ab')
        maquina.fatiar(x, m, IMITAM + 32, '------------cc.c')
        maquina.gaguejar(x, m, IMITAM + 60, IMITAM + 64, 0.5)
        maquina.fatiar(x, m, MARCHA + 16, '------------ccde', '..............<.')
    return m, -10.6, defeitos


# ---- 11. atualizar(dt) ----

# Os passos do motor (MotorDoJogo.h: EntrePassos, kPicos, kTravado): nada na tela anda entre um e o outro, e a musica
# tambem nao. Cada passo e uma colcheia, e eles vao de 79 a 128 batidas por minuto.
PASSO_LENTO, PASSO_RAPIDO, PICOS, TRAVADO, DURA_O_ATO = 0.38, 0.235, (8.0, 15.5, 22.0), 1.05, 27.0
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


def _semicolcheias(trechos_dele):
    """
    A duracao de cada semicolcheia do ato: duas por passo. Cada trecho entre dois picos sao dois compassos e um
    terceiro, que o pico corta ao meio; o que falta dele e a trava.
    """
    saida = [PRIMEIRO_PASSO / PASSOS] * PASSOS
    fins = list(PICOS) + [DURA_O_ATO]
    for k, instantes in enumerate(trechos_dele):
        for de, ate in zip(instantes, instantes[1:] + [fins[k]]):
            saida += [(ate - de) / 2.0] * 2
        if k < len(PICOS):
            faltam = 3 * PASSOS - 2 * len(instantes)
            saida += [TRAVADO / faltam] * faltam
    return saida


# A maquina diz o tema corrompido, um passo de cada vez; o professor que o mouse traz canta o de sempre; e no fim os
# dois.
EM_PASSOS = (
    ('Dm Dm Fm/Ab Eb | Cm Bdim7 | Dm Dm Fm/Ab Eb', '''
>D4:2 D4:2 >A4:2 A4:2 >Ab4:2 F4:2 >Ab4:2 Eb4:2 |
>C4:2 C4:2 >F4:2 F4:2 >Eb4:2 D4:2 >D4:2 D4:2 |
>D4:2 D4:2 >A4:2 A4:2 >Ab4:2 r:6 |
'''),
    ('Dm C#dim7 | Dm/C Bm7b5 | Bb A7', '''
>D5:2 D5:2 >A5:2 A5:2 >G5:2 F5:2 >G5:2 E5:2 |
>C5:2 C5:2 >F5:2 F5:2 >E5:2 D5:2 >D5:2 D5:2 |
>F5:2 F5:2 >C6:2 C6:2 >Bb5:2 r:6 |
'''),
    ('Fm Fm Abm/B Gb | Ebm Bdim7 | Abm', '''
>F5:2 F5:2 >C6:2 C6:2 >B5:2 Ab5:2 >B5:2 Gb5:2 |
>Eb5:2 Eb5:2 >Ab5:2 Ab5:2 >Gb5:2 F5:2 >F5:2 F5:2 |
>Ab5:2 Ab5:2 >Eb6:2 Eb6:2 r:8 |
'''),
    ('Dm Bbm | Gm A7', '''
>D5:2 D5:2 >A5:2 A5:2 >Bb5:2 F5:2 >Db6:2 Bb5:2 |
>D6:2 Bb5:2 >G5:2 Bb5:2 >C#6:2 A5:2 >E6:2 C#6:2 |
'''))


def atualizacao():
    trechos_dele, tom = passos_do_motor(), SI_MENOR
    m = Musica([(12, _semicolcheias(trechos_dele))])
    pecas = _fabrica()
    m.faixa('passos', None, -20.0, sala=0.10)
    m.faixa('chip', som.solo_pulso, -15.5, eco=0.10, corte=(150.0, 0.0))
    m.faixa('solo', maquina.sincrono, -15.0, eco=0.12, sala=0.10, corte=(150.0, 0.0))
    m.faixa('professor', som.solo_fm, -14.2, eco=0.15, sala=0.15, corte=(150.0, 0.0))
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
    for k, (acordes, texto) in enumerate(EM_PASSOS):
        parte, quantos = 1 + 3 * k, 2 * len(trechos_dele[k])
        # So ate a trava: o que ela corta nao soa.
        inteiro, solo = cifra(acordes, tom), _ate(notas(texto, tom), quantos)
        c = _ate(inteiro, quantos)
        segunda = segunda_voz(solo, inteiro)

        def bate(faixa, desenho, amostras):
            m.bater(faixa, parte, _casas(desenho, quantos), amostras)

        # Um passo, uma prensada: o ponteiro, a chapa e o bumbo.
        bate('passos', dict(t='x...x...x...x...', u='..x...x...x...x.'), ponteiro)
        bate('bateria', dict(K='X...X...X...X...', M='o.o.o.o.o.o.o.o.'), pecas)
        m.tocar('baixo', parte, baixo(c, 'X.o.X.o.X.o.X.o.', 31), solta=0.70)
        if k == 0:
            m.tocar('chip', parte, solo, solta=0.55)
            m.tocar('enxame', parte, solo, tom=-12, solta=0.55)
            m.tocar('grave', parte, baixo(c, 'X---X---X---X---', 31), solta=0.60)
            m.tocar('robos', parte, base(c, 50, 4, 'x...x...x...x...'), solta=0.45, forca=0.8)
            continue
        m.tocar('grave', parte, baixo(c, 'X-------X-------', 31), solta=0.95)
        m.tocar('orgao', parte, base(c, 50, 4, 'X.x.X.x.X.x.X.x.'), solta=0.70)
        m.tocar('enxame', parte, segunda, solta=0.60)
        if k == 1:
            m.tocar('professor', parte, solo, solta=0.62)
            m.tocar('chip', parte, solo, tom=-12, solta=0.55)
            bate('bateria', dict(S='....X.......X...', H='..x...x...x...x.'), pecas)
        if k >= 2:
            m.tocar('solo', parte, solo, solta=0.66)
            m.tocar('chip', parte, solo, tom=-12, solta=0.55)
            m.tocar('robos', parte, base(c, 53, 4), solta=0.95)
            m.tocar('dados', parte, arpejo(c, '0213243524354657', 58), solta=0.85)
            bate('bateria', dict(S='....X.......X...', H='x.x.x.x.x.x.x.x.', N='......x.......x.'), pecas)
        if k == 3:
            m.tocar('professor', parte, solo, tom=-12, solta=0.70)
            m.bater('bateria', parte + 1, dict(S='........x.x.xxXX', X='........x...x...', Y='..........x...x.'), pecas)
        # O passo que vale tres: a pancada de quando o jogo destrava, com o professor ja no campo.
        m.soltar('golpes', parte * 16, som.impacto(), 1.0)
        _golpe(m, parte * 16, c[0][2])
        m.bater('bateria', parte, dict(C='X...............'), pecas)

    # O mouse arrasta o professor para dentro, e o solta.
    for k, pico in enumerate(PICOS):
        trava = 1 + 3 * k + _em(2 * len(trechos_dele[k]))
        cabem = 3 * PASSOS - 2 * len(trechos_dele[k])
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

# (passos, ate que segundo). No escuro, um compasso por varredura da tela (kVarredura, 2,3 s); a tela tomba dos 7,4 aos
# 8,5, e dai vem uma parede de cubos a cada 1,25 s, meio compasso; ela se levanta dos 15,5 aos 16,6; ele a pega, e a
# inclina para um lado ate os 18,3, para o outro ate os 20,4, e da a volta inteira dos 21,7 aos 25; e a devolve ate os
# 26,4.
VARREDURA = 2.3
DO_DESENHO = ((48, 3 * VARREDURA), (16, 8.5), (32, 13.5), (12, 15.5), (8, 16.6), (6, 17.4), (8, 18.3), (8, 19.3),
              (9, 20.4),
              (8, 21.4), (3, 21.7), (28, 25.0), (5, 25.6), (7, 26.4), (5, 27.0))
TOMBA, CUBOS, ULTIMOS, LEVANTA, NAS_MAOS, UM_LADO, OUTRO_LADO, RESPIRA, GIRA, PARA, DEVOLVE, SOLTA = (
    48, 64, 96, 108, 116, 122, 138, 155, 158, 186, 191, 198)
FA_MENOR = 3


def desenho():
    m, tom = _musica(DO_DESENHO), FA_MENOR
    pecas = _fabrica()
    m.faixa('fio', None, -26.0, sala=0.4)
    m.faixa('longe', som.sino, -17.0, eco=0.45, sala=0.6)
    m.faixa('varre', None, -24.0, sala=0.3)
    m.faixa('fundo', maquina.tubos, -21.0, sala=0.5, corte=(60.0, 1400.0))
    m.faixa('solo', maquina.sincrono, -16.8, eco=0.15, sala=0.25, corte=(150.0, 0.0))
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
    m.faixa('golpes', None, -14.5, sala=0.35)
    m.faixa('bateria', None, -14.5, sala=0.20)
    m.faixa('percussao', None, -19.0, sala=0.35)
    m.faixa('efeitos', None, -20.0, sala=0.3)

    # A tela por desenhar: o tema no sino, o baixo que desce, e a varredura que passa, uma por compasso.
    c, tema = cifra(DO_LAMENTO, tom), notas(secreta.TEMA, tom)
    m.soltar('golpes', 0, som.impacto(), 0.9)
    m.soltar('efeitos', 0, som.desligar(0.8), 0.5)
    m.soltar('fio', 0, maquina.zumbido(float(som.hertz(41)), 7.2))
    desce = som.subida(2.0, 400.0, 6000.0)[::-1]
    for compasso in range(3):
        m.soltar('varre', compasso * 16, desce, 0.8 + 0.1 * compasso)
    m.tocar('longe', 0, tema)
    m.tocar('longe', 2, notas(FIM_DO_LAMENTO, tom))
    m.tocar('fundo', 0, base(c, 46, 3), solta=1.0)
    m.tocar('grave', 0, baixo(c, 'X-------X-------', 29), solta=0.95)
    m.crescer('fundo', 0, 3, -7.0, 0.0)
    m.tocar('gigante', 2, baixo(trechos(a_partir(c, 2), 0, 1), 'X-------X-------', 41), solta=0.95)
    m.bater('percussao', 0, dict(T='X..x............'), {'T': (som.timpano(43.65), 1.0, 0.0)}, 3)

    # Ela tomba: a nota de cima, e tudo escorrega para o fundo.
    a7 = cifra('C#dim7/A', tom)
    m.tocar('robos', _em(TOMBA), base(a7, 52, 5), solta=1.0)
    m.tocar('orgao', _em(TOMBA), base(a7, 50, 4), solta=1.0)
    m.tocar('solo', _em(TOMBA), notas('>A5:16', tom), solta=1.0)
    m.tocar('gigante', _em(TOMBA), baixo(a7, 'X---------------', 41), solta=1.0)
    m.bater('percussao', _em(TOMBA), dict(T='X...x...x.x.xxXX'), pecas)
    m.bater('bateria', _em(TOMBA), dict(Z='....x...........', Y='.......x........', X='..........x..x..'), pecas)
    m.soltar('efeitos', CUBOS, som.ao_contrario(1.0), 0.9, ate=True)

    # As paredes de cubos: o tema inteiro, no orgao e na maquina, um passo de gigante a cada parede.
    dois, corrido = trechos(c, 0, 2), '0123432101234321'
    m.tocar('solo', _em(CUBOS), notas(secreta.TEMA, tom), solta=0.95)
    m.tocar('enxame', _em(CUBOS), notas(secreta.TEMA, tom), tom=-12, solta=0.95)
    m.tocar('orgao', _em(CUBOS), base(dois, 45, 5), solta=0.98)
    m.tocar('robos', _em(CUBOS), base(dois, 52, 5), solta=0.98)
    m.tocar('toca', _em(CUBOS), alargar(arpejo([(2 * p, 2 * d, a) for p, d, a in dois], corrido, 62), 0.5), solta=0.85)
    m.tocar('baixo', _em(CUBOS), baixo(dois, 'X--x--x-X--x--x-', 29))
    m.tocar('grave', _em(CUBOS), baixo(dois, 'X-------X-------', 29), solta=0.95)
    for k, (_, _, acorde) in enumerate(dois):
        _golpe(m, CUBOS + 8 * k, acorde)
    m.bater('bateria', _em(CUBOS), dict(K='X..x..x.X.x...x.', S='....X.......X...', H='xxxxxxxxxxxxxxxx',
                                        C='X...............',
                                        M='x.......x.......'), pecas, 2)
    fim = [(6 * k, 6, a) for k, (_, _, a) in enumerate(cifra('Bb A7', tom))]
    m.tocar('solo', _em(ULTIMOS), notas('>F5:3 >C6:3 >Bb5:2 A5:2 >G5:2', tom, 12), solta=0.95)
    m.tocar('enxame', _em(ULTIMOS), notas('>F5:3 >C6:3 >Bb5:2 A5:2 >G5:2', tom, 12), tom=-12, solta=0.95)
    m.tocar('orgao', _em(ULTIMOS), base(fim, 45, 5), solta=0.98)
    m.tocar('robos', _em(ULTIMOS), base(fim, 52, 5), solta=0.98)
    m.tocar('baixo', _em(ULTIMOS), baixo(fim, 'X--x--', 29))
    m.tocar('grave', _em(ULTIMOS), baixo(fim, 'X-----', 29), solta=0.95)
    _golpe(m, ULTIMOS, fim[0][2])
    m.bater('bateria', _em(ULTIMOS), dict(K='X..x..X..x......', S='....X.....xxx...', H='xxxxxxxxxxxx....'), pecas)

    # Ela se levanta: o som volta para cima junto. E ele a pega: tudo o que tocava cabe numa caixinha.
    sobe = _ate(cifra('C#dim7/A', tom), 14)
    m.tocar('orgao', _em(LEVANTA), base(sobe, 45, 5), solta=1.0)
    m.tocar('robos', _em(LEVANTA), base(sobe, 52, 5), solta=1.0)
    m.tocar('solo', _em(LEVANTA), notas('>E4:2 >G4:2 >Bb4:2 >C#5:2 >E5:6', tom, 14), solta=0.95)
    m.tocar('baixo', _em(LEVANTA), baixo(_ate(sobe, 8), 'X.x.X.xx', 29))
    m.bater('bateria', _em(LEVANTA), dict(K='X...X...........', S='x.x.xxXX........', C='........X.......'), pecas)
    m.soltar('efeitos', NAS_MAOS, som.subida(1.0), 0.6, ate=True)

    # Nas maos dele: o jogo, pequeno, escorre para o lado de baixo, e o gigante diz o tema dele.
    dm, bbm = cifra('Dm', tom)[0][2], cifra('Bbm', tom)[0][2]
    for passo, quantos, acorde, diz in ((UM_LADO, 16, dm, '>D3:3 >A3:3 >Ab3:2 r:8'),
                                        (OUTRO_LADO, 17, bbm, '>Bb2:3 >F3:3 >E3:2 r:8')):
        cai = acorde.do_chao(56, 9)[::-1]
        m.tocar('jogo', _em(passo), [(k, 1, cai[k % 8], 0.95 if k % 8 == 0 else 0.75, False) for k in range(quantos)],
                solta=0.75)
        m.tocar('jogo2', _em(passo), [(k, 1, cai[(k + 2) % 8] + 12, 0.7, False) for k in range(quantos)], solta=0.75)
        m.tocar('gigante', _em(passo), notas(diz, tom), solta=0.95)
        m.tocar('grave', _em(passo), [(0, 7, acorde.grave(29), 1.0, False), (8, 7, acorde.grave(29), 0.9, False)])
        _golpe(m, passo, acorde, forca=0.8)
        m.bater('bateria', _em(passo), dict(K='X.......X..x....', S='........X.......', H='..x...x...x...x.',
                                            N='....x.......x...'), pecas)
        m.bater('percussao', _em(passo), dict(T='X.....x.X.......'), pecas)
    m.bater('bateria', _em(RESPIRA), dict(s='xxx.............'), pecas)
    # A volta inteira: ele cai sem nunca chegar ao chao - a escada desce, e uma oitava entra em cima enquanto outra
    # some.
    for volta, nome in enumerate(('C#dim7', 'Cdim7', 'Bdim7', 'C#dim7/A')):
        (_, _, acorde), passo = cifra(nome, tom)[0], GIRA + 7 * volta
        for oitava, forca in ((24, 0.25 + 0.20 * volta), (12, 0.95), (0, 0.90 - 0.20 * volta)):
            cai = [n for n in acorde.do_chao(49, 24) if n < 49 + 24][::-1][:7]
            m.tocar('jogo', _em(passo), [(k, 1, n + oitava - 6, forca, False) for k, n in enumerate(cai)], solta=0.80)
        m.tocar('robos', _em(passo), [(0, 7, n, 1.0, False) for n in acorde.do_chao(52, 4)], solta=0.98)
        m.tocar('gigante', _em(passo), [(0, 7, acorde.grave(41), 1.0, False)], solta=0.98)
        m.tocar('grave', _em(passo), [(0, 7, acorde.grave(29), 1.0, False)], solta=0.95)
        m.bater('bateria', _em(passo), dict(K='X..x............', S='....x...........', H='xxxxxxx.........',
                                            C='X...............'), pecas)
        m.soltar('golpes', passo, som.impacto(), 0.6)
    # Ele para, devolve a tela, e o silencio de antes do laco. O acorde fica; o baixo e que vai buscar o tom do motor.
    _golpe(m, PARA, a7[0][2])
    m.tocar('gigante', _em(PARA), [(0, 5, 45 + tom, 1.0, False), (5, 7, 45 + DO_MOTOR, 1.0, False)], solta=0.98)
    m.tocar('grave', _em(DEVOLVE), [(0, 7, 33 + DO_MOTOR, 1.0, False)], solta=0.95)
    m.tocar('robos', _em(PARA), base(_ate(a7, 12), 52, 5), solta=1.0)
    m.tocar('orgao', _em(DEVOLVE), base(_ate(a7, 7), 45, 5), solta=1.0)
    m.bater('bateria', _em(DEVOLVE), dict(K='X.x.xxx.........', S='x.xxxXX.........'), pecas)
    m.soltar('efeitos', DEVOLVE, maquina.ligar(0.8), 0.8)
    _golpe(m, SOLTA, a7[0][2])
    m.tocar('grave', _em(SOLTA), [(0, 2, 33 + DO_MOTOR, 1.0, False)])
    m.soltar('efeitos', SOLTA + 5, som.ao_contrario(0.45), 1.0, ate=True)

    def defeitos(x):
        maquina.gaguejar(x, m, CUBOS + 30, CUBOS + 32, 0.5)
        maquina.derrubar(x, 7.4, 8.48, 11.0)
        maquina.levantar(x, 15.5, 16.55, 9.0)
        maquina.na_caixinha(x, 16.6, 17.4, 0.45, 0.05)
        maquina.pender(x, ((17.4, 0.0), (18.3, -0.85), (19.3, -0.85), (20.4, 0.9), (21.4, 0.9), (21.7, 0.3),
                           (22.4, 0.95),
                           (23.35, 0.0), (24.3, -0.95), (25.0, 0.0)))
    return m, -11.8, defeitos


# ---- 13. while (jogando) ----

# As voltas (MotorDoJogo::kVoltas): cada uma reparte o tempo entre as tres funcoes, e cada uma perde um tempo da
# anterior. No atualizar(dt), quatro casas para cada passo do motor. Aos 22,4 a variavel do laco fica ao alcance de quem
# joga, e o break vem quando ela vira "false": dos 23,8 aos 25,6. Quem ainda nao tem a nota ouve ate o fim.
VOLTAS = ((8.6, (32, 37, 32), -6), (7.4, (28, 36, 28), -4), (6.4, (24, 36, 24), -2))
DURA_O_LACO, NO_FIM = 28.0, 56
NA_VOLTA = '>D5:4 D5:4 >A5:4 A5:4 | >G5:4 F5:4 >G5:4 E5:4 | >D5:4 r:12 |'
ACORDES_NA_VOLTA = 'Dm | C#dim7 | Dm'
DESENHA_NA_VOLTA = '''
>C5:3 >F5:3 E5:2 >D5:8 |
>F5:8 >F#5:4 >A5:4 |
'''


def _do_laco():
    marcas, agora = [], 0.0
    for dura, casas, _ in VOLTAS:
        for passos in casas:
            agora += dura / 3.0
            marcas.append((passos, agora))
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
    m.faixa('longe', som.sino, -21.0, eco=0.30, sala=0.45)
    m.faixa('golpes', None, -15.5, sala=0.25)
    m.faixa('bateria', None, -13.8, sala=0.08)
    m.faixa('efeitos', None, -20.0, sala=0.25)

    passo, giros = 0, []
    for volta, (_, (entra, anda, desenha), tom) in enumerate(VOLTAS):
        # processarEntrada(): o rife do motor e o tema corrompido.
        c = _ate(cifra(DO_CORROMPIDO, tom), entra)
        rife, tema = _ate(notas(RIFE, tom), entra), _ate(notas(TEMA_CORROMPIDO, tom), entra)
        aqui = _em(passo)
        m.soltar('golpes', passo, som.impacto(), 1.0)
        _golpe(m, passo, c[0][2])
        for faixa in ('baixo', 'grave', 'fala'):
            m.tocar(faixa, aqui, rife)
        m.tocar('solo', aqui, tema)
        m.tocar('enxame', aqui, tema, tom=-12)
        m.tocar('robos', aqui, base(c, 52, 4, 'x-----x---x-x---'), solta=0.90)
        m.bater('bateria', aqui, _casas(dict(CORRE, C='X...............' '................'), entra), pecas)
        if volta:
            m.tocar('dados', aqui, arpejo(c, '0213243524354657', 58))

        # atualizar(dt): uma prensada por passo do motor, e o professor com o tema de sempre.
        aqui = _em(passo + entra)
        c, tema = cifra(ACORDES_NA_VOLTA, tom), notas(NA_VOLTA, tom)
        c = _ate(c, 36)
        _golpe(m, passo + entra, c[0][2], forca=0.8)
        repete = [(p + q, 2, a, f, False) for p, _, a, f, _ in tema for q in (0, 2)]
        m.tocar('professor', aqui, repete, solta=0.70)
        m.tocar('chip', aqui, repete, tom=-12, solta=0.60)
        m.tocar('orgao', aqui, base(c, 50, 4, 'X.x.'), solta=0.70)
        m.tocar('baixo', aqui, baixo(c, 'X.o.', 32), solta=0.75)
        m.tocar('grave', aqui, baixo(c, 'X---', 32), solta=0.80)
        m.bater('bateria', aqui, _casas(dict(K='X...', A='..x.', M='x...', S='....X...'), 36), pecas)

        # desenhar(): o tema no fim do baixo que desce, com o orgao inteiro, ate o tom de cima.
        aqui = _em(passo + entra + anda)
        c = _ate(cifra('Dm/C Bm7b5 | Bb B7', tom), desenha)
        solo = _ate(notas(DESENHA_NA_VOLTA, tom), desenha)
        if desenha == 28:      # a volta mais curta perde o meio, e nunca a dominante do tom de cima
            c = cifra('Dm/C Bm7b5', tom) + [(16, 4, cifra('Bb', tom)[0][2]), (20, 8, cifra('B7', tom)[0][2])]
            solo = notas('>C5:3 >F5:3 E5:2 >D5:8', tom) + [(16, 4, 77 + tom, 1.0, False), (20, 4, 78 + tom, 1.0, False),
                                                          (24, 4, 81 + tom, 1.0, False)]
        if desenha == 24:
            c = cifra('Dm/C Bm7b5', tom) + [(16, 8, cifra('B7', tom)[0][2])]
            solo = notas('>C5:3 >F5:3 E5:2 >D5:8', tom) + [(16, 4, 78 + tom, 1.0, False), (20, 4, 81 + tom, 1.0, False)]
        _golpe(m, passo + entra + anda, c[0][2])
        m.tocar('solo', aqui, solo, solta=0.95)
        m.tocar('enxame', aqui, solo, tom=-12, solta=0.95)
        m.tocar('orgao', aqui, base(c, 45, 5), solta=0.98)
        m.tocar('robos', aqui, base(c, 52, 5), solta=0.98)
        m.tocar('baixo', aqui, baixo(c, 'X--x--x-', 32))
        m.tocar('grave', aqui, baixo(c, 'X-------', 32), solta=0.95)
        m.tocar('dados', aqui, arpejo(c, '7654321076543210', 60))
        m.bater('bateria', aqui, _casas(dict(K='X.....x...x.....', S='........X.......', H='x.x.x.x.x.x.x.x.',
                                             C='X...............',
                                             X='x...............'), desenha), pecas)
        passo += entra + anda + desenha
        m.bater('bateria', _em(passo - 4), dict(S='x.xX............', K='x.x.............'), pecas)
        m.soltar('efeitos', passo, som.ao_contrario(0.5), 0.9, ate=True)
        giros.append(passo - desenha)

    # bool jogando = true: tudo some, e fica um coracao, cada vez mais depressa, e o tema aos pedacos.
    aqui = _em(passo)
    m.soltar('golpes', passo, som.impacto(), 1.0)
    m.soltar('efeitos', passo, som.desligar(0.5), 0.6)
    for quando in (0, 8, 16, 20, 24, 28, 32, 36, 40, 42, 44, 46, 48, 49, 50, 51, 52, 53, 54, 55):
        m.soltar('golpes', passo + quando, maquina.martelo(), 0.55 + 0.007 * quando)
    m.tocar('grave', aqui, [(p, 7 if p < 16 else 4, 38, 0.9, False) for p in (0, 8, *range(16, 56, 4))], solta=0.80)
    m.tocar('baixo', aqui, [(24 + p, 4, 38, 0.8, False) for p in range(0, 32, 4)], solta=0.90)
    pedacos = notas('>D5:4 r:4 >A5:4 r:4 | >Ab5:4 r:2 F5:2 >Ab5:4 >Eb5:4 | '
                    '>D5:2 r:2 >A5:2 r:2 >Ab5:2 F5:2 >Ab5:2 >Eb5:2 |')
    m.tocar('longe', aqui, pedacos)
    m.tocar('chip', aqui, pedacos, tom=-12, solta=0.50, forca=0.7)
    m.tocar('robos', aqui, base(cifra('Dm | Fm/Ab | Eb'), 50, 4), solta=0.98)
    m.tocar('orgao', aqui + 2, base(_ate(cifra('Eb | C#dim7/A'), 24), 45, 5), solta=0.98)
    m.bater('bateria', aqui + 2.5, dict(S='x.x.x.x.xxxxXXXX'), pecas)
    m.soltar('efeitos', passo + NO_FIM, som.subida(5.0), 0.9, ate=True)

    def defeitos(x):
        # A segunda volta inclina a tela para os dois lados; a terceira da a volta inteira.
        for volta, lados in ((1, (0.0, 0.8, 0.0, -0.8, 0.0)), (2, (0.0, 0.9, 0.0, -0.9, 0.0))):
            a, dura = m.segundos(giros[volta]), VOLTAS[volta][0] / 3.0
            maquina.pender(x, [(a + dura * (0.1 + 0.8 * k / 4.0), lado) for k, lado in enumerate(lados)])
        # E cada volta engasga onde perde o tempo dela.
        comeco = 0
        for _, (entra, anda, desenha), _ in VOLTAS:
            maquina.gaguejar(x, m, comeco + entra - 2, comeco + entra, 0.5)
            comeco += entra + anda + desenha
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
