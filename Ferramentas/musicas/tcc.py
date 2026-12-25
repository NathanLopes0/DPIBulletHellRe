"""
A musica do TCC: do maior, la menor, fa menor, sol menor e sol maior, 86 compassos.

Ela acompanha a luta: uma parte para cada fase do Assets/Attacks/hugo/fases.json, que dura o que ela dura. A cada
fase o tom e outro e o andamento sobe, como o prazo que vai chegando.

  compasso   segundo   bpm   parte
        0         0    144   a proposta: a fanfarra, e o tema em maior - aqui ainda vai dar tudo certo
       18        30    160   o desenvolvimento: o tema no grave, com a maquina de escrever por cima; depois ele em la
                             menor, e a subida em que cada capitulo e um tom acima do outro, com uma voz atras da outra
       38        60    176   a defesa: cada membro da banca pergunta com o tema torto, no grave, e o aluno responde com
                             ele direito, no agudo. As perguntas vem cada vez mais depressa
       60        90    192   as correcoes: o tema correndo, o refrao, e o tema da proposta de volta, em sol maior
       84       120          o ultimo acorde, com o fim da luta. Ele pede o do maior: o da marcha da formatura
                             (Ferramentas/gerar_sons.py), para quem passou, e o da fanfarra, na volta ao comeco
"""

from . import instrumentos as som
from .fases import andamentos, duracoes
from .mesa import Musica, acabar
from .partitura import a_partir, arpejo, baixo, base, cifra, notas, raizes, segunda_voz, trecho, trechos

ARQUIVO = 'tcc.ogg'

# Quantos compassos tem cada fase. Os dois do ultimo acorde vem depois da luta.
COMPASSOS = (18, 20, 22, 24)
DEPOIS = 2

# A equalizacao final: (Hz, oitavas, dB).
CORES = ((280.0, 0.7, -1.5), (3600.0, 0.8, 1.5), (10000.0, 1.0, 3.0))

# ---- A proposta ----

# A fanfarra e a cabeca do tema, na metade da velocidade.
FANFARRA = 'C C C F/A | C/G G7 G7 G7'
SOLO_DA_FANFARRA = '''
>C5:6 >G5:6 F5:4 |
>E5:4 F5:4 >D5:8 |
'''

PROPOSTA = 'C | Am7 | F F F C/E | G | C/E | F | Dm7 | G'
SOLO_DA_PROPOSTA = '''
>C5:3 >G5:3 F5:2 E5:2 F5:2 D5:4 |
>B4:3 >E5:3 D5:2 C5:4 E5:2 G5:2 |
>A5:3 >C6:3 B5:2 A5:2 G5:2 E5:4 |
>F5:3 >A5:3 G5:2 D5:6 G5:2 |
>E5:3 >C6:3 B5:2 A5:2 B5:2 G5:4 |
>F5:3 >C6:3 D6:2 C6:4 A5:4 |
>D6:3 >C6:3 A5:2 F5:2 A5:2 C6:4 |
>B5:6 C6:2 >D6:4 B5:2 D6:2 |
'''

# De novo, com o baixo descendo; o mi maior do fim abre a porta do la menor.
PROPOSTA_DE_NOVO = 'C | G/B | Am | Em/G | F | C/E | Dm7 | E7'
SOLO_DA_PROPOSTA_DE_NOVO = '''
>C6:3 >G6:3 F6:2 E6:2 F6:2 D6:4 |
>B5:3 >E6:3 D6:2 B5:4 G5:4 |
>A5:3 >E6:3 D6:2 C6:2 D6:2 B5:4 |
>G5:3 >B5:3 A5:2 G5:6 B5:2 |
>A5:3 >F6:3 E6:2 C6:4 A5:4 |
>G5:3 >E6:3 D6:2 C6:4 G5:4 |
>F5:2 A5:2 C6:2 D6:2 >F6:4 E6:2 D6:2 |
>E6:3 >D6:3 B5:2 G#5:2 B5:2 D6:4 |
'''

# ---- O desenvolvimento ----

RIFE = 'Am Am Am Em | Am'
CORDAS_DO_RIFE = '''
>A1:3 >E2:3 D2:2 C2:2 D2:2 B1:4 |
>G1:3 >C2:3 B1:2 >A1:6 r:2 |
'''

