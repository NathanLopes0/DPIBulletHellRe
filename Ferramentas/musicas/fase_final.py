"""
A musica da prova final do Modo Semestre (a INF 216, depois da oitava prova): re menor, 231 compassos.

Ela acompanha a luta, uma parte para cada fase do Assets/Attacks/ferreira/fases-final.json. As sete provas sao as da
INF 216, e a musica delas tambem: a secreta (musicas/secreta.py), com o orgao, as cordas correndo por baixo, mais
bateria e um sino de torre em cada fase. O que vem depois e novo. O motor do jogo mora num tom a um tritono de re, sol
sustenido menor, e o laco volta para casa um degrau por volta - ate o break, em re maior.

  compasso   segundo   parte
        0       0,0    as sete provas, nos compassos da secreta
      126     170,5    os creditos, em re maior: o baixo desafina embaixo da festa, tudo para na linha dos bugs, e ela
                       se corrige com o acorde errado
      142     194,5    a queda: a maquina desliga, o terminal escreve, e o motor se monta
      146     202,5    processarEntrada(): o tema, e as teclas que respondem a ele
      168     229,5    atualizar(dt): tudo em passos iguais. Nos tres picos de dt, a musica trava com o jogo
      188     256,5    desenhar(): no escuro, o tema no sino, na metade da velocidade
      202     283,5    while (jogando): tres voltas de seis compassos, dois para cada funcao, cada volta mais depressa e um
                       tom acima; e mais uma, para quem ainda nao tem a nota do break
      225     311,5    o break: a maquina para, e o tema volta em re maior, ate o ultimo acorde. O jogo pula para ca na
                       hora em que o motor racha
"""

from . import instrumentos as som
from . import secreta
from .fases import andamentos, duracoes
from .mesa import Musica, acabar
from .partitura import a_partir, alargar, arpejo, baixo, base, cifra, notas, raizes, segunda_voz, trecho, trechos

ARQUIVO = 'fase_final.ogg'

# Quantos compassos tem cada fase, menos o laco, que muda de andamento no meio.
COMPASSOS = secreta.COMPASSOS[:7] + (16, 4, 22, 20, 14)
# As voltas do laco, e a que so toca para quem nao tem a nota: (compassos, segundos), como em Source/Attacks/MotorDoJogo.h.
LACO = ((6, 8.6), (6, 7.4), (6, 6.4), (5, 5.6))
# O break, que dura o que o motor leva para rachar, o tema e o ultimo acorde.
BREAK = ((1, 1.7), (3, 3.9), (2, 2.6))

# O tom do motor, e o de cada volta do laco, em semitons de re menor.
DO_MOTOR = -6
DAS_VOLTAS = (-6, -4, -2, 0)

CORES = ((280.0, 0.7, -1.8), (3600.0, 0.8, 1.2), (10000.0, 1.0, 2.5))

# ---- Os creditos ----

CREDITOS = 'D | A/C# | Bm | G | G | A | Bm | A7sus4 | D | A/C# | Bm | G | Em | A7'
# O baixo, da nona linha em diante, nao acompanha mais.
BAIXO_CERTO = 'D | A/C# | Bm | G | G | A | Bm | A7sus4'
BAIXO_ERRADO = 'D/G# | A/D# | Bm/F | G/C# | Em/Bb | A7/Eb'
SOLO_DOS_CREDITOS = '''
>D5:6 >A5:6 G5:4 |
>F#5:4 G5:4 E5:8 |
>D5:6 >F#5:6 E5:4 |
>D5:12 E5:2 F#5:2 |
>G5:6 >D6:6 C#6:4 |
>B5:4 C#6:4 A5:8 |
>B5:6 >F#6:6 E6:4 |
>D6:4 E6:4 A5:8 |
>F#5:6 >D6:6 C#6:4 |
>E5:4 A5:4 C#6:8 |
>D6:6 >B5:6 F#5:4 |
>B5:4 D6:4 G5:8 |
>G5:6 F#5:2 E5:4 B4:4 |
>E5:4 G5:4 A5:4 r:4 |
'''

# ---- O motor, em re menor: quem toca sobe ou desce tudo ----

ENTRADA = 'Dm | Dm | Bb | A7 | Dm | F | Eb | A7'
SOLO_DA_ENTRADA = '''
>D5:3 >A5:3 G5:2 F5:2 G5:2 E5:4 |
r:16 |
>D5:3 >Bb5:3 A5:2 F5:2 A5:2 D5:4 |
r:16 |
>F5:3 >D6:3 C6:2 A5:2 C6:2 F5:4 |
r:16 |
>G5:3 >Eb6:3 D6:2 Bb5:2 D6:2 G5:4 |
>E5:3 >C#6:3 Bb5:2 G5:4 >A5:4 |
'''
# O direcional: quatro teclas, e a resposta.
TECLAS = '''
r:16 |
r:2 D5:1 D5:1 A5:1 A5:1 D6:2 r:2 D6:1 A5:1 F5:1 D5:1 A4:2 |
r:16 |
r:2 C#5:1 C#5:1 E5:1 E5:1 G5:2 r:2 G5:1 E5:1 C#5:1 A4:1 C#5:2 |
r:16 |
r:2 F5:1 F5:1 A5:1 A5:1 C6:2 r:2 C6:1 A5:1 F5:1 C5:1 A4:2 |
r:16 |
r:16 |
'''
FIM_DA_ENTRADA = 'Bb | C | Dm | Ab | Eb | A7'
SOLO_DO_FIM_DA_ENTRADA = '''
>D6:6 Bb5:2 F5:4 Bb5:4 |
>E6:6 C6:2 G5:4 C6:4 |
>F6:6 D6:2 A5:4 D6:4 |
>Eb6:4 C6:4 Ab5:4 Eb5:4 |
>G5:3 >Bb5:3 Eb6:2 G6:4 Eb6:4 |
E6:1 C#6:1 A5:1 G5:1 E5:1 G5:1 A5:1 C#6:1 >E6:4 r:4 |
'''

