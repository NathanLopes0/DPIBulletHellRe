#!/usr/bin/env python3
"""O Lucas Ferreira (INF 216 - Projeto e Implementacao de Jogos Digitais, a optativa secreta) em arte
final: o retrato, feito de uma foto, e a folha de animacoes - uma para cada comando dele.

Os outros professores sao animados por Ferramentas/animar_professores.py, que recorta o retrato e so
desloca as partes. O Ferreira e um boneco: a cabeca, o tronco e as pernas vem do molde (o Arroyo,
como em desenhar_retratos.py), e as mangas da jaqueta com as maos sao desenhadas a cada quadro, do
ombro ate onde a pose pede. Assim cada comando tem o gesto dele, o objeto na mao e o efeito em volta.

    python3 Ferramentas/desenhar_ferreira.py        # grava o retrato e a folha
    python3 Ferramentas/desenhar_ferreira.py --ver  # e uma prancha de conferencia, no scratchpad

O desenho: o cabelo castanho-escuro e baguncado, com a franja para um lado; a barba cheia e escura,
rente ao queixo; o headset gamer,
preto com luz de neon; a jaqueta acolchoada azul-marinho, aberta, com o forro azul na gola; a camiseta grafite com
um controle de videogame e o texto em cima; o jeans escuro.

A FOLHA (Assets/Teachers/DPIBHFerreiraAnimado.png/.json) tem quadros de 128x128, 8 por linha. Os 16
primeiros sao os de todo professor, na ordem de PoseDoProfessor.h (Idle, Andando, Atacando,
Perguntado); depois vem um comando por animacao, com o nome que PoseDoFerreira.h escolhe pela etapa:

    Abertura          hud.nota: o lapis que reescreve a nota para 15, com o cursor piscando
    BarraSobe         hud.nota.soltar(): a barra da nota erguida nas duas maos, sobe e desce
    BarraJoga         hud.nota.girar(): a barra de pe, girada de um lado ao outro
    Camera            camera.ligar(): o controle nas duas maos, o REC piscando e o visor nos cantos
    GravidadeBaixo    fisica.gravidade: flutuando, o cabelo em pe, apontando para o chao da vez,
    GravidadeEsquerda  com a seta grande e os cacos caindo para la
    GravidadeCima
    GravidadeDireita
    FogoAmigo         fogoAmigo = true: bracos cruzados, e o tiro que da a volta nele
    Fps               fps.limite = off: o quadro rasgado, o fantasma vermelho e azul, o contador
    SaveLoad          quicksave(): o disquete erguido, o fantasma do save e o "carregando"
    Creditos          creditos: o tchau, com o confete

O quadro 0 e o retrato (DPIBHFerreira.png, o dos menus). Tudo e desenhado na grade de 64x64 do
molde e dobrado para 128: os pixels de 2x2 nao quebram. Nada sai pelo alto da cabeca (o gorro de
Natal acha a cabeca pelo topo do desenho), e o quadro nao muda de tamanho (o colisor do chefe e
medido nele).
"""
from PIL import Image
import json
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.dont_write_bytecode = True
import desenhar_retratos as dr  # noqa: E402  (o molde e as funcoes de desenho de texto)

RAIZ = dr.RAIZ
PASTA = dr.PASTA
LADO = 64           # a grade do desenho
ESCALA = 2          # cada celula vira 2x2 pixels
VAZIO = (0, 0, 0, 0)

# ---- As cores ------------------------------------------------------------------------------------

PELE, PELE_SOMBRA, PELE_DOBRA = (234, 192, 162, 255), (212, 164, 134, 255), (192, 144, 116, 255)
CABELO = {"H": (34, 24, 20, 255), "G": (52, 37, 29, 255), "L": (86, 62, 46, 255)}
BARBA, BARBA_ESCURA = (50, 35, 27, 255), (36, 25, 20, 255)
JAQUETA, JAQUETA_LUZ, JAQUETA_SOMBRA = (34, 40, 60, 255), (52, 62, 90, 255), (20, 23, 36, 255)
FORRO = (60, 128, 160, 255)
# As mangas, na frente do corpo, pegam mais luz que o tronco: e o que as separa dele.
MANGA, MANGA_LUZ, MANGA_CONTORNO = (60, 72, 106, 255), (82, 96, 138, 255), (14, 16, 26, 255)
CAMISETA, CAMISETA_SOMBRA = (58, 58, 64, 255), (42, 42, 48, 255)
JEANS, JEANS_SOMBRA = (46, 56, 80, 255), (32, 38, 58, 255)
TENIS, TENIS_LUZ = (34, 34, 40, 255), (200, 200, 206, 255)
BRANCO = (246, 246, 242, 255)
VERMELHO = (226, 58, 66, 255)
# O headset: o plastico preto, o metal e a luz (ciano, violeta e rosa).
CONCHA, METAL = (22, 24, 34, 255), (92, 98, 122, 255)
NEON = [(70, 235, 255, 255), (150, 100, 255, 255), (255, 80, 200, 255)]

