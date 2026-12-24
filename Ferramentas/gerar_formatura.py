#!/usr/bin/env python3
"""A arte da formatura nas Quatro Pilastras (Source/Scenes/Battle/FormaturaNasPilastras.h), que sai de codigo.

As Quatro Pilastras sao o portal do campus da UFV, em Vicosa, cada uma com uma palavra do lema. A cena as mostra do
lado de quem chega, em que as palavras estao em latim e em letra gotica, de cima para baixo: Ediscere, Scire, Agere,
Vincere (estudar, saber, agir, vencer; as iniciais sao as da ESAV, o primeiro nome da universidade). As medidas, as
cores e as letras sao as das fotos: a moldura branca, o painel amarelo de reboco, a cornija em degraus e a luminaria
em cima; em volta, o morro de mata, as palmeiras, os postes de dois bracos e a ciclovia vermelha.

Em Assets/Formatura, em pixels de 1, que o jogo mostra em 2x:

  avenida.png     o fundo, de 600 x 400: o ceu do fim da tarde, o morro, as arvores e a avenida, com o ponto de fuga
                  no meio.
  pilastras.png   as quatro, lado a lado; na primeira linha com a luminaria apagada, na segunda com ela acesa e na
                  terceira no clarao de quem acabou de acender. O pe de cada uma e a borda de baixo do quadro.
  diploma.png     o canudo com a fita.

As pilastras sao caixas vistas em perspectiva, com a camera no meio da avenida: por isso cada uma mostra a face de
dentro. Cada cor tem poucos tons, e a passagem de um para o outro e um pontilhado.

  python3 Ferramentas/gerar_formatura.py
"""
import math
import os
import random

from PIL import Image

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PASTA = os.path.join(RAIZ, "Assets", "Formatura")

BAYER = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]


def degrau(tons, u, x, y):
    """O tom de 'u' (0 a 1) numa escada de tons, com o pontilhado entre um e outro."""
    v = max(0.0, min(1.0, u)) * (len(tons) - 1)
    i = min(int(v), len(tons) - 2)
    return tons[i + 1] if v - i > (BAYER[y % 4][x % 4] + 0.5) / 16.0 else tons[i]


class Tela:
    def __init__(self, largura, altura):
        self.im = Image.new("RGBA", (largura, altura), (0, 0, 0, 0))
        self.px = self.im.load()
        self.w, self.h = largura, altura

    def ponto(self, x, y, cor):
        if 0 <= x < self.w and 0 <= y < self.h:
            self.px[x, y] = cor + (255,)

    def caixa(self, x, y, w, h, cor):
        for j in range(y, y + h):
            for i in range(x, x + w):
                self.ponto(i, j, cor)

    def salvar(self, nome):
        self.im.save(os.path.join(PASTA, nome))


# ---- A avenida ----

LARGURA, ALTURA = 600, 400
MEIO = LARGURA // 2
HORIZONTE = 172
# As pilastras no cenario, nas medidas de NasPilastras.h em pixels de 1: o meio e o pe de cada uma, e o lado do fuste.
MEIOS = [65, 200, 400, 535]
CHAO = 305
LADO = 38.0

CEU = [(58, 84, 160), (84, 122, 194), (122, 164, 218), (178, 198, 218), (244, 214, 176), (255, 196, 128)]
NUVEM = [(255, 246, 226), (250, 214, 186), (214, 172, 180)]
LONGINQUO = [(148, 160, 176), (118, 138, 164)]
MATA = [(24, 50, 52), (32, 70, 58), (46, 92, 62), (72, 120, 70)]
FOLHAS = [(34, 70, 54), (50, 98, 58), (78, 132, 62), (128, 170, 76)]
PALMA = [(28, 62, 56), (52, 104, 62), (104, 152, 72)]
TRONCO = [(70, 50, 44), (104, 76, 58), (140, 108, 80)]
GRAMA = [(66, 116, 62), (84, 140, 68), (108, 162, 76)]
ASFALTO = [(72, 74, 92), (84, 86, 104), (98, 100, 116)]
CALCADA = [(150, 142, 138), (184, 174, 162), (212, 202, 184)]
CICLOVIA = [(142, 58, 62), (168, 74, 70), (188, 92, 82)]
TINTA = (226, 224, 222)
POSTE = [(84, 88, 112), (140, 146, 166)]