TEMA = 'Am | Am | F | G | Dm | Am/E | B7 | E7'
SOLO_DO_TEMA = '''
>A5:3 >E6:3 D6:2 C6:2 D6:2 B5:2 C6:1 D6:1 |
>G5:3 >C6:3 B5:2 A5:4 C6:2 E6:2 |
>F5:3 >C6:3 B5:2 A5:2 B5:2 G5:2 A5:1 B5:1 |
>G5:3 >D6:3 C6:2 B5:2 C6:2 D6:4 |
>D6:3 >A5:3 F5:2 >D6:2 E6:2 F6:4 |
>E6:3 >C6:3 A5:2 >E6:2 D6:2 C6:4 |
>D#6:3 >F#6:3 A5:2 B5:2 D#6:2 F#6:4 |
>E6:4 D6:2 B5:2 G#5:2 B5:2 D6:2 E6:2 |
'''

# Os capitulos: la, si, do sustenido e mi bemol menor, cada um com a dominante do seguinte.
CAPITULOS = 'Am | F#7 | Bm | G#7 | C#m | Bb7 | Ebm | C7'
PRIMEIRA_VOZ = '''
>A4:3 >E5:3 D5:2 C5:2 D5:2 B4:4 |
>C#5:3 >E5:3 C#5:2 A#4:4 C#5:2 E5:2 |
>B4:3 >F#5:3 E5:2 D5:2 E5:2 C#5:4 |
>D#5:3 >F#5:3 D#5:2 B#4:4 D#5:2 F#5:2 |
>C#5:3 >G#5:3 F#5:2 E5:2 F#5:2 D#5:4 |
>F5:3 >Ab5:3 F5:2 D5:4 F5:2 Ab5:2 |
>Eb5:3 >Bb5:3 Ab5:2 Gb5:2 Ab5:2 F5:4 |
>G5:3 >Bb5:3 G5:2 E5:4 G5:2 Bb5:2 |
'''

# ---- A defesa ----

# A banca entra.
ENTRADA = 'Fm Bdim | Fm C7'

# O tema torto: a quarta sobe meio tom, e a segunda desce.
PERGUNTAS = 'Fm Fm Fm C | Gb Fm | Ab | Fm7 | Bbm Bbm Bbm C | C7 | Db | Eb'
PRIMEIRA_PERGUNTA = '''
>F1:3 >C2:3 B1:2 Ab1:2 B1:2 G1:4 |
>Eb2:3 >Ab2:3 Gb2:2 >F2:6 r:2 |
'''
PRIMEIRA_RESPOSTA = '''
>Ab5:3 >Eb6:3 Db6:2 C6:2 Db6:2 Bb5:4 |
>G5:3 >C6:3 Bb5:2 Ab5:4 Bb5:2 C6:2 |
'''
SEGUNDA_PERGUNTA = '''
>Bb1:3 >F2:3 E2:2 Db2:2 E2:2 C2:4 |
>Bb1:3 >E2:3 Db2:2 >C2:6 r:2 |
'''
SEGUNDA_RESPOSTA = '''
>Db6:3 >Ab6:3 Gb6:2 F6:2 Gb6:2 Eb6:4 |
>Eb6:3 >G6:3 F6:2 Eb6:4 F6:2 G6:2 |
'''

# Um compasso para cada uma, e a pergunta sobe meio tom a cada vez.
DEPRESSA = 'Fm | Db | Gb | Ebm | G | Cm | Ab | C7'
PERGUNTAS_CURTAS = '''
>F1:3 >C2:3 B1:2 Ab1:2 B1:2 >C2:4 |
>Gb1:3 >Db2:3 C2:2 Bb1:2 C2:2 >Db2:4 |
>G1:3 >D2:3 C#2:2 B1:2 C#2:2 >D2:4 |
>Ab1:3 >Eb2:3 D2:2 C2:2 D2:2 >Eb2:4 |
'''
RESPOSTAS_CURTAS = '''
>F5:2 Ab5:2 Db6:2 F6:2 >Eb6:4 Db6:2 Ab5:2 |
>Gb5:2 Bb5:2 Eb6:2 Gb6:2 >F6:4 Eb6:2 Bb5:2 |
>G5:2 C6:2 Eb6:2 G6:2 >F6:4 Eb6:2 C6:2 |
>G5:2 Bb5:2 C6:2 E6:2 >G6:4 Bb6:4 |
'''

APERTO = 'Db | Ddim7 | Eb | D7'
SOLO_DO_APERTO = '''
F5:1 Ab5:1 Db6:1 Ab5:1 F5:1 Ab5:1 Db6:1 F6:1 >Ab6:4 F6:4 |
F5:1 Ab5:1 B5:1 Ab5:1 F5:1 Ab5:1 B5:1 D6:1 >Ab6:4 F6:4 |
G5:1 Bb5:1 Eb6:1 Bb5:1 G5:1 Bb5:1 Eb6:1 G6:1 >Bb6:4 G6:4 |
A5:1 C6:1 F#6:1 C6:1 A5:1 C6:1 F#6:1 A6:1 >C7:4 A6:4 |
'''