ATUALIZACAO = 'Dm | Dm | Eb | Eb | Gm | A7 | A7 | Dm | F | Eb | Gm | A7 | Bb | C | Dm | Ab | Eb | A7 | Bb | A7'
SOLO_DA_ATUALIZACAO = '''
>D5:2 D5:2 >A5:2 A5:2 G5:2 F5:2 G5:2 E5:2 |
>D5:2 D5:2 >A5:2 A5:2 C6:2 A5:2 F5:2 D5:2 |
>Eb5:2 Eb5:2 >Bb5:2 Bb5:2 Ab5:2 G5:2 Ab5:2 F5:2 |
>Eb5:2 Eb5:2 >Bb5:2 Bb5:2 D6:2 Bb5:2 G5:2 Eb5:2 |
>G5:2 G5:2 >D6:2 D6:2 C6:2 Bb5:2 C6:2 A5:2 |
>A5:2 A5:2 >E6:2 E6:2 D6:2 C#6:2 Bb5:2 G5:2 |
r:12 >A5:4 |
>D6:4 >A5:4 >F5:4 >A5:4 |
>F5:2 F5:2 >C6:2 C6:2 Bb5:2 A5:2 Bb5:2 G5:2 |
>Eb5:2 Eb5:2 >Bb5:2 Bb5:2 Ab5:2 G5:2 Ab5:2 F5:2 |
>G5:2 G5:2 >D6:2 D6:2 C6:2 Bb5:2 C6:2 A5:2 |
>A5:2 A5:2 >E6:2 E6:2 r:8 |
r:4 >D6:4 >Bb5:4 >F5:4 |
>E5:2 E5:2 >C6:2 C6:2 Bb5:2 G5:2 Bb5:2 E5:2 |
>D5:2 D5:2 >A5:2 A5:2 G5:2 F5:2 G5:2 E5:2 |
>Eb5:2 Eb5:2 >C6:2 C6:2 Bb5:2 Ab5:2 Bb5:2 G5:2 |
>Eb5:2 Eb5:2 >Bb5:2 Bb5:2 r:8 |
r:4 >C#6:4 >A5:4 >E5:4 |
>D5:2 F5:2 Bb5:2 D6:2 >F6:2 D6:2 Bb5:2 F5:2 |
C#5:1 E5:1 G5:1 A5:1 C#6:1 E6:1 C#6:1 A5:1 >G5:4 r:4 |
'''
# Os picos de dt (MotorDoJogo::kPicos, aos 8, 15,5 e 22 segundos do ato): em semicolcheias desde o comeco dele, onde a
# musica trava, e por quantas - os 1,05 s em que o laco fica preso.
TRAVAS = (6 * 16, 11 * 16 + 8, 16 * 16 + 8)
TRAVADA = 12

DESENHO = 'Dm | C | F | Bb | F | Gm | A7 | Dm/F | Bb | Gm | Eb | Ab | A7sus4 | A7'
METAIS_DO_DESENHO = '''
>D5:8 >F5:8 |
>D5:6 >Bb4:6 G4:4 |
>G5:6 >Eb5:6 Bb4:4 |
>Ab5:8 >C6:8 |
>D6:4 A5:4 E5:4 G5:4 |
>C#6:4 E5:4 G5:4 r:4 |
'''

VOLTA = 'Dm | F | Eb | Gm | Bb | A7'
SOLO_DA_VOLTA = '''
>D5:3 >A5:3 G5:2 F5:2 G5:2 E5:4 |
>C5:3 >F5:3 E5:2 D5:2 F5:2 A5:4 |
>Eb5:2 Eb5:2 >Bb5:2 Bb5:2 Ab5:2 G5:2 Ab5:2 F5:2 |
>G5:2 G5:2 >D6:2 D6:2 C6:2 Bb5:2 C6:2 A5:2 |
>Bb5:6 >F6:6 E6:4 |
>C#6:6 E6:2 A5:8 |
'''

DEPOIS_DO_BREAK = 'D | Bm G | A7'
SOLO_DEPOIS_DO_BREAK = '''
>D5:3 >A5:3 G5:2 F#5:2 G5:2 E5:4 |
>F#5:3 >D6:3 C#6:2 B5:2 C#6:2 D6:4 |
>E6:3 >C#6:3 A5:2 >E6:4 >C#6:4 |
'''

# ---- As provas ----