# As cores do confete dos creditos: vermelha a rosa.
CONFETE = [(235, 70, 70, 255), (245, 140, 50, 255), (240, 210, 60, 255), (100, 210, 110, 255),
         (70, 210, 220, 255), (70, 120, 235, 255), (150, 90, 235, 255), (235, 110, 190, 255)]
OURO, OURO_CLARO = (255, 196, 40, 255), (255, 240, 150, 255)

# Os ombros e as maos em repouso (na grade).
OMBRO_E, OMBRO_D = (24.5, 38.0), (39.5, 38.0)
MAO_E, MAO_D = (19.5, 45.0), (44.5, 45.0)
CABECA_ATE = 32     # as linhas da cabeca (com a barba e o pescoco): o que acena


# ---- O retrato parado, sem os bracos --------------------------------------------------------------

# O cabelo baguncado, de volume medio: as mechas se soltam em tufos curtos no alto; a franja, comprida, cai
# para o lado esquerdo da imagem ate a sobrancelha, e do outro lado a testa aparece. '.' deixa o rosto
# que ja esta ali.
MECHAS = {
    #    0123456789012345678901234567890123
    3:  "............HH.....HH.............",
    4:  "........HHHHHHHHHHHHHHHHHH........",
    5:  ".........HHHGGHHGGHHHGHHH.........",
    6:  ".......HHHGLGHHGGLGHHHGLGHHH......",
    7:  "......HHGGLGHHGGLGGHHHHGLGHHH.....",
    8:  ".....HHGGLGHHGGLGGHoHHGGLGHGH.....",
    9:  "......HGLGHHGGLGHHosoHHGGHHGH.....",
    10: ".....HGGLGHGGGHHossssoHHGHHGH.....",
    11: "......HGGHHGGHHosssssssoHHGHH.....",
    12: "......HHGHHHHo...........oHHGH....",
    13: "......HGHHo..............HHHH.....",
    14: "......HHo.................HHH.....",
    15: "......HH...................HH.....",
    16: "......H....................H......",
}


def _cabelo(g):
    pal = dict(CABELO, o=PELE_SOMBRA, s=PELE)
    for y, linha in MECHAS.items():
        for x, ch in enumerate(linha):
            if ch != ".":
                g[y][dr.COLUNA + x] = pal[ch]


def _rosto(g):
    pal = dict(dr.PALETA, s=PELE, o=PELE_SOMBRA, b=(36, 24, 20, 255), B=BARBA, D=BARBA_ESCURA,
               k=(150, 86, 80, 255), m=(196, 120, 110, 255), w=BRANCO, e=(170, 170, 176, 255))
    # o que o cabelo do molde deixou furado na testa e nas temporas vira pele
    for y in range(9, 16):
        for x in range(dr.COLUNA + 5, dr.COLUNA + 29):
            if g[y][x][3] == 0:
                g[y][x] = PELE
    desenho = {
        12: dr.linha((8, "bbbb"), (21, "bbbb"), fundo="."),
        13: dr.linha((7, "bbbbbb"), (20, "bbbbbb"), fundo="."),
    }
    # a barba cheia, das costeletas ao queixo em ponta
    dr.junta(desenho, {y: [(5, "D"), (28, "D")] for y in range(14, 19)})
    dr.junta(desenho, {
        19: [(5, "DD"), (27, "DD")],
        20: [(5, "DDD"), (26, "DDD")],
        21: [(5, "DDDD"), (25, "DDDD")],
        22: [(5, "DDDDD"), (13, "BBBBBBBB"), (24, "DDDDD")],
        23: [(5, "DDDDDD"), (11, "BBBBBBBBBBBB"), (23, "DDDDDD")],
        24: [(5, "DDDDDDDD"), (13, "BBBBBBBB"), (21, "DDDDDDDD")],
        25: [(5, "DDDDDDDD"), (13, "kmmmmmmk"), (21, "DDDDDDDD")],
        26: [(6, "DDDDDDDBBBBBBBBDDDDDDD")],
        27: [(7, "DDDDDDBBBBBBBBDDDDDD")],
        28: [(8, "DDDDDBBBBBBBBDDDDD")],
        29: [(10, "DDDDBBBBBBDDDD")],
        30: [(12, "DDBBBBBBDD")],
    })
    dr.salpica(desenho, "D", "B", 5, range(14, 34))
    dr.pinta(g, desenho, pal)
    _de_frente(g)
    # o rosto mais fino que o do molde
    dr.afina(g, (22, 31, 32, 43), range(0, 32))


def _neon(y):
    """A luz do headset na linha y: do ciano, no alto, ao violeta e ao rosa, embaixo."""
    t = max(0.0, min(1.0, (y - 2) / 20.0)) * (len(NEON) - 1)
    k = min(int(t), len(NEON) - 2)
    return tuple(int(round(a + (b - a) * (t - k))) for a, b in zip(NEON[k], NEON[k + 1]))