# ---- As correcoes ----

CORRIDA = 'Gm | Eb | Bb | F | Gm | Eb | Cm | D7'
SOLO_DA_CORRIDA = '''
>G5:3 >D6:3 C6:2 Bb5:2 C6:2 A5:2 Bb5:1 A5:1 |
>F5:3 >Bb5:3 A5:2 G5:4 Bb5:2 D6:2 |
>Bb5:3 >F6:3 Eb6:2 D6:2 Eb6:2 C6:2 D6:1 Eb6:1 |
>F6:3 >C6:3 A5:2 C6:2 D6:2 Eb6:2 F6:2 |
>G6:3 >D6:3 Bb5:2 G6:2 A6:2 >Bb6:4 |
>Bb6:3 >G6:3 Eb6:2 G6:2 F6:2 Eb6:4 |
>Eb6:3 >G6:3 F6:2 Eb6:2 D6:2 C6:4 |
D6:1 F#6:1 A6:1 F#6:1 D6:1 F#6:1 A6:1 C7:1 >A6:4 F#6:4 |
'''

REFRAO = 'Eb | F | Dm | Gm | Cm | D7 | Eb | F'
SOLO_DO_REFRAO = '''
>Bb5:6 C6:2 Bb5:4 G5:4 |
>A5:6 Bb5:2 C6:4 F6:4 |
>F6:6 Eb6:2 D6:4 A5:4 |
>Bb5:4 D6:4 >G6:8 |
>G6:6 F6:2 Eb6:4 C6:4 |
>D6:4 F#6:4 >A6:8 |
>G6:6 F6:2 Eb6:4 G6:4 |
>A6:6 G6:2 A6:4 C7:4 |
'''
# Entre as notas longas, a cabeca do tema, na oitava de baixo.
RESPOSTA_DO_REFRAO = '''
r:8 Eb5:2 Bb5:2 Ab5:2 G5:2 |
r:8 F5:2 C6:2 Bb5:2 A5:2 |
r:8 D5:2 A5:2 G5:2 F5:2 |
r:8 G5:2 D6:2 C6:2 Bb5:2 |
r:8 C5:2 G5:2 F5:2 Eb5:2 |
r:8 D5:2 A5:2 G5:2 F#5:2 |
r:8 Eb5:2 Bb5:2 Ab5:2 G5:2 |
r:8 F5:2 C6:2 Bb5:2 A5:2 |
'''

# O tema da proposta, uma quinta acima, e um fim que so aparece aqui.
ENTREGA = 'G | Em7 | C C C G/B | D | G/B | C | Eb | F'
SOLO_DA_ENTREGA = '''
>G5:3 >D6:3 C6:2 B5:2 C6:2 A5:4 |
>F#5:3 >B5:3 A5:2 G5:4 B5:2 D6:2 |
>E6:3 >G6:3 F#6:2 E6:2 D6:2 B5:4 |
>C6:3 >E6:3 D6:2 A5:4 D6:2 F#6:2 |
>G6:3 >D6:3 C6:2 B5:2 C6:2 D6:4 |
>E6:3 >G6:3 A6:2 G6:4 E6:4 |
>G6:3 >Bb6:3 Ab6:2 G6:4 Eb6:2 G6:2 |
>A6:3 >C7:3 Bb6:2 A6:4 C7:4 |
'''
SINO_DO_FIM = '''
r:8 G6:3 D7:3 (C7:2 |
(B6:16 |
'''


TIMPANOS = {'do': 65.4, 're': 73.4, 'mi': 82.4, 'fa': 87.3, 'sol': 98.0}


def _bateria():
    """(amostra, volume, lado) de cada peca."""
    return {
        'K': (som.bumbo(0.7), 1.0, 0.0), 'k': (som.bumbo(0.02), 0.95, 0.0),
        'S': (som.caixa(1.15), 0.95, 0.05), 'H': (som.chimbal(), 0.50, -0.25),
        'O': (som.chimbal(True), 0.50, -0.25), 'C': (som.prato(), 0.80, 0.2), 'R': (som.conducao(), 0.5, 0.3),
        '1': (som.tom(220.0), 0.8, -0.35), '2': (som.tom(155.0), 0.85, 0.0), '3': (som.tom(105.0), 0.9, 0.35),
        'tecla': (som.aro(), 1.0, 0.0),   # a da maquina de escrever
        **{nota: (som.timpano(hz), 1.0, 0.0) for nota, hz in TIMPANOS.items()},
    }


