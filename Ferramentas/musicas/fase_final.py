"""
A musica da prova final do Modo Semestre (a INF 216, depois da oitava prova): o remix da musica da INF 216.

As melodias sao as da secreta (musicas/secreta.py), na mesma ordem das provas; a batida, os baixos e os defeitos sao do
remix (musicas/remix.py). Ela acompanha a luta: uma parte para cada fase do Assets/Attacks/ferreira/fases-final.json, e
dentro de cada uma, os segundos do que acontece nela. Quem muda um tempo da luta muda aqui o trecho dela, que e uma
musica inteira, com o andamento, as faixas e o volume dele.

  segundo   parte
      0,0   a barra da nota: o tema num radio, o numero que sobe ate o cem, a batida quando a barra se solta e a bateria
            quebrada quando ela vira
     26,5   a camera: o rife pesado. Nos dois menus em que o professor pausa o jogo, a musica fica atras da porta; com
            os eixos invertidos, o tema sai de cabeca para baixo; com a camera suave, ele escorrega, e o chao treme
     48,5   a fisica: o jogo de plataforma, com o tom subindo na hora em que a gravidade vira
     88,5   o fogo amigo: o baixo acido, e tres cobras, uma voz para cada uma
    110,5   o FPS: a parte mais corrida, que engasga junto com o jogo e corre atras do que perdeu
    128,5   o save: o tema no piano, numa fita velha, e a subida
    144,5   os poderes: o tema grande, devagar enquanto se escolhe, e depois correndo
    170,5   os creditos, em re maior, que vao se corrompendo ate a linha dos bugs
    194,5   a queda: o som trava com o jogo, o terminal escreve, e o motor se monta, em sol sustenido menor
    202,5   processarEntrada(): o motor mostra as notas, respira, e as pancadas caem com as paredes
    229,5   atualizar(dt): cada passo do motor e uma colcheia, e os dois aceleram juntos, em si menor. Os picos de dt
            travam a musica
    256,5   desenhar(): no escuro, em fa menor, um compasso por varredura da tela
    283,5   while (jogando): as tres funcoes em cada volta, e um tom acima na seguinte, ate voltar a re
    311,5   o break: a maquina para, e o tema volta em re maior, ate o ultimo acorde. O jogo pula para ca na hora em
            que o motor racha
"""

import numpy as np

from . import instrumentos as som
from . import remix, secreta
from .fases import duracoes
from .instrumentos import TAXA
from .mesa import Musica, acabar, volume
from .partitura import (PASSOS, a_partir, alargar, arpejo, baixo, base, cifra, notas, raizes, segunda_voz, trecho,
                        trechos)

ARQUIVO = 'fase_final.ogg'
CORES = ((280.0, 0.7, -1.5), (3600.0, 0.8, 1.2), (10000.0, 1.0, 2.8))


def _bateria():
    """(amostra, volume, lado) de cada peca."""
    return dict(secreta._bateria(), **{
        'P': (remix.palmas(), 0.95, 0.0), 'R': (som.conducao(), 0.5, 0.3), 'A': (som.aro(), 0.8, 0.1)})


def _quebrada():
    """A mesma bateria, tirada de um disco: e dela a batida quebrada."""
    return {'K': (remix.velho(som.bumbo(0.40)), 1.0, 0.0), 'S': (remix.velho(som.caixa(0.85)), 0.95, 0.06),
            'H': (remix.velho(som.chimbal(), 7), 0.55, -0.25), 'O': (remix.velho(som.chimbal(True), 7), 0.50, -0.25),
            'R': (remix.velho(som.conducao(), 7), 0.60, 0.28)}


# A orquestra bate o acorde inteiro numa nota so: a da terca menor e a da maior.
PANCADA = {3: remix.orquestra((0, 7, 12, 15, 19)), 4: remix.orquestra((0, 7, 12, 16, 19))}


def _pancadas(m, compasso, acordes, chao=50):
    """A orquestra em cada um dos 'acordes', na faixa 'pancada'."""
    for passo, dur, a in acordes:
        terca = 3 if (a.raiz + 3) % 12 in a.classes else 4
        m.tocar('pancada', compasso, [(passo, dur, a.grave(chao), 1.0, False)], instrumento=PANCADA[terca])


PRATO = dict(C='X...............')
# A batida quebrada, em dois compassos.
QUEBRA = dict(K='x.x.......xx....' 'x.x.......x.....', S='....X..o.o..X..o' '....X..o.o..X.o.',
              R='x.x.x.x.x.x.x.x.' 'x.x.x.x.x.x.x.x.')
DOIS_TEMPOS = dict(K='X.........x.....', S='....X.......X...')
MEIO_TEMPO = dict(K='X.....x..x......', S='........X.......')


# ---- 1. A barra da nota ----

NO_RADIO = '>D6:3 >A6:3 G6:2 F6:2 G6:2 E6:4 |'
REESCREVE = 'D4:1 E4:1 F4:1 G4:1 A4:1 Bb4:1 C5:1 D5:1 E5:1 F5:1 G5:1 A5:1 Bb5:1 C6:1 C#6:1 E6:1 |'
CEM = 'r:8 >D6:1 >F#6:1 >A6:1 >D7:1 r:4 |'
TEMA_PICOTADO = '''
>D5:1 D5:1 D5:1 >A5:1 A5:1 A5:1 >G5:2 >F5:2 >G5:2 >E5:1 E5:1 E5:2 |
>C5:1 C5:1 C5:1 >F5:1 F5:1 F5:1 >E5:2 >D5:1 D5:1 D5:2 >D5:4 |
'''
DA_BARRA = 'Dm C | F Bb | Dm C | F Bb | F Gm | A7 Dm | A7 | A7'
DA_VIRADA = 'Dm | Csus4 C | F | Bb | F F F Bb/F | Gm | A7 | A7'
FIM_DA_VIRADA = '>E5:6 >A5:6 G5:4 | F5:2 E5:2 >C#5:4 r:8 |'


def _barra():
    # 4,5 s da mao do professor, 11 s da barra deitada e 11 s dela de pe.
    m = Musica([(3, 160.0), (16, 240.0 / 1.375)])
    pecas, quebrada = _bateria(), _quebrada()
    m.faixa('radio', som.sino, -18.5, eco=0.25, sala=0.25, corte=(480.0, 2400.0))
    m.faixa('numero', som.arpejo(0.25), -21.0, eco=0.20, sala=0.15, corte=(250.0, 0.0))
    m.faixa('disco', None, -33.0)
    m.faixa('fundo', som.cordas(700.0, 0.9, 1.2), -24.0, sala=0.4)
    m.faixa('vozes', remix.coro_picotado('a'), -16.5, eco=0.22, sala=0.20, cede=0.20, corte=(200.0, 0.0))
    m.faixa('chip', som.solo_pulso, -18.5, lado=-0.15, eco=0.28, cede=0.15, corte=(220.0, 0.0))
    m.faixa('solo', som.solo_fm, -14.2, eco=0.22, sala=0.10, corte=(200.0, 0.0))
    m.faixa('metais', som.solo_fm, -20.5, eco=0.15, sala=0.30, corte=(120.0, 4200.0))
    m.faixa('dobra', som.solo_pulso, -20.5, lado=0.35, eco=0.20, corte=(250.0, 0.0))
    m.faixa('serras', remix.serras(), -19.5, sala=0.12, cede=0.55, folego=0.11, corte=(190.0, 0.0))
    m.faixa('arpejo', som.arpejo(0.125), -23.5, lado=-0.45, eco=0.20, cede=0.25, corte=(350.0, 0.0))
    m.faixa('baixo', som.baixo_fm, -17.0, cede=0.30)
    m.faixa('rosnado', remix.rosnado, -16.0, cede=0.35)
    m.faixa('quebra', None, -15.5, sala=0.05)
    m.faixa('bateria', None, -15.0, sala=0.06)
    m.faixa('efeitos', None, -20.0, sala=0.25)

    # O numero treme e vai ate ele; ele o reescreve; e o devolve, cheio.
    m.tocar('radio', 0, notas(NO_RADIO))
    m.soltar('disco', 0, remix.vinil(4.4))
    m.tocar('fundo', 0, [(0, 48, 38, 1.0, False), (0, 48, 45, 0.8, False)], solta=1.0)
    m.crescer('fundo', 0, 3, -8.0, 0.0)
    m.tocar('numero', 1, notas(REESCREVE), solta=0.8)
    m.crescer('numero', 1, 2, -9.0, 0.0)
    m.bater('bateria', 1, dict(H='o.o.o.o.oooooooo'), pecas)
    m.crescer('bateria', 1, 2, -8.0, -2.0)
    m.tocar('radio', 2, notas(CEM))
    m.tocar('numero', 2, notas(CEM), solta=0.9)
    m.bater('bateria', 2, dict(S='............xxxX', K='............x.x.'), pecas)
    m.soltar('efeitos', 0, som.impacto(), 0.7)
    m.soltar('efeitos', 2 * 16 + 8, som.ao_contrario(0.75), 0.6, ate=True)

    # A barra se solta: a batida na metade do andamento, e o tema picotado.
    daqui, c = 3, cifra(DA_BARRA)
    m.soltar('efeitos', daqui * 16, som.impacto(), 1.0)
    m.tocar('vozes', daqui, notas(TEMA_PICOTADO), solta=0.80)
    m.tocar('chip', daqui, notas(TEMA_PICOTADO), solta=0.55)
    m.tocar('solo', daqui + 2, notas(secreta.TEMA))
    m.tocar('vozes', daqui + 2, segunda_voz(notas(TEMA_PICOTADO), trechos(c, 0, 2)), solta=0.80, forca=0.8)
    alto = notas(secreta.TEMA_MAIS_ALTO)
    m.tocar('solo', daqui + 4, alto)
    m.tocar('dobra', daqui + 4, segunda_voz(alto, a_partir(c, 4)))
    chega = trecho(notas(secreta.SOLO_QUE_CHEGA), 2, 4)
    m.tocar('solo', daqui + 6, chega)
    m.tocar('dobra', daqui + 6, segunda_voz(chega, a_partir(c, 6)))
    m.tocar('chip', daqui + 6, chega, tom=-12)
    m.tocar('serras', daqui, base(trechos(c, 0, 7), 57, 3, 'x..x..x.x..x..x.'), solta=0.75)
    m.tocar('serras', daqui + 7, base(cifra('A7'), 57, 4, 'x.x.x...........'), solta=0.75)
    m.tocar('baixo', daqui, baixo(trechos(c, 0, 6), 'X--x--x-X--x--x-', 28), solta=0.85)
    m.tocar('baixo', daqui + 6, baixo(cifra('A7'), 'X.x.X.x.X.x.X.x.', 28), solta=0.80)
    m.tocar('baixo', daqui + 7, baixo(cifra('A7'), 'X.x.X...........', 28), solta=0.80)
    m.tocar('arpejo', daqui + 4, arpejo(trechos(a_partir(c, 4), 0, 3), '0213243524354657', 62), solta=0.85)
    m.bater('bateria', daqui, dict(MEIO_TEMPO, H='x.x.x.x.x.x.x.x.'), pecas, 4)
    m.bater('quebra', daqui + 2, dict(QUEBRA, K='................' * 2, S='.......o.o.....o' '.......o.o....o.'),
            quebrada)
    m.bater('bateria', daqui + 4, dict(K='X...X...X...X...', P='....x.......x...', H='x.x.x.x.x.x.x.x.',
                                       O='..x...x...x...x.'), pecas, 2)
    m.bater('bateria', daqui + 6, dict(K='X...X...X...X...', S='x.x.x.x.xxxxxxxx'), pecas)
    m.bater('bateria', daqui + 7, dict(K='x...X...........', S='xxxxX...........', C='....X...........'), pecas)
    for compasso in (0, 4):
        m.bater('bateria', daqui + compasso, PRATO, pecas)
    m.soltar('efeitos', (daqui + 8) * 16, som.subida(2.6), 0.6, ate=True)
    m.soltar('efeitos', (daqui + 8) * 16, som.ao_contrario(0.68), 0.9, ate=True)

    # Ela vira: a bateria quebrada, e por cima dela o tema na metade da velocidade.
    daqui, c = 11, cifra(DA_VIRADA)
    solo = (alargar(notas(secreta.TEMA), 2)
            + [(p + 64, d, a, f, l) for p, d, a, f, l in alargar(trecho(notas(secreta.TEMA_MAIS_ALTO), 0, 1), 2)]
            + [(p + 96, d, a, f, l) for p, d, a, f, l in notas(FIM_DA_VIRADA)])
    m.soltar('efeitos', daqui * 16, som.impacto(), 1.0)
    m.tocar('solo', daqui, solo, solta=0.96)
    m.tocar('metais', daqui, solo, tom=-12, solta=0.96)
    m.tocar('dobra', daqui + 4, segunda_voz(trecho(solo, 4, 8), a_partir(c, 4)))
    m.tocar('chip', daqui + 3, notas('r:4 F5:2 Bb5:2 D6:2 F6:2 D6:2 Bb5:2'), solta=0.8)
    m.tocar('serras', daqui, base(trechos(c, 0, 7), 57, 4), solta=0.99)
    m.tocar('serras', daqui + 7, base(cifra('A7'), 57, 4, 'x-------........'), solta=0.95)
    m.tocar('rosnado', daqui, baixo(trechos(c, 0, 7), 'X-----x---x-----', 28), solta=0.97)
    m.tocar('rosnado', daqui + 7, baixo(cifra('A7'), 'X--x--X-........', 28), solta=0.90)
    m.tocar('arpejo', daqui, arpejo(trechos(c, 0, 7), '0213243524354657', 62), solta=0.85)
    m.tocar('vozes', daqui, base(trechos(c, 0, 7), 65, 2, '..x..x....x..x..'), solta=0.55, forca=0.7)
    m.bater('quebra', daqui, QUEBRA, quebrada, 3)
    m.bater('bateria', daqui, DOIS_TEMPOS, pecas, 6)
    m.bater('quebra', daqui + 6, dict(K='x.x.......x.x.x.', S='....X..o.ox.X.xx', R='x.x.x.x.x.x.x.x.'), quebrada)
    m.bater('bateria', daqui + 6, dict(K='X.........x.....', S='....X.......X.x.'), pecas)
    m.bater('bateria', daqui + 7, dict(K='X..x..X.........', S='X..x..X.........', C='X.....X.........'), pecas)
    for compasso in (0, 4):
        m.bater('bateria', daqui + compasso, PRATO, pecas)
    m.soltar('efeitos', 19 * 16, som.ao_contrario(0.68), 1.0, ate=True)
    return m, -12.6, None