def meia_avenida(y):
    """A metade da largura da avenida na linha 'y': some no horizonte."""
    return 5 + (y - HORIZONTE) * 0.50


def nuvem(t, x, y, bolas):
    for dx, dy, r in bolas:
        for j in range(-r, r + 1):
            for i in range(-2 * r, 2 * r + 1):
                if (i / 2.0) ** 2 + j ** 2 <= r * r and dy + j <= 4:
                    u = (dy + j + 10) / 16.0
                    t.ponto(x + dx + i, y + dy + j, degrau(NUVEM, u, x + dx + i, y + dy + j))


def bola(t, cx, cy, r, tons, claro):
    """Uma copa redonda, com a luz de cima e da esquerda."""
    for j in range(int(-r), int(r) + 1):
        for i in range(int(-r), int(r) + 1):
            if i * i + j * j <= r * r:
                x, y = int(cx + i), int(cy + j)
                t.ponto(x, y, degrau(tons, claro - 0.5 * (i + 1.4 * j) / (1.7 * r), x, y))


def arvore(t, x, pe, raio, sorteio):
    tronco = max(1, raio // 6)
    for j in range(pe - raio, pe):
        for i in range(-tronco, tronco + 1):
            t.ponto(x + i, j, TRONCO[1] if i < 0 else TRONCO[0])
    copas = [(0, -raio * 1.7, raio)] + [(sorteio.uniform(-0.8, 0.8) * raio, -raio * sorteio.uniform(1.1, 2.0),
                                        raio * sorteio.uniform(0.5, 0.75)) for _ in range(5)]
    for j in range(int(-3.0 * raio), 0):
        for i in range(-2 * raio, 2 * raio + 1):
            luz = None
            for cx, cy, r in copas:
                d = math.hypot(i - cx, j - cy)
                if d <= r:
                    v = 0.55 - 0.5 * ((i - cx) + 1.4 * (j - cy)) / (1.7 * r)
                    luz = v if luz is None else max(luz, v)
            if luz is not None:
                t.ponto(x + i, pe + j, degrau(FOLHAS, luz * 0.95, x + i, pe + j))


def palmeira(t, x, pe, alto, folha, sorteio):
    """O tronco fino, um pouco curvo, e as folhas em leque, que caem nas pontas."""
    curva = sorteio.uniform(-0.06, 0.06) * alto
    for j in range(alto):
        cx = x + curva * (j / alto) ** 2
        for i in range(-1, 2):
            t.ponto(int(cx) + i, pe - j, TRONCO[1 - i] if j % 5 else TRONCO[0])
    cx, cy = x + curva, pe - alto
    # As de tras primeiro, no escuro; as da frente, mais altas, no claro.
    folhas = [(a, 0) for a in (-28, -8, 14, 40, 68, 95, 122, 146, 168, 188, 208)] + \
             [(a, 1) for a in (-16, 6, 28, 54, 82, 108, 134, 156, 178, 198)]
    for graus, frente in folhas:
        a = math.radians(graus + sorteio.uniform(-5, 5))
        longa = folha * (0.88 + 0.12 * frente)
        passos = int(longa * 1.5)
        for k in range(passos):
            u = k / passos
            fx = cx + math.cos(a) * longa * u
            fy = cy - math.sin(a) * longa * 0.8 * u + longa * 0.62 * u * u
            franja = 1.0 + 0.20 * longa * math.sin(math.pi * min(1.0, 0.12 + 0.88 * u))
            for j in range(int(franja) + 1):
                # Os foliolos: riscos caidos, com um vao entre eles.
                if j > 1 and k % 3 == 2:
                    continue
                tom = min(frente + (1 if j == 0 else 0), 2) if j < franja * 0.6 else 0
                t.ponto(int(fx - math.cos(a) * 0.4 * j), int(fy) + j, PALMA[tom])


def poste(t, x, pe, alto, braco):
    """O poste fino, com os dois bracos em arco."""
    for j in range(alto):
        t.ponto(x, pe - j, POSTE[1])
        t.ponto(x + 1, pe - j, POSTE[0])
    for lado in (-1, 1):
        for k in range(braco * 3):
            u = k / (braco * 3.0)
            px, py = int(x + lado * braco * u), int(pe - alto - braco * 0.55 * math.sin(u * math.pi * 0.55))
            t.ponto(px, py, POSTE[1])
            t.ponto(px, py + 1, POSTE[0])
        for k in range(5):
            t.ponto(int(x + lado * (braco + k)), int(pe - alto - braco * 0.55), POSTE[1])
            t.ponto(int(x + lado * (braco + k)), int(pe - alto - braco * 0.55) + 1, POSTE[0])


def ceu(t, sorteio):
    for y in range(HORIZONTE + 8):
        for x in range(LARGURA):
            # Mais claro perto do sol, que se poe no fim da avenida.
            sol = max(0.0, 1.0 - math.hypot((x - MEIO) / 330.0, (y - HORIZONTE) / 190.0))
            t.ponto(x, y, degrau(CEU, 0.72 * y / HORIZONTE + 0.38 * sol, x, y))
    nuvem(t, 118, 34, [(0, 0, 9), (22, -5, 12), (48, 0, 9), (70, 2, 6)])
    nuvem(t, 430, 28, [(0, 0, 8), (20, -4, 11), (42, 1, 8)])
    nuvem(t, 276, 74, [(0, 1, 5), (14, -2, 7), (30, 1, 5)])
    for x in range(LARGURA):
        topo = HORIZONTE - 30 * (0.75 + 0.45 * math.sin(0.013 * x + 0.4) + 0.2 * math.sin(0.031 * x + 1.0))
        for y in range(int(topo), HORIZONTE + 8):
            t.ponto(x, y, degrau(LONGINQUO, (y - topo) / 22.0, x, y))
    # O morro de mata: alto a esquerda, baixo no fim da avenida, onde o sol se poe. Do fundo para a frente.
    for fila in range(7):
        x = -8.0
        while x < LARGURA + 8:
            de_lado = (x - MEIO) / MEIO
            alto = (78 if de_lado < 0 else 58) * min(1.0, abs(de_lado) * 1.35) ** 0.8 + 7 * math.sin(0.045 * x + 1.0)
            if fila == 0:
                t.caixa(int(x) - 4, int(HORIZONTE + 6 - max(3.0, alto)), 14, int(max(3.0, alto)) + 2, MATA[0])
            r = sorteio.uniform(5.0, 9.5)
            bola(t, x, HORIZONTE + 3 - max(3.0, alto) * (1.0 - fila / 7.0) + sorteio.uniform(-2, 2), r, MATA,
                 0.62 - 0.05 * fila)
            x += r * 0.95


def na_sombra(x, y):
    """A sombra das pilastras: o sol se poe no ponto de fuga, e ela vem de la para ca, ate sumir."""
    if y <= CHAO - 6:
        return False
    no_pe = MEIO + (x + 0.5 - MEIO) * (CHAO - HORIZONTE) / (y - HORIZONTE)
    forca = 0.9 - 0.9 * (y - CHAO) / (ALTURA - CHAO)
    return any(abs(no_pe - m) < LADO / 2 + 3 for m in MEIOS) and forca > (BAYER[y % 4][x % 4] + 0.5) / 16.0


def escurecer(cor):
    return tuple(int(c * f) for c, f in zip(cor, (0.62, 0.66, 0.80)))


def chao(t):
    for y in range(HORIZONTE, ALTURA):
        perto = (y - HORIZONTE) / (ALTURA - HORIZONTE)
        meia = meia_avenida(y)
        passeio = meia + 4 + 88 * perto
        guia = 1 + 2.4 * perto
        # As faixas da grama e do asfalto alargam com a perspectiva.
        faixa = int(9.0 * math.log(1.0 + 14.0 * perto)) % 2
        for x in range(LARGURA):
            d = abs(x - MEIO)
            na_ciclovia = (x - MEIO) / meia
            if d <= meia:
                cor = degrau(ASFALTO, 0.62 - 0.35 * perto + 0.10 * faixa, x, y)
                # A ciclovia, do lado direito, entre dois riscos brancos.
                if 0.66 < na_ciclovia < 0.96:
                    risco = min(na_ciclovia - 0.66, 0.96 - na_ciclovia) * meia
                    cor = TINTA if risco < 0.6 + 1.6 * perto else degrau(CICLOVIA, 0.66 - 0.4 * perto, x, y)
            elif d <= meia + guia:
                cor = TINTA
            elif d <= passeio:
                cor = degrau(CALCADA, 0.58 - 0.2 * faixa, x, y)
            else:
                cor = degrau(GRAMA, 0.62 - 0.30 * perto + 0.14 * faixa, x, y)
            t.ponto(x, y, escurecer(cor) if na_sombra(x, y) else cor)
    # A faixa elevada, bem na linha das pilastras: quem se forma a atravessa.
    for y in range(CHAO - 9, CHAO + 9):
        meia = meia_avenida(y)
        for x in range(int(MEIO - meia) + 1, int(MEIO + meia) + 1):
            listra = int((x - MEIO + meia) / (2.0 * meia) * 17.0)
            t.ponto(x, y, TINTA if listra % 2 == 0 else ASFALTO[1])


def avenida():
    t = Tela(LARGURA, ALTURA)
    sorteio = random.Random(1926)
    ceu(t, sorteio)
    chao(t)
    # As arvores da reta, das duas beiradas, do fundo para a frente, e os postes entre elas.
    for perto in (0.02, 0.05, 0.09, 0.14, 0.20):
        pe = int(HORIZONTE + perto * (ALTURA - HORIZONTE)) + 1
        for lado in (-1, 1):
            arvore(t, int(MEIO + lado * (meia_avenida(pe) + 12 + 170 * perto)), pe, int(5 + 84 * perto), sorteio)
    for lado in (-1, 1):
        poste(t, MEIO + lado * 52, HORIZONTE + 30, 92, 20)
    # As palmeiras, a esquerda, e as arvores grandes, a direita, como na entrada do campus.
    for x, pe, alto, folha in ((22, 226, 132, 34), (112, 214, 116, 30), (148, 206, 84, 24)):
        palmeira(t, x, pe, alto, folha, sorteio)
    arvore(t, 584, 236, 46, sorteio)
    arvore(t, 470, 212, 34, sorteio)
    # Tufos na grama de perto.
    for _ in range(150):
        y = sorteio.randrange(HORIZONTE + 60, ALTURA)
        x = sorteio.randrange(LARGURA)
        if abs(x - MEIO) < meia_avenida(y) + 8 + 88 * (y - HORIZONTE) / (ALTURA - HORIZONTE):
            continue
        for dx, dy in ((0, 0), (1, -1), (2, 0)):
            t.ponto(x + dx, y + dy, GRAMA[0] if dy == 0 else GRAMA[2])
    t.salvar("avenida.png")


# ---- As pilastras ----

QUADRO_W, QUADRO_H = 84, 264
LONGE = 500.0                    # da camera a face da frente
PALAVRAS = ["Ediscere", "Scire", "Agere", "Vincere"]
CONTORNO = (48, 38, 58)
LETRA = (30, 24, 34)

# Os tons do branco, do amarelo, do ferro e do vidro: com a luminaria apagada, acesa e no clarao.
BRANCO = [[(118, 110, 138), (166, 158, 176), (214, 208, 212), (244, 242, 234)],
          [(168, 128, 112), (220, 186, 146), (250, 232, 192), (255, 252, 232)],
          [(232, 184, 118), (255, 230, 166), (255, 248, 216), (255, 255, 252)]]
AMARELO = [[(126, 80, 54), (168, 116, 62), (204, 154, 80), (226, 182, 108)],
           [(164, 96, 42), (212, 142, 50), (244, 186, 70), (255, 220, 116)],
           [(224, 150, 58), (250, 198, 82), (255, 230, 128), (255, 248, 190)]]
FERRO = [[(44, 40, 58), (58, 54, 74), (76, 72, 94), (96, 92, 114)]] * 3
VIDRO = [[(110, 106, 128), (156, 152, 170), (200, 198, 206), (232, 232, 232)],
         [(248, 184, 92), (255, 222, 132), (255, 246, 196), (255, 255, 244)],
         [(255, 226, 140), (255, 246, 196), (255, 255, 244), (255, 255, 255)]]
HALO = [None, ((255, 214, 120), 25), ((255, 236, 170), 34)]     # a cor e o raio

# De baixo para cima: de que altura a que altura, quanto passa do fuste para cada lado, e de que e.
CAIXAS = [
    (0, 5, 4.0, BRANCO), (5, 9, 2.0, BRANCO),                                               # a sapata
    (9, 38, 0.5, AMARELO),                                                                  # o pedestal
    (38, 43, 3.0, BRANCO), (43, 47, 1.5, BRANCO),                                           # o rodape
    (47, 168, 0.0, BRANCO),                                                                 # o fuste
    (168, 172, 1.5, BRANCO), (172, 177, 3.5, BRANCO), (177, 183, 7.0, BRANCO),              # a cornija
    (183, 192, -0.5, BRANCO), (192, 203, -5.0, BRANCO), (203, 207, -3.0, BRANCO),
    (207, 211, -14.0, BRANCO), (211, 215, -16.0, FERRO),                                    # o pe da luminaria
]
FUSTE = 5
PAINEL = (52, 162, 5.0)          # no fuste, dos dois lados que se veem: de que altura a que altura, e a moldura
CUIA = (215, 234, 5.0, 14.0)     # a luminaria: de que altura a que altura, e o raio embaixo e em cima

# As letras das fotos, em pixels.
LETRAS = {
    "E": [".....#####...##.", "...############.", "..####..######..", ".####...##......", ".###....##...#..",
          ".###....##..##..", ".###....######..", ".###....######..", ".###....##..##..", ".###....##...#..",
          ".###....##......", ".####...##......", "..####..##....#.", "..#######...###.", "...###########..",
          ".##..#######....", "##..............", "##..#...........", ".###............"],
    "S": ["......#####..#..", "....#########...", "...####...###...", "..####.....#....", "..#####.........",
          "..#######.......", "...########.....", "....#########...", "......########..", "........######..",
          "..........####..", "...###.....###..", "..##.##....###..", ".##...##..###...", ".##....#####....",
          "..##.######.....", "...#####........"],
    "A": ["....####........", "..#######.......", ".##...####......", "......#####.....", ".....##.###.....",
          ".....##.####....", "....##...###....", "..#.##...####...", "..#########.##..", "...##########...",
          "...##.....###...", "..##......####..", "..##.......###..", ".####......#####", ".#.###......###.",
          "##..............", "##..#...........", ".###............"],
    "V": ["..###.....###...", ".#####...#####..", "##.####.#######.", "#...###..#..###.", "....###..#..###.",
          "....###..#..###.", "...####..#..###.", "..#.###..#..###.", "....###..#..###.", "....###..#..###.",
          "....###..#..###.", "....###..#.###..", "....####.####...", "....#######.....", ".##..####.......",
          "##....#.........", "##..#...........", ".###............"],
    "d": [".##.......", ".####.....", "...####...", "....####..", "..#######.", ".###..###.", ".###..###.",
          ".###..###.", ".###..###.", ".###..###.", "..######..", "...###...."],
    "i": ["....#.....", "...###....", "....#.....", "..........", "...##.....", "..####....", "...###....",
          "...###....", "...###....", "...###....", "...####...", "....##...."],
    "s": ["....###.#.", "..#######.", "..###..#..", "..####....", "...#####..", "....#####.", ".#...####.",
          ".##...##..", ".#######..", ".#.###...."],
    "c": ["....###.#.", "..#######.", ".###..##..", ".###......", ".###......", ".###......", ".###......",
          ".####...#.", "..######..", "...###...."],
    "e": ["....###...", "..######..", ".###..###.", ".###..###.", ".###.###..", ".#####....", ".###......",
          ".####...#.", "..######..", "...###...."],
    "r": ["..##..###.", ".#########", "..######..", "..###.....", "..###.....", "..###.....", "..###.....",
          "..###.....", "..#####...", "...##....."],
    "g": ["...###.##.", "..#######.", ".###..###.", ".###..###.", ".###..###.", ".###..###.", "..#######.",
          "...##.##..", "..#####...", ".###.####.", ".##....##.", ".###..###.", "...####..."],
    "n": ["..##..##..", ".########.", "..###.###.", "..###.###.", "..###.###.", "..###.###.", "..###.###.",
          "..###.###.", "..####.###", "...##..##."],
}


def acertar(raio, caixa):
    """Onde o raio (dx, dy por unidade de fundo) entra na caixa: o fundo e a face ('x', 'y' ou 'z'), ou None."""
    entra, sai, face = -1e9, 1e9, None
    for eixo, d, (a, b) in zip("xyz", (raio[0], raio[1], 1.0), caixa):
        if abs(d) < 1e-9:
            if not a <= 0.0 <= b:
                return None
            continue
        t0, t1 = sorted((a / d, b / d))
        if t0 > entra:
            entra, face = t0, eixo
        sai = min(sai, t1)
    return (entra, face) if face and entra < sai else None


def letreiro(palavra):
    """Os pontos da palavra, de cima para baixo: (do meio para o lado, do alto do painel para baixo)."""
    pontos, y = set(), 4
    vao = 1 if len(palavra) > 7 else 2
    for c in palavra:
        for j, linha in enumerate(LETRAS[c]):
            pontos |= {(i - len(linha) // 2, y + j) for i, p in enumerate(linha) if p == "#"}
        y += len(LETRAS[c]) + vao
    return pontos


def corpo(coluna, linha, chao):
    """Os pontos da alvenaria no quadro, {(x, y): cor}: o que o raio de cada pixel acerta primeiro."""
    # O eixo dela cai em MEIOS: a face da frente fica mais para fora, e a de dentro aparece.
    eixo = (MEIOS[coluna] - MEIO) * (LONGE + LADO / 2) / LONGE
    caixas = [((eixo - LADO / 2 - fora, eixo + LADO / 2 + fora), (chao - alto, chao - baixo),
               (LONGE - fora, LONGE + LADO + fora)) for baixo, alto, fora, _ in CAIXAS]
    palavra = letreiro(PALAVRAS[coluna])
    reboco = random.Random(1929 + coluna)
    granulado = [[reboco.random() for _ in range(64)] for _ in range(QUADRO_H)]
    cheio = {}
    for y in range(QUADRO_H):
        for x in range(QUADRO_W):
            sx, sy = MEIOS[coluna] + x - QUADRO_W // 2 + 0.5, CHAO - QUADRO_H + y + 0.5
            raio = ((sx - MEIO) / LONGE, (sy - HORIZONTE) / LONGE)
            batidas = [(b[0], b[1], n) for n, b in ((n, acertar(raio, c)) for n, c in enumerate(caixas)) if b]
            if not batidas:
                continue
            z, face, n = min(batidas)
            de_lado = raio[0] * z - eixo if face == "z" else z - LONGE - LADO / 2     # do meio da face
            altura = chao - raio[1] * z
            baixo, alto, fora, tons = CAIXAS[n]
            # A luz: a frente clara, a face de dentro na sombra, e cada degrau com a quina clara em cima e a
            # sombra dele no de baixo.
            luz = {"z": 0.68, "x": 0.35, "y": 0.02 if raio[1] < 0 else 1.0}[face]
            pintada = False
            if face != "y":
                saliencia = CAIXAS[n + 1][2] - fora if n + 1 < len(CAIXAS) else 0.0
                if saliencia > 0 and alto - altura < 1.6 * saliencia:
                    luz -= 0.33
                elif saliencia <= 0 and alto - altura < 1.0:
                    luz += 0.32
            if n == FUSTE and face != "y":
                do_canto = min(LADO / 2 - abs(de_lado) - PAINEL[2], altura - PAINEL[0], PAINEL[1] - altura)
                if do_canto > 0:
                    tons = AMARELO
                    # O painel e fundo: a borda de cima faz sombra nele.
                    if PAINEL[1] - altura < 1.5:
                        luz -= 0.45
                    if face == "z":
                        pintada = (math.floor(de_lado), int(PAINEL[1] - altura)) in palavra
                elif do_canto > -1:
                    luz -= 0.30
            if tons is AMARELO:
                luz += 0.34 * (granulado[int(altura) % QUADRO_H][int(de_lado) % 64] - 0.5)
            # Acesa, a luminaria lava a pilastra de cima para baixo.
            if linha > 0:
                luz += 0.30 * max(0.0, altura / 200.0 - 0.30)
            cheio[(x, y)] = LETRA if pintada else degrau(tons[linha], luz, x, y)
    return cheio


def luminaria(linha, chao):
    """Os da cuia de vidro, com a borda clara, no eixo da pilastra."""
    cheio = {}
    longe = LONGE + LADO / 2
    baixo, alto, de, ate = CUIA
    for y in range(QUADRO_H):
        altura = chao - (CHAO - QUADRO_H + y + 0.5 - HORIZONTE) * longe / LONGE
        if not baixo <= altura < alto:
            continue
        raio = ate if altura >= alto - 2 else de + (ate - de - 1.0) * (altura - baixo) / (alto - 2 - baixo)
        for x in range(QUADRO_W):
            u = (x + 0.5 - QUADRO_W / 2) / (raio * LONGE / longe)
            if abs(u) < 1.0:
                luz = 0.95 if altura >= alto - 2 else 0.62 - 0.42 * u + 0.25 * (altura - baixo) / (alto - baixo)
                cheio[(x, y)] = degrau(VIDRO[linha], luz, x, y)
    return cheio


def halo(t, x0, y0, linha, chao):
    cor, raio = HALO[linha]
    cy = QUADRO_H - (CHAO - HORIZONTE) - (CUIA[1] - 6 - chao) * LONGE / (LONGE + LADO / 2)
    for y in range(QUADRO_H):
        for x in range(QUADRO_W):
            d = math.hypot(x + 0.5 - QUADRO_W / 2, y + 0.5 - cy) / raio
            forca = degrau([0, 60, 120, 170], 1.0 - d, x, y) if d < 1.0 else 0
            if forca:
                t.px[x0 + x, y0 + y] = cor + (forca,)


def pilastra(t, coluna, linha):
    x0, y0 = coluna * QUADRO_W, linha * QUADRO_H
    # A distancia, para baixo, dos olhos ao chao: a sapata, que vem mais para a frente, encosta na borda do quadro.
    chao = (CHAO - HORIZONTE) * (LONGE - CAIXAS[0][2]) / LONGE
    if HALO[linha]:
        halo(t, x0, y0, linha, chao)
    cheio = {**corpo(coluna, linha, chao), **luminaria(linha, chao)}
    for (x, y), cor in cheio.items():
        t.ponto(x0 + x, y0 + y, cor)
        for vx, vy in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)):
            if (vx, vy) not in cheio and 0 <= vx < QUADRO_W and 0 <= vy < QUADRO_H:
                t.ponto(x0 + vx, y0 + vy, CONTORNO)


def pilastras():
    t = Tela(QUADRO_W * len(MEIOS), QUADRO_H * 3)
    for linha in range(3):
        for coluna in range(len(MEIOS)):
            pilastra(t, coluna, linha)
    t.salvar("pilastras.png")


# ---- O diploma ----

def diploma():
    t = Tela(24, 12)
    papel = [(176, 142, 110), (224, 200, 158), (250, 238, 208)]
    fita = [(132, 24, 40), (200, 44, 56), (240, 96, 92)]
    contorno = (62, 40, 44)
    for y in range(1, 9):
        for x in range(0, 24):
            borda = y in (1, 8) or x in (0, 23)
            if (x in (0, 23)) and y in (1, 8):
                continue
            t.ponto(x, y, contorno if borda else papel[2] if y < 4 else papel[1] if y < 7 else papel[0])
    for x in (2, 21):
        for y in range(2, 8):
            t.ponto(x, y, papel[0])
    for y in range(1, 9):
        for x in range(10, 14):
            t.ponto(x, y, contorno if y in (1, 8) else fita[2] if x == 10 else fita[1] if x < 13 else fita[0])
    for x, y in ((9, 9), (10, 9), (8, 10), (9, 10), (13, 9), (14, 9), (14, 10), (15, 10), (11, 9), (12, 9)):
        t.ponto(x, y, fita[1])
    t.salvar("diploma.png")


if __name__ == "__main__":
    os.makedirs(PASTA, exist_ok=True)
    avenida()
    pilastras()
    diploma()
    print("Assets/Formatura: avenida.png, pilastras.png, diploma.png")