ROLA = dict(K='x...x...x...x...', S='oooooooxoxxxxxxX')
VIRA = dict(K='x.......x.......', S='x.xx..xx..xxxxxX',
            **{'1': '....x...........', '2': '........xx......', '3': '..........x.....'})
CORRE = dict(K='x.x...x.x.x...x.', S='....X..o....X.o.', H='x.o.x.o.x.o.x.o.', O='..x...x...x...x.')
METRALHA = dict(k='xoxoxoxoxoxoxoxo', S='....X.......X...', O='..x...x...x...x.', H='x...x...x...x...')
PRATO = dict(C='X...............')


def compor():
    fases = andamentos(COMPASSOS, duracoes('hugo'))
    m = Musica(fases + [(DEPOIS, fases[-1][1])])
    m.partes = [sum(COMPASSOS[:k]) for k in range(len(COMPASSOS) + 1)]
    m.faixa('bateria', None, -13.8, sala=0.06)
    m.faixa('percussao', None, -19.5, sala=0.30)
    m.faixa('maquina', None, -25.0, lado=0.30, sala=0.10)
    m.faixa('baixo', som.baixo_fm, -16.8, cede=0.30)
    m.faixa('guitarra', som.guitarra(False), -18.5, cede=0.20)
    m.faixa('solo', som.solo_fm, -13.6, eco=0.22, sala=0.08, corte=(200.0, 0.0))
    m.faixa('dobra', som.solo_pulso, -19.0, lado=0.35, eco=0.20, corte=(250.0, 0.0))
    m.faixa('resposta', som.solo_pulso, -19.0, lado=-0.40, eco=0.25, corte=(250.0, 0.0))
    m.faixa('metais', som.solo_fm, -18.0, eco=0.15, sala=0.35, corte=(110.0, 4200.0))
    m.faixa('orgao', som.orgao, -19.0, sala=0.25, cede=0.20, corte=(90.0, 0.0))
    m.faixa('banca1', som.orgao, -15.5, lado=-0.50, sala=0.25, corte=(70.0, 0.0))
    m.faixa('banca2', som.solo_fm, -15.5, lado=0.50, sala=0.25, corte=(70.0, 3000.0))
    m.faixa('dedilhado', som.corda_solta, -20.0, lado=0.40, eco=0.30, sala=0.15, corte=(250.0, 0.0))
    m.faixa('arpejo', som.arpejo(0.125), -20.5, lado=-0.45, eco=0.18, cede=0.20, corte=(350.0, 0.0))
    m.faixa('arpejo2', som.arpejo(0.25), -21.5, lado=0.50, eco=0.18, cede=0.20, corte=(350.0, 0.0))
    m.faixa('cordas', som.cordas(2300.0, 0.05, 0.25), -21.0, sala=0.20, cede=0.30, corte=(220.0, 0.0))
    m.faixa('coro', som.coro, -19.0, sala=0.35, cede=0.30, corte=(180.0, 0.0))
    m.faixa('sino', som.sino, -21.0, eco=0.35, sala=0.40)
    m.faixa('efeitos', None, -20.0, sala=0.25)

    pecas, abafada = _bateria(), som.guitarra(True)
    proposta, desenvolvimento, defesa, correcoes, fim = m.partes
    _proposta(m, proposta, pecas)
    _desenvolvimento(m, desenvolvimento, pecas, abafada)
    _defesa(m, defesa, pecas, abafada)
    _correcoes(m, correcoes, pecas, abafada)
    _ultimo_acorde(m, fim, pecas)

    for parte in m.partes:
        m.soltar('efeitos', parte * 16, som.impacto(), 1.0)
    m.soltar('efeitos', desenvolvimento * 16, som.subida(2.6), 0.5, ate=True)
    m.soltar('efeitos', defesa * 16, som.subida(5.2), 0.55, ate=True)
    m.soltar('efeitos', defesa * 16, som.ao_contrario(0.75), 0.8, ate=True)
    m.soltar('efeitos', correcoes * 16, som.subida(5.2), 0.6, ate=True)
    return m