# ---- 2. A camera ----

# Os segundos da prova (JogosDigitais.h, HudHostil): os dois menus que pausam o jogo, e os pisoes da camera suave, um a
# cada 1,25 s. Cada pedaco tem os compassos dele: 5, 1 e meio, 3 e meio, 1 e meio, 3 e 2.
DA_CAMERA = ((5, 6.8), (1.5, 2.2), (3.5, 4.6), (1.5, 2.2), (3, 3.75), (2, 2.45))
RIFE = secreta.CORDAS_DO_RIFE + '>A1:3 >A1:3 A1:2 r:8 |'
ACORDES_DO_RIFE = 'Dm | Dm | Bb | A | A7'
SOLO_DA_CAMERA = '''
>A5:6 >D6:6 C6:4 |
A5:4 C6:4 A5:8 |
>Bb5:6 >F6:6 E6:4 |
>C#6:6 E6:2 A5:8 |
A5:1 C#6:1 E6:1 C#6:1 A5:1 G5:1 E5:1 G5:1 >A5:8 |
'''
# Os eixos invertidos: cada nota do tema do outro lado do fa, o la pelo re, o sol pelo mi.
DO_AVESSO = 'Dm C | Bb F | Bb C | Gm -'
TEMA_DO_AVESSO = '''
>A5:3 >D5:3 E5:2 F5:2 E5:2 G5:4 |
>Bb5:3 >F5:3 G5:2 A5:8 |
>F5:3 >Bb4:3 C5:2 D5:2 C5:2 E5:4 |
>G5:3 >D5:3 E5:2 r:8 |
'''
RIFE_DO_AVESSO = '''
>D2:3 >D2:3 D2:2 r:2 >C2:2 >B1:2 >C2:2 |
>Bb1:3 >Bb1:3 Bb1:2 r:2 >F1:2 >G1:2 >A1:2 |
>Bb1:3 >Bb1:3 Bb1:2 r:2 >C2:2 >D2:2 >E2:2 |
>G1:3 >G1:3 G1:2 r:8 |
'''
# A camera suave: ela chega atrasada em cada nota.
SUAVE = 'Dm | Bb | Gm'
SOLO_SUAVE = '''
>D5:4 ~A5:4 ~G5:4 ~F5:4 |
>F5:4 ~D6:4 ~C6:4 ~Bb5:4 |
>Bb5:4 ~A5:4 ~G5:4 ~D5:4 |
'''
VOLTA_A_CASA = 'A7 | C7'
SOLO_DA_VOLTA_A_CASA = '''
>A5:2 C#6:1 A5:1 >G5:2 A5:1 G5:1 >E5:2 G5:1 E5:1 >C#5:2 E5:1 G5:1 |
>Bb5:2 G5:1 E5:1 >C5:2 E5:1 G5:1 >C6:4 r:4 |
'''


def _camera():
    m = Musica([(quantos, 240.0 * quantos / segundos) for quantos, segundos in DA_CAMERA])
    pecas, quebrada = _bateria(), _quebrada()
    m.faixa('guitarra', som.guitarra(False), -16.6, sala=0.05, cede=0.20)
    m.faixa('uau', remix.uau(5.9), -16.0, cede=0.30)
    m.faixa('baixo', som.baixo_fm, -17.0, cede=0.30)
    m.faixa('rosnado', remix.rosnado, -16.5, cede=0.35)
    m.faixa('solo', som.solo_fm, -14.5, eco=0.22, sala=0.10, corte=(200.0, 0.0))
    m.faixa('chip', som.solo_pulso, -16.5, lado=-0.10, eco=0.18, corte=(220.0, 0.0))
    m.faixa('dobra', som.solo_pulso, -20.0, lado=0.35, eco=0.20, corte=(250.0, 0.0))
    m.faixa('escorrega', remix.escorrega, -14.5, eco=0.20, sala=0.18, corte=(200.0, 0.0))
    m.faixa('coro', som.coro, -20.0, sala=0.35, cede=0.30, corte=(180.0, 0.0))
    m.faixa('serras', remix.serras(), -20.5, sala=0.12, cede=0.50, folego=0.10, corte=(190.0, 0.0))
    m.faixa('arpejo', som.arpejo(0.125), -23.0, lado=-0.45, eco=0.18, cede=0.25, corte=(350.0, 0.0))
    m.faixa('pancada', None, -20.0, sala=0.25)
    m.faixa('quebra', None, -16.0, sala=0.05)
    m.faixa('bateria', None, -13.8, sala=0.07)
    m.faixa('percussao', None, -20.0, sala=0.30)
    m.faixa('efeitos', None, -20.0, sala=0.25)
    livre, menu, avesso, menu2, suave, casa = 0, 5, 6.5, 10, 11.5, 14.5

    # O rife, na metade do andamento, com o baixo abrindo a boca em cada nota.
    c = cifra(ACORDES_DO_RIFE)
    m.soltar('efeitos', 0, som.impacto(), 1.0)
    m.tocar('guitarra', livre, notas(RIFE), solta=0.92)
    m.tocar('uau', livre, notas(RIFE), solta=0.94)
    m.tocar('solo', livre, notas(SOLO_DA_CAMERA))
    m.tocar('dobra', livre, segunda_voz(notas(SOLO_DA_CAMERA), c))
    m.tocar('coro', livre, base(c, 57, 3), solta=0.98)
    m.tocar('arpejo', livre, arpejo(c, '0.3.2.4.3.5.4.2.', 62), solta=0.9)
    _pancadas(m, livre, cifra('Dm | - | Bb | - | -'), 54)
    m.bater('bateria', livre, dict(MEIO_TEMPO, H='x.x...x.x.x...x.', O='....x.......x...'), pecas, 4)
    m.bater('quebra', livre, dict(S='....o..o.o..o..o' '....o..o.o..o.o.', R='x.x.x.x.x.x.x.x.' * 2), quebrada, 2)
    m.bater('bateria', livre + 4, dict(K='X..X..X.x...x...', S='X..X..X...x.xxxX', C='X.....X.........'), pecas)
    for compasso in (0, 2):
        m.bater('bateria', livre + compasso, dict(PRATO, T='X...............'), pecas)

    # Os menus: o jogo parado, e so o rife atras da porta.
    for menu_em, comeco in ((menu, 0), (menu2, 2)):
        parado = [(p, d, a, f, l) for p, d, a, f, l in trecho(notas(RIFE), comeco, comeco + 2) if p < 20]
        acordes = [(p, min(d, 24 - p), a) for p, d, a in trechos(a_partir(cifra('Dm | Dm | Gm | A7'), comeco), 0, 2)]
        m.tocar('baixo', menu_em, parado, solta=0.92)
        m.tocar('guitarra', menu_em, parado, solta=0.92, forca=0.7)
        m.tocar('coro', menu_em, base(acordes, 57, 4), solta=1.0)
        m.tocar('serras', menu_em, base(acordes, 57, 4), solta=1.0)
        m.bater('bateria', menu_em, dict(K='x.......x.......' '................',
                                         H='x.x.x.x.x.x.x.x.' 'x.x.x.x.........',
                                         S='................' 'xxxxxxxX........'), pecas)
        m.soltar('efeitos', menu_em * 16 + 24, som.ao_contrario(0.9), 1.0, ate=True)

    # Os eixos invertidos: o tema do avesso, com a batida quebrada.
    c = cifra(DO_AVESSO)
    m.soltar('efeitos', avesso * 16, som.impacto(), 1.0)
    m.tocar('guitarra', avesso, notas(RIFE_DO_AVESSO), solta=0.92)
    m.tocar('rosnado', avesso, notas(RIFE_DO_AVESSO), solta=0.95)
    m.tocar('chip', avesso, notas(TEMA_DO_AVESSO))
    m.tocar('solo', avesso, notas(TEMA_DO_AVESSO), forca=0.85)
    m.tocar('dobra', avesso, segunda_voz(notas(TEMA_DO_AVESSO), c))
    m.tocar('serras', avesso, base(c, 57, 3, 'x..x..x.x..x..x.'), solta=0.70)
    m.tocar('arpejo', avesso, arpejo(c, '7564534253423120', 60), solta=0.85)
    m.bater('quebra', avesso, QUEBRA, quebrada)
    m.bater('quebra', avesso + 2, {p: d[:16] for p, d in QUEBRA.items()}, quebrada)
    m.bater('bateria', avesso, DOIS_TEMPOS, pecas, 3)
    m.bater('bateria', avesso + 3, dict(K='X.....x.........', S='....X.x.........'), pecas)
    m.bater('bateria', avesso, PRATO, pecas)

    # A camera suave: o tema escorregando de nota em nota, e um pisao por compasso.
    c = cifra(SUAVE)
    m.tocar('escorrega', suave, notas(SOLO_SUAVE))
    m.tocar('uau', suave, baixo(c, 'X-------x---x---', 28), solta=0.97, instrumento=remix.uau(6.4, 110.0, 1500.0))
    m.tocar('coro', suave, base(c, 57, 4), solta=0.98)
    m.tocar('serras', suave, base(c, 57, 4), solta=0.98)
    m.tocar('guitarra', suave, raizes(c, 'X-------------..', 28), solta=0.95)
    _pancadas(m, suave, c, 54)
    m.bater('bateria', suave, dict(K='X.....x...x.....', S='X.......X.......', H='..x...x...x...x.',
                                   C='X...............'), pecas, 3)
    m.bater('percussao', suave, dict(T='X.......x...x...'), pecas, 3)
    for compasso in range(3):
        m.soltar('efeitos', (suave + compasso) * 16, som.impacto(), 1.0)

    # A volta para casa: a corrida ate o fa do jogo de plataforma.
    c, solo = cifra(VOLTA_A_CASA), notas(SOLO_DA_VOLTA_A_CASA)
    m.soltar('efeitos', casa * 16, som.impacto(), 1.0)
    m.tocar('solo', casa, solo)
    m.tocar('chip', casa, solo, tom=-12)
    m.tocar('baixo', casa, baixo(c, 'X.x.X.x.X.x.X...', 28), solta=0.80)
    m.tocar('guitarra', casa, raizes(c, 'X.xxX.xxX.xxX...', 33), solta=0.95, instrumento=som.guitarra(True))
    m.tocar('coro', casa, base(c, 57, 4, 'x-----------....'), solta=0.98)
    m.bater('bateria', casa, dict(K='X...X...X...X...', S='x.x.x.x.x.x.xxxx', C='X...............'), pecas)
    m.bater('bateria', casa + 1, dict(K='X...X...X.......', S='xxxxxxxxX.......',
                                      **{'1': '.........xx.....', '3': '...........x....'}),
            pecas)

    def defeitos(x):
        for de in (6.8, 13.6):
            remix.abafar(x, de, de + 2.2, [(de, 3000.0), (de + 0.10, 420.0), (de + 1.5, 520.0), (de + 2.2, 4500.0)])
    return m, -10.9, defeitos


# ---- 3. A fisica ----

# Cada lado da gravidade dura dez segundos, que sao oito compassos: o tom vira com ela. O ultimo cai ate re menor.
LADOS = (0, 3, -6, -3)
PLATAFORMA = 'F | Bb | C7 | F | Dm | Bb | C7 | Eb7'
ULTIMO_LADO = 'F | Bb | C7 | F | Dm | Bb'