def _headset(g):
    """O headset gamer: o arco preto com o fio de luz por fora, a almofada no alto e as conchas grandes,
    com o anel de luz. Simetrico em volta de MEIO."""
    def dois(x, y, cor):
        g[y][x] = g[y][2 * MEIO - 1 - x] = cor

    def alto(c):
        return 2.0 + 11.0 * (1.0 - math.sqrt(max(0.0, 1.0 - ((31.5 - c) / 12.0) ** 2)))
    for x in range(20, 32):
        # de coluna em coluna o arco desce; a altura inteira do degrau e pintada, para nao abrir buraco
        de, ate = int(round(alto(x))), int(round(alto(x - 1))) if x > 20 else 14
        for y in range(de, max(de + 1, ate) + 1):
            dois(x, y, _neon(y) if y < max(de + 1, ate) else CONCHA)
            dois(x + 1 if x < 31 else x, y + 1, CONCHA)
    for x in range(28, 32):
        dois(x, 1, METAL)
    concha = [
        "..kkk",
        ".kMMk",
        "kMnnk",
        "knkkn",
        "knkkn",
        "knkkn",
        "knkkn",
        "kMnnk",
        ".kMMk",
        "..kkk",
    ]
    for dy, linha in enumerate(concha):
        for dx, ch in enumerate(linha):
            if ch != ".":
                dois(17 + dx, 13 + dy, _neon(13 + dy) if ch == "n" else {"k": CONCHA, "M": METAL}[ch])


def _de_frente(g):
    """O rosto de frente, com a barba no meio. A foto e um pouco de lado, e o molde tem a sombra do
    queixo so do lado esquerdo: a pele que sobrava ali, ao lado da barba, a puxava para a direita.
    A barba desce ate a beira do rosto (a sombra do queixo vira barba) e o lado direito e o espelho
    do esquerdo - das orelhas para fora em cima, e o rosto inteiro da boca para baixo."""
    C = dr.COLUNA
    for y in range(20, 29):
        for x in range(0, 8):
            if g[y][C + x] == PELE_SOMBRA:
                g[y][C + x] = BARBA_ESCURA if (x * 7 + y * 13 + (x * y) % 5) % 3 else BARBA
    for y in range(13, 34):
        for x in range(0, 17):
            if y >= 22 or x <= 6:
                g[y][C + 33 - x] = g[y][C + x]


# O casaco e simetrico em volta do meio do corpo, que passa entre as colunas 31 e 32 (o vao das pernas):
# so o lado esquerdo se escreve, e o direito e o espelho dele. Cada linha diz onde o casaco comeca.
MEIO = 32
BEIRA_DO_CASACO = {31: 26, 32: 25, 33: 25, 53: 25}     # nas outras linhas, a coluna 24


def _casaco(y, x):
    """A cor da metade esquerda, da beira de fora ate o meio (a camiseta vai da coluna 28 a 31)."""
    if x >= 28:
        return CAMISETA_SOMBRA if x == 28 or y <= 32 else CAMISETA
    if x == 27:
        return FORRO if y <= 38 else JAQUETA_SOMBRA
    if y >= 33 and (y - 33) % 4 == 3 or y == 53:
        return JAQUETA_SOMBRA                             # a costura entre os gomos
    return JAQUETA_LUZ if y >= 33 and (y - 33) % 4 == 0 else JAQUETA


def _roupa(g):
    """A jaqueta aberta por cima da camiseta, e o jeans. O que era do molde, do pescoco a cintura, some."""
    for y in range(31, 54):
        inicio = BEIRA_DO_CASACO.get(y, 24)
        for x in range(MEIO):
            pescoco = y == 31 and x >= 28
            for lado in (x, 2 * MEIO - 1 - x):
                if x < inicio:
                    g[y][lado] = VAZIO
                elif not pescoco:
                    g[y][lado] = _casaco(y, x)
    dr.troca(g, {dr.CALCA: JEANS, dr.CALCA_SOMBRA: JEANS_SOMBRA, dr.FIVELA: JEANS_SOMBRA}, range(53, 62))
    dr.troca(g, {dr.SAPATO: TENIS, dr.SAPATO_LUZ: TENIS_LUZ}, range(60, 64))
    # a estampa: o texto branco em cima e um controle de videogame (o direcional e dois botoes)
    dr.estampa(g, [
        "ww.ww.ww",
        "........",
        ".gggggg.",
        "ggwgggrg",
        "gwwwgbgg",
        "ggwggggg",
        "gg....gg",
    ], dict(w=(210, 210, 214, 255), g=(150, 150, 162, 255), r=VERMELHO, b=(80, 150, 235, 255)), 28, 38)


def corpo():
    """O boneco sem os bracos, na grade: um dicionario (x, y) -> cor."""
    g = dr.grade()
    dr.troca(g, {dr.PELE: PELE, dr.PELE_SOMBRA: PELE_SOMBRA}, range(0, 32))
    dr.sem_cabelo(g)
    _rosto(g)
    _cabelo(g)
    # A cabeca do molde fica uma coluna a direita do meio do corpo.
    for y in range(0, 32):
        g[y] = g[y][1:] + [VAZIO]
    _headset(g)
    _roupa(g)
    return {(x, y): g[y][x] for y in range(64) for x in range(64) if g[y][x][3]}