def _proposta(m, onde, pecas):
    c, solo = cifra(FANFARRA), notas(SOLO_DA_FANFARRA)
    m.tocar('metais', onde, solo, tom=-12)
    m.tocar('metais', onde, segunda_voz(solo, c), tom=-12, forca=0.7)
    m.tocar('solo', onde, solo, forca=0.9)
    m.tocar('orgao', onde, base(c, 48, 5), solta=0.98)
    m.tocar('coro', onde, base(c, 53, 4), solta=0.98)
    m.tocar('baixo', onde, baixo(c, 'X-------x---x---', 28), solta=0.95)
    m.bater('percussao', onde, dict(do='X.....x...X.x...' 'X...............',
                                    sol='................' '....x...X.x.xxxX'), pecas)
    m.bater('bateria', onde, dict(C='X...............', K='X.....x...x.....'), pecas)
    m.bater('bateria', onde + 1, dict(K='x...x...x...x...', S='........o.oxxxxX'), pecas)

    daqui, c, solo = onde + 2, cifra(PROPOSTA), notas(SOLO_DA_PROPOSTA)
    m.tocar('solo', daqui, solo)
    m.tocar('baixo', daqui, baixo(c, 'X..x..o.X..x..o5', 28), solta=0.80)
    m.tocar('dedilhado', daqui, arpejo(c, '02134243', 60, 2), solta=1.0)
    m.tocar('cordas', daqui, base(c, 57, 4), solta=0.98)
    m.tocar('arpejo', daqui, arpejo(c, '0213243524354657', 64), solta=0.9)
    m.crescer('arpejo', daqui, daqui + 8, -9.0, 0.0)
    anda = dict(K='x..x..x...x..x..', S='....X.......X..o', H='x.o.x.o.x.o.x.o.')
    m.bater('bateria', daqui, PRATO, pecas)
    m.bater('bateria', daqui, anda, pecas, 7)
    m.bater('bateria', daqui + 7, VIRA, pecas)
    m.bater('bateria', daqui + 4, dict(C='x...............'), pecas)

    daqui, c, solo = onde + 10, cifra(PROPOSTA_DE_NOVO), notas(SOLO_DA_PROPOSTA_DE_NOVO)
    m.tocar('solo', daqui, solo)
    m.tocar('dobra', daqui, segunda_voz(solo, c))
    m.tocar('metais', daqui, trecho(solo, 0, 4), tom=-12, forca=0.8)
    m.tocar('baixo', daqui, baixo(c, 'X.xxo.x.X.xxo.x5', 28), solta=0.80)
    m.tocar('guitarra', daqui, raizes(c, 'X-----X-----X---', 33), solta=0.95)
    m.tocar('coro', daqui, base(c, 53, 4), solta=0.98)
    m.tocar('dedilhado', daqui, arpejo(c, '02134243', 60, 2), solta=1.0)
    m.tocar('arpejo', daqui, arpejo(c, '0213243524354657', 64), solta=0.9)
    m.tocar('arpejo2', daqui, arpejo(c, '7.5.6.4.5.3.4.2.', 60), solta=0.9)
    m.bater('bateria', daqui, CORRE, pecas, 7)
    m.bater('bateria', daqui + 7, ROLA, pecas)
    for compasso in (0, 4):
        m.bater('bateria', daqui + compasso, PRATO, pecas)
        m.bater('percussao', daqui + compasso, dict(do='X...............'), pecas)
    m.bater('percussao', daqui + 7, dict(mi='x...x...x.x.xxxX'), pecas)