# Os acordes delas, na ordem da secreta: a abertura, a camera, a fisica nos quatro lados, as cobras, o FPS, o save e
# os poderes.
DAS_PROVAS = (((0, secreta.LONGE, 0), (8, secreta.PERTO, 0), (16, secreta.CHEGA, 0)),
              ((0, secreta.RIFE, 0), (4, secreta.RIFE, 0), (8, secreta.RIFE_CORRIDO, 0)),
              ((0, secreta.PLATAFORMA, 0), (8, secreta.PLATAFORMA, 3), (16, secreta.PLATAFORMA, -6)),
              ((0, secreta.COBRAS, 0), (8, secreta.COBRAS, 0)),
              ((0, secreta.SEM_LIMITE, 0),),
              ((0, secreta.SAVE, 0), (8, secreta.SUBIDA, 0)),
              ((0, secreta.PODERES, 0),))


def _pecas():
    return dict(secreta._bateria(), **{
        'R': (som.conducao(), 0.5, 0.3), 'g': (som.timpano(51.9), 1.0, 0.0), 'd': (som.timpano(73.4), 1.0, 0.0),
        't': (som.relogio(1450.0), 1.0, -0.1), 'u': (som.relogio(1080.0), 1.0, 0.1)})


PRATO = dict(C='X...............')
CORRE = dict(K='x.x...x.x.x...x.', S='....X..o....X.o.', H='x.o.x.o.x.o.x.o.', O='..x...x...x...x.')
METRALHA = dict(k='xoxoxoxoxoxoxoxo', S='....X.......X...', R='x...x...x...x...', H='..x...x...x...x.')
PASSO = dict(K='X...x...X...x...', S='....X.......X...', H='x.x.x.x.x.x.x.x.')
ESCURO = dict(K='X.....x.........', S='........X.......', R='x...x...x...x...')
VIRA = dict(K='x.......x.......', S='x.xx..xx..xxxxxX',
            **{'1': '....x...........', '2': '........xx......', '3': '..........x.....'})


def compor():
    segundos = duracoes('ferreira', arquivo='fases-final.json')
    laco, depois = ([(n, 240.0 * n / s) for n, s in trecho_dela] for trecho_dela in (LACO, BREAK))
    if abs(sum(s for _, s in LACO) - segundos[-1]) > 0.01:
        raise ValueError('o laco nao dura o que a fase dele dura')
    m = Musica(andamentos(COMPASSOS, segundos[:-1]) + laco + depois)
    # As faixas da secreta.
    m.faixa('fundo', som.cordas(700.0, 0.9, 1.2), -22.0, sala=0.4)
    m.faixa('longe', som.sino, -19.5, lado=0.1, eco=0.55, sala=0.6)
    m.faixa('metais', som.solo_fm, -17.5, eco=0.25, sala=0.45, corte=(120.0, 4200.0))
    m.faixa('relogio', som.arpejo(0.125), -26.0, lado=-0.3, eco=0.40, sala=0.2, corte=(300.0, 0.0))
    m.faixa('percussao', None, -19.5, sala=0.30)
    m.faixa('piano', som.piano_fm, -19.0, eco=0.30, sala=0.45)
    m.faixa('almofada', som.cordas(1500.0, 0.4, 0.8), -23.0, sala=0.4, corte=(180.0, 0.0))
    m.faixa('bateria', None, -13.6, sala=0.06)
    m.faixa('bateria8', None, -15.5)
    m.faixa('baixo', som.baixo_fm, -16.6, cede=0.30)
    m.faixa('baixo8', som.baixo_triangulo, -17.0)
    m.faixa('guitarra', som.guitarra(False), -17.8, cede=0.20)
    m.faixa('solo', som.solo_fm, -14.2, eco=0.22, sala=0.08, corte=(200.0, 0.0))
    m.faixa('solo8', som.solo_pulso, -15.0, eco=0.12, corte=(200.0, 0.0))
    m.faixa('dobra', som.solo_pulso, -19.5, lado=0.35, eco=0.20, corte=(250.0, 0.0))
    m.faixa('arpejo', som.arpejo(0.125), -21.5, lado=-0.45, eco=0.18, cede=0.20, corte=(350.0, 0.0))
    m.faixa('arpejo2', som.arpejo(0.25), -22.5, lado=0.50, eco=0.18, cede=0.20, corte=(350.0, 0.0))
    m.faixa('coro', som.coro, -18.5, sala=0.35, cede=0.30, corte=(180.0, 0.0))
    m.faixa('efeitos', None, -19.5, sala=0.25)
    # As da prova final.
    m.faixa('orgao', som.orgao, -18.8, sala=0.30, cede=0.15, corte=(90.0, 0.0))
    m.faixa('cordas', som.cordas(2300.0, 0.02, 0.10), -21.5, lado=0.25, sala=0.22, cede=0.25, corte=(110.0, 0.0))
    m.faixa('torre', som.sino_grande, -18.5, sala=0.40)
    m.faixa('terminal', None, -26.0, sala=0.15)

    quantos = COMPASSOS + (sum(n for n, _ in LACO),)
    m.partes = [sum(quantos[:k]) for k in range(len(quantos) + 1)]
    provas, (creditos, queda, entrada, atualizacao, desenho, laco_em, fim) = m.partes[:7], m.partes[7:]
    pecas, abafada, oitavada = _pecas(), som.guitarra(True), som.guitarra(False, ((0, 1.0), (12, 0.55)))

    _provas(m, provas, pecas, abafada)
    _creditos(m, creditos, pecas)
    _queda(m, queda, pecas, oitavada)
    _entrada(m, entrada, pecas, abafada)
    _atualizacao(m, atualizacao, pecas, abafada)
    _desenho(m, desenho, pecas, oitavada)
    _laco(m, laco_em, pecas, abafada, oitavada)
    _break(m, fim, pecas)
    # Os dois primeiros atos tem mais silencio entre as notas do que as provas, e nao podem soar menores do que elas.
    for faixa, db in (('bateria', 1.5), ('baixo', 2.0), ('guitarra', 3.0), ('solo', 2.5), ('solo8', 3.0), ('orgao', 3.0),
                      ('dobra', 2.0), ('coro', 1.5)):
        m.crescer(faixa, entrada, atualizacao, db, db)
        m.crescer(faixa, atualizacao, desenho, db + 1.5, db + 1.5)
    return m