def _fisica():
    m = Musica([(32, 192.0)])
    pecas, quebrada, chip = _bateria(), _quebrada(), secreta._bateria_de_8_bits()
    m.faixa('solo8', som.solo_pulso, -14.2, eco=0.12, corte=(200.0, 0.0))
    m.faixa('solo', som.solo_fm, -16.0, eco=0.20, sala=0.08, corte=(200.0, 0.0))
    m.faixa('dobra', som.solo_pulso, -20.0, lado=0.35, eco=0.18, corte=(250.0, 0.0))
    m.faixa('baixo8', som.baixo_triangulo, -16.5)
    m.faixa('baixo', som.baixo_fm, -17.0, cede=0.30)
    m.faixa('rosnado', remix.rosnado, -16.8, cede=0.35)
    m.faixa('acordes8', som.arpejo(0.25), -21.5, lado=0.30, eco=0.15, corte=(300.0, 0.0))
    m.faixa('pincas', remix.pinca(3000.0, 0.07), -19.0, sala=0.10, cede=0.30, corte=(220.0, 0.0))
    m.faixa('serras', remix.serras(), -20.0, sala=0.12, cede=0.50, folego=0.10, corte=(190.0, 0.0))
    m.faixa('arpejo', som.arpejo(0.125), -22.5, lado=-0.45, eco=0.18, cede=0.20, corte=(350.0, 0.0))
    m.faixa('guitarra', som.guitarra(True), -19.5, lado=0.10, cede=0.20)
    m.faixa('coro', som.coro, -19.5, sala=0.35, cede=0.30, corte=(180.0, 0.0))
    m.faixa('metais', som.solo_fm, -21.0, eco=0.15, sala=0.30, corte=(120.0, 4200.0))
    m.faixa('bateria8', None, -15.5)
    m.faixa('quebra', None, -16.0, sala=0.05)
    m.faixa('bateria', None, -15.0, sala=0.06)
    m.faixa('efeitos', None, -21.0, sala=0.25)

    for lado, tom in enumerate(LADOS):
        parte, ultimo = 8 * lado, lado == 3
        c = cifra(ULTIMO_LADO if ultimo else PLATAFORMA, tom)
        solo = trecho(notas(secreta.SOLO_DA_PLATAFORMA, tom), 0, 6 if ultimo else 8)
        # O tom vira na hora em que a gravidade vira.
        m.soltar('efeitos', parte * 16, som.impacto(), 0.8 if lado else 0.5)
        m.tocar('solo8', parte, solo, solta=0.85)
        # O contratempo, que e o do remix: os acordes caem entre as batidas.
        m.tocar('acordes8', parte, base(c, 60, 3, '..x...x...x...x.'), solta=0.60)
        if lado == 0:
            m.tocar('baixo8', parte, baixo(c, 'x..x..o.x..5..o.', 40), solta=0.85)
            m.bater('bateria8', parte, dict(K='x.....x...x.....', S='........x.......', H='x.x.x.x.x.x.x.xx'), chip, 7)
        if lado == 1:
            m.tocar('baixo8', parte, baixo(c, 'x..x..o.x..5..o.', 40), solta=0.85, forca=0.7)
            m.tocar('baixo', parte, baixo(c, 'X..x..o.x.x5..o.', 28), solta=0.75)
            m.tocar('pincas', parte, base(c, 60, 3, '..x..x....x..x..'), solta=0.60)
            m.tocar('dobra', parte, segunda_voz(solo, c), solta=0.85)
            m.tocar('arpejo', parte, arpejo(c, '0.1.2.1.3.2.1.2.', 60), solta=0.7)
            m.bater('bateria', parte, dict(MEIO_TEMPO, H='x.xxx.x.x.xxx.x.', O='......x.......x.'), pecas, 7)
        if lado == 2:
            # O moedor: tudo pesado, e a oitava de baixo do solo.
            m.tocar('solo', parte, solo, tom=-12)
            m.tocar('rosnado', parte, baixo(c, 'X--x--x-X--x--x-', 28), solta=0.90)
            m.tocar('guitarra', parte, raizes(c, 'X.xxX.xxX.xxX.xx', 33), solta=0.95)
            m.tocar('pincas', parte, base(c, 60, 3, '..x..x....x..x..'), solta=0.60)
            m.tocar('arpejo', parte, arpejo(c, '0121324312132431', 60), solta=0.85)
            m.bater('bateria', parte, dict(K='X.x...x.x.x...x.', S='........X......o', H='x.x.x.x.x.x.x.x.',
                                           P='........x.......'), pecas, 7)
            m.bater('quebra', parte, dict(QUEBRA, K='................' * 2, S='....o..o.o..o..o' '....o..o.o..o.o.'),
                    quebrada, 3)
        if ultimo:
            # O ultimo lado: a batida quebrada inteira, com o coro.
            m.tocar('solo', parte, solo)
            m.tocar('dobra', parte, segunda_voz(solo, c), solta=0.85)
            m.tocar('metais', parte, base(c, 50, 3), solta=0.95)
            m.tocar('rosnado', parte, baixo(c, 'X-----x---x-----', 28), solta=0.95)
            m.tocar('serras', parte, base(c, 57, 4), solta=0.98)
            m.tocar('coro', parte, base(c, 57, 3), solta=0.98)
            m.tocar('arpejo', parte, arpejo(c, '0213243524354657', 60), solta=0.85)
            m.bater('quebra', parte, QUEBRA, quebrada, 3)
            m.bater('bateria', parte, DOIS_TEMPOS, pecas, 6)
        else:
            # O desafio acaba aos 9,2 s de cada lado, e a virada enche o que falta.
            vira = dict(K='x...x...x.......', S='....x...x.x.xxxx')
            m.bater('bateria8', parte + 7, dict(vira, H='x.x.x.x.........'), chip)
            if lado:
                m.bater('bateria', parte + 7, dict(vira, **{'1': '......x..x......', '2': '...........x....'}), pecas)
        if lado:
            m.bater('bateria', parte, PRATO, pecas)
    m.crescer('bateria', 8, 16, -3.0, -1.5)

    queda, c = 30, cifra(secreta.QUEDA)
    solo = notas(secreta.SOLO_DA_QUEDA)
    m.tocar('solo8', queda, solo)
    m.tocar('solo', queda, solo, tom=-12)
    m.tocar('dobra', queda, segunda_voz(solo, c))
    m.tocar('baixo', queda, baixo(c, 'X.x.X.x.X.x.X.x.', 28), solta=0.85)
    m.tocar('serras', queda, base(c, 57, 4, 'x-------x---x---'), solta=0.85)
    m.tocar('coro', queda, base(c, 57, 4), solta=0.98)
    m.bater('bateria', queda, dict(K='X...X...X...X...', S='x...x...x.x.x.x.', C='X...............'), pecas)
    m.bater('bateria', queda + 1, dict(K='X...X...X...X...', S='xoxoxoxoxxxxxxXX'), pecas)
    m.soltar('efeitos', 32 * 16, som.subida(2.4), 0.6, ate=True)
    return m, -12.0, None


# ---- 4. O fogo amigo ----

AS_COBRAS = 'Dm | Dm | Eb | Eb | Dm | Dm | Bb | A7 | Dm | Eb | Bb | A7'
# O baixo acido, por cima da nota 'D': cada compasso o leva para o acorde dele.
ACIDO_MENOR = '>D2:1 D2:1 D3:1 D2:1 >Eb2:1 D2:1 F2:1 ~D2:1 >D2:1 D3:1 D2:1 C2:1 >Eb2:1 ~D2:1 C#2:1 ~D2:1 |'
ACIDO_MAIOR = '>D2:1 D2:1 D3:1 D2:1 >E2:1 D2:1 F#2:1 ~D2:1 >D2:1 D3:1 D2:1 A1:1 >E2:1 ~F#2:1 A2:1 ~D2:1 |'
ACIDO_DA_VOLTA = '>A1:1 A1:1 A2:1 A1:1 >Bb1:1 A1:1 C#2:1 ~A1:1 >E2:1 A1:1 G2:1 A1:1 >Bb1:1 ~C#2:1 E2:1 ~G2:1 |'
# As tres cobras: a do meio, a da esquerda, meio compasso atras, e a da direita, por baixo.
COBRA_DO_MEIO = '''
r:16 |
>D5:1 Eb5:1 F5:1 Eb5:1 >D5:4 r:8 |
>Eb5:1 F5:1 G5:1 Ab5:1 >Bb5:4 r:8 |
Bb5:1 C6:1 Db6:1 C6:1 Bb5:1 Ab5:1 G5:1 F5:1 Eb5:1 F5:1 G5:1 F5:1 Eb5:1 D5:1 C#5:1 D5:1 |
'''
COBRA_DA_ESQUERDA = '''
r:16 |
r:8 >D5:1 Eb5:1 F5:1 Eb5:1 >D5:4 |
r:8 >Eb5:1 F5:1 G5:1 Ab5:1 >Bb5:4 |
G5:1 Ab5:1 Bb5:1 Ab5:1 G5:1 F5:1 Eb5:1 D5:1 C5:1 D5:1 Eb5:1 D5:1 C5:1 Bb4:1 A4:1 Bb4:1 |
'''
COBRA_DA_DIREITA = '''
r:16 |
r:16 |
r:4 >Eb4:1 F4:1 G4:1 Ab4:1 >Bb4:4 r:4 |
>Eb4:1 F4:1 G4:1 Ab4:1 >Bb4:4 >G4:4 >F4:4 |
'''
# No meio, o tema por cima, e elas nos vaos dele.
NOS_VAOS = '''
r:16 |
r:8 D5:1 Eb5:1 F5:1 Eb5:1 >D5:4 |
r:12 F5:1 G5:1 A5:1 Bb5:1 |
r:12 E5:1 G5:1 Bb5:1 A5:1 |
'''
SOLO_DAS_COBRAS = '''
>D5:3 >A5:3 G5:2 F5:2 G5:2 E5:4 |
>Eb5:3 >Bb5:3 Ab5:2 G5:2 Ab5:2 F5:4 |
>Bb5:3 >F6:3 Eb6:2 D6:2 Eb6:2 C6:4 |
>A5:3 >C#6:3 Bb5:2 G5:2 E5:2 C#5:4 |
'''