def _desenvolvimento(m, onde, pecas, abafada):
    c = cifra(RIFE)
    # Duas linhas batidas na maquina, com o sininho no fim de cada uma.
    linha = dict(tecla='xxx.xx.xxxx.x.xx' 'x.xxx.xxx.xx....')
    for vez in range(2):
        parte = onde + 2 * vez
        m.tocar('guitarra', parte, notas(CORDAS_DO_RIFE), solta=0.92)
        m.tocar('baixo', parte, notas(CORDAS_DO_RIFE), solta=0.92)
        m.tocar('orgao', parte, notas(CORDAS_DO_RIFE, 24), solta=0.92, forca=0.7)
        m.tocar('arpejo', parte, arpejo(c, '0.3.2.4.3.5.4.2.', 64), solta=0.9)
        m.tocar('coro', parte, base(c, 57, 3), solta=0.98)
        m.bater('maquina', parte, linha, pecas)
        m.tocar('sino', parte, notas('r:16 | r:12 >E7:4 |'))
    pesada = dict(K='X..x..x...x.....', S='........X.......', O='....x.......x...', H='x...x...x...x...')
    m.bater('bateria', onde, PRATO, pecas)
    m.bater('bateria', onde, pesada, pecas, 3)
    m.bater('bateria', onde + 3, dict(K='x...x...x...x...', S='x...x...x.x.xxxX'), pecas)

    daqui, c, solo = onde + 4, cifra(TEMA), notas(SOLO_DO_TEMA)
    m.tocar('solo', daqui, solo)
    m.tocar('dobra', daqui + 4, segunda_voz(trecho(solo, 4, 8), a_partir(c, 4)))
    m.tocar('guitarra', daqui, raizes(c, 'X.xxX.xxX.xxX.xx', 33), solta=0.95, instrumento=abafada)
    m.tocar('baixo', daqui, baixo(c, 'X.xxo.xxX.xxo.x5', 28), solta=0.80)
    m.tocar('cordas', daqui, base(c, 57, 3), solta=0.98)
    m.tocar('coro', daqui + 4, base(a_partir(c, 4), 53, 4), solta=0.98)
    m.tocar('arpejo', daqui, arpejo(c, '0213243524354657', 64), solta=0.9)
    m.tocar('arpejo2', daqui + 4, arpejo(a_partir(c, 4), '7.5.6.4.5.3.4.2.', 60), solta=0.9)
    m.bater('maquina', daqui, linha, pecas, 4)
    anda = dict(K='x..x..x.x..x..x.', S='....X..o.o..X..o', H='xoxoxoxoxoxoxoxo')
    m.bater('bateria', daqui, anda, pecas, 7)
    m.bater('bateria', daqui + 7, VIRA, pecas)
    for compasso in (0, 4):
        m.bater('bateria', daqui + compasso, PRATO, pecas)

    # Os capitulos: a segunda voz repete, meio compasso depois e uma oitava acima, o comeco de cada compasso.
    daqui, c, voz = onde + 12, cifra(CAPITULOS), notas(PRIMEIRA_VOZ)
    m.tocar('solo', daqui, voz)
    m.tocar('dobra', daqui, [(p + 8, d, a, f, l) for p, d, a, f, l in voz if p % 16 < 8], tom=12)
    m.tocar('baixo', daqui, baixo(c, 'X.x.o.x.X.x.o.x.', 28), solta=0.85)
    m.tocar('guitarra', daqui, raizes(c, 'X-------X-------', 33), solta=0.95)
    m.tocar('coro', daqui, base(c, 57, 4), solta=0.98)
    m.tocar('cordas', daqui, base(c, 57, 3), solta=0.98)
    m.tocar('arpejo', daqui, arpejo(c, '0213243524354657', 62), solta=0.9)
    m.crescer('coro', daqui, daqui + 8, -6.0, 0.0)
    m.crescer('bateria', daqui, daqui + 7, -3.0, 0.0)
    meio = dict(K='x...x...x...x...', S='....X.......X...', H='x.x.x.x.x.x.x.x.')
    cheio = dict(K='x...x...x...x...', S='o.o.X.o.o.o.X.oo', H='xoxoxoxoxoxoxoxo')
    m.bater('bateria', daqui, meio, pecas, 4)
    m.bater('bateria', daqui + 4, cheio, pecas, 3)
    m.bater('bateria', daqui + 7, dict(K='x...x...x...x...', S='xoxoxoxoxxxxxxXX'), pecas)
    for compasso in (0, 2, 4, 6):
        m.bater('bateria', daqui + compasso, dict(C='x...............'), pecas)
    m.bater('percussao', daqui + 7, dict(do='x.x.x.x.xxxxxxxX'), pecas)