# ---- Os bracos: a manga da jaqueta e a mao, do ombro ate onde a pose pede -------------------------

def _distancia(p, a, b):
    ax, ay = a
    bx, by = b
    px, py = p
    dx, dy = bx - ax, by - ay
    t = 0.0 if dx == dy == 0 else max(0.0, min(1.0, ((px - ax) * dx + (py - ay) * dy) / (dx * dx + dy * dy)))
    return math.hypot(px - (ax + t * dx), py - (ay + t * dy))


def braco(pontos, raio=2.1, mao=True):
    """A manga acolchoada pelos 'pontos' (o ombro, o cotovelo se houver, a mao), com o contorno, e a
    mao de pele na ponta."""
    camada = {}
    x0 = int(min(p[0] for p in pontos) - 4)
    x1 = int(max(p[0] for p in pontos) + 4)
    y0 = int(min(p[1] for p in pontos) - 4)
    y1 = int(max(p[1] for p in pontos) + 4)
    fim = pontos[-1]
    antes = pontos[-2]
    d = math.hypot(fim[0] - antes[0], fim[1] - antes[1]) or 1.0
    ux, uy = (fim[0] - antes[0]) / d, (fim[1] - antes[1]) / d
    punho = (fim[0] - ux * 1.6, fim[1] - uy * 1.6) if mao else fim
    trechos = list(zip(pontos[:-2], pontos[1:-1])) + [(antes, punho)]
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            c = (x + 0.5, y + 0.5)
            m = min(_distancia(c, a, b) for a, b in trechos)
            if m <= raio:
                camada[(x, y)] = MANGA_LUZ if m <= raio - 1.3 else MANGA
    # o contorno da manga
    for (x, y) in list(camada):
        if any((x + a, y + b) not in camada for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1))):
            camada[(x, y)] = MANGA_CONTORNO
    if mao:
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                m = math.hypot(x + 0.5 - fim[0], y + 0.5 - fim[1])
                if m <= 1.25:
                    camada[(x, y)] = PELE if (x + 0.5 - fim[0]) * ux + (y + 0.5 - fim[1]) * uy > -0.6 else PELE_SOMBRA
    return camada


# ---- As camadas e o quadro --------------------------------------------------------------------------

def mover(camada, dx=0, dy=0):
    return {(x + dx, y + dy): c for (x, y), c in camada.items()}


def junto(*camadas):
    """As camadas na ordem: a de depois cobre a de antes."""
    saida = {}
    for camada in camadas:
        saida.update(camada)
    return saida


def imagem(camada):
    im = Image.new("RGBA", (LADO * ESCALA, LADO * ESCALA), VAZIO)
    px = im.load()
    for (x, y), c in camada.items():
        if 0 <= x < LADO and 0 <= y < LADO and c[3]:
            for a in range(ESCALA):
                for b in range(ESCALA):
                    px[x * ESCALA + a, y * ESCALA + b] = c
    return im


class Boneco:
    """O corpo partido no que mexe: a cabeca (que acena), o tronco e as duas pernas."""

    def __init__(self):
        c = corpo()
        self.cabeca = {k: v for k, v in c.items() if k[1] < CABECA_ATE}
        self.tronco = {k: v for k, v in c.items() if CABECA_ATE <= k[1] < 54}
        self.pernaE = {k: v for k, v in c.items() if k[1] >= 54 and k[0] < 32}
        self.pernaD = {k: v for k, v in c.items() if k[1] >= 54 and k[0] >= 32}

    def pose(self, maoE=MAO_E, maoD=MAO_D, cotoveloE=None, cotoveloD=None, cabeca=(0, 0), dy=0,
             pernas=(0, 0), atras=(), meio=(), frente=(), bracoE_na_frente=True):
        """Um quadro: as maos (e os cotovelos) na grade, o aceno da cabeca, o corpo subindo ou
        descendo, as pernas (quanto cada uma sobe) e o que vai atras do corpo, entre o corpo e os
        bracos (o que ele segura) e na frente de tudo."""
        def b(ombro, cotovelo, mao):
            pts = [(ombro[0], ombro[1] + dy)] + ([cotovelo] if cotovelo else []) + [mao]
            return braco(pts)
        e = b(OMBRO_E, cotoveloE, maoE)
        d = b(OMBRO_D, cotoveloD, maoD)
        pernas_ = junto(mover(self.pernaE, 0, -pernas[0]), mover(self.pernaD, 0, -pernas[1]))
        camadas = [*atras, pernas_, mover(self.tronco, 0, dy), mover(self.cabeca, cabeca[0], cabeca[1] + dy), *meio]
        camadas += [d, e] if bracoE_na_frente else [e, d]
        return junto(*camadas, *frente)


