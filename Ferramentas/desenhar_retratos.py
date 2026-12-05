#!/usr/bin/env python3
"""Os retratos em arte final do Thiago, do Michel, do Hugo e da Sabrina, feitos de uma foto.

O molde e o Arroyo (Assets/Teachers/DPIBHArroyo.png, desenhado no Aseprite): o corpo de frente, a
camisa polo, os olhos sem oculos. Por cima dele vem o que e de cada um - o cabelo, a barba, a boca,
as cores da roupa -, escrito como desenho de texto na grade do molde (pixels de 2x2, 64x64 "pixels
de desenho").

Nas linhas de desenho, cada letra e uma cor da PALETA (ou da paleta do professor), '.' deixa o que o
molde tem e ' ' apaga. As linhas cobrem as colunas 16 a 49 da grade (ate a 51 nas montadas por
linha()); a cara do molde vai da coluna 18 a 45 e o meio dela fica entre as
colunas 31 e 32.

    python3 Ferramentas/desenhar_retratos.py             # os quatro
    python3 Ferramentas/desenhar_retratos.py Michel      # so um

Depois, Ferramentas/animar_professores.py refaz as animacoes de quem mudou.
"""
from PIL import Image
import json
import os
import sys

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PASTA = os.path.join(RAIZ, "Assets", "Teachers")
MOLDE = os.path.join(PASTA, "DPIBHArroyo.png")
COLUNA = 16          # a primeira coluna das linhas de desenho
LARGURA = 34        # o tamanho das linhas escritas a mao
LARGURA_MAXIMA = 36 # o das montadas por linha(), que podem ir alem (o rabo do Hugo)

# As cores do molde, pelo nome do que sao.
PELE = (242, 197, 147, 255)
PELE_SOMBRA = (237, 184, 124, 255)
CABELO_DO_MOLDE = {(31, 8, 2, 255), (22, 3, 1, 255), (72, 35, 16, 255), (76, 29, 12, 255)}
CAMISA = (76, 83, 107, 255)
CAMISA_SOMBRA = (57, 57, 85, 255)
CAMISA_BORDA = (67, 75, 103, 255)
CALCA = (5, 68, 148, 255)
CALCA_SOMBRA = (2, 2, 110, 255)
FIVELA = (207, 207, 207, 255)
SAPATO = (13, 24, 40, 255)
SAPATO_LUZ = (28, 47, 75, 255)

PALETA = {
    "s": PELE, "o": PELE_SOMBRA, "n": (224, 172, 134, 255),
    "w": (255, 255, 255, 255), "p": (16, 8, 32, 255),
    "m": (224, 125, 98, 255), "t": (250, 248, 240, 255), "k": (122, 48, 42, 255),
}


def grade():
    lp = Image.open(MOLDE).convert("RGBA").load()
    return [[lp[2 * X, 2 * Y] for X in range(64)] for Y in range(64)]


def pinta(g, desenho, paleta, y0=0):
    """'desenho' e um dicionario linha -> texto de LARGURA letras."""
    for Y, linha in desenho.items():
        assert len(linha) in (LARGURA, LARGURA_MAXIMA), (Y, len(linha), linha)
        for i, ch in enumerate(linha):
            if ch == ".":
                continue
            g[Y][COLUNA + i] = (0, 0, 0, 0) if ch == " " else paleta[ch]


def troca(g, de_para, linhas=range(64)):
    for Y in linhas:
        for X in range(64):
            if g[Y][X] in de_para:
                g[Y][X] = de_para[g[Y][X]]


def sem_cabelo(g):
    """Tira o cabelo do molde: o que fica na cara vira pele, o resto some."""
    for Y in range(0, 16):
        for X in range(64):
            if g[Y][X] in CABELO_DO_MOLDE:
                g[Y][X] = (0, 0, 0, 0)


def roupa(g, camisa, calca, sapato):
    """A camisa (corpo, sombra, borda), a calca (corpo, sombra) e o sapato (corpo, luz)."""
    troca(g, {CAMISA: camisa[0], CAMISA_SOMBRA: camisa[1], CAMISA_BORDA: camisa[2]}, range(30, 54))
    troca(g, {CALCA: calca[0], CALCA_SOMBRA: calca[1], FIVELA: calca[1]}, range(53, 62))
    troca(g, {SAPATO: sapato[0], SAPATO_LUZ: sapato[1]}, range(60, 64))