def _defesa(m, onde, pecas, abafada):
    c = cifra(ENTRADA)
    tritono = ((0, 1.0), (6, 0.8), (12, 0.55))
    m.tocar('orgao', onde, base(c, 48, 5, 'X-------X-------'), solta=0.90)
    m.tocar('coro', onde, base(c, 53, 4, 'X-------X-------'), solta=0.95)
    m.tocar('guitarra', onde, raizes(c, 'X-------X-------', 33), solta=0.90)
    m.tocar('guitarra', onde, raizes(c, 'X-------X-------', 33, firmes=False), solta=0.90,
            instrumento=som.guitarra(False, tritono))
    m.tocar('baixo', onde, baixo(c, 'X-------X-------', 28), solta=0.90)
    m.bater('percussao', onde, dict(fa='X.......X.......' 'X...............',
                                    do='................' '........X.xxxxxX'), pecas)
    m.bater('bateria', onde, dict(C='X.......X.......', K='X.......X.......'), pecas)
    m.bater('bateria', onde + 1, dict(C='X...............', K='X.......X.......', S='............xxxX', **{
        '1': '........xx......', '2': '..........xx....'}), pecas)

    # A pergunta pesa e a resposta corre.
    pesa = dict(K='X..x..x...x.....', S='........X.......', H='x...x...x...x...')
    corre = dict(K='x...x...x...x...', S='....X.......X...', H='xoxoxoxoxoxoxoxo', O='..x...x...x...x.')

    def perguntar(compasso, membro, linha, acordes):
        m.tocar(membro, compasso, linha, tom=12, solta=0.92)
        m.tocar(membro, compasso, linha, tom=24, solta=0.92, forca=0.6)
        m.tocar('guitarra', compasso, linha, solta=0.92)
        m.tocar('baixo', compasso, linha, solta=0.92)
        m.tocar('coro', compasso, base(acordes, 45, 3), solta=0.98, forca=0.8)
        m.bater('bateria', compasso, PRATO, pecas)

    def responder(compasso, linha, acordes):
        m.tocar('solo', compasso, linha)
        m.tocar('dobra', compasso, segunda_voz(linha, acordes))
        m.tocar('baixo', compasso, baixo(acordes, 'X.o.x.o.X.o.x.o5', 28), solta=0.80)
        m.tocar('cordas', compasso, base(acordes, 57, 4), solta=0.98)
        m.tocar('arpejo', compasso, arpejo(acordes, '0213243524354657', 64), solta=0.9)

    c = cifra(PERGUNTAS)
    rodadas = (('banca1', PRIMEIRA_PERGUNTA, PRIMEIRA_RESPOSTA), ('banca2', SEGUNDA_PERGUNTA, SEGUNDA_RESPOSTA))
    for k, (membro, pergunta, resposta) in enumerate(rodadas):
        parte = onde + 2 + 4 * k
        perguntar(parte, membro, notas(pergunta), a_partir(trechos(c, 0, 4 * k + 2), 4 * k))
        m.bater('bateria', parte, pesa, pecas, 2)
        responder(parte + 2, notas(resposta), a_partir(trechos(c, 0, 4 * k + 4), 4 * k + 2))
        m.bater('bateria', parte + 2, corre, pecas)
        m.bater('bateria', parte + 3, corre if not k else VIRA, pecas)

    c, perguntas, respostas = cifra(DEPRESSA), notas(PERGUNTAS_CURTAS), notas(RESPOSTAS_CURTAS)
    for k in range(4):
        parte, membro = onde + 10 + 2 * k, ('banca1', 'banca2')[k % 2]
        perguntar(parte, membro, trecho(perguntas, k, k + 1), a_partir(trechos(c, 0, 2 * k + 1), 2 * k))
        m.bater('bateria', parte, pesa, pecas)
        responder(parte + 1, trecho(respostas, k, k + 1), a_partir(trechos(c, 0, 2 * k + 2), 2 * k + 1))
        m.bater('bateria', parte + 1, corre, pecas)

    daqui, c, solo = onde + 18, cifra(APERTO), notas(SOLO_DO_APERTO)
    m.tocar('solo', daqui, solo)
    m.tocar('dobra', daqui, segunda_voz(solo, c))
    m.tocar('baixo', daqui, baixo(c, 'XxxxXxxxXxxxXxxx', 28), solta=0.80)
    m.tocar('guitarra', daqui, raizes(c, 'X.xxX.xxX.xxX.xx', 33), solta=0.95, instrumento=abafada)
    m.tocar('guitarra', daqui, raizes(c, 'X.xxX.xxX.xxX.xx', 33, firmes=False), solta=0.95,
            instrumento=som.guitarra(True, tritono))
    m.tocar('orgao', daqui, base(c, 48, 5), solta=0.98)
    m.tocar('coro', daqui, base(c, 57, 4), solta=0.98)
    m.tocar('arpejo', daqui, arpejo(c, '0213243524354657', 64), solta=0.9)
    m.bater('bateria', daqui, PRATO, pecas)
    m.bater('bateria', daqui, dict(K='x...x...x...x...', S='x...x...x...x...', H='x.x.x.x.x.x.x.x.'), pecas, 2)
    m.bater('bateria', daqui + 2, dict(K='x...x...x...x...', S='x.x.x.x.x.x.x.x.'), pecas)
    m.bater('bateria', daqui + 3, dict(K='x...x...x...x...', S='xoxoxoxoxxxxxxXX'), pecas)
    m.bater('percussao', daqui + 3, dict(re='x.x.x.x.xxxxxxxX'), pecas)