def _provas(m, partes, pecas, abafada):
    abertura, camera, fisica, cobras, fps, save, poderes = partes
    secreta._abertura(m, pecas)
    secreta._camera(m, camera, pecas, abafada)
    secreta._fisica(m, fisica, pecas, secreta._bateria_de_8_bits())
    secreta._cobras(m, cobras, pecas)
    secreta._fps(m, fps, pecas, abafada)
    secreta._save(m, save, pecas)
    secreta._poderes(m, poderes, pecas)

    # O orgao e as cordas por baixo de todas, e a torre em cada uma.
    for parte, acordes in zip(partes, DAS_PROVAS):
        for daqui, texto, tom in acordes:
            c = cifra(texto, tom)
            # No save eles ficam de fora: e o lugar seguro.
            if texto == secreta.SAVE:
                continue
            m.tocar('orgao', parte + daqui, base(c, 45, 4), solta=0.98)
            if parte != abertura or daqui:
                m.tocar('cordas', parte + daqui, arpejo(c, '0010020100100201', 50), solta=0.7)
        m.tocar('torre', parte, notas('D3:16'))
    m.crescer('orgao', abertura, abertura + 16, -14.0, 0.0)
    m.crescer('cordas', abertura + 8, abertura + 20, -8.0, 0.0)
    # Quem ja sabe jogar nao ganha compasso de folga: o bumbo dobrado e os timpanos entram antes.
    dobrado = dict(k='x.x.x.x.x.x.x.x.')
    m.bater('percussao', abertura + 4, dict(T='x..x..x...x.x...'), pecas, 4, 0.7)
    m.bater('percussao', camera, dict(T='X.....x...x.x.x.'), pecas, 8)
    m.bater('bateria', camera + 8, dobrado, pecas, 7, 0.8)
    m.bater('percussao', fisica, dict(T='X.......x.....x.'), pecas, 28)
    m.bater('percussao', cobras, dict(T='X..x..x.X..x..x.'), pecas, 14)
    m.bater('bateria', cobras + 8, dobrado, pecas, 7, 0.8)
    m.bater('percussao', fps, dict(T='X...x...x...x.x.'), pecas, 12)
    m.bater('percussao', poderes, dict(T='X.....x.X.....x.'), pecas, 16)

    m.soltar('efeitos', 0, som.impacto(), 1.0)
    for parte in (camera, cobras, fps, poderes):
        m.soltar('efeitos', parte * 16, som.impacto(), 1.0)
    m.soltar('efeitos', (camera - 1) * 16 + 8, som.subida(5.2), 0.55, ate=True)
    m.soltar('efeitos', camera * 16, som.ao_contrario(0.68), 0.9, ate=True)
    m.soltar('efeitos', cobras * 16, som.subida(2.6), 0.5, ate=True)
    m.soltar('efeitos', fps * 16, som.subida(1.3), 0.5, ate=True)
    m.soltar('efeitos', (save - 1) * 16 + 8, som.desligar(0.68), 0.7)
    m.soltar('efeitos', poderes * 16, som.subida(5.2), 0.6, ate=True)