def botoes(g, cor, linhas, botao=(236, 236, 236, 255)):
    """A carreira de botoes da camisa, no meio do peito."""
    for Y in linhas:
        g[Y][31] = botao if (Y - linhas[0]) % 4 == 2 else cor


def bermuda(g, pele, meia, ate=58):
    """A calca vira bermuda: da linha 'ate' para baixo, a perna e de pele, com a meia por cima do
    sapato."""
    for Y in range(ate + 1, 62):
        for X in range(64):
            c = g[Y][X]
            if c[3] and c not in (SAPATO, SAPATO_LUZ):
                g[Y][X] = meia if Y == 61 else (pele if X not in (31, 32) else c)


def linha(*trechos, fundo=" "):
    """Uma linha de desenho a partir de trechos (coluna, texto): o resto e 'fundo' (' ' apaga, '.'
    deixa o molde)."""
    l = [fundo] * LARGURA_MAXIMA
    for coluna, texto in trechos:
        for i, ch in enumerate(texto):
            l[coluna + i] = ch
    return "".join(l)


def estampa(g, desenho, paleta, x0, y0):
    """Uma estampa no peito: linhas de texto a partir da coluna x0 e da linha y0 da grade ('.' deixa
    a camisa)."""
    for dy, texto in enumerate(desenho):
        for dx, ch in enumerate(texto):
            if ch != ".":
                g[y0 + dy][x0 + dx] = paleta[ch]


# ---- Thiago -------------------------------------------------------------------------------------
# O rosto mais fino que o do molde (a cara vai da coluna 6 a 25, e o queixo desce estreito); cabelo
# castanho escuro, curto dos lados e com volume ondulado em cima; o sorriso aberto; a camisa
# azul-clara com a estampa de Computacao Grafica - o triangulo RGB, o "ola mundo" de quem rasteriza,
# com as tres cores dos vertices misturadas por dentro; bermuda caqui, meia branca e sapato marrom.

def triangulo_rgb(g, x0=26, y0=39, largura=12, altura=10):
    for dy in range(altura):
        meia = (dy + 1) * largura / (2.0 * altura)
        centro = x0 + (largura - 1) / 2.0
        for X in range(x0, x0 + largura):
            if abs(X - centro) > meia:
                continue
            topo = 1.0 - dy / (altura - 1.0)
            resto = 1.0 - topo
            u = 0.5 if meia < 0.6 else min(1.0, max(0.0, (X - (centro - meia)) / (2 * meia)))
            r, gr, b = topo, resto * (1 - u), resto * u
            m = max(r, gr, b)
            g[y0 + dy][X] = (int(255 * r / m), int(230 * gr / m), int(255 * b / m), 255)


