#!/usr/bin/env python3
"""O retrato do Goulart (INF 451 - Sistemas Operacionais), em arte final.

Feito a partir de uma foto dele, no molde dos professores de arte final: o corpo e o rosto de baixo
sao os do Luizinho (Assets/Teachers/DPIBHLuizinho.png, desenhado no Aseprite), e por cima vem o que e
dele - o cabelo cheio, grisalho escuro e penteado para o lado, com as temporas mais brancas; as
sobrancelhas grossas; os oculos finos prateados; o nariz marcado; a boca fechada, calma - e a camisa
verde de botao, sem gravata nem estampa.

A grade e a do molde: pixels de 2x2, 64x64 "pixels de desenho". As contas abaixo sao nessa grade,
com x relativo a coluna 16 (onde o rosto comeca); o rosto vai de x 9 a 25.

    python3 Ferramentas/desenhar_goulart.py     # grava Assets/Teachers/DPIBHGoulart.png e .json

Depois dele, Ferramentas/animar_professores.py refaz as animacoes (DPIBHGoulartAnimado). O
gerar_goulart.py chama este para o retrato, entao rodar aquele tambem serve.
"""
from PIL import Image
import json
import os

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MOLDE = os.path.join(RAIZ, "Assets", "Teachers", "DPIBHLuizinho.png")

T = (0, 0, 0, 0)
P = dict(
    O=(34, 34, 40, 255), H=(62, 62, 70, 255), G=(96, 96, 104, 255), S=(142, 142, 150, 255),
    c=(255, 209, 157, 255), d=(242, 194, 140, 255), n=(224, 172, 134, 255), B=(238, 192, 146, 255),
    b=(48, 42, 44, 255), e=(184, 186, 194, 255), h=(196, 112, 96, 255),
)
LUIZ_PELE = (255, 209, 157, 255)
LUIZ_SOMBRA = (242, 194, 140, 255)
LUIZ_ARMACAO = (145, 145, 148, 255)
LUIZ_CABELO = {(3, 9, 31, 255), (9, 34, 45, 255)}


