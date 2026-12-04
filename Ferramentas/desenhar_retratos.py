#!/usr/bin/env python3
"""Os retratos em arte final do Thiago, do Michel e do Hugo, feitos de uma foto.

O molde e o Arroyo (Assets/Teachers/DPIBHArroyo.png, desenhado no Aseprite): o corpo de frente, a
camisa polo, os olhos sem oculos. Por cima dele vem o que e de cada um - o cabelo, a barba, a boca,
as cores da roupa -, escrito como desenho de texto na grade do molde (pixels de 2x2, 64x64 "pixels
de desenho").

Nas linhas de desenho, cada letra e uma cor da PALETA (ou da paleta do professor), '.' deixa o que o
molde tem e ' ' apaga. As linhas cobrem as colunas 16 a 49 da grade; a cara do molde vai da coluna
18 a 45 e o meio dela fica entre as colunas 31 e 32.

    python3 Ferramentas/desenhar_retratos.py             # os tres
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
LARGURA = 34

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
        assert len(linha) == LARGURA, (Y, len(linha), linha)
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


# ---- Thiago -------------------------------------------------------------------------------------
# Cabelo castanho escuro, curto dos lados e com volume ondulado em cima; o sorriso aberto; a camisa
# de botao azul-clara; bermuda caqui, meia branca e sapato marrom.

def thiago(g):
    pal = dict(PALETA, H=(44, 30, 24, 255), G=(70, 48, 36, 255), L=(98, 70, 52, 255), b=(52, 36, 30, 255))
    sem_cabelo(g)
    pinta(g, {
        2:  "..................................",
        3:  "..........HHGGHHHHGGHH............",
        4:  "........HHGLGHHHHHGLGHHH..........",
        5:  "......HHGLGHHGGHHHGLLGHHHH........",
        6:  ".....HHGGHHHGLGHHHGGHHHGHHH.......",
        7:  "....HHHGHHHGGHHHHGLGHHHGHHHH......",
        8:  "....HHHHHGHHHHHHHHHHGHHHHHHH......",
        9:  "....HHHHssHHHssssHHHssHHHHHH......",
        10: "....HHHsssssssssssssssssssHH......",
        11: "....HHssssssssssssssssssssHH......",
        12: "....HsssssssssssssssssssssHH......",
        13: "....HsssbbbbbssssssbbbbbsssH......",
        14: "....HssssssssssssssssssssssH......",
        23: "..........o..........o............",
        24: "...........mttttttttm.............",
        25: "............mttttttm..............",
        26: ".............mmmmmm...............",
    }, pal)
    azul = ((170, 200, 228, 255), (136, 168, 204, 255), (152, 184, 216, 255))
    roupa(g, azul, ((196, 174, 128, 255), (164, 142, 100, 255)), ((112, 70, 44, 255), (146, 96, 62, 255)))
    botoes(g, azul[1], range(34, 53))
    bermuda(g, PELE, (236, 236, 236, 255))


# ---- Michel -------------------------------------------------------------------------------------
# A cabeca raspada, so com a sombra do cabelo curtinho dos lados; a barba curta e escura, com o
# bigode; o sorriso com os dentes; a camisa de botao rosa-clara; calca verde-oliva e sapato marrom.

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
        25: "....DDDDDDkttttttttttkDDDDDD......",
        26: ".....DDDDDBBBBBBBBBBBBDDDDD.......",
        27: "......DDDDBBBBBBBBBBBBDDDD........",
        28: ".......DDDBBBBBBBBBBBBDDD.........",
        29: "...........DBBBBBBBBD.............",
    }, pal)
    rosa = ((240, 200, 216, 255), (212, 160, 186, 255), (226, 182, 202, 255))
    roupa(g, rosa, ((128, 120, 84, 255), (100, 94, 64, 255)), ((112, 70, 44, 255), (146, 96, 62, 255)))
    botoes(g, rosa[1], range(34, 53))


# ---- Hugo ---------------------------------------------------------------------------------------
# O cabelo comprido, escuro e ondulado, caindo pelos ombros; a barba cheia e escura; a polo
# azul-marinho; calca e sapato pretos.

def hugo(g):
    pal = dict(PALETA, H=(30, 22, 20, 255), G=(54, 40, 34, 255), L=(84, 64, 54, 255),
               B=(36, 26, 22, 255), D=(62, 46, 38, 255), b=(40, 30, 26, 255))
    sem_cabelo(g)
    pinta(g, {
        3:  "..........HHHHHHHHHHHH............",
        4:  "........HHHGGHHHHHHGGHHH..........",
        5:  "......HHHGLGHHHHHHHHGLGHHH........",
        6:  ".....HHGLGHHHHHHHHHHHHGLGHH.......",
        7:  "....HHGGHHHHHHHHHHHHHHHHGGHH......",
        8:  "...HHGHHHHsssHHHHHHsssHHHHGHH.....",
        9:  "...HGHHHssssssHHHHssssssHHHGHH....",
        10: "..HHGHHssssssssssssssssssHHGHHH...",
        11: "..HGLHHsssssssssssssssssssHHLGH...",
        12: ".HHGLHsssssssssssssssssssssHLGHH..",
        13: ".HGLHHsbbbbbsssssssbbbbbssHHLGH...",
        14: ".HGHHHssssssssssssssssssssHHHGHH..",
        15: ".HGHLHs....................sHLHGH.",
        16: "HHGHLHs....................sHLHGH.",
        17: "HGHHLHs....................sHLHHGH",
        18: "HGHLHHs....................sHHLHGH",
        19: "HGHLHDs....................sDHLHGH",
        20: "HHGLHDD....................DDHLGHH",
        21: "HGHLHDDs..................sDDHLHGH",
        22: "HGHLHDDDsssssssssssssssssDDDHLHGH.",
        23: "HGHHLDDDDssBBBBBBBBBBBBssDDDDLHHGH",
        24: "HHGHLDDDDDBBBBBBBBBBBBBBDDDDDLHGHH",
        25: "HGHLH.DDDDDDkmmmmmmmmkDDDDDDHLHGH.",
        26: "HGHLH.DDDDDDDBBBBBBBBDDDDDDDHLHGH.",
        27: "HHGLH..DDDDDDDDDDDDDDDDDDD..HLGHH.",
        28: "HGHLH...DDDDDDDDDDDDDDDDD...HLHGH.",
        29: ".HGHLH....DDDDDDDDDDDDDD...HLHGH..",
        30: ".HGHLH.....DDDDDDDDDDDD....HLHGH..",
        31: ".HHGHH.......DDDDDDD.......HHGHH..",
        32: "..HGH.......................HGH...",
        33: "..HH.........................HH...",
    }, pal)
    # Os lados, que caem pelos ombros, em ondas: faixas inclinadas de luz no escuro, e nao listras
    # retas (que pareciam trancas).
    escuro, meio, claro = pal["H"], pal["G"], pal["L"]
    for Y in range(14, 34):
        for X in range(64):
            if g[Y][X] in (escuro, meio, claro) and not (COLUNA + 6 <= X <= COLUNA + 26):
                lado = X - COLUNA if X < COLUNA + 16 else COLUNA + 33 - X
                onda = (lado + Y // 2) % 5
                g[Y][X] = meio if onda == 2 else (claro if onda == 3 and Y % 2 == 0 else escuro)
    marinho = ((40, 50, 92, 255), (28, 34, 66, 255), (34, 42, 80, 255))
    roupa(g, marinho, ((54, 54, 62, 255), (30, 30, 36, 255)), ((18, 18, 22, 255), (48, 48, 56, 255)))


QUEM = {"Thiago": thiago, "Michel": michel, "Hugo": hugo}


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