def thiago(g):
    pal = dict(PALETA, H=(44, 30, 24, 255), G=(70, 48, 36, 255), L=(98, 70, 52, 255), b=(52, 36, 30, 255))
    sem_cabelo(g)
    cara = {
        2:  linha(),
        3:  linha((10, "HHGGHHHHGGHH")),
        4:  linha((8, "HHGLGHHHHHGLGHHH")),
        5:  linha((7, "HHGLGHHGGHHHGLLGHH")),
        6:  linha((6, "HHGGHHHGLGHHHGGHHHGH")),
        7:  linha((5, "HHHGHHHGGHHHHGLGHHHGHH")),
        8:  linha((5, "HHHHGHHHHHHHHHHGHHHHHH")),
        9:  linha((5, "HHHssHHHssssHHHssHHHHH")),
        10: linha((5, "HH"), (7, "s" * 17), (24, "HHH")),
        11: linha((5, "H"), (6, "s" * 19), (25, "HH")),
        12: linha((5, "H"), (6, "s" * 20), (26, "H")),
        13: linha((5, "H"), (6, "ss"), (8, "bbbbb"), (13, "s" * 6), (19, "bbbbb"), (24, "ss"), (26, "H")),
        14: linha((5, "H"), (6, "s" * 20), (26, "H")),
        15: linha((6, "ss"), (8, "ooooo"), (13, "s" * 6), (19, "ooooo"), (24, "ss")),
        16: linha((4, "so"), (6, "ss"), (8, "owwwo"), (13, "s" * 6), (19, "owwwo"), (24, "ss"), (26, "os")),
        17: linha((4, "oo"), (6, "ss"), (8, "owwpo"), (13, "s" * 6), (19, "owwpo"), (24, "ss"), (26, "oo")),
        18: linha((4, "oo"), (6, "ss"), (8, "ooooo"), (13, "s" * 6), (19, "ooooo"), (24, "ss"), (26, "oo")),
        19: linha((4, "so"), (6, "s" * 20), (26, "os")),
        20: linha((5, "o"), (6, "s" * 20), (26, "o")),
        21: linha((6, "o"), (7, "s" * 18), (25, "o")),
        22: linha((6, "o"), (7, "s" * 18), (25, "o")),
        23: linha((6, "o"), (7, "s" * 18), (25, "o"), (10, "o"), (21, "o")),
        24: linha((6, "o"), (7, "s" * 18), (25, "o"), (11, "mttttttttm")),
        25: linha((7, "o"), (8, "s" * 16), (24, "o"), (12, "mttttttm")),
        26: linha((7, "o"), (8, "s" * 16), (24, "o"), (13, "mmmmmm")),
        27: linha((8, "o"), (9, "s" * 14), (23, "o")),
        28: linha((9, "o"), (10, "s" * 12), (22, "o")),
        29: linha((11, "o" * 10)),
    }
    pinta(g, cara, pal)
    azul = ((170, 200, 228, 255), (136, 168, 204, 255), (152, 184, 216, 255))
    roupa(g, azul, ((196, 174, 128, 255), (164, 142, 100, 255)), ((112, 70, 44, 255), (146, 96, 62, 255)))
    triangulo_rgb(g)
    bermuda(g, PELE, (236, 236, 236, 255))


# ---- Michel -------------------------------------------------------------------------------------
# A cabeca raspada, so com a sombra do cabelo curtinho dos lados; a barba curta e escura, com o
# bigode; a boca fechada, serio (ele quase nunca sorri); a camisa rosa-clara com a estampa de Visao
# Computacional - um olho dentro da caixa de deteccao, com a etiqueta em cima; calca verde-oliva e
# sapato marrom.

def michel(g):
    pal = dict(PALETA, L=(255, 226, 190, 255), D=(84, 62, 52, 255), B=(52, 38, 32, 255),
               b=(56, 40, 34, 255), c=(150, 120, 100, 255))
    sem_cabelo(g)
    pinta(g, {
        4:  "..................................",
        5:  ".........ssssssssssssss...........",
        6:  ".......ssssLLLsssssssssss.........",
        7:  "......sssLLLssssssssssssss........",
        8:  ".....ossLLsssssssssssssssso.......",
        9:  "....cossssssssssssssssssssoc......",
        10: "....cssssssssssssssssssssssc......",
        11: "....ccsssssssssssssssssssscc......",
        12: "....ccsssssssssssssssssssscc......",
        13: "....ccssbbbbbssssssbbbbbsscc......",
        14: "....DcsssssssssssssssssssscD......",
        15: "....D......................D......",
        19: "....D......................D......",
        20: "....D......................D......",
        21: "....DD....................DD......",
        22: "....DDssssssssssssssssssssDD......",
        23: "....DDssssDDDDDDDDDDDDssssDD......",
        24: "....DDDsssBBBBBBBBBBBBsssDDD......",
        25: "....DDDDDDDBkmmmmmmkBDDDDDDD......",
        26: ".....DDDDDBBBBBBBBBBBBDDDDD.......",
        27: "......DDDDBBBBBBBBBBBBDDDD........",
        28: ".......DDDBBBBBBBBBBBBDDD.........",
        29: "...........DBBBBBBBBD.............",
    }, pal)
    rosa = ((240, 200, 216, 255), (212, 160, 186, 255), (226, 182, 202, 255))
    roupa(g, rosa, ((128, 120, 84, 255), (100, 94, 64, 255)), ((112, 70, 44, 255), (146, 96, 62, 255)))
    cv = dict(g=(36, 168, 84, 255), e=(250, 250, 250, 255), i=(64, 110, 190, 255), p=(16, 8, 32, 255),
              w=(250, 250, 250, 255))
    estampa(g, [
        "gggggg......",
        "gwgwwg......",
        "gggggggggggg",
        "g..........g",
        "g..pppppp..g",
        "g.pwwiiwwp.g",
        "g.pwippiwp.g",
        "g.pwwiiwwp.g",
        "g..pppppp..g",
        "g..........g",
        "gggggggggggg",
    ], cv, 26, 38)