def _creditos(m, onde, pecas):
    c, solo = cifra(CREDITOS), notas(SOLO_DOS_CREDITOS)
    m.soltar('efeitos', onde * 16, som.impacto(), 1.0)
    m.tocar('solo', onde, solo)
    m.tocar('dobra', onde, segunda_voz(solo, c))
    m.tocar('coro', onde, base(c, 53, 5), solta=0.98)
    m.tocar('orgao', onde, base(trechos(c, 0, 8), 45, 4), solta=0.98)
    m.tocar('guitarra', onde, raizes(trechos(c, 0, 8), 'X-------x-------', 33), solta=0.95)
    m.tocar('baixo', onde, baixo(cifra(BAIXO_CERTO), 'X--x--x-x--x--x-', 28), solta=0.85)
    m.tocar('arpejo', onde, arpejo(c, '0213243524354657', 62), solta=0.9)
    m.tocar('arpejo2', onde, arpejo(trechos(c, 0, 8), '7.5.6.4.5.3.4.2.', 62), solta=0.9)
    # As letras comecam a cair: o baixo erra, e as cordas insistem nele.
    errado = cifra(BAIXO_ERRADO)
    m.tocar('baixo', onde + 8, baixo(errado, 'X--x--x-x--x--x-', 28), solta=0.85)
    m.tocar('cordas', onde + 8, baixo(errado, 'x.xxx.xxx.xxx.xx', 40), solta=0.7)
    m.crescer('cordas', onde + 8, onde + 14, -10.0, 3.0)
    m.crescer('coro', onde + 8, onde + 14, 0.0, -6.0)
    anda = dict(K='X.....x...x.....', S='........X.......', O='....x.......x...', H='x.x.x.x.x.x.x.x.', T='x...............')
    corre = dict(K='x..x..x.x..x..x.', S='....X.......X..o', O='..x...x...x...x.', H='x...x...x...x...')
    m.bater('bateria', onde, anda, pecas, 7)
    m.bater('bateria', onde + 7, dict(K='x...x...x...x...', S='x...x...x.x.xxxX'), pecas)
    m.bater('bateria', onde + 8, corre, pecas, 5)
    m.bater('bateria', onde + 13, dict(K='x...x...x...X...', S='x.x.x.x.xxxxX...'), pecas)
    for compasso in (0, 4, 8, 12):
        m.bater('bateria', onde + compasso, PRATO, pecas)

    # BUGS CONHECIDOS: NENHUM, e o sino sozinho. E entao ela se corrige: o tritono, e a maquina engasga.
    m.tocar('longe', onde + 13, notas('r:12 (D5:4 | (F#5:4 (A5:4 (D6:8 |'))
    m.tocar('almofada', onde + 14, base(cifra('D'), 57, 3), solta=0.7)
    engasga = 'X...x...x.x.xxxx'
    certo = onde + 15
    m.tocar('orgao', certo, baixo(cifra('D/G#'), engasga, 44), solta=0.6)
    m.tocar('orgao', certo, baixo(cifra('D'), engasga, 50), solta=0.6)
    m.tocar('solo8', certo, baixo(cifra('D/G#'), engasga, 68), solta=0.6)
    m.bater('bateria8', certo, dict(K=engasga, S=engasga), secreta._bateria_de_8_bits())
    m.soltar('efeitos', certo * 16, som.impacto(), 0.9)


def _queda(m, onde, pecas, oitavada):
    """Oito segundos: a tela apaga, o terminal escreve, e aos cinco o motor acende (MotorDoJogo::kAcende)."""
    m.soltar('efeitos', onde * 16, som.desligar(1.1), 1.0)
    m.soltar('efeitos', onde * 16, som.impacto(), 0.8)
    # O tom do motor, la no fundo.
    grave = notas('G#2:16 | G#2:16 | G#2:16 | G#2:16 |')
    m.tocar('fundo', onde, [(4, 60, a, 1.0, False) for _, _, a, _, _ in grave[:1]], solta=1.0)
    m.tocar('fundo', onde, [(20, 44, a + 6, 0.7, False) for _, _, a, _, _ in grave[:1]], solta=1.0)
    # As teclas do terminal.
    m.bater('terminal', onde, dict(t='.....xx.x.xx.x..' 'x.xxx.xx..x.xx.x' '.xx.x.xx........',
                                   u='......x.xx..x.x.' '.x..x.x.xx.x..x.' 'x..x.x..........'), pecas)
    # Ele se monta: o tema inteiro numa oitava so, pesado.
    acende = notas('r:8 >G#1:3 >D#2:3 C#2:2 | >B1:2 >C#2:2 >A#1:4 >G1:8 |')
    m.tocar('guitarra', onde + 2, acende, solta=0.95, instrumento=oitavada)
    m.tocar('baixo', onde + 2, acende, solta=0.95)
    m.tocar('orgao', onde + 2, acende, tom=24, solta=0.95)
    m.tocar('metais', onde + 2, acende, tom=24, solta=0.95)
    m.tocar('torre', onde + 2, notas('r:8 G#2:8'))
    m.tocar('coro', onde + 3, base(cifra('G#m D#7'), 56, 4), solta=0.98)
    m.bater('bateria', onde + 2, dict(K='........X..X..X.', C='........X.......', S='........X..X..X.'), pecas)
    m.bater('bateria', onde + 3, dict(K='X.X.X...X...X...', S='X.X.X...xoxxxxxX'), pecas)
    m.bater('percussao', onde + 2, dict(g='........X..X..X.' 'X.X.X...x.x.xxxX'), pecas)
    m.soltar('efeitos', onde * 16 + 40, som.ao_contrario(1.4), 0.9, ate=True)
    m.soltar('efeitos', onde * 16 + 40, som.impacto(), 1.0)