def _cobras():
    m = Musica([(12, 240.0 * 12 / 22.0)])
    pecas, quebrada = _bateria(), _quebrada()
    m.faixa('acido', remix.acido(), -15.0, eco=0.10, cede=0.35)
    m.faixa('grave', remix.grave, -17.5, cede=0.45)
    m.faixa('meio', som.solo_pulso, -15.2, eco=0.18, corte=(220.0, 0.0))
    m.faixa('esquerda', som.solo_pulso, -17.0, lado=-0.65, eco=0.15, corte=(220.0, 0.0))
    m.faixa('direita', som.solo_fm, -17.0, lado=0.60, eco=0.12, corte=(180.0, 0.0))
    m.faixa('solo', som.solo_fm, -14.3, eco=0.20, sala=0.08, corte=(200.0, 0.0))
    m.faixa('dobra', som.solo_pulso, -20.0, lado=0.30, eco=0.18, corte=(250.0, 0.0))
    m.faixa('pincas', remix.pinca(2600.0, 0.08), -20.5, sala=0.15, eco=0.20, cede=0.35, corte=(220.0, 0.0))
    m.faixa('coro', som.coro, -21.0, sala=0.35, cede=0.35, corte=(180.0, 0.0))
    m.faixa('guitarra', som.guitarra(False), -20.0, cede=0.25)
    m.faixa('quebra', None, -18.5, sala=0.05)
    m.faixa('bateria', None, -13.8, sala=0.06)
    m.faixa('efeitos', None, -21.0, sala=0.25)

    c = cifra(AS_COBRAS)
    # O filtro do baixo abre de quatro em quatro compassos.
    por_acorde = {'Dm': (ACIDO_MENOR, 0), 'Eb': (ACIDO_MENOR, 1), 'Bb': (ACIDO_MAIOR, -4), 'A7': (ACIDO_DA_VOLTA, 0)}
    for compasso, nome in enumerate(AS_COBRAS.split(' | ')):
        linha, tom = por_acorde[nome]
        m.tocar('acido', compasso, notas(linha, tom), solta=0.90,
                instrumento=remix.acido((480.0, 720.0, 1000.0)[compasso // 4]))
    m.tocar('grave', 0, baixo(c, 'X-------x-----x-', 28), solta=0.95)
    m.tocar('meio', 0, notas(COBRA_DO_MEIO))
    m.tocar('esquerda', 0, notas(COBRA_DA_ESQUERDA))
    m.tocar('direita', 0, notas(COBRA_DA_DIREITA))
    m.tocar('coro', 2, base(trechos(a_partir(c, 2), 0, 2), 57, 3), solta=0.98)

    tema = trecho(notas(secreta.PRIMEIRA_COBRA), 4, 8)
    m.tocar('solo', 4, tema)
    m.tocar('dobra', 4, segunda_voz(tema, a_partir(c, 4)))
    m.tocar('esquerda', 4, notas(NOS_VAOS))
    m.tocar('direita', 4, notas(NOS_VAOS), tom=-12)
    m.tocar('pincas', 4, base(trechos(a_partir(c, 4), 0, 4), 60, 3, '..x..x..x..x..x.'), solta=0.60)

    # No fim, as tres correm juntas atras do tema, que sobe meio tom.
    fim, solo = a_partir(c, 8), notas(SOLO_DAS_COBRAS)
    m.tocar('solo', 8, solo)
    m.tocar('meio', 8, solo, tom=-12)
    m.tocar('dobra', 8, segunda_voz(solo, fim))
    m.tocar('esquerda', 8, arpejo(fim, '3210321032103210', 62), solta=0.70, forca=0.8)
    m.tocar('direita', 8, arpejo(fim, '0123012301230123', 50), solta=0.70, forca=0.8)
    m.tocar('coro', 8, base(fim, 57, 4), solta=0.98)
    m.tocar('guitarra', 8, raizes(fim, 'X--x--x---------', 33), solta=0.95)
    m.tocar('pincas', 8, base(fim, 60, 3, '..x..x..x..x..x.'), solta=0.60)

    reto = dict(K='X...X...X...X...', H='x.oxx.oxx.oxx.ox')
    m.soltar('efeitos', 0, som.impacto(), 0.9)
    m.bater('bateria', 0, dict(K='X...X...X...X...'), pecas)
    m.bater('bateria', 1, dict(reto, P='....x.......x...'), pecas, 2)
    m.bater('bateria', 3, dict(reto, K='X...X...X...X.x.', P='....x.......x.xx'), pecas)
    m.bater('bateria', 4, dict(reto, P='....x.......x...', O='..x...x...x...x.'), pecas, 3)
    m.bater('bateria', 7, dict(K='X...X...X...X...', P='....x.......x...', S='........x.x.xxxx', O='..x...x.........'),
            pecas)
    m.bater('bateria', 8, dict(reto, S='....X.......X..o', P='....x.......x...', O='..x...x...x...x.'), pecas, 3)
    m.bater('bateria', 11, dict(K='X...X...X...X...', S='x.x.x.x.xxxxxxXX'), pecas)
    m.bater('quebra', 8, QUEBRA, quebrada)
    m.bater('quebra', 10, {p: d[:16] for p, d in QUEBRA.items()}, quebrada)
    for compasso in (4, 8, 10):
        m.bater('bateria', compasso, PRATO, pecas)
    m.soltar('efeitos', 4 * 16, som.subida(1.8), 0.5, ate=True)
    m.soltar('efeitos', 8 * 16, som.subida(1.8), 0.5, ate=True)
    m.soltar('efeitos', 12 * 16, som.subida(1.4), 0.6, ate=True)
    return m, -11.2, None


# ---- 5. O FPS ----

# O jogo engasga aos 4 s e a cada 3,4 s (RegrasTrocadas::kPrimeiroEngasgo, kEntreEngasgos): tres compassos, e depois
# de dois e meio em dois e meio. Ele fica preso 0,55 s, e corre o que devia em 0,16. O ultimo segura ate o save.
ENGASGOS = (4.0, 7.4, 10.8, 14.2)
PRESO, SALTO = 0.55, 0.16
ACORDES_DO_FPS = 'Dm | Bb | Gm | A | Dm | Bb | C | F | Gm | Dm/F | Em7b5 | A7 | A7'


def _fps():
    m = Musica([(3, 180.0), (10, 2400.0 / 13.6), (1, 600.0)])
    pecas, quebrada = _bateria(), _quebrada()
    m.faixa('solo', som.solo_fm, -13.8, eco=0.18, sala=0.08, corte=(180.0, 0.0))
    m.faixa('chip', som.solo_pulso, -20.0, lado=-0.10, eco=0.15, corte=(250.0, 0.0))
    m.faixa('dobra', som.solo_pulso, -20.0, lado=0.35, eco=0.18, corte=(250.0, 0.0))
    m.faixa('serras', remix.serras(), -18.5, sala=0.12, cede=0.55, folego=0.10, corte=(190.0, 0.0))
    m.faixa('arpejo', som.arpejo(0.125), -23.0, lado=-0.45, eco=0.18, cede=0.20, corte=(350.0, 0.0))
    m.faixa('rosnado', remix.rosnado, -16.2, cede=0.35)
    m.faixa('baixo', som.baixo_fm, -18.0, cede=0.30)
    m.faixa('guitarra', som.guitarra(True), -19.0, cede=0.20)
    m.faixa('coro', som.coro, -19.5, sala=0.35, cede=0.30, corte=(180.0, 0.0))
    m.faixa('quebra', None, -14.8, sala=0.05)
    m.faixa('bateria', None, -14.6, sala=0.06)
    m.faixa('efeitos', None, -21.0, sala=0.25)

    c, solo = cifra(ACORDES_DO_FPS), trecho(notas(secreta.SOLO_SEM_LIMITE), 0, 12)
    corre = trechos(c, 0, 12)
    m.soltar('efeitos', 0, som.impacto(), 1.0)
    m.tocar('solo', 0, solo, tom=-12)
    m.tocar('chip', 0, trecho(solo, 0, 4))
    m.tocar('chip', 8, trecho(solo, 8, 12))
    m.tocar('dobra', 0, segunda_voz(solo, corre), tom=-12)
    m.tocar('serras', 0, base(corre, 57, 4), solta=0.98)
    m.tocar('arpejo', 0, arpejo(corre, '0213243524354657', 60), solta=0.85)
    m.tocar('rosnado', 0, baixo(corre, 'X-----x---x--x--', 28), solta=0.95)
    m.tocar('guitarra', 4, raizes(trechos(a_partir(c, 4), 0, 8), 'X.xxX.xxX.xxX.xx', 33), solta=0.95)
    m.tocar('coro', 8, base(trechos(a_partir(c, 8), 0, 4), 57, 4), solta=0.98)
    m.bater('quebra', 0, QUEBRA, quebrada, 5)
    m.bater('bateria', 0, DOIS_TEMPOS, pecas, 11)
    m.bater('bateria', 8, dict(H='x.o.x.o.x.o.x.o.'), pecas, 3)
    m.bater('quebra', 10, {p: d[:16] for p, d in QUEBRA.items()}, quebrada)
    m.bater('bateria', 11, dict(K='x...x...x...x...', S='xxxxxxxxxxxxxxxX'), pecas)
    for compasso in (0, 4, 8):
        m.bater('bateria', compasso, PRATO, pecas)
    # O jogo trava.
    trava, a7 = 'X.X.XXXX........', cifra('A7')
    m.bater('bateria', 12, dict(K=trava, S=trava), pecas)
    m.tocar('baixo', 12, baixo(a7, trava, 33), solta=0.70)
    m.tocar('guitarra', 12, raizes(a7, trava, 33), solta=0.70)
    m.tocar('serras', 12, base(a7, 57, 4, trava), solta=0.70)
    m.tocar('solo', 12, [(p, d, 81, f, l) for p, d, _, f, l in baixo(a7, trava, 33)], solta=0.70)

    def defeitos(x):
        # O tamanho do pedaco preso, em semicolcheias: igual, cada vez menor, e cada vez maior.
        cada = 0.085
        for onde, pedacos in zip(ENGASGOS, ((1,), (1, 1, 0.5), (0.5,), (2, 1, 1, 0.5, 0.5, 0.25))):
            remix.engasgar(x, onde, PRESO, SALTO, [p * cada for p in pedacos])
    return m, -10.7, defeitos


# ---- 6. O save ----

# A mao esquerda, sem a fundamental, que e do baixo: assim nao sobra meio tom entre duas notas graves.
MAO_ESQUERDA = 'Dm7 | Gm7 Em7b5 | Fadd9 | Fmaj7 | Gm7 | Em7b5 | Fadd9 Fadd9 Fadd9 Gm7 | A7sus4'
# Os instantes em que o segundo disquete, o corrompido, deixa a marca dele: (segundo, quanto dura).
CORROMPIDO = ((3.0, 0.30), (5.45, 0.18), (6.95, 0.35), (9.25, 0.22), (9.95, 0.50))
SOLO_DA_SUBIDA = '''
>D5:3 F5:3 >Bb5:2 >D5:3 F5:3 >Bb5:2 |
>E5:3 G5:3 >C6:2 >E5:3 G5:3 >C6:2 |
>F5:2 A5:2 >D6:2 A5:2 >F5:2 A5:2 >D6:2 A5:2 |
>A5:1 C#6:1 E6:1 G6:1 >E6:4 r:4 >A5:2 >C#6:2 |
'''


def _save():
    m = Musica([(12, 180.0)])
    pecas, quebrada = _bateria(), _quebrada()
    # O disco velho: tudo baixo e sem brilho.
    m.faixa('piano', remix.piano_de_fita, -17.0, eco=0.25, sala=0.35, corte=(150.0, 5200.0))
    m.faixa('mao', remix.piano_de_fita, -23.0, lado=-0.25, sala=0.35, corte=(130.0, 2600.0))
    m.faixa('macio', som.baixo_macio, -20.5)
    m.faixa('fundo', som.cordas(900.0, 0.5, 0.9), -26.0, sala=0.4, corte=(120.0, 0.0))
    m.faixa('longe', som.sino, -23.5, lado=0.25, eco=0.45, sala=0.5)
    m.faixa('disco', None, -33.0)
    m.faixa('batida', None, -21.0, sala=0.12, corte=(45.0, 4200.0))
    # A subida: o remix volta.
    m.faixa('solo', som.solo_pulso, -16.0, eco=0.22, sala=0.10, corte=(200.0, 0.0))
    m.faixa('vozes', remix.coro_picotado('a'), -18.0, eco=0.15, sala=0.20, corte=(200.0, 0.0))
    m.faixa('serras', remix.serras(), -18.0, sala=0.15, cede=0.45, folego=0.10, corte=(190.0, 0.0))
    m.faixa('baixo', som.baixo_fm, -18.0, cede=0.25)
    m.faixa('arpejo', som.arpejo(0.125), -23.0, lado=-0.45, eco=0.20, corte=(350.0, 0.0))
    m.faixa('bateria', None, -16.0, sala=0.08)
    m.faixa('efeitos', None, -21.0, sala=0.25)

    c, mao = cifra(secreta.SAVE), cifra(MAO_ESQUERDA)
    m.soltar('disco', 0, remix.vinil(10.6))
    m.tocar('longe', 0, notas('D6:1 F6:1 A6:1 D7:5 r:8'))
    m.tocar('longe', 0, notas(secreta.SINO_DO_SAVE), forca=0.8)
    m.tocar('piano', 0, notas(secreta.PIANO_DO_SAVE), solta=1.0)
    m.tocar('mao', 0, base(mao, 53, 4, 'x-----x---x-----'), solta=0.95, forca=0.7)
    m.tocar('fundo', 0, base(mao, 53, 3), solta=1.0)
    m.tocar('macio', 0, baixo(c, 'x-------..x-5---', 33), solta=0.95)
    # A batida anda na metade: dois compassos daqui sao um dela, e ela arrasta o pe.
    m.bater('batida', 0, dict(K='x.............o.' 'x.....x.........', S='........x.......' '........x......o',
                              H='x...x..ox...x..o' 'x...x..ox...x.o.'), quebrada, 4)

    daqui, c = 8, cifra(secreta.SUBIDA)
    solo = notas(SOLO_DA_SUBIDA)
    m.tocar('solo', daqui, solo)
    m.tocar('vozes', daqui, trecho(solo, 0, 3), solta=0.6)
    m.tocar('serras', daqui, base(trechos(c, 0, 3), 55, 4, 'x..x..x.x..x..x.'), solta=0.75)
    m.tocar('serras', daqui + 3, base(cifra('A7'), 55, 4, 'x...x...........'), solta=0.75)
    m.tocar('arpejo', daqui, arpejo(trechos(c, 0, 3), '0213243524354657', 62), solta=0.85)
    m.tocar('baixo', daqui, baixo(trechos(c, 0, 3), 'X.x.x.x.X.x.x.x.', 33), solta=0.85)
    m.tocar('baixo', daqui + 3, baixo(cifra('A7'), 'X.x.X...........', 33), solta=0.85)
    for faixa in ('solo', 'vozes', 'serras', 'arpejo', 'baixo', 'bateria'):
        m.crescer(faixa, daqui, daqui + 3, -9.0, 0.0)
    m.bater('bateria', daqui, dict(K='X...X...X...X...', S='x...x...x...x...'), pecas)
    m.bater('bateria', daqui + 1, dict(K='X...X...X...X...', S='x.x.x.x.x.x.x.x.'), pecas)
    m.bater('bateria', daqui + 2, dict(K='X.X.X.X.X.X.X.X.', S='xoxoxoxoxxxxxxxx'), pecas)
    m.bater('bateria', daqui + 3, dict(K='X...X...........', S='xxxxX.......x.x.', C='....X...........',
                                       **{'2': '............xx..', '3': '..............xx'}), pecas)
    m.soltar('efeitos', (daqui + 3) * 16 + 4, som.subida(4.2), 0.8, ate=True)
    m.soltar('efeitos', 12 * 16, som.ao_contrario(0.60), 1.0, ate=True)

    def defeitos(x):
        for onde, dura in CORROMPIDO:
            remix.gastar(x, onde, onde + dura, [(onde, 1.0), (onde + dura, 1.0)], 4)
        # A subida vem de tras da porta, que se abre.
        remix.abafar(x, 10.667, 14.667, [(10.667, 500.0), (14.667, 14000.0)])
    return m, -15.0, defeitos


# ---- 7. Os poderes ----

# A escolha acaba aos 7,5 s (TresPoderes::kFimDaEscolha): ate la, quatro compassos largos; dali em diante, a corrida.
ESCOLHA = 'Dm | Csus4 C | F | Bb Bb Bb C'
SOLO_DA_ESCOLHA = '''
>D5:6 >A5:6 G5:4 |
>F5:4 G5:4 E5:8 |
>C5:6 >F5:6 E5:4 |
>D5:12 E5:2 F5:2 |
'''
CORRIDA = 'F F F Bb/F | Gm | A7 | Dm | Bb | C | Dm | F | Gm | A7 | Bb | C | Gm | A7sus4 A7'
SOLO_DA_CORRIDA = '''
>F5:6 >C6:6 Bb5:4 |
>A5:4 Bb5:4 G5:8 |
>E5:6 >A5:6 G5:4 |
>F5:8 A5:4 C6:4 |
>D6:6 Bb5:2 D6:4 F6:4 |
>E6:6 D6:2 C6:4 G5:4 |
>F6:6 E6:2 D6:4 A5:4 |
>A5:3 >C6:3 F6:2 >C6:8 |
>Bb5:6 A5:2 G5:4 D5:4 |
>A5:6 G5:2 E5:4 C#5:4 |
>D5:4 F5:4 Bb5:4 A5:4 |
>G5:6 E5:2 C5:4 E5:4 |
>D5:4 >G5:4 >Bb5:4 >D6:4 |
>D6:8 >C#6:4 r:4 |
'''


def _poderes():
    m = Musica([(4, 128.0), (14, 240.0 * 14 / 18.5)])
    pecas, quebrada = _bateria(), _quebrada()
    m.faixa('solo', som.solo_fm, -13.8, eco=0.20, sala=0.12, corte=(200.0, 0.0))
    m.faixa('metais', som.solo_fm, -19.5, eco=0.12, sala=0.30, corte=(120.0, 4200.0))
    m.faixa('dobra', som.solo_pulso, -20.0, lado=0.35, eco=0.18, corte=(250.0, 0.0))
    m.faixa('serras', remix.serras(), -16.8, sala=0.14, cede=0.60, folego=0.12, corte=(170.0, 0.0))
    m.faixa('coro', som.coro, -18.0, sala=0.35, cede=0.30, corte=(180.0, 0.0))
    m.faixa('vozes', remix.coro_picotado('e'), -22.5, lado=0.20, eco=0.20, sala=0.20, corte=(250.0, 0.0))
    m.faixa('arpejo', som.arpejo(0.125), -22.5, lado=-0.45, eco=0.18, cede=0.25, corte=(350.0, 0.0))
    m.faixa('arpejo2', som.arpejo(0.25), -23.5, lado=0.50, eco=0.18, cede=0.25, corte=(350.0, 0.0))
    m.faixa('grave', remix.grave, -17.0, cede=0.30)
    m.faixa('rosnado', remix.rosnado, -17.0, cede=0.35)
    m.faixa('guitarra', som.guitarra(False), -19.5, cede=0.20)
    m.faixa('pancada', None, -21.0, sala=0.25)
    m.faixa('quebra', None, -15.5, sala=0.05)
    m.faixa('bateria', None, -14.0, sala=0.08)
    m.faixa('percussao', None, -20.0, sala=0.30)
    m.faixa('efeitos', None, -20.0, sala=0.25)

    c, solo = cifra(ESCOLHA), notas(SOLO_DA_ESCOLHA)
    m.soltar('efeitos', 0, som.impacto(), 1.0)
    m.tocar('solo', 0, solo, solta=0.96)
    m.tocar('metais', 0, solo, tom=-12, solta=0.96)
    m.tocar('dobra', 0, segunda_voz(solo, c), solta=0.96)
    m.tocar('serras', 0, base(c, 53, 5, 'x--x--x-x--x--x-'), solta=0.92)
    m.tocar('coro', 0, base(c, 53, 5), solta=0.98)
    m.tocar('grave', 0, baixo(c, 'X---------x---x-', 28), solta=0.97)
    m.tocar('rosnado', 0, baixo(c, 'X---------x---x-', 28), solta=0.97, forca=0.8)
    m.tocar('guitarra', 0, raizes(c, 'X---------------', 33), solta=0.95)
    m.tocar('vozes', 0, base(c, 69, 2, '..x...x.....x.x.'), solta=0.60)
    _pancadas(m, 0, cifra('Dm | - | F | -'), 54)
    m.bater('bateria', 0, dict(K='X.....x...x.....', S='........X.......', H='x.x.x.x.x.xxx.x.', O='..............x.'),
            pecas, 3)
    m.bater('bateria', 3, dict(K='X.....x...x.....', S='........X...xxxX', H='x.x.x.x.x.x.....',
                               **{'1': '..........x.....'}), pecas)
    m.bater('percussao', 0, dict(T='X.......x.....x.'), pecas, 4)
    for compasso in (0, 2):
        m.bater('bateria', compasso, PRATO, pecas)
    m.soltar('efeitos', 4 * 16, som.subida(1.8), 0.6, ate=True)

    daqui, c, solo = 4, cifra(CORRIDA), notas(SOLO_DA_CORRIDA)
    m.soltar('efeitos', daqui * 16, som.impacto(), 1.0)
    m.tocar('solo', daqui, solo, solta=0.95)
    m.tocar('metais', daqui, solo, tom=-12, solta=0.95)
    m.tocar('dobra', daqui, segunda_voz(solo, c))
    m.tocar('serras', daqui, base(trechos(c, 0, 13), 55, 5), solta=0.99)
    m.tocar('serras', daqui + 13, base(a_partir(c, 13), 55, 5, 'x---x---x---....'), solta=0.90)
    m.tocar('coro', daqui + 4, base(trechos(a_partir(c, 4), 0, 9), 55, 5), solta=0.98)
    m.tocar('coro', daqui + 13, base(a_partir(c, 13), 55, 5, 'x-----------....'), solta=0.98)
    m.tocar('arpejo', daqui, arpejo(trechos(c, 0, 13), '0213243524354657', 62), solta=0.85)
    m.tocar('arpejo2', daqui + 8, arpejo(trechos(a_partir(c, 8), 0, 5), '7.5.6.4.5.3.4.2.', 62), solta=0.85)
    m.tocar('rosnado', daqui, baixo(trechos(c, 0, 13), 'X-----x---x--x--', 28), solta=0.95)
    m.tocar('rosnado', daqui + 13, baixo(a_partir(c, 13), 'X..x..X.X.X.....', 28), solta=0.85)
    m.tocar('guitarra', daqui, raizes(trechos(c, 0, 13), 'X-------x-------', 33), solta=0.95)
    m.tocar('guitarra', daqui + 13, raizes(cifra('A7'), 'X..x..X.X.X.....', 33), solta=0.85)
    m.bater('quebra', daqui, QUEBRA, quebrada, 6)
    m.bater('bateria', daqui, DOIS_TEMPOS, pecas, 7)
    m.bater('bateria', daqui + 7, dict(K='X.........x.x.x.', S='....X.......xxxX',
                                       **{'1': '......x.........', '2': '.........x......'}), pecas)
    m.bater('bateria', daqui + 8, dict(k='x.x.x.x.x.x.x.x.', S='....X.......X...', H='x.o.x.o.x.o.x.o.'), pecas, 4)
    m.bater('bateria', daqui + 12, dict(K='X...X...X...X...', S='x..x..x.x..x..x.', C='X.......x.......'), pecas)
    m.bater('bateria', daqui + 13, dict(K='X..x..X.X.X.....', S='X..x..X.xxxxXXXX', C='X.....X.........'), pecas)
    m.bater('percussao', daqui + 8, dict(T='X.....x...x...x.'), pecas, 4)
    for compasso in (0, 4, 8, 10):
        m.bater('bateria', daqui + compasso, PRATO, pecas)
    m.soltar('efeitos', (daqui + 8) * 16, som.subida(2.6), 0.5, ate=True)
    m.soltar('efeitos', (daqui + 8) * 16, som.impacto(), 0.9)
    return m, -10.3, None


# ---- 8. Os creditos ----

# As letras comecam a cair aos 3,2 s, e o baixo erra da metade em diante. Aos 20,6 s a tela diz que nao ha bugs, e aos
# 22,3 ela se corrige (Lancamento::kSegundosDoBug, kCorrigeOBug).
CREDITOS = 'Dadd9 | A/C# | Bm7 | Gadd9 | G | A | Bm7 | A7sus4 | D | A/C# | Bm | G'
CREDITOS_ERRADOS = 'D | A/C# A/D# | Bm Bm/F | G/C#'
SOLO_DOS_CREDITOS = '''
>F#5:6 >D6:6 C#6:4 |
>E5:4 A5:4 C#6:8 |
>D6:6 >B5:6 F#5:4 |
>B5:4 D6:4 G5:8 |
'''


def _creditos():
    m = Musica([(12, 240.0 * 12 / 20.6), (2, 240.0 * 2 / 3.4)])
    pecas, quebrada = _bateria(), _quebrada()
    m.faixa('solo', som.solo_fm, -14.8, eco=0.22, sala=0.12, corte=(200.0, 0.0))
    m.faixa('vozes', remix.coro_picotado('a'), -17.5, eco=0.22, sala=0.20, cede=0.15, corte=(220.0, 0.0))
    m.faixa('dobra', som.solo_pulso, -21.0, lado=0.35, eco=0.20, corte=(250.0, 0.0))
    m.faixa('serras', remix.serras(6200.0), -15.8, sala=0.15, cede=0.65, folego=0.13, corte=(170.0, 0.0))
    m.faixa('pincas', remix.pinca(4200.0, 0.09), -21.5, lado=-0.35, eco=0.30, sala=0.15, corte=(300.0, 0.0))
    m.faixa('grave', remix.grave, -16.8, cede=0.30)
    m.faixa('errado', som.cordas(2300.0, 0.02, 0.10), -20.5, lado=0.2, sala=0.2, corte=(70.0, 0.0))
    m.faixa('longe', som.sino, -17.0, eco=0.40, sala=0.6)
    m.faixa('orgao', som.orgao, -19.0, sala=0.2)
    m.faixa('quebra', None, -18.5, sala=0.05)
    m.faixa('bateria', None, -15.0, sala=0.08)
    m.faixa('bateria8', None, -18.0)
    m.faixa('efeitos', None, -21.0, sala=0.25)

    c = cifra(CREDITOS)
    solo = trecho(notas(secreta.SOLO_DOS_CREDITOS), 0, 8)
    fim = notas(SOLO_DOS_CREDITOS)
    m.soltar('efeitos', 0, som.impacto(), 0.8)
    m.tocar('solo', 0, solo)
    m.tocar('solo', 8, fim)
    m.tocar('vozes', 0, trecho(solo, 0, 4), solta=0.55)
    m.tocar('vozes', 4, base(trechos(a_partir(c, 4), 0, 8), 62, 2, '..x..x..x...x.x.'), solta=0.50)
    m.tocar('dobra', 4, segunda_voz(trecho(solo, 4, 8), a_partir(c, 4)))
    # Os acordes abrem e fecham com o bumbo.
    m.tocar('serras', 0, base(c, 54, 5, 'x--x--x...x-x-x.'), solta=0.92)
    m.tocar('pincas', 0, arpejo(c, '4.2.3.1.4.2.3.5.', 66), solta=0.7)
    m.tocar('grave', 0, baixo(trechos(c, 0, 8), 'X-----x---x-----', 28), solta=0.95)
    errado = cifra(CREDITOS_ERRADOS)
    m.tocar('grave', 8, baixo(errado, 'X-----x---x-----', 28), solta=0.95)
    m.tocar('errado', 8, baixo(errado, 'x.xxx.xxx.xxx.xx', 40), solta=0.7)
    m.crescer('errado', 8, 12, -9.0, 2.0)
    m.bater('bateria', 0, dict(K='X.....x...x.....', P='........x.......', S='........x.......', H='x.x.x.x.x.x.x.x.'),
            pecas, 3)
    m.bater('bateria', 3, dict(K='X.....x...x.....', S='........x...xxxX', H='x.x.x.x.x.x.....'), pecas)
    m.bater('bateria', 4, dict(K='X.....x...x.....', P='........x.......', S='........x.......', H='x.x.xxx.x.x.x.xx'),
            pecas, 3)
    m.bater('bateria', 7, dict(K='X.....x...x...x.', S='........x.x.xxxX', H='x.x.x.x.........'), pecas)
    m.bater('bateria', 8, dict(K='X..x..x...x..x..', S='........X......o', H='x.x.x.x.x.x.x.x.'), pecas, 3)
    m.bater('bateria', 11, dict(K='X...X...X.X.XXXX', S='x...x...x.x.xxxx'), pecas)
    m.bater('quebra', 8, QUEBRA, quebrada, 2)
    for compasso in (0, 4, 8):
        m.bater('bateria', compasso, PRATO, pecas)

    # BUGS CONHECIDOS: NENHUM, e o sino sozinho. E entao a linha se corrige: o tritono, e a maquina engasga.
    m.tocar('longe', 12, notas('>D5:2 >F#5:2 >A5:2 >D6:10'))
    m.tocar('orgao', 12, base(cifra('D'), 50, 4), solta=0.95, forca=0.5)
    gagueja, certo = 'X...x...x.x.xxxx', 13
    m.tocar('orgao', certo, baixo(cifra('D/G#'), gagueja, 44), solta=0.6)
    m.tocar('orgao', certo, baixo(cifra('D'), gagueja, 50), solta=0.6)
    m.tocar('errado', certo, baixo(cifra('D/G#'), gagueja, 56), solta=0.6)
    m.bater('bateria8', certo, dict(K=gagueja, S=gagueja), secreta._bateria_de_8_bits())
    m.soltar('efeitos', certo * 16, som.impacto(), 1.0)

    def defeitos(x):
        # O arquivo se corrompe aos poucos.
        remix.gastar(x, 13.7, 20.6, [(13.7, 0.0), (17.2, 0.35), (20.6, 1.0)], 5)
        remix.engasgar(x, 15.45, 0.42, 0.12, [0.107])
        remix.engasgar(x, 18.88, 0.42, 0.12, [0.107, 0.107, 0.0535])
        remix.gastar(x, 22.3, 24.0, [(22.3, 1.0), (24.0, 1.0)], 4)
        # E o jogo cai: o que sobra e o ultimo decimo de segundo, preso, que o desliga de uma vez.
        x[m.fim:] = 0.0
        remix.colar(x, m.fim, remix.presa(x, 24.0 - 0.11, 0.6, [0.11]))
    return m, -11.6, defeitos


# ---- 9. A queda ----

# O motor do jogo mora a um tritono de re.
DO_MOTOR = -6
# Aos 0,6 s o terminal comeca a escrever, uma linha a cada 0,55 s, e aos 5 s o motor acende (MotorDoJogo.h).
NO_TERMINAL = '>D3:8 A3:8 | G3:8 F3:8 | G3:8 E3:8 | C3:8 C#3:8 |'
DIGITA = ('t.tut.tuuttut...', 'tututt.u' 't.uttut.', 'u.tutt.u' 'tut.uttu', 'ttut.u..' '........')


def _queda():
    m = Musica([(1, 400.0), (4, 240.0 / 1.1), (2, 160.0)])
    pecas = _bateria()
    m.faixa('fundo', som.cordas(700.0, 0.4, 1.2), -21.0, sala=0.5)
    m.faixa('linhas', remix.rosnado, -21.0, eco=0.30, sala=0.25, corte=(50.0, 1500.0))
    m.faixa('teclas', None, -26.0, sala=0.12)
    m.faixa('longe', som.sino, -22.0, eco=0.50, sala=0.6)
    m.faixa('guitarra', som.guitarra(False, ((0, 1.0), (12, 0.55))), -14.5, sala=0.10)
    m.faixa('uau', remix.uau(5.33), -15.5)
    m.faixa('metais', som.solo_fm, -18.0, sala=0.35, corte=(100.0, 4200.0))
    m.faixa('coro', som.coro, -18.5, sala=0.40, corte=(180.0, 0.0))
    m.faixa('torre', som.sino_grande, -17.0, sala=0.40)
    m.faixa('bateria', None, -14.0, sala=0.12)
    m.faixa('percussao', None, -17.5, sala=0.30)
    m.faixa('efeitos', None, -19.0, sala=0.3)

    m.soltar('efeitos', 16, som.desligar(1.0), 0.6)
    m.tocar('fundo', 1, [(0, 64, 38 + DO_MOTOR + 12, 1.0, False), (0, 64, 45 + DO_MOTOR + 12, 0.7, False)], solta=1.0)
    m.crescer('fundo', 1, 5, -8.0, 0.0)
    # Cada linha do terminal e uma nota do tema, la no fundo.
    m.tocar('linhas', 1, notas(NO_TERMINAL, DO_MOTOR), solta=0.55)
    teclas = {'t': (remix.tecla(1500.0), 1.0, -0.15), 'u': (remix.tecla(1150.0), 0.9, 0.15)}
    for compasso, linha in enumerate(DIGITA):
        casas = {peca: ''.join('x' if letra == peca else '.' for letra in linha) for peca in teclas}
        m.bater('teclas', 1 + compasso, casas, teclas)
    # Segmentation fault: a segunda linha.
    m.soltar('efeitos', 1 * 16 + 8, som.impacto(), 0.8)
    m.tocar('longe', 4, notas('>G#5:16'))

    # O motor se monta: o tema inteiro, numa oitava so, pesado.
    monta = 5
    fundo = notas('>D2:3 >A2:3 G2:2 F2:2 G2:2 E2:4 | >C2:3 >F2:3 E2:2 >A2:8 |', DO_MOTOR)
    m.soltar('efeitos', monta * 16, som.ao_contrario(1.3), 1.0, ate=True)
    m.soltar('efeitos', monta * 16, som.impacto(), 1.0)
    m.tocar('guitarra', monta, fundo, solta=0.95)
    m.tocar('uau', monta, fundo, solta=0.95)
    m.tocar('metais', monta, fundo, tom=24, solta=0.95)
    m.tocar('coro', monta, base(cifra('Dm C | F A7', DO_MOTOR), 56, 4), solta=0.98)
    m.tocar('torre', monta, notas('G#2:16'))
    m.bater('bateria', monta, dict(K='X..X..X.x.x.X...', S='X..X..X.........', C='X...............'), pecas)
    m.bater('bateria', monta + 1, dict(K='X..X..X.X...X...', S='X..X..X.xoxxxxxX'), pecas)
    m.bater('percussao', monta, dict(T='X..X..X.x.x.X...' 'X..X..X.x.x.xxxx'), pecas)
    m.soltar('efeitos', 7 * 16, som.subida(1.4), 0.7, ate=True)
    return m, -14.0, None


# ---- 10. processarEntrada() ----

# O direcional mostra as setas e depois as aperta, uma a cada 0,82 s: a primeira parede cai aos 6,52 s, e a da segunda
# sequencia, aos 16,26 (MotorDoJogo::kEventos, QuandoAperta). E o quarto e o decimo compasso, e as pancadas, dois tempos
# uma da outra.
DA_ENTRADA = ((4, 6.52), (6, 9.74), (6.5, 10.74))
RIFE_DO_MOTOR = '''
>D2:3 >D2:3 D2:2 r:2 >F2:2 >G2:2 >Ab2:2 |
>D2:3 >D2:3 C2:2 r:2 >F2:2 >E2:2 >C2:2 |
>Bb1:3 >Bb1:3 Bb1:2 r:2 >D2:2 >F2:2 >E2:2 |
'''
SOLO_DA_ENTRADA = '''
>D5:3 >A5:3 G5:2 F5:2 G5:2 E5:4 |
>C5:3 >F5:3 E5:2 D5:8 |
>D5:3 >Bb5:3 A5:2 F5:2 A5:2 D5:4 |
'''
# O que ele mostra, e as pancadas que caem com as paredes: as mesmas notas, na mesma ordem.
MOSTRA_TRES = '>D5:4 >F5:4 >A5:4 r:4 |'
APERTA_TRES = 'Dm Bb | A7 A7'
RESPOSTA_DE_TRES = '''
r:2 D5:1 D5:1 A5:1 A5:1 D6:2 r:2 F5:1 F5:1 Bb5:1 Bb5:1 D6:2 |
r:2 A5:1 A5:1 C#6:1 C#6:1 E6:2 >G6:2 E6:1 C#6:1 A5:1 G5:1 E5:1 C#5:1 |
'''
RIFE_DO_MEIO = '''
>F2:3 >F2:3 F2:2 r:2 >Ab2:2 >Bb2:2 >B2:2 |
>G2:3 >G2:3 G2:2 r:2 >Bb2:2 >A2:2 >F2:2 |
>Eb2:3 >Eb2:3 Eb2:2 >A1:4 r:4 |
'''
SOLO_DO_MEIO = '''
>F5:3 >C6:3 Bb5:2 A5:2 Bb5:2 G5:4 |
>G5:3 >D6:3 C6:2 Bb5:2 C6:2 A5:4 |
>Bb5:3 >G5:3 Eb5:2 >E5:4 r:4 |
'''
MOSTRA_QUATRO = '>A5:4 >F5:4 >G5:4 >E5:4 |'
APERTA_QUATRO = 'Dm Bb | Gm A7'
RESPOSTA_DE_QUATRO = '''
r:2 A5:1 A5:1 D6:1 D6:1 F6:2 r:2 F5:1 F5:1 Bb5:1 Bb5:1 D6:2 |
r:2 G5:1 G5:1 Bb5:1 Bb5:1 D6:2 r:2 E5:1 E5:1 A5:1 A5:1 C#6:2 |
'''
FIM_DA_ENTRADA = 'Dm | C | Bb | A7 | A7'
SOLO_DO_FIM_DA_ENTRADA = '''
>A5:6 >D6:6 C6:4 |
>C6:4 >G5:4 >E6:8 |
>D6:6 >Bb5:6 D6:4 |
>C#6:6 >E6:6 G6:4 |
A5:1 C#6:1 E6:1 C#6:1 >G6:2 >E6:2 r:8 |
'''


def _entrada():
    m = Musica([(quantos, 240.0 * quantos / segundos) for quantos, segundos in DA_ENTRADA])
    pecas, quebrada = _bateria(), _quebrada()
    m.faixa('guitarra', som.guitarra(False), -16.4, sala=0.05, cede=0.20)
    m.faixa('acido', remix.acido(620.0, 4.0), -16.8, cede=0.30)
    m.faixa('grave', remix.grave, -18.5, cede=0.40)
    m.faixa('solo', som.solo_fm, -14.2, eco=0.20, sala=0.10, corte=(180.0, 0.0))
    m.faixa('metais', som.solo_fm, -19.5, sala=0.30, corte=(100.0, 4200.0))
    m.faixa('dobra', som.solo_pulso, -20.0, lado=0.35, eco=0.18, corte=(220.0, 0.0))
    m.faixa('bipe', remix.bipe, -17.0, eco=0.35, sala=0.20)
    m.faixa('responde', som.solo_pulso, -18.0, lado=-0.30, eco=0.25, corte=(220.0, 0.0))
    m.faixa('pancada', None, -14.5, sala=0.25)
    m.faixa('coro', som.coro, -19.0, sala=0.35, cede=0.30, corte=(160.0, 0.0))
    m.faixa('serras', remix.serras(), -19.0, sala=0.12, cede=0.45, folego=0.10, corte=(170.0, 0.0))
    m.faixa('arpejo', som.arpejo(0.125), -23.0, lado=-0.45, eco=0.18, cede=0.25, corte=(300.0, 0.0))
    m.faixa('quebra', None, -15.2, sala=0.06)
    m.faixa('bateria', None, -14.0, sala=0.08)
    m.faixa('percussao', None, -19.5, sala=0.30)
    m.faixa('efeitos', None, -20.5, sala=0.25)
    tom = DO_MOTOR
    levada = dict(K='x..x......x.....' 'x..x......x..x..', S='....X..o.o..X..o' '....X..o.o..X.oo',
                  R='x.x.x.x.x.x.x.x.' * 2)
    firme = dict(K='X..x......x.....', S='....X.......X...')

    # O rife da camera, no tom do motor, com o tema por cima.
    c = cifra('Dm | F C | Bb', tom)
    m.soltar('efeitos', 0, som.impacto(), 1.0)
    m.tocar('guitarra', 0, notas(RIFE_DO_MOTOR, tom), solta=0.92)
    m.tocar('acido', 0, notas(RIFE_DO_MOTOR, tom + 12), solta=0.92)
    m.tocar('grave', 0, notas(RIFE_DO_MOTOR, tom), solta=0.92)
    m.tocar('solo', 0, notas(SOLO_DA_ENTRADA, tom))
    m.tocar('metais', 0, notas(SOLO_DA_ENTRADA, tom), tom=-12)
    m.tocar('dobra', 0, segunda_voz(notas(SOLO_DA_ENTRADA, tom), c))
    m.bater('quebra', 0, levada, quebrada)
    m.bater('quebra', 2, {p: d[:16] for p, d in levada.items()}, quebrada)
    m.bater('bateria', 0, firme, pecas, 3)
    m.bater('bateria', 0, PRATO, pecas)

    # Ele mostra; respira; e aperta, na mesma ordem.
    for mostra, aperta, pergunta, acordes, resposta in ((3, 4, MOSTRA_TRES, APERTA_TRES, RESPOSTA_DE_TRES),
                                                        (8.75, 10, MOSTRA_QUATRO, APERTA_QUATRO, RESPOSTA_DE_QUATRO)):
        m.tocar('bipe', mostra, notas(pergunta, tom), solta=0.55)
        m.tocar('bipe', mostra, notas(pergunta, tom), tom=12, solta=0.30, forca=0.5)
        m.bater('bateria', mostra, dict(H='x.x.x.x.x.x.x.x.'), pecas)
        m.tocar('grave', mostra, baixo(cifra('A7', tom), 'x---------------', 28), solta=0.95)
        m.soltar('efeitos', aperta * 16, som.ao_contrario(0.80), 1.0, ate=True)
        c = cifra(acordes, tom)
        _pancadas(m, aperta, c)
        m.tocar('solo', aperta, [(p // 4 * 8, 6, a, 1.0, False) for p, _, a, _, _ in notas(pergunta, tom)], solta=0.95)
        m.tocar('guitarra', aperta, raizes(c, 'X-----..X-----..', 28), solta=0.95)
        m.tocar('grave', aperta, baixo(c, 'X-----x.X-----x.', 28), solta=0.95)
        m.tocar('serras', aperta, base(c, 52, 5, 'X-----..X-----..'), solta=0.92)
        m.tocar('responde', aperta, notas(resposta, tom), solta=0.60)
        m.bater('bateria', aperta, dict(K='X.....x.X.....x.', S='X...o.o.X...o.o.', C='X.......X.......'), pecas)
        m.bater('percussao', aperta, dict(T='X.......X.......'), pecas, 2)
        for passo in range(0, 32, 8):
            m.soltar('efeitos', aperta * 16 + passo, som.impacto(), 0.8)
    m.bater('bateria', 5, dict(K='X.....x.........', S='X...o.x.x.x.xxxX', C='X...............'), pecas)
    m.bater('bateria', 11, dict(K='X.....x.X.....x.', S='X...o.o.X..xxxxX', C='X.......X.......'), pecas)

    # O rife uma terca acima.
    meio, c = 6, cifra('F | Gm Gm Gm F/A | Eb A7', tom)
    m.soltar('efeitos', meio * 16, som.impacto(), 0.8)
    m.tocar('guitarra', meio, notas(RIFE_DO_MEIO, tom), solta=0.92)
    m.tocar('acido', meio, notas(RIFE_DO_MEIO, tom + 12), solta=0.92)
    m.tocar('grave', meio, notas(RIFE_DO_MEIO, tom), solta=0.92)
    m.tocar('solo', meio, notas(SOLO_DO_MEIO, tom))
    m.tocar('metais', meio, notas(SOLO_DO_MEIO, tom), tom=-12)
    m.tocar('dobra', meio, segunda_voz(notas(SOLO_DO_MEIO, tom), c))
    m.tocar('coro', meio, base(trechos(c, 0, 2), 53, 4), solta=0.98)
    m.bater('quebra', meio, levada, quebrada)
    m.bater('bateria', meio, firme, pecas, 2)
    m.bater('bateria', meio + 2, dict(K='X..x....X.......', S='....X...x.xX....'), pecas)
    m.bater('bateria', meio, PRATO, pecas)

    # O fim: o rife correndo, com o coro.
    fim, c, solo = 12, cifra(FIM_DA_ENTRADA, tom), notas(SOLO_DO_FIM_DA_ENTRADA, tom)
    corre, a7 = trechos(c, 0, 4), cifra('A7', tom)
    m.soltar('efeitos', fim * 16, som.impacto(), 1.0)
    m.tocar('solo', fim, solo, solta=0.95)
    m.tocar('metais', fim, solo, tom=-12, solta=0.95)
    m.tocar('dobra', fim, segunda_voz(solo, c))
    m.tocar('coro', fim, base(corre, 52, 5), solta=0.98)
    m.tocar('serras', fim, base(corre, 52, 5), solta=0.98)
    m.tocar('guitarra', fim, raizes(corre, 'X.xxX.xxX.xxX.xx', 28), solta=0.95, instrumento=som.guitarra(True))
    m.tocar('guitarra', fim + 4, raizes(a7, 'X.x.X...........', 28), solta=0.80)
    m.tocar('acido', fim, baixo(corre, 'X.oxX.oxX.oxX.ox', 40), solta=0.85)
    m.tocar('grave', fim, baixo(corre, 'X-----x---x-----', 28), solta=0.95)
    m.tocar('grave', fim + 4, baixo(a7, 'X.x.X...........', 28), solta=0.80)
    m.tocar('arpejo', fim, arpejo(corre, '0213243524354657', 58), solta=0.85)
    m.bater('quebra', fim, levada, quebrada)
    m.bater('quebra', fim + 2, levada, quebrada)
    m.bater('bateria', fim, dict(firme, k='x.x.x.x.x.x.x.x.'), pecas, 3)
    m.bater('bateria', fim + 3, dict(K='X...X...X...X...', S='x.x.x.x.x.x.xxxx'), pecas)
    m.bater('bateria', fim + 4, dict(K='X.x.X...........', S='x.x.X...........', C='X...X...........'), pecas)
    m.bater('percussao', fim, dict(T='X.....x...x...x.'), pecas, 4)
    for compasso in (0, 2):
        m.bater('bateria', fim + compasso, PRATO, pecas)
    m.soltar('efeitos', 16.5 * 16, som.ao_contrario(0.75), 1.0, ate=True)
    return m, -10.5, None


# ---- 11. atualizar(dt) ----

# Os passos do motor (MotorDoJogo.h: EntrePassos, kPicos, kTravado): nada na tela anda entre um e o outro, e a musica
# tambem nao. Cada passo e uma colcheia, e eles vao de 79 a 128 batidas por minuto.
PASSO_LENTO, PASSO_RAPIDO, PICOS, TRAVADO, DURA_O_ATO = 0.38, 0.235, (8.0, 15.5, 22.0), 1.05, 27.0
PRIMEIRO_PASSO = 0.5
# Cada trecho entre dois picos: dois compassos, e um terceiro que o pico corta ao meio. O que falta dele e a trava.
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
    """A duracao de cada semicolcheia do ato: duas por passo, e as da trava enchem o terceiro compasso."""
    saida = [PRIMEIRO_PASSO / PASSOS] * PASSOS
    fins = list(PICOS) + [DURA_O_ATO]
    for k, instantes in enumerate(trechos_dele):
        for de, ate in zip(instantes, instantes[1:] + [fins[k]]):
            saida += [(ate - de) / 2.0] * 2
        if k < len(PICOS):
            faltam = 3 * PASSOS - 2 * len(instantes)
            saida += [TRAVADO / faltam] * faltam
    return saida


# O tema em passos iguais.
EM_PASSOS = (
    ('Dm | F Bb | F', '''
>D5:2 D5:2 >A5:2 A5:2 >G5:2 F5:2 >G5:2 E5:2 |
>C5:2 C5:2 >F5:2 F5:2 >E5:2 D5:2 >F5:2 D5:2 |
>F5:2 F5:2 >C6:2 C6:2 >Bb5:2 r:6 |
'''),
    ('F Gm | A7 Dm | Gm', '''
>F5:2 F5:2 >C6:2 C6:2 >Bb5:2 A5:2 >Bb5:2 G5:2 |
>E5:2 E5:2 >A5:2 A5:2 >G5:2 F5:2 >A5:2 F5:2 |
>G5:2 G5:2 >D6:2 D6:2 >C6:2 r:6 |
'''),
    ('Dm C | Bb | A7', '''
>D6:2 A5:2 >F5:2 A5:2 >E6:2 C6:2 >G5:2 C6:2 |
>F6:2 D6:2 >Bb5:2 D6:2 >F6:2 D6:2 >Bb5:2 F5:2 |
>E5:2 A5:2 >C#6:2 E6:2 r:8 |
'''),
    ('Dm Bb | Gm A7', '''
>D6:2 D6:2 >A5:2 A5:2 >F6:2 D6:2 >Bb5:2 D6:2 |
>G5:2 Bb5:2 >D6:2 Bb5:2 >C#6:2 E6:2 >G6:2 >E6:2 |
'''))


def _atualizacao():
    trechos_dele = passos_do_motor()
    m = Musica([(12, _semicolcheias(trechos_dele))])
    pecas, quebrada, tom = _bateria(), _quebrada(), SI_MENOR
    m.faixa('passos', None, -20.5, sala=0.10)
    m.faixa('chip', som.solo_pulso, -15.0, eco=0.10, corte=(180.0, 0.0))
    m.faixa('solo', som.solo_fm, -14.6, eco=0.12, sala=0.10, corte=(180.0, 0.0))
    m.faixa('metais', som.solo_fm, -19.0, sala=0.30, corte=(100.0, 4200.0))
    m.faixa('dobra', som.solo_pulso, -20.0, lado=0.35, corte=(220.0, 0.0))
    m.faixa('cordas', som.cordas(2300.0, 0.02, 0.10), -19.0, lado=0.25, sala=0.22, cede=0.20, corte=(110.0, 0.0))
    m.faixa('baixo', som.baixo_fm, -16.5, cede=0.20)
    m.faixa('grave', remix.grave, -18.5, cede=0.35)
    m.faixa('guitarra', som.guitarra(True), -17.5, cede=0.15)
    m.faixa('coro', som.coro, -19.5, sala=0.35, cede=0.20, corte=(160.0, 0.0))
    m.faixa('serras', remix.serras(), -19.0, sala=0.12, cede=0.40, corte=(170.0, 0.0))
    m.faixa('arpejo', som.arpejo(0.125), -22.5, lado=-0.45, corte=(300.0, 0.0))
    m.faixa('pancada', None, -16.5, sala=0.25)
    m.faixa('quebra', None, -17.0, sala=0.06)
    m.faixa('bateria', None, -14.0, sala=0.08)
    m.faixa('efeitos', None, -20.0, sala=0.25)

    m.soltar('efeitos', 0, som.impacto(), 0.9)
    m.tocar('grave', 0, [(0, 16, 38 + tom, 1.0, False)], solta=0.9)
    ponteiro = {'t': (som.relogio(1450.0), 1.0, -0.15), 'u': (som.relogio(1080.0), 1.0, 0.15)}
    for k, (acordes, texto) in enumerate(EM_PASSOS):
        parte, quantos = 1 + 3 * k, 2 * len(trechos_dele[k])
        c, solo = cifra(acordes, tom), notas(texto, tom)
        # So ate a trava: o que ela corta nao soa.
        anda = [(p, d, a) for p, d, a in ((p, min(d, quantos - p), a) for p, d, a in c) if d > 0]
        solo = [n for n in solo if n[0] < quantos]
        compassos, resto = divmod(quantos, 16)

        def bate(faixa, desenho, amostras):
            for compasso in range(compassos + (resto > 0)):
                cabe = 16 if compasso < compassos else resto
                m.bater(faixa, parte + compasso, {p: d[:cabe] + '.' * (16 - cabe) for p, d in desenho.items()},
                        amostras)

        # O ponteiro, uma vez por passo.
        bate('passos', dict(t='x...x...x...x...', u='..x...x...x...x.'), ponteiro)
        m.tocar('baixo', parte, baixo(anda, 'X.o.X.o.X.o.X.o.', 28), solta=0.60)
        m.tocar('chip', parte, solo, tom=-12 if not k else 0, solta=0.55)
        m.tocar('dobra', parte, segunda_voz(solo, c), tom=-12 if not k else 0, solta=0.55)
        if k == 0:
            bate('bateria', dict(K='X.......x.......', A='....x.......x...'), pecas)
            m.tocar('cordas', parte, baixo(anda, 'x...x...x...x...', 40), solta=0.45)
        if k >= 1:
            m.tocar('metais', parte, solo, tom=-12, solta=0.60)
            m.tocar('cordas', parte, arpejo(anda, '0.2.1.3.0.2.1.3.', 50), solta=0.90)
            m.tocar('guitarra', parte, raizes(anda, 'X.x.X.x.X.x.X.x.', 33), solta=0.80)
        if k == 1:
            bate('bateria', dict(K='X...x...X...x...', S='....X.......X...', H='x.x.x.x.x.x.x.x.'), pecas)
        if k >= 2:
            m.tocar('solo', parte, solo, solta=0.70)
            m.tocar('coro', parte, base(anda, 53, 4), solta=0.95)
            m.tocar('serras', parte, base(anda, 53, 5, 'x.x.x.x.x.x.x.x.'), solta=0.70)
            m.tocar('arpejo', parte, arpejo(anda, '0213243524354657', 60), solta=0.85)
            m.tocar('grave', parte, baixo(anda, 'X-------X-------', 28), solta=0.95)
        if k == 2:
            bate('bateria', dict(K='X...X...X...X...', S='....X.......X...', H='xoxoxoxoxoxoxoxo'), pecas)
        if k == 3:
            m.bater('quebra', parte, QUEBRA, quebrada)
            m.bater('bateria', parte, dict(K='X...X...X...X...', S='....X.......X...', H='xoxoxoxoxoxoxoxo'), pecas)
            m.bater('bateria', parte + 1, dict(K='X...X...X...X...', S='x.x.x.x.xxxxXXXX'), pecas)
        # O passo que vale tres: a pancada de quando o jogo destrava.
        if k:
            m.soltar('efeitos', parte * 16, som.impacto(), 1.0)
            _pancadas(m, parte, c[:1])
            m.bater('bateria', parte, PRATO, pecas)

    def defeitos(x):
        # O pico: o ultimo passo se repete, cada vez mais curto, ate o jogo destravar.
        for pico, instantes in zip(PICOS, trechos_dele):
            passo = instantes[-1] - instantes[-2]
            fonte = instantes[-2]
            pedacos = [passo / 2] * 2 + [passo / 4] * 4 + [passo / 8]
            preso = remix.presa(x, fonte, TRAVADO - 0.09, pedacos)
            sobe = np.linspace(0.75, 1.05, len(preso), dtype=np.float32)[:, None]
            silencio = np.zeros((int(0.09 * TAXA), 2), dtype=np.float32)
            remix.colar(x, int(round(pico * TAXA)), np.concatenate([preso * sobe, silencio]))
    return m, -11.3, defeitos


# ---- 12. desenhar() ----

# Um compasso por varredura da tela (MotorDoJogo::kVarredura). Em fa menor.
VARREDURA = 2.3
FA_MENOR = 3
DESENHO = 'Dm C | F Bb | Dm C | F Bb | F Gm | A7 Dm | Bb C | F A7 | Dm | Bb | Gm A7 | A7'
SOLO_DO_DESENHO = '''
>D5:3 >F5:3 >Bb5:2 A5:2 G5:2 E5:4 |
>C5:3 >F5:3 >A5:2 >A5:4 >C#5:4 |
'''
SUBIDA_DO_DESENHO = '''
>D5:6 >A5:6 F5:4 |
>Bb5:6 >F5:6 D5:4 |
>G5:4 >Bb5:4 >A5:4 >C#6:4 |
'''


def _desenho():
    m = Musica([(11, 240.0 / VARREDURA), (1, 240.0 / 1.7)])
    pecas, quebrada, alto = _bateria(), _quebrada(), FA_MENOR
    m.faixa('fundo', som.cordas(700.0, 0.5, 1.2), -21.0, sala=0.5)
    m.faixa('longe', som.sino, -16.0, eco=0.45, sala=0.6)
    m.faixa('almofada', som.cordas(1500.0, 0.4, 0.8), -22.0, sala=0.4, corte=(180.0, 0.0))
    m.faixa('varre', None, -25.0, sala=0.3)
    m.faixa('metais', som.solo_fm, -16.0, eco=0.20, sala=0.40, corte=(110.0, 4200.0))
    m.faixa('dobra', som.solo_pulso, -21.0, lado=0.35, eco=0.25, sala=0.2, corte=(220.0, 0.0))
    m.faixa('coro', som.coro, -19.0, sala=0.45, corte=(150.0, 0.0))
    m.faixa('relogio', som.arpejo(0.125), -24.0, lado=-0.35, eco=0.40, sala=0.2, corte=(300.0, 0.0))
    m.faixa('grave', remix.grave, -16.0, cede=0.25)
    m.faixa('rosnado', remix.rosnado, -18.5, cede=0.25)
    m.faixa('serras', remix.serras(2600.0), -20.5, sala=0.2, cede=0.45, folego=0.14, corte=(170.0, 0.0))
    m.faixa('quebra', None, -18.5, sala=0.12)
    m.faixa('bateria', None, -15.0, sala=0.15)
    m.faixa('percussao', None, -19.0, sala=0.35)
    m.faixa('efeitos', None, -21.0, sala=0.3)

    c = cifra(DESENHO, alto)
    m.soltar('efeitos', 0, som.impacto(), 0.9)
    m.soltar('efeitos', 0, som.desligar(0.8), 0.5)
    # A varredura desce a tela: um sopro que cai, um por compasso.
    desce = som.subida(2.0, 400.0, 7000.0)[::-1]
    for compasso in range(11):
        m.soltar('varre', compasso * 16, desce, 0.8 + 0.02 * compasso)
    m.tocar('fundo', 0, baixo(c, 'x---------------', 34), solta=1.0)
    m.tocar('almofada', 0, base(trechos(c, 0, 8), 53, 3), solta=1.0)
    m.crescer('almofada', 0, 4, -8.0, 0.0)
    m.tocar('grave', 0, baixo(trechos(c, 0, 4), 'X-------........', 26), solta=0.95)
    m.tocar('grave', 4, baixo(trechos(a_partir(c, 4), 0, 7), 'X-----x---x-----', 26), solta=0.95)
    m.tocar('rosnado', 4, baixo(trechos(a_partir(c, 4), 0, 7), 'X-----x---x-----', 26), solta=0.95)

    # O tema: o sino sozinho, depois com os metais uma oitava abaixo.
    tema, sobe, fim = notas(secreta.TEMA, alto), notas(secreta.TEMA_MAIS_ALTO, alto), notas(SUBIDA_DO_DESENHO, alto)
    m.tocar('longe', 0, tema)
    m.tocar('longe', 2, tema)
    m.tocar('metais', 2, tema, tom=-12, forca=0.8)
    m.tocar('metais', 4, sobe, tom=-12)
    m.tocar('longe', 4, sobe, forca=0.8)
    m.tocar('metais', 6, notas(SOLO_DO_DESENHO, alto), tom=-12)
    m.tocar('longe', 6, notas(SOLO_DO_DESENHO, alto), forca=0.8)
    m.tocar('metais', 8, fim, tom=-12, solta=0.96)
    m.tocar('dobra', 4, segunda_voz(sobe, a_partir(c, 4)), tom=-12)
    m.tocar('dobra', 8, segunda_voz(fim, a_partir(c, 8)), tom=-12)
    m.tocar('coro', 4, base(trechos(a_partir(c, 4), 0, 7), 48, 4), solta=1.0)
    m.crescer('coro', 4, 11, -8.0, 0.0)
    m.tocar('relogio', 6, arpejo(trechos(a_partir(c, 6), 0, 5), '0.2.1.3.2.4.3.2.', 60), solta=0.9)
    m.tocar('serras', 8, base(trechos(a_partir(c, 8), 0, 3), 53, 5, 'x--x--x-x--x--x-'), solta=0.92)

    # O coracao, a batida que arrasta, e o peso.
    m.bater('percussao', 0, dict(T='X..x............'), {'T': (som.timpano(43.65), 1.0, 0.0)}, 4)
    m.bater('quebra', 2, dict(R='x...x.x.x...x.x.', K='x.........x.....', S='........x.......'), quebrada, 2)
    m.bater('bateria', 4, dict(K='X.....x...x.....', S='........X.......', H='x.x.x.x.x.x.x.x.'), pecas, 3)
    m.bater('quebra', 4, dict(S='....o..o.o..o..o' '....o..o.o..o.o.', R='x.x.x.x.x.x.x.x.' * 2), quebrada, 3)
    m.bater('bateria', 7, dict(K='X.....x...x...x.', S='........X...x.xX', H='x.x.x.x.x.x.....'), pecas)
    m.bater('bateria', 8, dict(K='X..x..x...x..x..', S='........X......o', H='x.xxx.xxx.xxx.xx', T='X.......x.......'),
            pecas, 2)
    m.bater('bateria', 10, dict(K='X...X...X...X...', S='x...x...x.x.x.x.', T='X...x...X...x...'), pecas)
    m.bater('bateria', 11, dict(K='X...X...X.......', S='xxxxxxxxX.......', C='........X.......'), pecas)
    for compasso in (4, 8):
        m.bater('bateria', compasso, PRATO, pecas)
    m.soltar('efeitos', 8 * 16, som.subida(2.6), 0.6, ate=True)
    m.soltar('efeitos', 11 * 16 + 8, som.subida(3.0, 200.0, 7000.0), 0.8, ate=True)
    m.soltar('efeitos', 12 * 16, som.ao_contrario(0.80), 1.0, ate=True)
    return m, -13.2, None


# ---- 13. while (jogando) ----

# As voltas (MotorDoJogo::kVoltas): cada uma reparte o tempo entre as tres funcoes, dois compassos para cada. Quem ainda
# nao tem a nota do break ouve mais uma, no passo da ultima. (compassos, segundos, tom)
VOLTAS = ((6, 8.6, -6), (6, 7.4, -4), (6, 6.4, -2), (5.25, 5.6, 0))
VOLTA = 'Dm C | F Bb | F Gm | A7 Dm | Bb C | A7 B7'
DESENHA_NA_VOLTA = '''
>Bb5:8 >C6:8 |
>C#6:8 >D#6:8 |
'''
ATUALIZA_NA_VOLTA = '''
>F5:2 F5:2 >C6:2 C6:2 >Bb5:2 A5:2 >Bb5:2 G5:2 |
>E5:2 E5:2 >A5:2 A5:2 >G5:2 F5:2 >A5:2 F5:2 |
'''


def _laco():
    m = Musica([(quantos, 240.0 * quantos / segundos) for quantos, segundos, _ in VOLTAS])
    pecas, quebrada = _bateria(), _quebrada()
    m.faixa('solo', som.solo_fm, -13.8, eco=0.18, sala=0.10, corte=(180.0, 0.0))
    m.faixa('chip', som.solo_pulso, -16.5, eco=0.10, corte=(200.0, 0.0))
    m.faixa('metais', som.solo_fm, -18.5, sala=0.30, corte=(100.0, 4200.0))
    m.faixa('dobra', som.solo_pulso, -20.0, lado=0.35, eco=0.15, corte=(220.0, 0.0))
    m.faixa('guitarra', som.guitarra(False), -17.5, sala=0.05, cede=0.20)
    m.faixa('rosnado', remix.rosnado, -16.5, cede=0.35)
    m.faixa('acido', remix.acido(700.0, 4.0), -18.5, cede=0.30)
    m.faixa('grave', remix.grave, -17.5, cede=0.30)
    m.faixa('serras', remix.serras(), -18.0, sala=0.14, cede=0.50, folego=0.10, corte=(170.0, 0.0))
    m.faixa('coro', som.coro, -17.5, sala=0.35, cede=0.25, corte=(160.0, 0.0))
    m.faixa('arpejo', som.arpejo(0.125), -22.5, lado=-0.45, eco=0.15, cede=0.20, corte=(320.0, 0.0))
    m.faixa('torre', som.sino_grande, -19.0, sala=0.40)
    m.faixa('pancada', None, -17.5, sala=0.25)
    m.faixa('quebra', None, -15.0, sala=0.05)
    m.faixa('bateria', None, -14.0, sala=0.08)
    m.faixa('percussao', None, -19.0, sala=0.30)
    m.faixa('efeitos', None, -20.0, sala=0.25)

    parte = 0
    for volta, (quantos, _, tom) in enumerate(VOLTAS):
        c, ultima = cifra(VOLTA, tom), volta == 3
        tema, passos, desenha = (notas(t, tom) for t in (secreta.TEMA, ATUALIZA_NA_VOLTA, DESENHA_NA_VOLTA))
        if ultima:
            desenha = notas('>Bb5:4 >C#6:4 >E6:8 |', tom)
            c = cifra('Dm C | F Bb | F Gm | A7 Dm | A7', tom)
        entrada, atualiza, desenho = trechos(c, 0, 2), trechos(a_partir(c, 2), 0, 2), a_partir(c, 4)
        m.soltar('efeitos', parte * 16, som.impacto(), 1.0)
        _pancadas(m, parte, entrada[:1], 44)
        m.tocar('torre', parte, [(0, 16, 50 + tom, 1.0, False)])

        # processarEntrada(): o tema, com a batida quebrada.
        m.tocar('solo', parte, tema)
        m.tocar('metais', parte, tema, tom=-12)
        m.tocar('dobra', parte, segunda_voz(tema, entrada))
        m.tocar('guitarra', parte, raizes(entrada, 'X--x--x-X--x--x-', 28), solta=0.92)
        m.tocar('rosnado', parte, baixo(entrada, 'X--x--x-X--x--x-', 28), solta=0.92)
        m.tocar('serras', parte, base(entrada, 52, 5, 'x..x..x.x..x..x.'), solta=0.75)
        m.bater('quebra', parte, QUEBRA, quebrada)
        m.bater('bateria', parte, DOIS_TEMPOS, pecas, 2)
        m.bater('bateria', parte, PRATO, pecas)

        # atualizar(dt): em passos iguais.
        m.tocar('chip', parte + 2, passos, solta=0.55)
        m.tocar('solo', parte + 2, passos, tom=-12, solta=0.60)
        m.tocar('dobra', parte + 2, segunda_voz(passos, atualiza), solta=0.55)
        m.tocar('guitarra', parte + 2, raizes(atualiza, 'X.x.X.x.X.x.X.x.', 28), solta=0.80,
                instrumento=som.guitarra(True))
        m.tocar('acido', parte + 2, baixo(atualiza, 'X.o.X.o.X.o.X.o.', 40), solta=0.70)
        m.tocar('grave', parte + 2, baixo(atualiza, 'X-------X-------', 28), solta=0.95)
        m.tocar('serras', parte + 2, base(atualiza, 52, 5, 'x.x.x.x.x.x.x.x.'), solta=0.60, forca=0.8)
        m.bater('bateria', parte + 2, dict(K='X...X...X...X...', S='....X.......X...', H='x.x.x.x.x.x.x.x.',
                                           P='....x.......x...'), pecas, 2)

        # desenhar(): as notas longas, com o coro, ate o tom de cima.
        m.tocar('solo', parte + 4, desenha, solta=0.97)
        m.tocar('metais', parte + 4, desenha, tom=-12, solta=0.97)
        m.tocar('dobra', parte + 4, segunda_voz(desenha, desenho))
        m.tocar('coro', parte + 4, base(desenho, 52, 5), solta=0.98)
        m.tocar('serras', parte + 4, base(desenho, 52, 5), solta=0.98)
        m.tocar('grave', parte + 4, baixo(desenho, 'X-------X-------', 28), solta=0.97)
        m.tocar('rosnado', parte + 4, baixo(desenho, 'X-------X-------', 28), solta=0.97)
        m.tocar('arpejo', parte + 4, arpejo(desenho, '0213243524354657', 58), solta=0.85)
        m.bater('percussao', parte + 4, dict(T='X.......X.......'), pecas, 1 if ultima else 2)
        if ultima:
            m.bater('bateria', parte + 4, dict(K='X...X...X...X...', S='x.x.x.x.xxxxXXXX', C='X...............'), pecas)
        else:
            m.bater('bateria', parte + 4, dict(K='X.....x.........', S='........X.......', R='x...x...x...x...',
                                               C='X...............'), pecas)
            m.bater('bateria', parte + 5, dict(K='X...X...X...X...', S='x...x...x.x.xxxx'), pecas)
        # Cada volta tem mais gente que a anterior.
        if volta >= 1:
            m.tocar('coro', parte, base(entrada, 52, 4), solta=0.98)
            m.tocar('arpejo', parte, arpejo(entrada, '0213243524354657', 58), solta=0.85)
        if volta >= 2:
            m.tocar('coro', parte + 2, base(atualiza, 52, 4), solta=0.98)
            m.bater('percussao', parte, dict(T='X.....x...x...x.'), pecas, 4)
        parte += quantos
    return m, -10.4, None


# ---- O break ----

# O motor para, racha por 1,7 s (MotorDoJogo::kRacha) e estoura: dai em diante, re maior.
DEPOIS_DO_BREAK = 'D A7 | Bm G | Em7 A7'
SOLO_DEPOIS_DO_BREAK = '''
>D5:3 >A5:3 G5:2 F#5:2 G5:2 E5:4 |
>F#5:3 >B5:3 A5:2 >B5:3 >D6:3 C#6:2 |
>E6:3 >D6:3 B5:2 >C#6:4 >E6:4 |
'''


def _break():
    m = Musica([(1, 240.0 / 1.7), (3, 720.0 / 3.9), (2, 480.0 / 2.6)])
    pecas, quebrada = _bateria(), _quebrada()
    m.faixa('solo', som.solo_fm, -13.8, eco=0.22, sala=0.15, corte=(200.0, 0.0))
    m.faixa('metais', som.solo_fm, -18.0, eco=0.10, sala=0.30, corte=(120.0, 4200.0))
    m.faixa('dobra', som.solo_pulso, -20.0, lado=0.35, eco=0.18, corte=(250.0, 0.0))
    m.faixa('serras', remix.serras(), -17.0, sala=0.15, cede=0.55, folego=0.10, corte=(170.0, 0.0))
    m.faixa('coro', som.coro, -17.5, sala=0.40, cede=0.20, corte=(170.0, 0.0))
    m.faixa('guitarra', som.guitarra(False), -18.5, cede=0.20)
    m.faixa('rosnado', remix.rosnado, -16.5, cede=0.35)
    m.faixa('arpejo', som.arpejo(0.125), -22.5, lado=-0.45, eco=0.18, cede=0.20, corte=(350.0, 0.0))
    m.faixa('longe', som.sino, -20.0, eco=0.30, sala=0.5)
    m.faixa('torre', som.sino_grande, -19.0, sala=0.40)
    m.faixa('quebra', None, -15.5, sala=0.05)
    m.faixa('bateria', None, -14.0, sala=0.10)
    m.faixa('percussao', None, -18.5, sala=0.30)
    m.faixa('efeitos', None, -18.5, sala=0.3)

    m.bater('bateria', 0, dict(K='X...............', S='X...............', C='X...............'), pecas)
    m.bater('percussao', 0, dict(T='X...........xxxX'), pecas)
    m.soltar('efeitos', 0, som.impacto(), 1.0)
    m.soltar('efeitos', 1, som.desligar(1.2), 0.9)
    m.soltar('efeitos', 16, som.ao_contrario(1.1), 1.0, ate=True)

    c, solo, d = cifra(DEPOIS_DO_BREAK), notas(SOLO_DEPOIS_DO_BREAK), cifra('D')
    m.soltar('efeitos', 16, som.impacto(), 1.0)
    m.tocar('solo', 1, solo)
    m.tocar('metais', 1, solo, tom=-12)
    m.tocar('dobra', 1, segunda_voz(solo, c))
    m.tocar('serras', 1, base(c, 54, 5), solta=0.98)
    m.tocar('coro', 1, base(c, 54, 5), solta=0.98)
    m.tocar('guitarra', 1, raizes(c, 'X-------x-------', 33), solta=0.95)
    m.tocar('rosnado', 1, baixo(c, 'X-----x-X-----x-', 28), solta=0.92)
    m.tocar('arpejo', 1, arpejo(c, '0213243524354657', 62), solta=0.85)
    m.bater('quebra', 1, QUEBRA, quebrada)
    m.bater('bateria', 1, DOIS_TEMPOS, pecas, 2)
    m.bater('bateria', 3, dict(K='X...X...X...X...', S='x.x.x.x.xxxxXXXX', T='X...x...x...x...'), pecas)
    m.bater('bateria', 1, PRATO, pecas)

    # O re maior, segurado, e o silencio de onde a musica recomeca.
    fim = 4
    for faixa, linha in (('coro', base(d, 54, 5)), ('serras', base(d, 54, 5)), ('solo', notas('>D6:16')),
                         ('metais', notas('>F#5:16')), ('guitarra', raizes(d, 'X---------------', 33)),
                         ('rosnado', baixo(d, 'X---------------', 28))):
        m.tocar(faixa, fim, [(p, 22, a, 1.0, l) for p, _, a, _, l in linha])
    m.tocar('torre', fim, notas('D3:16'))
    m.tocar('longe', fim, notas('r:4 D6:2 F#6:2 A6:2 D7:6'))
    m.bater('bateria', fim, dict(K='X...............', S='X...............', C='X...............'), pecas)
    m.bater('percussao', fim, dict(T='X.....x...x.....'), pecas)
    m.soltar('efeitos', fim * 16, som.impacto(), 1.0)
    return m, -10.5, None


# ---- A musica inteira ----

TRECHOS = (_barra, _camera, _fisica, _cobras, _fps, _save, _poderes, _creditos,
           _queda, _entrada, _atualizacao, _desenho, _laco, _break)


class Emendada:
    """Os trechos de uma musica, um atras do outro. Cada um e uma Musica, e a cauda dele soa por cima do seguinte."""

    def __init__(self, trechos):
        self.trechos = trechos
        self.comecos = np.concatenate([[0.0], np.cumsum([m.duracao for m, _, _ in trechos])])
        self.duracao = self.comecos[-1]
        self.fim = int(round(self.duracao * TAXA))
        self.partes = range(len(trechos))   # para o gerador, cada trecho e um compasso

    def segundos(self, passo):
        return self.comecos[passo // PASSOS]

    def mixar(self):
        tudo = np.zeros((self.fim + 4 * TAXA, 2), dtype=np.float32)
        for comeco, (m, lufs, defeitos) in zip(self.comecos, self.trechos):
            x = m.mixar(sala=1.4)
            if defeitos:
                defeitos(x)
            onde = int(round(comeco * TAXA))
            x = x[:len(tudo) - onde] * np.float32(10 ** ((lufs - volume(x[:m.fim])) / 20))
            tudo[onde:onde + len(x)] += x
        return tudo


def compor():
    duram = duracoes('ferreira', arquivo='fases-final.json')
    m = Emendada([compoe() for compoe in TRECHOS])
    for compoe, (parte, _, _), segundos in zip(TRECHOS, m.trechos, duram):
        if abs(parte.duracao - segundos) > 0.001:
            raise ValueError(f'{compoe.__name__} dura {parte.duracao:.3f} s, e a fase dela, {segundos}')
    return m


def acabamento(m):
    return acabar(m.mixar(), m.fim, -11.5, CORES, 1.3)