# ---- O que ele segura e o que acontece em volta -----------------------------------------------------

FONTE = {  # 3x5
    "0": ["###", "#.#", "#.#", "#.#", "###"], "1": [".#.", "##.", ".#.", ".#.", "###"],
    "2": ["###", "..#", "###", "#..", "###"], "3": ["###", "..#", ".##", "..#", "###"],
    "5": ["###", "#..", "###", "..#", "###"], "6": ["###", "#..", "###", "#.#", "###"],
    "R": ["##.", "#.#", "##.", "#.#", "#.#"], "E": ["###", "#..", "##.", "#..", "###"],
    "C": ["###", "#..", "#..", "#..", "###"], "F": ["###", "#..", "##.", "#..", "#.."],
    "P": ["##.", "#.#", "##.", "#..", "#.."], "S": ["###", "#..", "###", "..#", "###"],
    "I": ["###", ".#.", ".#.", ".#.", "###"], "M": ["#.#", "###", "###", "#.#", "#.#"],
    "?": ["##.", "..#", ".#.", "...", ".#."], "!": [".#.", ".#.", ".#.", "...", ".#."],
    ".": ["...", "...", "...", "...", ".#."],
}


def texto(s, x, y, cor):
    camada = {}
    for i, ch in enumerate(s):
        for j, linha_ in enumerate(FONTE[ch]):
            for k, v in enumerate(linha_):
                if v == "#":
                    camada[(x + i * 4 + k, y + j)] = cor
    return camada


def mapa(linhas, x, y, cores):
    """Um desenho de texto na grade: cada letra uma cor de 'cores', '.' vazio."""
    return {(x + i, y + j): cores[ch] for j, l in enumerate(linhas) for i, ch in enumerate(l) if ch != "."}


def lapis(x, y):
    return mapa(["...p", "..yy", ".yy.", "kk..", "k..."], x, y,
                dict(p=(240, 150, 160, 255), y=(250, 200, 60, 255), k=(60, 40, 30, 255)))


def cursor(x, y, aceso):
    return {(x, y + i): BRANCO for i in range(5)} if aceso else {}


def barra_da_nota(x0, y0, x1, y1, cheia=0.6):
    """A barra da nota da HUD: a moldura, o pedaco cheio (verde) e o vazio."""
    camada = {}
    dx, dy = x1 - x0, y1 - y0
    n = max(abs(dx), abs(dy))
    for i in range(n + 1):
        x = round(x0 + dx * i / n)
        y = round(y0 + dy * i / n)
        cor = (90, 220, 110, 255) if i <= cheia * n else (40, 46, 60, 255)
        if abs(dx) >= abs(dy):
            camada[(x, y - 1)] = (220, 224, 236, 255)
            camada[(x, y)] = cor
            camada[(x, y + 1)] = (220, 224, 236, 255)
        else:
            camada[(x - 1, y)] = (220, 224, 236, 255)
            camada[(x, y)] = cor
            camada[(x + 1, y)] = (220, 224, 236, 255)
    return camada


def controle(x, y, apertado):
    return mapa([
        ".gggggggg.",
        "ggwggggrgg" if not apertado else "ggwggggbgg",
        "gwwwggbgrg" if not apertado else "gwwwggrgbg",
        "ggwggggbgg",
        "gg......gg",
    ], x, y, dict(g=(70, 74, 90, 255), w=(230, 230, 236, 255), r=(230, 70, 70, 255), b=(80, 140, 240, 255)))


def faisca(x, y, cor=BRANCO):
    return {(x, y): cor, (x - 1, y): cor, (x + 1, y): cor, (x, y - 1): cor, (x, y + 1): cor}


def brilho(x, y, cor=BRANCO):
    return {(x, y): cor}


_SETA = ["...kk...", "...aa...", "...aa...", "...aa...", "k.kaak.k", "kaaaaaak", ".kaaaak.", "..kaak..", "...kk..."]
SETAS = {
    "Baixo": _SETA,
    "Cima": _SETA[::-1],
    # a de baixo girada um quarto de volta no sentido do relogio aponta para a esquerda
    "Esquerda": ["".join(l[j] for l in _SETA[::-1]) for j in range(8)],
}
SETAS["Direita"] = [l[::-1] for l in SETAS["Esquerda"]]
RUMO = {"Baixo": (0, 1), "Cima": (0, -1), "Esquerda": (-1, 0), "Direita": (1, 0)}


def seta(lado, x, y, cor):
    """A seta grossa da virada da gravidade, com o contorno escuro."""
    return mapa(SETAS[lado], x, y, dict(a=cor, k=(60, 40, 10, 255)))


def disquete(x, y):
    return mapa([
        "bbbbbbb",
        "bwwwwgb",
        "bwwwwgb",
        "bbbbbbb",
        "bbkkkbb",
        "bbkskbb",
        "bbbbbbb",
    ], x, y, dict(b=(60, 90, 200, 255), w=(236, 236, 240, 255), g=(120, 120, 130, 255), k=(180, 186, 200, 255),
                  s=(60, 60, 70, 255)))