def _entrada(m, onde, pecas, abafada):
    c = cifra(ENTRADA, DO_MOTOR)
    solo, teclas = notas(SOLO_DA_ENTRADA, DO_MOTOR), notas(TECLAS, DO_MOTOR)
    m.soltar('efeitos', onde * 16, som.impacto(), 1.0)
    for vez in range(2):
        parte = onde + 8 * vez
        m.tocar('solo', parte, solo)
        m.tocar('dobra', parte, segunda_voz(solo, c))
        # As teclas respondem ao tema, e na segunda vez, dos dois lados.
        m.tocar('solo8', parte, teclas, solta=0.6)
        m.tocar('arpejo2', parte, teclas, tom=12, solta=0.5)
        m.tocar('guitarra', parte, raizes(c, 'X.xxX.xxX.xxX.xx', 33), solta=0.95, instrumento=abafada)
        m.tocar('baixo', parte, baixo(c, 'X.xxo.xxX.xxo.x5', 28), solta=0.80)
        m.tocar('cordas', parte, arpejo(c, '0121324312132431', 56), solta=0.7)
        m.tocar('coro', parte, base(c, 56, 4), solta=0.98)
        if vez:
            m.tocar('orgao', parte, base(c, 44, 5), solta=0.98)
            m.tocar('metais', parte, solo, tom=-12)
        m.bater('bateria', parte, CORRE if not vez else METRALHA, pecas, 7)
        m.bater('bateria', parte + 7, VIRA, pecas)
        m.bater('bateria', parte, PRATO, pecas)
        m.bater('bateria', parte + 4, PRATO, pecas)
        m.tocar('torre', parte, notas('G#2:16'))

    daqui, c, solo = onde + 16, cifra(FIM_DA_ENTRADA, DO_MOTOR), notas(SOLO_DO_FIM_DA_ENTRADA, DO_MOTOR)
    m.tocar('solo', daqui, solo)
    m.tocar('dobra', daqui, segunda_voz(solo, c))
    m.tocar('guitarra', daqui, raizes(c, 'X-----X-----X---', 33), solta=0.95)
    m.tocar('baixo', daqui, baixo(c, 'X.xxo.xxX.xxo.xx', 28), solta=0.80)
    m.tocar('orgao', daqui, base(c, 44, 5), solta=0.98)
    m.tocar('coro', daqui, base(c, 56, 4), solta=0.98)
    m.tocar('arpejo', daqui, arpejo(c, '0213243524354657', 56), solta=0.9)
    m.bater('bateria', daqui, METRALHA, pecas, 4)
    m.bater('bateria', daqui + 4, dict(K='x...x...x...x...', S='x..x..x.x..x..x.', C='X.......x.......'), pecas)
    m.bater('bateria', daqui + 5, dict(K='x...x...x.......', S='xoxoxxxxXXXX....'), pecas)
    m.bater('percussao', daqui, dict(g='X.....x.X.....x.'), pecas, 5)


def _sem_as_travas(linha):
    """A linha do ato, sem o que cai nas travas; a nota que entra numa se corta nela."""
    saida = []
    for passo, dur, altura, forca, liga in linha:
        if any(t <= passo < t + TRAVADA for t in TRAVAS):
            continue
        corta = min([t - passo for t in TRAVAS if passo < t] + [dur])
        saida.append((passo, min(dur, corta), altura, forca, liga))
    return saida


def _atualizacao(m, onde, pecas, abafada):
    c, solo = cifra(ATUALIZACAO, DO_MOTOR), notas(SOLO_DA_ATUALIZACAO, DO_MOTOR)
    m.soltar('efeitos', onde * 16, som.impacto(), 1.0)
    m.tocar('torre', onde, notas('G#2:16'))
    # Tudo anda em colcheias iguais: cada uma e um passo do laco.
    m.tocar('solo8', onde, solo, solta=0.55)
    m.tocar('solo', onde + 7, a_partir_da(solo, 7), solta=0.6)
    m.tocar('dobra', onde, segunda_voz(solo, c), solta=0.55)
    m.tocar('guitarra', onde, _sem_as_travas(raizes(c, 'X.x.X.x.X.x.X.x.', 33)), solta=0.8, instrumento=abafada)
    m.tocar('baixo', onde, _sem_as_travas(baixo(c, 'X.o.X.o.X.o.X.o.', 28)), solta=0.6)
    m.tocar('cordas', onde, _sem_as_travas(arpejo(c, '0.2.1.3.0.2.1.3.', 50)), solta=0.9)
    m.tocar('orgao', onde, _sem_as_travas(base(c, 44, 4, 'X...x...X...x...')), solta=0.45)
    m.tocar('coro', onde + 7, _sem_as_travas_desde(base(c, 56, 4), 7), solta=0.98)
    for compasso in range(COMPASSOS[10] - 1):
        # As travas comecam no compasso 6, no meio do 11 e no meio do 16.
        if compasso == 6:
            continue
        antes, depois = compasso in (11, 16), compasso in (12, 17)
        casas = {peca: (d[:8] + '........' if antes else '....' + d[4:] if depois else d) for peca, d in PASSO.items()}
        m.bater('bateria', onde + compasso, casas, pecas)
    m.bater('bateria', onde + 19, dict(K='x...x...x.......', S='xoxoxxxxXXXX....'), pecas)
    for compasso in (0, 2, 4, 9, 14, 18):
        m.bater('bateria', onde + compasso, PRATO, pecas)
    # O laco preso: a ultima nota gagueja, cada vez mais depressa, e o pico cai com tudo.
    for i, t in enumerate(TRAVAS):
        parte, dentro = onde + t // 16, t % 16
        gagueja = 'x..x..x.x.xxxxxx'[16 - TRAVADA:]
        for k, casa in enumerate(gagueja):
            if casa == 'x':
                m.tocar('solo8', parte, [(dentro + k, 1, 69 + DO_MOTOR + i, 0.6 + 0.03 * k, False)], solta=0.6)
                m.tocar('orgao', parte, [(dentro + k, 1, 57 + DO_MOTOR + i, 0.6 + 0.03 * k, False)], solta=0.6)
        m.soltar('efeitos', onde * 16 + t, som.desligar(0.5), 0.5)
        m.soltar('efeitos', onde * 16 + t + TRAVADA, som.impacto(), 1.0)
        bate = ['.'] * 32
        bate[dentro + TRAVADA] = 'X'
        m.bater('bateria', parte, dict(K=''.join(bate), S=''.join(bate), C=''.join(bate)), pecas)