# ---- Hugo ---------------------------------------------------------------------------------------
# O cabelo comprido, escuro, puxado para tras e preso num rabo de cavalo, que fica atras da cabeca:
# de frente, so aparece a ponta do elastico atras da orelha e o rabo descendo atras do pescoco, do
# lado direito da imagem. A barba cheia e escura; a polo azul-marinho; calca e sapato pretos. O rabo
# tem cores so dele (RABO_DO_HUGO): e por elas que animar_professores.py o acha e o faz balancar,
# por tras do corpo.

RABO_DO_HUGO = [(34, 26, 23, 255), (60, 45, 38, 255), (92, 70, 58, 255), (168, 56, 50, 255)]


def hugo(g):
    escuro, meio, claro, elastico = RABO_DO_HUGO
    pal = dict(PALETA, H=(30, 22, 20, 255), G=(54, 40, 34, 255), L=(84, 64, 54, 255),
               B=(36, 26, 22, 255), D=(62, 46, 38, 255), b=(40, 30, 26, 255),
               P=escuro, Q=meio, U=claro, T=elastico)
    sem_cabelo(g)
    desenho = {
        # o cabelo puxado para tras: as mechas correm do rosto para a nuca
        3:  linha((10, "HHHHHHHHHHHH"), fundo="."),
        4:  linha((8, "HHHGGGHHHHGGGHHH"), fundo="."),
        5:  linha((6, "HHHHHGGGHHHHGGGHHHHH"), fundo="."),
        6:  linha((5, "HHGGGHHHHHHHHHHHHGGGHH"), fundo="."),
        7:  linha((4, "HHHHHHGGGHHHHHHGGGHHHHHH"), fundo="."),
        8:  linha((4, "HHGHHHHHHHHHHHHHHHHHHGHH"), fundo="."),
        9:  linha((4, "HHHH"), (8, "s" * 16), (24, "HHHH"), fundo="."),
        10: linha((4, "HHH"), (7, "s" * 18), (25, "HHH"), fundo="."),
        11: linha((4, "HH"), (6, "s" * 20), (26, "HH"), fundo="."),
        12: linha((4, "HH"), (6, "s" * 20), (26, "HH"), fundo="."),
        13: linha((4, "HH"), (6, "ss"), (8, "bbbbb"), (13, "s" * 6), (19, "bbbbb"), (24, "ss"), (26, "HH"),
                  fundo="."),
        14: linha((4, "HD"), (6, "s" * 20), (26, "DH"), fundo="."),
    }
    # as costeletas e a barba cheia
    for Y in range(15, 21):
        l = desenho.get(Y, linha(fundo="."))
        desenho[Y] = l[:4] + "D" + l[5:27] + "D" + l[28:]
    barba = {
        21: [(4, "DD"), (26, "DD")],
        22: [(4, "DDDD"), (24, "DDDD")],
        23: [(4, "DDDDD"), (10, "B" * 12), (23, "DDDDD")],
        24: [(4, "DDDDDD"), (10, "B" * 12), (22, "DDDDDD")],
        25: [(4, "DDDDDDDD"), (12, "kmmmmmmk"), (20, "DDDDDDDD")],
        26: [(5, "DDDDDDD"), (12, "BBBBBBBB"), (20, "DDDDDDD")],
        27: [(6, "D" * 20)],
        28: [(7, "D" * 18)],
        29: [(9, "D" * 14)],
        30: [(10, "D" * 12)],
        31: [(12, "D" * 8)],
    }
    for Y, trechos in barba.items():
        l = list(desenho.get(Y, linha(fundo=".")))
        for coluna, texto in trechos:
            l[coluna:coluna + len(texto)] = texto
        desenho[Y] = "".join(l)
    pinta(g, desenho, pal)
    # O rabo, atras da cabeca: o desenho dele inteiro, mas so vai para a grade onde ela esta vazia -
    # o que a cabeca, a orelha e a barba cobrem nao aparece. Fica o elastico atras da orelha e o rabo
    # descendo atras do pescoco.
    rabo = {Y: (25, "PQUQP") for Y in range(15, 21)}
    rabo.update({11: (26, "PQP"), 12: (26, "TTT"), 13: (26, "TTT"), 14: (25, "PQUQP")})
    onda = ["PUQQ", "PQUQ", "PQQU"]
    rabo.update({Y: (26, onda[Y % 3] + "P") for Y in range(21, 28)})
    rabo.update({28: (26, "PQUP"), 29: (27, "PQP"), 30: (27, "PP"), 31: (28, "P")})
    for Y, (x0, texto) in rabo.items():
        for i, ch in enumerate(texto):
            X = COLUNA + x0 + i
            if g[Y][X][3] == 0:
                g[Y][X] = pal[ch]
    marinho = ((40, 50, 92, 255), (28, 34, 66, 255), (34, 42, 80, 255))
    roupa(g, marinho, ((54, 54, 62, 255), (30, 30, 36, 255)), ((18, 18, 22, 255), (48, 48, 56, 255)))