# ---- Os filtros (o que o comando faz com o desenho inteiro) ----------------------------------------

def tingido(camada, cor, quanto):
    return {k: (int(c[0] + (cor[0] - c[0]) * quanto), int(c[1] + (cor[1] - c[1]) * quanto),
                int(c[2] + (cor[2] - c[2]) * quanto), c[3]) for k, c in camada.items()}


def rasgado(camada, faixas):
    """O quadro rasgado (o tearing): cada faixa de linhas (de, ate, deslocamento) anda para o lado."""
    saida = {}
    for (x, y), c in camada.items():
        dx = next((d for a, b, d in faixas if a <= y < b), 0)
        saida[(x + dx, y)] = c
    return saida


def silhueta(camada, cor):
    return {k: cor for k in camada}


def opaco(camada):
    return {k: c for k, c in camada.items() if c[3]}


# ---- As animacoes ---------------------------------------------------------------------------------

def animacoes(b):
    A = {}
    base = b.pose()
    # Idle: a respiracao, e a mao que vai ao fone de vez em quando.
    A["Idle"] = [base, base, b.pose(dy=1), b.pose(dy=1, maoD=(45.5, 46.0))]
    # Andando: o passo, os bracos ao contrario das pernas.
    A["Andando"] = [
        b.pose(pernas=(1, 0), maoE=(21.0, 46.0), maoD=(43.0, 44.0)),
        b.pose(dy=-1),
        b.pose(pernas=(0, 1), maoE=(18.0, 44.0), maoD=(46.0, 46.0)),
        b.pose(dy=-1),
    ]
    # Atacando: o dedo que aperta o Enter - a tecla aparece, desce, e a faisca sai.
    tecla = lambda baixa: mapa(["wwwww", "wkkkw" if not baixa else "wwwww", "wk.kw" if not baixa else "wkkkw",
                                "wwwww"], 49, 30 + baixa, dict(w=(230, 230, 236, 255), k=(90, 90, 100, 255)))
    A["Atacando"] = [
        b.pose(maoD=(48.0, 34.0), cotoveloD=(45.0, 41.0)),
        b.pose(maoD=(50.5, 33.0), cotoveloD=(46.0, 40.0), frente=[tecla(0)]),
        b.pose(maoD=(51.0, 31.5), cotoveloD=(46.0, 39.0), frente=[tecla(1), faisca(55, 29, OURO_CLARO)]),
        b.pose(maoD=(48.0, 37.0), cotoveloD=(45.0, 42.0), frente=[brilho(56, 27, OURO), brilho(54, 26, OURO)]),
    ]
    # Perguntado: a mao no queixo, pensando, e os tres pontinhos do balao do lado.
    pontos = lambda n: {(48 + 2 * i, 20): BRANCO for i in range(n)}
    queixo = dict(maoD=(35.0, 30.0), cotoveloD=(45.0, 44.0))
    A["Perguntado"] = [
        b.pose(cabeca=(0, 1), frente=[pontos(1)], **queixo),
        b.pose(frente=[pontos(2)], **queixo),
        b.pose(cabeca=(0, 1), frente=[pontos(3)], **queixo),
        b.pose(frente=[pontos(3)], **queixo),
    ]

    # ---- Prova 1: a interface ----
    # Abertura: o lapis reescreve a nota, e o cursor pisca no fim do 15.
    A["Abertura"] = []
    for i, (mx, my) in enumerate(((47.0, 30.0), (49.0, 28.0), (48.0, 31.0), (50.0, 29.0))):
        digitos = ["1", "1", "15", "15"][i]
        A["Abertura"].append(b.pose(maoD=(mx, my), cotoveloD=(45.0, 40.0), cabeca=(0, 1 if i % 2 else 0), frente=[
            lapis(int(mx) - 1, int(my) - 4), texto(digitos, 50, 17, (255, 214, 90, 255)),
            cursor(50 + 4 * len(digitos), 17, i % 2 == 0)]))
    # BarraSobe: a barra da nota erguida nas duas maos, sobe e desce.
    A["BarraSobe"] = []
    for i, h in enumerate((41.0, 37.0, 35.0, 39.0)):
        A["BarraSobe"].append(b.pose(maoE=(19.0, h), maoD=(45.0, h), cotoveloE=(18.0, h + 7), cotoveloD=(46.0, h + 7),
                                     dy=1 if i in (0, 3) else 0, frente=[barra_da_nota(11, int(h) - 1, 53, int(h) - 1)]))
    # BarraJoga: a barra de pe, girada de um lado ao outro.
    A["BarraJoga"] = []
    for i, (topo, pe) in enumerate((((54, 20), (48, 44)), ((50, 18), (50, 44)), ((46, 20), (52, 44)),
                                    ((50, 18), (50, 44)))):
        mx = (topo[0] + pe[0]) / 2.0
        A["BarraJoga"].append(b.pose(maoD=(mx, 32.0), cotoveloD=(46.0, 41.0), maoE=(mx - 1.5, 36.0),
                                     cotoveloE=(30.0, 44.0), bracoE_na_frente=False,
                                     atras=[barra_da_nota(topo[0], topo[1], pe[0], pe[1], 0.55)]))
    # Camera: o controle nas duas maos, o polegar alternando; o REC pisca e o visor marca os cantos.
    A["Camera"] = []
    visor = junto(*[mapa(m, x, y, dict(v=BRANCO)) for m, x, y in (
        (["vvv", "v..", "v.."], 1, 9), (["vvv", "..v", "..v"], 60, 9),
        (["v..", "v..", "vvv"], 1, 60), (["..v", "..v", "vvv"], 60, 60))])
    for i in range(4):
        rec = junto(mapa([".rr.", "rrrr", "rrrr", ".rr."], 4, 13, dict(r=VERMELHO)), texto("REC", 4, 18, BRANCO)) \
            if i < 2 else texto("REC", 4, 18, BRANCO)
        A["Camera"].append(b.pose(maoE=(28.0, 44.0), maoD=(36.0, 44.0), cotoveloE=(22.0, 46.0), cotoveloD=(42.0, 46.0),
                                  dy=i % 2, frente=[controle(27, 42 + i % 2, i % 2 == 1), visor, rec]))
    # ---- Prova 2: a fisica ----
    for lado in ("Baixo", "Esquerda", "Cima", "Direita"):
        rx, ry = RUMO[lado]
        A["Gravidade" + lado] = []
        for i in range(4):
            sobe = (0, -1, -2, -1)[i]
            # a mao que aponta para o chao da vez; a outra aberta, equilibrando
            if lado == "Baixo":
                aponta, outra = (44.0, 52.0), (14.0, 40.0)
            elif lado == "Cima":
                aponta, outra = (46.0, 24.0), (17.0, 46.0)
            elif lado == "Esquerda":
                aponta, outra = (10.0, 38.0), (48.0, 46.0)
            else:
                aponta, outra = (54.0, 38.0), (16.0, 46.0)
            maoE, maoD = (aponta, outra) if lado == "Esquerda" else (outra, aponta)
            maoE = (maoE[0], maoE[1] + sobe)
            maoD = (maoD[0], maoD[1] + sobe)
            sx, sy = {"Baixo": (46, 53), "Cima": (48, 12), "Esquerda": (0, 30), "Direita": (55, 30)}[lado]
            # os cacos caindo para o chao novo, cada um com o rastro
            cacos = {}
            for k in range(6):
                passo = (i * 3 + k * 5) % 12
                cx = 6 + k * 10 if ry else (32 + rx * (8 + passo * 2))
                cy = 32 + ry * (8 + passo * 2) if ry else 22 + k * 7
                cacos[(cx, cy)] = (200, 210, 240, 255)
                cacos[(cx - rx, cy - ry)] = (130, 140, 180, 255)
                cacos[(cx - 2 * rx, cy - 2 * ry)] = (80, 88, 120, 255)
            cor_seta = OURO if i % 2 == 0 else OURO_CLARO
            A["Gravidade" + lado].append(b.pose(maoE=maoE, maoD=maoD, dy=sobe, pernas=(1, 1) if i % 2 else (0, 0),
                                               atras=[cacos], frente=[seta(lado, sx + rx * (i % 2), sy + ry * (i % 2),
                                                                           cor_seta)]))

    # ---- Prova 3: as regras ----
    # FogoAmigo: os bracos cruzados, e o tiro que da a volta nele, deixando o rastro.
    A["FogoAmigo"] = []
    volta = [(52, 52), (56, 34), (46, 18), (12, 30)]
    for i in range(4):
        tiro = {}
        for k in range(1, 4):
            a0, a1 = volta[(i - k) % 4], volta[(i - k + 1) % 4]
            for t in (0.25, 0.5, 0.75):
                tiro[(round(a0[0] + (a1[0] - a0[0]) * t), round(a0[1] + (a1[1] - a0[1]) * t))] = \
                    ((255, 170, 80, 255), (200, 110, 50, 255), (120, 70, 40, 255))[k - 1]
        x, y = volta[i]
        tiro.update(mapa([".o.", "oyo", ".o."], x - 1, y - 1, dict(o=(255, 120, 40, 255), y=(255, 236, 120, 255))))
        A["FogoAmigo"].append(b.pose(maoE=(37.0, 43.0), cotoveloE=(26.0, 45.0), maoD=(27.0, 42.0),
                                     cotoveloD=(38.0, 44.0), bracoE_na_frente=False, cabeca=(0, i % 2),
                                     frente=[opaco(tiro)]))
    # Fps: o quadro rasgado, o fantasma vermelho e azul (o sem deltaTime e o com), e o contador.
    A["Fps"] = []
    for i in range(4):
        quadro = b.pose(maoE=(20.0, 44.0), maoD=(44.0, 44.0))
        contador = texto(["60", "12", "30", "60"][i], 2, 10, (120, 255, 120, 255))
        if i == 1:
            quadro = rasgado(quadro, [(8, 18, 2), (24, 30, -2), (40, 48, 3)])
        elif i == 2:
            quadro = junto(mover(silhueta(quadro, (230, 60, 60, 255)), -2, 0),
                           mover(silhueta(quadro, (60, 110, 240, 255)), 2, 0), quadro)
        elif i == 3:
            quadro = rasgado(quadro, [(14, 22, -2), (34, 44, 2)])
        A["Fps"].append(junto(quadro, contador))
    # SaveLoad: o disquete erguido; o fantasma do save; o carregando.
    A["SaveLoad"] = []
    for i in range(4):
        quadro = b.pose(maoD=(47.0, 28.0 + (i % 2)), cotoveloD=(46.0, 38.0))
        fantasma = tingido(mover(b.pose(), -6, 0), (120, 160, 255, 255), 0.6) if i >= 2 else {}
        fantasma = {k: (c[0], c[1], c[2], 110) for k, c in fantasma.items()}
        girando = {}
        for k in range(8):
            a = k * math.pi / 4
            girando[(round(55 + 3 * math.cos(a)), round(55 + 3 * math.sin(a)))] = \
                BRANCO if (k - i * 2) % 8 < 3 else (110, 110, 130, 255)
        A["SaveLoad"].append(junto(fantasma, quadro, disquete(44, 18 + (i % 2)),
                                   faisca(52, 17, BRANCO) if i % 2 == 0 else brilho(43, 17), girando))

    # ---- A prova final: os creditos ----
    # Creditos: o tchau, e o confete caindo.
    A["Creditos"] = []
    for i in range(4):
        confete = {}
        for k in range(10):
            x = (k * 13 + 5) % 60 + 2
            y = (k * 7 + i * 4) % 30 + 30
            confete[(x, y)] = CONFETE[k % 8]
            confete[(x + (1 if (k + i) % 2 else 0), y + (0 if (k + i) % 2 else 1))] = CONFETE[k % 8]
        mao = (49.0 + (i % 2) * 3, 24.0)
        A["Creditos"].append(b.pose(maoD=mao, cotoveloD=(46.0, 34.0), atras=[confete]))
    return A