def a_partir_da(linha, compasso):
    """As notas de um compasso em diante, contadas do zero de novo."""
    return trecho(linha, compasso, 10 ** 4)


def _sem_as_travas_desde(linha, compasso):
    return a_partir_da(_sem_as_travas(linha), compasso)


def _desenho(m, onde, pecas, oitavada):
    c = cifra(DESENHO, DO_MOTOR)
    m.soltar('efeitos', onde * 16, som.impacto(), 0.8)
    m.tocar('fundo', onde, baixo(c, 'x---------------', 32), solta=1.0)
    m.tocar('almofada', onde, base(c, 51, 3), solta=1.0)
    # O tema no sino, na metade da velocidade; nos quatro de cima, os metais com ele.
    m.tocar('longe', onde, alargar(notas(secreta.TEMA), 2), tom=DO_MOTOR + 12)
    m.tocar('longe', onde + 4, alargar(notas(secreta.TEMA_MAIS_ALTO), 2), tom=DO_MOTOR + 12)
    m.tocar('metais', onde + 4, alargar(notas(secreta.TEMA_MAIS_ALTO), 2), tom=DO_MOTOR - 12)
    m.tocar('coro', onde + 4, base(a_partir(c, 4), 51, 4), solta=1.0)
    m.crescer('coro', onde + 4, onde + 14, -7.0, 0.0)
    # As cordas andam no escuro, e chegam perto.
    m.tocar('cordas', onde, arpejo(c, '0.0.1.0.0.0.2.0.', 44), solta=0.9)
    m.crescer('cordas', onde, onde + 14, -8.0, 3.0)
    m.tocar('relogio', onde + 8, arpejo(a_partir(c, 8), '0213243524354657', 56), solta=0.9)
    m.tocar('metais', onde + 8, notas(METAIS_DO_DESENHO, DO_MOTOR), solta=0.98)
    m.tocar('orgao', onde + 8, base(a_partir(c, 8), 44, 4), solta=0.98)
    m.tocar('guitarra', onde + 8, raizes(a_partir(c, 8), 'X-----x---------', 28), solta=0.95, instrumento=oitavada)
    m.tocar('baixo', onde, baixo(trechos(c, 0, 8), 'X.....x.........', 28), solta=0.9)
    m.tocar('baixo', onde + 8, baixo(a_partir(c, 8), 'X..x..x.X..x..x.', 28), solta=0.85)
    m.tocar('torre', onde, notas('G#2:16 | r:16 | r:16 | r:16 | G#2:16 | r:16 | r:16 | r:16 | G#2:16 | r:16 | G#2:16 | '
                                 'r:16 | G#2:16 | G#2:16 |'))
    # O coracao, e depois o peso.
    m.bater('percussao', onde, dict(g='X..x............'), pecas, 8)
    m.bater('percussao', onde + 8, dict(g='X..x....X..x..x.'), pecas, 5)
    m.bater('bateria', onde + 4, dict(R='x...x...x...x...', K='x.......x.......'), pecas, 4)
    m.bater('bateria', onde + 8, ESCURO, pecas, 5)
    m.bater('bateria', onde + 13, dict(K='x...x...x...x...', S='x.x.x.x.xxxxXXXX', T='X...x...x...x.x.'), pecas)
    for compasso in (4, 8, 12):
        m.bater('bateria', onde + compasso, PRATO, pecas)
    m.soltar('efeitos', (onde + 14) * 16, som.subida(5.6, 200.0, 7000.0), 0.7, ate=True)


