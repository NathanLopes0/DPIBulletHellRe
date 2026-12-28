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
    194,5   a Fase Final, que so tem a maquina (musicas/motor_do_jogo.py). A queda: o som trava com o jogo, o terminal
            escreve, e o motor se monta, em sol sustenido menor, e diz o tema corrompido
    202,5   processarEntrada(): o rife e o canto da maquina; as paredes do direcional; o Ctrl+C e cada Ctrl+V, uma terca
            menor acima do outro; as copias atras da melodia; e a fila, que marcha como uma procissao
    244,5   atualizar(dt): cada passo do motor e uma colcheia, e os dois aceleram juntos, em si menor. Nos picos de dt
            o som trava, e no do meio a fita volta; e cada professor que chega traz uma frase dele
    286,5   desenhar(): no escuro, em fa menor, um compasso por varredura; o som cai com a tela; um golpe por parede de
            cubos; o tema inteiro com as naves; um acorde por torre que tomba; a fuga do cubo gigante; e o jogo,
            pequeno, escorre para o lado de baixo nas maos dele
    348,5   while (jogando): duas voltas, uma terca menor acima a cada uma, com a fila, o pendulo e a perspectiva, e
            depois as copias, o pico e as maos dele; e o coracao de quando a variavel do laco fica ao alcance de quem
            joga, com o tema que tenta se escrever
    405,0   o break: a maquina racha, estoura, diz o tema uma vez so e se apaga. O jogo pula para ca na hora em que o
            motor racha
"""

import numpy as np

from . import instrumentos as som
from . import motor_do_jogo, remix, secreta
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


# ---- A musica inteira ----

TRECHOS = (_barra, _camera, _fisica, _cobras, _fps, _save, _poderes, _creditos) + motor_do_jogo.TRECHOS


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