def _correcoes(m, onde, pecas, abafada):
    c, solo = cifra(CORRIDA), notas(SOLO_DA_CORRIDA)
    m.tocar('solo', onde, solo)
    m.tocar('dobra', onde, segunda_voz(solo, c))
    m.tocar('guitarra', onde, raizes(c, 'X.xxX.xxX.xxX.xx', 33), solta=0.95, instrumento=abafada)
    m.tocar('baixo', onde, baixo(c, 'X.xxo.xxX.xxo.x5', 28), solta=0.80)
    m.tocar('arpejo', onde, arpejo(c, '0213243524354657', 62), solta=0.85)
    m.tocar('arpejo2', onde, arpejo(c, '7654654354324321', 62), solta=0.85)
    m.tocar('orgao', onde, base(c, 53, 4), solta=0.98)
    m.bater('bateria', onde, METRALHA, pecas, 7)
    m.bater('bateria', onde + 7, ROLA, pecas)

    daqui, c, solo = onde + 8, cifra(REFRAO), notas(SOLO_DO_REFRAO)
    m.tocar('solo', daqui, solo)
    m.tocar('dobra', daqui, segunda_voz(solo, c))
    m.tocar('resposta', daqui, notas(RESPOSTA_DO_REFRAO))
    m.tocar('guitarra', daqui, raizes(c, 'X-------x-------', 33), solta=0.95)
    m.tocar('baixo', daqui, baixo(c, 'x.o.x.ox.xo.x.o5', 28), solta=0.80)
    m.tocar('arpejo', daqui, arpejo(c, '0213243524354657', 62), solta=0.9)
    m.tocar('coro', daqui, base(c, 53, 5), solta=0.98)
    m.bater('bateria', daqui, CORRE, pecas, 7)
    m.bater('bateria', daqui + 7, VIRA, pecas)

    daqui, c, solo = onde + 16, cifra(ENTREGA), notas(SOLO_DA_ENTREGA)
    m.tocar('solo', daqui, solo)
    m.tocar('metais', daqui, solo, tom=-12)
    m.tocar('dobra', daqui, segunda_voz(solo, c))
    m.tocar('guitarra', daqui, raizes(c, 'X-------x-------', 33), solta=0.95)
    m.tocar('baixo', daqui, baixo(c, 'X.xxo.xxX.xxo.x5', 28), solta=0.80)
    m.tocar('arpejo', daqui, arpejo(c, '0213243524354657', 62), solta=0.9)
    m.tocar('arpejo2', daqui, arpejo(c, '7.5.6.4.5.3.4.2.', 62), solta=0.9)
    m.tocar('coro', daqui, base(c, 53, 5), solta=0.98)
    m.tocar('orgao', daqui, base(c, 48, 5), solta=0.98)
    m.bater('bateria', daqui, METRALHA, pecas, 6)
    m.bater('bateria', daqui + 6, dict(K='x...x...x...x...', S='x..x..x.x..x..x.', C='X.......x.......'), pecas)
    m.bater('bateria', daqui + 7, dict(K='x...x...x...x...', S='x.x.x.x.xxxxxxXX', C='X...............'), pecas)
    m.bater('percussao', daqui + 6, dict(sol='X..x..x.X..x..x.' '................',
                                         re='................' 'X...X...x.x.xxxX'), pecas)
    for compasso in (0, 4, 8, 12, 16, 20):
        m.bater('bateria', onde + compasso, PRATO, pecas)
        m.bater('percussao', onde + compasso, dict(sol='X...............'), pecas)


def _ultimo_acorde(m, fim, pecas):
    """Segurado, com o tema no sino, ate a musica recomecar."""
    c = cifra('G')
    for faixa, linha in (('coro', base(c, 53, 5)), ('orgao', base(c, 48, 5)), ('cordas', base(c, 57, 4)),
                         ('guitarra', raizes(c, 'X---------------', 33)), ('baixo', baixo(c, 'X---------------', 28)),
                         ('solo', notas('>B6:16')), ('dobra', notas('>G6:16'))):
        m.tocar(faixa, fim, [(p, 18, a, 1.0, l) for p, d, a, f, l in linha])
    m.tocar('sino', fim, notas(SINO_DO_FIM))
    m.bater('bateria', fim, dict(K='X...............', S='X...............', C='X...............'), pecas)
    m.bater('percussao', fim, dict(sol='X.....x...x.....'), pecas)


def acabamento(m, relato=None):
    return acabar(m.mixar(sala=1.4, relato=relato), m.fim, -11.0, CORES, 1.3)