# ---- Sabrina ------------------------------------------------------------------------------------
# A pele bem clara; o cabelo escuro, cheio e cacheado, que emoldura o rosto, cobre as orelhas e cai
# ate os ombros, por cima da blusa; os oculos redondos de aro fino dourado; a boca pequena, fechada,
# num meio sorriso; a blusa creme com a gola em V; calca e sapato pretos. A estampa e da pesquisa
# dela: a dupla helice do DNA, com os degraus na cor de cada base (as de gerar_sabrina.py), e um
# peptideo de penetracao celular - a corrente de residuos positivos (azuis, como o Positivo dos
# projeteis dela) atravessando a membrana, as duas fileiras de cabecas de lipidio.

def sabrina(g):
    pele, sombra, dobra = (250, 226, 210, 255), (236, 200, 182, 255), (222, 184, 166, 255)
    troca(g, {PELE: pele, PELE_SOMBRA: sombra, (224, 172, 134, 255): dobra})
    sem_cabelo(g)
    pal = dict(PALETA, s=pele, o=sombra, H=(28, 20, 20, 255), G=(52, 38, 36, 255), L=(84, 62, 56, 255),
               b=(46, 34, 32, 255), y=(204, 172, 112, 255), Y=(170, 138, 86, 255),
               r=(206, 124, 124, 255), q=(176, 98, 100, 255))
    # O cabelo: a silhueta (de-ate, por linha) e o que fica de fora dela - a testa e o rosto.
    fora = {3: (10, 21), 4: (7, 24), 5: (5, 27), 6: (4, 28), 7: (3, 29), 8: (2, 30)}
    for Y in range(9, 13):
        fora[Y] = (2, 31)
    for Y in range(13, 29):
        fora[Y] = (1 - (Y % 2) * (Y > 20), 32 + (Y % 2) * (Y > 20))
    for Y in range(29, 35):
        fora[Y] = (1, 33)
    fora.update({35: (1, 33), 36: (2, 32), 37: (3, 31)})
    rosto = {8: (11, 20), 9: (8, 24), 10: (7, 25), 11: (6, 26), 12: (6, 27), 13: (5, 28), 14: (5, 28)}
    for Y in range(15, 26):
        rosto[Y] = (5, 28)
    rosto.update({26: (6, 27), 27: (7, 26), 28: (8, 25), 29: (9, 25), 30: (9, 24), 31: (9, 24)})
    for Y in range(32, 38):
        rosto[Y] = (8 - (Y > 34), 25 + (Y > 34))
    # A franja: as mechas que caem do repartido (na esquerda de quem olha) pela testa.
    franja = {8: range(11, 21), 9: [8, 9, 10, 11, 12, 13, 14, 15], 10: [7, 8, 9, 10, 11], 11: [6, 7, 8]}
    # Os cachos: a luz em pequenos arcos, espalhada sem repetir em listras.
    def cacho(X, Y):
        k = (X * 7 + Y * 13 + (X * Y) % 5) % 11
        return "L" if k == 0 else ("G" if k in (1, 5) else "H")
    desenho = {}
    for Y, (x0, x1) in fora.items():
        l = ["."] * LARGURA_MAXIMA
        r0, r1 = rosto.get(Y, (99, -1))
        for X in range(x0, x1 + 1):
            if r0 <= X <= r1 and X not in franja.get(Y, ()):
                continue
            borda = X in (x0, x1) or Y == 3 or Y == max(fora) or (Y > 30 and (X + Y) % 3 == 0)
            if Y >= 35 and (X % 3 == 1) and Y == 37:
                continue
            l[X] = "H" if borda else cacho(X, Y)
        desenho[Y] = "".join(l)
    pinta(g, desenho, pal)
    # As sobrancelhas finas, os oculos redondos (sem a sombra quadrada do olho do molde), o nariz e a
    # boca pequena, com os cantos subindo.
    rosto_fino = {
        12: linha((9, "bbbb"), (21, "bbbb"), fundo="."),
        13: linha((8, "ssssss"), (19, "ssssss"), fundo="."),
        14: linha((10, "yyy"), (21, "yyy"), fundo="."),
        15: linha((8, "syssssys"), (19, "syssssys"), fundo="."),
        16: linha((8, "ys"), (13, "sy"), (15, "yyyy"), (19, "ys"), (24, "sy"), fundo="."),
        17: linha((8, "ys"), (13, "sy"), (19, "ys"), (24, "sy"), fundo="."),
        18: linha((8, "sYsssYs"), (19, "sYsssYs"), fundo="."),
        19: linha((10, "YYY"), (21, "YYY"), fundo="."),
        22: linha((16, "oo"), fundo="."),
        24: linha((14, "q"), (19, "q"), fundo="."),
        25: linha((13, "ss"), (15, "rrrr"), (19, "ss"), fundo="."),
    }
    pinta(g, rosto_fino, pal)
    troca(g, {PALETA["m"]: pele}, range(20, 30))   # o que sobrou da boca larga do molde
    creme = ((240, 234, 222, 255), (208, 198, 182, 255), (224, 216, 202, 255))
    roupa(g, creme, ((36, 36, 42, 255), (20, 20, 24, 255)), ((16, 16, 18, 255), (46, 46, 52, 255)))
    base = dict(A=(80, 186, 96, 255), C=(70, 140, 230, 255), G=(232, 172, 40, 255), T=(226, 76, 76, 255),
                a=(70, 64, 110, 255), b=(130, 112, 170, 255),
                m=(186, 110, 64, 255), M=(214, 140, 84, 255), c=(214, 178, 128, 255),
                P=(40, 80, 200, 255), p=(110, 150, 245, 255))
    # A esquerda, a helice (as fitas se cruzando, os degraus em pares A-T e C-G); a direita, o
    # peptideo descendo pela membrana e saindo do outro lado, com a ponta de seta.
    estampa(g, [
        "aCCGGb..P...",
        ".aTAb....p..",
        "..ab....P...",
        "..ba.....p..",
        ".bGCa.mMmPmM",
        "bAATTaccccpc",
        ".bCGa.cccPcc",
        "..ba..MmMpMm",
        "..ab....P...",
        ".aATb..pPp..",
        "aGGCCb..p...",
    ], base, 27, 40)