def _laco(m, onde, pecas, abafada, oitavada):
    # A ultima e um compasso mais curta, e o jogo so a deixa ouvir a quem ainda nao pode quebrar o laco.
    for volta, tom in enumerate(DAS_VOLTAS):
        parte, c = onde + 6 * volta, trechos(cifra(VOLTA, tom), 0, LACO[volta][0])
        solo = trecho(notas(SOLO_DA_VOLTA, tom), 0, LACO[volta][0])
        m.soltar('efeitos', parte * 16, som.impacto(), 1.0)
        m.tocar('torre', parte, [(0, 16, 50 + tom, 1.0, False)])
        # processarEntrada(), atualizar(dt) e desenhar(): dois compassos de cada.
        m.tocar('solo', parte, solo)
        m.tocar('solo8', parte + 2, trecho(solo, 2, 4), solta=0.55)
        m.tocar('metais', parte + 4, trecho(solo, 4, 6), tom=-12)
        m.tocar('dobra', parte, segunda_voz(solo, c))
        m.tocar('orgao', parte, base(c, 45 + tom + 5, 4), solta=0.98)
        m.tocar('coro', parte, base(c, 56, 4 + volta // 2), solta=0.98)
        m.tocar('baixo', parte, baixo(trechos(c, 0, 2), 'X.xxo.xxX.xxo.xx', 28), solta=0.80)
        m.tocar('baixo', parte, baixo(trechos(c, 2, 4), 'X.o.X.o.X.o.X.o.', 28), solta=0.60)
        m.tocar('baixo', parte, baixo(trechos(c, 4, 6), 'X..x..x.X..x..x.', 28), solta=0.85)
        m.tocar('guitarra', parte, raizes(trechos(c, 0, 2), 'X.xxX.xxX.xxX.xx', 33), solta=0.95, instrumento=abafada)
        m.tocar('guitarra', parte, raizes(trechos(c, 2, 4), 'X.x.X.x.X.x.X.x.', 33), solta=0.80, instrumento=abafada)
        m.tocar('guitarra', parte, raizes(trechos(c, 4, 6), 'X-----x---------', 33), solta=0.95, instrumento=oitavada)
        m.tocar('arpejo', parte, arpejo(c, '0213243524354657', 58), solta=0.9)
        m.tocar('cordas', parte, arpejo(c, '0010020100100201', 50), solta=0.7)
        m.bater('bateria', parte, METRALHA if volta else CORRE, pecas, 2)
        m.bater('bateria', parte + 2, PASSO, pecas, 2)
        m.bater('bateria', parte + 4, dict(K='X..x..x.X..x..x.', S='........X.......', R='x...x...x...x...'), pecas)
        if LACO[volta][0] > 5:
            m.bater('bateria', parte + 5, dict(K='x...x...x...x...', S='x.x.x.x.xxxxXXXX'), pecas)
        m.bater('percussao', parte, dict(d='X.....x.X.....x.'), pecas, 5)
        for compasso in (0, 2, 4):
            m.bater('bateria', parte + compasso, PRATO, pecas)


def _break(m, parte, pecas):
    """A pancada, a maquina que cai, e o silencio de onde sai o re maior."""
    m.bater('bateria', parte, dict(K='X...............', S='X...............', C='X...............'), pecas)
    m.bater('percussao', parte, dict(d='X...........xxxX'), pecas)
    m.soltar('efeitos', parte * 16, som.impacto(), 1.0)
    m.soltar('efeitos', parte * 16 + 1, som.desligar(1.2), 1.0)
    m.soltar('efeitos', (parte + 1) * 16, som.ao_contrario(1.1), 1.0, ate=True)

    parte, c, solo = parte + 1, cifra(DEPOIS_DO_BREAK), notas(SOLO_DEPOIS_DO_BREAK)
    m.soltar('efeitos', parte * 16, som.impacto(), 1.0)
    m.tocar('torre', parte, notas('D3:16'))
    m.tocar('solo', parte, solo)
    m.tocar('metais', parte, solo, tom=-12)
    m.tocar('dobra', parte, segunda_voz(solo, c))
    m.tocar('coro', parte, base(c, 53, 5), solta=0.98)
    m.tocar('orgao', parte, base(c, 45, 5), solta=0.98)
    m.tocar('guitarra', parte, raizes(c, 'X-------x-------', 33), solta=0.95)
    m.tocar('baixo', parte, baixo(c, 'x.o.x.ox.xo.x.o5', 28), solta=0.80)
    m.tocar('arpejo', parte, arpejo(c, '0213243524354657', 62), solta=0.9)
    m.bater('bateria', parte, METRALHA, pecas, 2)
    m.bater('bateria', parte + 2, dict(K='x...x...x...x...', S='x.x.x.x.xxxxXXXX', T='X...x...x...x...'), pecas)
    m.bater('bateria', parte, PRATO, pecas)
    _ultimo_acorde(m, parte + 3, pecas)


def _ultimo_acorde(m, onde, pecas):
    """O re maior, segurado, e o silencio de onde a musica recomeca."""
    c = cifra('D')
    for faixa, linha in (('coro', base(c, 53, 5)), ('orgao', base(c, 45, 5)), ('guitarra', raizes(c, 'X---------------', 33)),
                         ('baixo', baixo(c, 'X---------------', 28)), ('solo', notas('>D6:16 |')), ('metais', notas('>F#5:16 |'))):
        m.tocar(faixa, onde, [(p, 22, a, 1.0, l) for p, _, a, _, l in linha])
    m.tocar('torre', onde, notas('D3:16'))
    m.tocar('longe', onde, notas('r:4 D6:2 F#6:2 A6:2 D7:6'))
    m.bater('bateria', onde, dict(K='X...............', S='X...............', C='X...............', T='X.....x...x.....'), pecas)
    m.soltar('efeitos', onde * 16, som.impacto(), 1.0)


def acabamento(m, relato=None):
    return acabar(m.mixar(sala=1.6, relato=relato), m.fim, -11.5, CORES, 1.3)