def retrato():
    """O retrato, 128x128."""
    molde = Image.open(MOLDE).convert("RGBA")
    lp = molde.load()
    g = [[lp[2 * X, 2 * Y] for X in range(64)] for Y in range(64)]

    def pinta(Y, x0, s):
        for i, ch in enumerate(s):
            if ch == '.':
                continue
            g[Y][16 + x0 + i] = T if ch == ' ' else P[ch]

    # ---- limpa o cabelo do Luizinho (e o que fica acima da testa) ----
    for Y in range(0, 15):
        for X in range(64):
            if g[Y][X] in LUIZ_CABELO:
                g[Y][X] = T

    # ---- o cabelo do Goulart: cheio, grisalho escuro, penteado para a esquerda ----
    # A silhueta (x relativo a coluna 16, de-ate inclusive) e a testa que aparece.
    silhueta = {3: (12, 18), 4: (9, 21), 5: (7, 23), 6: (6, 25), 7: (6, 26), 8: (6, 27), 9: (6, 27),
                10: (6, 27), 11: (6, 27), 12: (6, 27), 13: (6, 27), 14: (6, 27), 15: (7, 27), 16: (7, 27)}
    testa = {11: (16, 22), 12: (12, 24), 13: (10, 25), 14: (9, 25), 15: (8, 26), 16: (8, 26)}
    # As mechas claras, no sentido do penteado (da direita, em cima, para a esquerda, embaixo).
    mechas = {4: [14, 15], 5: [12, 13, 19], 6: [10, 11, 17, 18], 7: [9, 15, 16, 21, 22],
              8: [13, 14, 19, 20], 9: [11, 12, 17], 10: [9, 10, 14, 15], 11: [11, 12, 13]}
    # As temporas, mais grisalhas.
    temporas = {11: [7, 26], 12: [7, 8, 26], 13: [7, 8, 25, 26], 14: [7, 8, 26], 15: [8], 16: [8]}
    for Y, (x0, x1) in silhueta.items():
        for x in range(x0, x1 + 1):
            t0, t1 = testa.get(Y, (99, -1))
            if t0 <= x <= t1:
                continue
            if Y >= 15 and x not in (7, 8, 26, 27):
                continue
            borda = x in (x0, x1) or Y == min(silhueta) or (Y - 1 in silhueta and not (silhueta[Y - 1][0] <= x <= silhueta[Y - 1][1]))
            cor = 'O' if borda else ('S' if x in temporas.get(Y, []) else ('G' if x in mechas.get(Y, []) else 'H'))
            g[Y][16 + x] = P[cor]
    # a testa inteira em pele (o que era cabelo do molde nao fica furado), sem as sobrancelhas dele
    for Y, (x0, x1) in testa.items():
        for x in range(x0, x1 + 1):
            if g[Y][16 + x][3] == 0 or g[Y][16 + x] == LUIZ_SOMBRA:
                g[Y][16 + x] = LUIZ_PELE
    # as sobrancelhas, grossas e escuras, logo acima da armacao
    pinta(14, 10, "bbbbb")
    pinta(14, 19, "bbbbbb")

    # ---- o rosto de baixo: o do molde, recolorido ----
    for Y in range(15, 31):
        for X in range(64):
            if g[Y][X] == LUIZ_ARMACAO:
                g[Y][X] = P['e']
    for Y in range(24, 29):
        for X in range(16 + 9, 16 + 27):
            if g[Y][X] == LUIZ_SOMBRA and Y in (24, 25, 28):
                g[Y][X] = LUIZ_PELE
    for X in range(64):
        if g[27][X] == (224, 125, 98, 255):
            g[27][X] = LUIZ_PELE
    # o nariz, mais marcado: a ponte e a base
    for Y in (20, 21, 22):
        g[Y][16 + 18] = P['d']
    pinta(23, 17, "ddd")
    # a boca: fechada, mais curta que a do molde, com a sombra do labio de baixo
    pinta(26, 14, "hhhhhh")
    pinta(27, 15, "ddd")
    # ---- a camisa: verde, sem gravata nem texto, com a carreira de botoes ----
    VERDE = {
        (149, 210, 165, 255): (86, 172, 98, 255),    # k, o corpo
        (165, 224, 170, 255): (128, 204, 130, 255),  # j, a luz da gola
        (120, 188, 149, 255): (66, 146, 82, 255),    # i, a dobra
        (94, 174, 150, 255): (54, 128, 70, 255),     # l
        (48, 107, 79, 255): (36, 96, 56, 255),       # q, a sombra da barra
    }
    for Y in range(31, 54):
        for X in range(64):
            c = g[Y][X]
            if c in ((3, 9, 31, 255), (63, 63, 63, 255), (10, 19, 53, 255), (165, 162, 171, 255)):
                g[Y][X] = (149, 210, 165, 255)   # a gravata e o texto viram camisa
    for Y in range(31, 54):
        for X in range(64):
            if g[Y][X] in VERDE:
                g[Y][X] = VERDE[g[Y][X]]
    # o decote da gola: a pele entre as pontas
    pinta(32, 17, "cc")
    pinta(33, 17, "dd")
    # a carreira de botoes
    for Y in range(34, 52):
        g[Y][16 + 17] = (66, 146, 82, 255) if Y % 4 else (226, 238, 226, 255)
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
            "meta": {"app": "desenhar_goulart.py", "version": "1.0", "image": f"{nome}.png",
                     "format": "RGBA8888", "size": {"w": 128, "h": 128}, "scale": "1"}}


def grava():
    destino = os.path.join(RAIZ, "Assets", "Teachers")
    retrato().save(os.path.join(destino, "DPIBHGoulart.png"))
    with open(os.path.join(destino, "DPIBHGoulart.json"), "w", encoding="utf-8") as f:
        json.dump(quadro_json("DPIBHGoulart"), f, indent=1)
    print("  Assets/Teachers/DPIBHGoulart.png  128x128")


if __name__ == "__main__":
    grava()