QUEM = {"Thiago": thiago, "Michel": michel, "Hugo": hugo, "Sabrina": sabrina}


def retrato(nome):
    g = grade()
    QUEM[nome](g)
    im = Image.new("RGBA", (128, 128))
    px = im.load()
    for Y in range(64):
        for X in range(64):
            for dy in (0, 1):
                for dx in (0, 1):
                    px[2 * X + dx, 2 * Y + dy] = g[Y][X]
    return im


def quadro_json(nome):
    return {"frames": [{
                "filename": f"{nome} 0.png",
                "frame": {"x": 0, "y": 0, "w": 128, "h": 128},
                "rotated": False, "trimmed": False,
                "spriteSourceSize": {"x": 0, "y": 0, "w": 128, "h": 128},
                "sourceSize": {"w": 128, "h": 128},
                "duration": 100}],
            "meta": {"app": "desenhar_retratos.py", "version": "1.0", "image": f"{nome}.png",
                     "format": "RGBA8888", "size": {"w": 128, "h": 128}, "scale": "1"}}


def grava(nome):
    arquivo = f"DPIBH{nome}"
    retrato(nome).save(os.path.join(PASTA, arquivo + ".png"))
    with open(os.path.join(PASTA, arquivo + ".json"), "w", encoding="utf-8") as f:
        json.dump(quadro_json(arquivo), f, indent=1)
    print(f"  Assets/Teachers/{arquivo}.png  128x128")


if __name__ == "__main__":
    for nome in sys.argv[1:] or list(QUEM):
        grava(nome)