ORDEM = ["Idle", "Andando", "Atacando", "Perguntado",
         "Abertura", "BarraSobe", "BarraJoga", "Camera",
         "GravidadeBaixo", "GravidadeEsquerda", "GravidadeCima", "GravidadeDireita",
         "FogoAmigo", "Fps", "SaveLoad", "Creditos"]
COLUNAS = 8


def folha():
    b = Boneco()
    A = animacoes(b)
    assert list(A) == ORDEM, list(A)
    quadros, tags = [], []
    for nome in ORDEM:
        tags.append({"name": nome, "from": len(quadros), "to": len(quadros) + len(A[nome]) - 1, "direction": "forward"})
        quadros += [imagem(q) for q in A[nome]]
    lado = LADO * ESCALA
    linhas = (len(quadros) + COLUNAS - 1) // COLUNAS
    f = Image.new("RGBA", (COLUNAS * lado, linhas * lado), VAZIO)
    frames = []
    for i, q in enumerate(quadros):
        x, y = (i % COLUNAS) * lado, (i // COLUNAS) * lado
        f.alpha_composite(q, (x, y))
        frames.append({"filename": f"DPIBHFerreiraAnimado {i}.png", "frame": {"x": x, "y": y, "w": lado, "h": lado},
                       "rotated": False, "trimmed": False, "spriteSourceSize": {"x": 0, "y": 0, "w": lado, "h": lado},
                       "sourceSize": {"w": lado, "h": lado}, "duration": 125})
    js = {"frames": frames, "meta": {"app": "desenhar_ferreira.py", "version": "1.0",
                                     "image": "DPIBHFerreiraAnimado.png", "format": "RGBA8888",
                                     "size": {"w": f.width, "h": f.height}, "scale": "1", "frameTags": tags}}
    return f, js, quadros, A


def retrato():
    return imagem(Boneco().pose())


def grava():
    im = retrato()
    im.save(os.path.join(PASTA, "DPIBHFerreira.png"))
    with open(os.path.join(PASTA, "DPIBHFerreira.json"), "w", encoding="utf-8") as f:
        json.dump(dr.quadro_json("DPIBHFerreira"), f, indent=1)
    print("  Assets/Teachers/DPIBHFerreira.png  128x128")
    fl, js, quadros, _ = folha()
    fl.save(os.path.join(PASTA, "DPIBHFerreiraAnimado.png"))
    with open(os.path.join(PASTA, "DPIBHFerreiraAnimado.json"), "w", encoding="utf-8") as f:
        json.dump(js, f, indent=1)
    print(f"  Assets/Teachers/DPIBHFerreiraAnimado.png  {fl.width}x{fl.height}  ({len(quadros)} quadros)")


if __name__ == "__main__":
    grava()
