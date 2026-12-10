#!/usr/bin/env python3
"""Os projeteis do Arroyo (INF 332 - Projeto e Analise de Algoritmos).

O retrato do professor (Assets/Teachers/DPIBHArroyo.png) e arte final, desenhada
no Aseprite, e e o molde dos retratos de Ferramentas/desenhar_retratos.py: este
script NAO o toca. Aqui so saem os projeteis - placeholders no estilo de cartao,
que se trocam pelo PNG; o json de quadro continua valendo.

OS PROJETEIS (Assets/Teachers/Projectiles/DPIBHArroyo*), uma folha por assunto:

    Disco      E1..E6 M1..M6   as contas de cada disco da Torre de Hanoi: a ponta
               D1..D6 N1..N6   esquerda, o meio, a ponta direita e o meio com o
                               numero do disco, do 1 (frio) ao 6 (quente)
    Pino       PA PB PC        o nome de cada pino (enfeite)
    Trabalho   C               o tiro de sempre
    Moeda      M100 .. M1      as moedas do troco guloso (DPIBHArroyoMoedas)
    Valor      V1..V8          o valor do vetor do quicksort
    Celula     V0..V9 C1..C9   a casa da tabela da programacao dinamica:
                               calculada, e a que casou letra com letra
    Gota       Gota            a chuva da tabela e do quicksort
    Rainha     Rainha          a rainha do backtracking (enfeite)
    Ataque     Ataque          o tiro da rainha
    Cidade     Cidade Acesa    a cidade do caixeiro viajante
    Caixeiro   Caixeiro        o caixeiro, que corre a rota

    python3 Ferramentas/gerar_arroyo.py               # grava as folhas
    python3 Ferramentas/gerar_arroyo.py --animacoes   # as animacoes de projeteis.json
"""
from PIL import Image, ImageDraw, ImageFont
import json, math, os, sys

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CARLITO = os.path.join(RAIZ, "Assets", "Fonts", "Carlito-Regular.ttf")

CARTAO = (36, 62, 70, 255)
BORDA = (126, 214, 190, 255)
TINTA = (232, 246, 240, 255)
TRACO = (14, 26, 30, 255)
FOLHA = (250, 214, 110, 255)


def fonte(tamanho, negrito=False):
    caminho = os.path.join(RAIZ, "Assets", "Fonts", "Carlito-Bold.ttf") if negrito else CARLITO
    try:
        return ImageFont.truetype(caminho if os.path.exists(caminho) else CARLITO, tamanho)
    except OSError:
        return ImageFont.load_default()


def centrado(d, texto, cx, cy, f, cor):
    caixa = d.textbbox((0, 0), texto, font=f)
    w, h = caixa[2] - caixa[0], caixa[3] - caixa[1]
    d.text((cx - w / 2 - caixa[0], cy - h / 2 - caixa[1]), texto, font=f, fill=cor)


# ---- A fase 1: as Torres de Hanoi --------------------------------------------

DW = 36   # a conta do disco: as contas lado a lado fazem o disco (Hanoi::kLarguraDaConta)
CORES_DOS_DISCOS = [(90, 140, 255), (90, 200, 240), (110, 220, 150), (240, 220, 90), (250, 150, 70), (240, 80, 90)]
PARTES = ["E", "M", "D", "N"]


def conta(parte, disco):
    """Um pedaco do disco 'disco': a ponta esquerda (E), o meio (M), a ponta direita (D) ou o meio
    com o numero (N). O corpo tem 30 px de altura (as linhas 3 a 32), centrado no quadro de 36
    (Hanoi::kMeiaAlturaDoCorpo)."""
    im = Image.new("RGBA", (DW, DW), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    cor = CORES_DOS_DISCOS[disco - 1]
    claro = tuple(min(255, int(c * 0.6 + 255 * 0.4)) for c in cor)
    topo, fundo = 3, 32
    if parte == "E":
        d.rounded_rectangle([1, topo, DW + 10, fundo], radius=10, fill=cor + (255,), outline=TRACO, width=2)
    elif parte == "D":
        d.rounded_rectangle([-11, topo, DW - 2, fundo], radius=10, fill=cor + (255,), outline=TRACO, width=2)
    else:
        d.rectangle([0, topo, DW - 1, fundo], fill=cor + (255,))
        d.line([(0, topo), (DW - 1, topo)], fill=TRACO, width=2)
        d.line([(0, fundo - 1), (DW - 1, fundo - 1)], fill=TRACO, width=2)
    # O brilho de cima.
    x0 = 6 if parte == "E" else 0
    x1 = DW - 7 if parte == "D" else DW - 1
    d.line([(x0, topo + 4), (x1, topo + 4)], fill=claro + (255,), width=2)
    if parte == "N":
        centrado(d, str(disco), DW / 2, (topo + fundo) / 2 + 1, fonte(22, True), TRACO)
    return im


PW, PH = 30, 22


def pino(nome):
    im = Image.new("RGBA", (PW, PH), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.rounded_rectangle([1, 1, PW - 2, PH - 2], radius=5, fill=CARTAO, outline=BORDA, width=2)
    centrado(d, nome, PW / 2, PH / 2, fonte(14, True), TINTA)
    return im


def trabalho():
    im = Image.new("RGBA", (16, 16), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.ellipse([1, 1, 14, 14], fill=(250, 214, 110, 255), outline=(120, 80, 20, 255))
    d.ellipse([4, 4, 7, 7], fill=(255, 250, 220, 255))
    return im


# ---- A fase 2: os paradigmas -------------------------------------------------

MW = 30
MOEDAS = [100, 50, 25, 10, 9, 6, 5, 4, 3, 1]


def moeda(valor):
    im = Image.new("RGBA", (MW, MW), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    ouro = valor in (100, 25, 9, 4)
    face = (236, 196, 84) if ouro else (206, 212, 222)
    borda = (140, 96, 30) if ouro else (110, 116, 130)
    d.ellipse([1, 1, MW - 2, MW - 2], fill=borda + (255,))
    d.ellipse([3, 3, MW - 4, MW - 4], fill=face + (255,))
    d.ellipse([5, 5, MW - 6, MW - 6], outline=borda + (255,), width=1)
    d.arc([6, 6, MW - 7, MW - 7], 200, 280, fill=(255, 255, 240, 255), width=2)
    centrado(d, str(valor), MW / 2, MW / 2 + 1, fonte(12 if valor < 100 else 10, True), (60, 40, 16, 255))
    return im


CW, CH = 32, 24


def celula(valor, casou):
    im = Image.new("RGBA", (CW, CH), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    fundo = (60, 120, 70) if casou else (34, 52, 78)
    borda = (150, 240, 160) if casou else (110, 150, 200)
    d.rectangle([0, 0, CW - 1, CH - 1], fill=fundo + (235,), outline=borda + (255,))
    centrado(d, str(valor), CW / 2, CH / 2, fonte(15, True), (240, 250, 255, 255))
    return im


def gota():
    im = Image.new("RGBA", (14, 18), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.polygon([(7, 1), (12, 10), (7, 16), (2, 10)], fill=(120, 190, 255, 255), outline=(30, 60, 120, 255))
    d.line([(5, 8), (6, 11)], fill=(230, 245, 255, 255))
    return im


RW = 34


def rainha():
    im = Image.new("RGBA", (RW, RW), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    cor, escuro = (240, 120, 150), (90, 30, 50)
    # A coroa: cinco pontas sobre a base.
    pontas = [(5, 12), (10, 18), (17, 6), (24, 18), (29, 12)]
    d.polygon([(5, 26)] + pontas + [(29, 26)], fill=cor + (255,), outline=escuro + (255,))
    for (x, y) in pontas:
        d.ellipse([x - 2, y - 2, x + 2, y + 2], fill=(255, 230, 120, 255), outline=escuro + (255,))
    d.rectangle([4, 26, 30, 30], fill=cor + (255,), outline=escuro + (255,))
    d.line([(8, 22), (26, 22)], fill=(255, 200, 215, 255))
    return im


def ataque():
    im = Image.new("RGBA", (16, 16), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.polygon([(8, 1), (15, 8), (8, 15), (1, 8)], fill=(255, 140, 170, 255), outline=(110, 30, 60, 255))
    d.point((6, 6), fill=(255, 240, 245, 255))
    return im


# ---- O quicksort e o caixeiro ------------------------------------------------

VW = 28


def valor(v):
    im = Image.new("RGBA", (VW, VW), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    # Cada valor numa cor, do frio (1) ao quente (8): ordenado, o vetor vira um degrade.
    cores = [(90, 120, 255), (90, 170, 250), (90, 210, 230), (110, 220, 150), (190, 225, 100),
             (240, 210, 90), (250, 150, 70), (240, 80, 90)]
    c = cores[v - 1]
    d.rounded_rectangle([1, 1, VW - 2, VW - 2], radius=6, fill=c + (255,), outline=TRACO, width=2)
    d.line([(5, 5), (12, 5)], fill=(255, 255, 255, 255), width=2)
    centrado(d, str(v), VW / 2, VW / 2 + 1, fonte(16, True), TRACO)
    return im


CI = 30


def cidade(acesa):
    im = Image.new("RGBA", (CI, CI), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    cor = (250, 214, 110) if acesa else (150, 200, 230)
    d.ellipse([2, 2, CI - 3, CI - 3], fill=(20, 30, 50, 230), outline=cor + (255,), width=3)
    d.ellipse([10, 10, CI - 11, CI - 11], fill=cor + (255,))
    return im


def caixeiro():
    im = Image.new("RGBA", (24, 24), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    # A maleta.
    d.rectangle([3, 8, 20, 20], fill=(170, 100, 50, 255), outline=(60, 30, 10, 255))
    d.rectangle([8, 4, 15, 8], outline=(60, 30, 10, 255), width=2)
    d.line([(3, 13), (20, 13)], fill=(220, 170, 90, 255))
    return im


# ---- Gravar ------------------------------------------------------------------

def tira(quadros, w, h, colunas):
    linhas = (len(quadros) + colunas - 1) // colunas
    f = Image.new("RGBA", (w * colunas, h * linhas), (0, 0, 0, 0))
    for i, im in enumerate(quadros):
        f.alpha_composite(im, ((i % colunas) * w, (i // colunas) * h))
    return f


def tira_json(nome, f, w, h, n):
    colunas = f.width // w
    frames = []
    for i in range(n):
        x, y = (i % colunas) * w, (i // colunas) * h
        frames.append({
            "filename": f"{nome} {i}.placeholder",
            "frame": {"x": x, "y": y, "w": w, "h": h},
            "rotated": False, "trimmed": False,
            "spriteSourceSize": {"x": 0, "y": 0, "w": w, "h": h},
            "sourceSize": {"w": w, "h": h},
            "duration": 120,
        })
    return {"frames": frames,
            "meta": {"app": "gerar_arroyo.py", "version": "1.0", "image": f"{nome}.png",
                     "format": "RGBA8888", "size": {"w": f.width, "h": f.height}, "scale": "1"}}


def grava_tira(quadros, nome, w, h, colunas):
    f = tira(quadros, w, h, colunas)
    destino = os.path.join(RAIZ, "Assets/Teachers/Projectiles")
    f.save(os.path.join(destino, nome + ".png"))
    with open(os.path.join(destino, nome + ".json"), "w", encoding="utf-8") as arq:
        json.dump(tira_json(nome, f, w, h, len(quadros)), arq, indent=1)
    print(f"  Assets/Teachers/Projectiles/{nome}.png  {f.width}x{f.height}  ({len(quadros)} quadro(s))")


CELULAS = [(f"V{v}", v, False) for v in range(10)] + [(f"C{v}", v, True) for v in range(1, 10)]


def animacoes():
    return {
        "Disco": {f"{p}{k}": [(k - 1) * len(PARTES) + i] for k in range(1, 7) for i, p in enumerate(PARTES)},
        "Pino": {f"P{n}": [i] for i, n in enumerate("ABC")},
        "Moeda": {f"M{v}": [i] for i, v in enumerate(MOEDAS)},
        "Celula": {nome: [i] for i, (nome, _, _) in enumerate(CELULAS)},
        "Valor": {f"V{v}": [v - 1] for v in range(1, 9)},
        "Cidade": {"Cidade": [0], "Acesa": [1]},
    }


if __name__ == "__main__":
    if "--animacoes" in sys.argv:
        print(json.dumps(animacoes(), ensure_ascii=False))
        sys.exit(0)
    grava_tira([conta(p, k) for k in range(1, 7) for p in PARTES], "DPIBHArroyoDiscos", DW, DW, len(PARTES))
    grava_tira([pino(n) for n in "ABC"], "DPIBHArroyoPinos", PW, PH, 3)
    grava_tira([trabalho()], "DPIBHArroyoTrabalho", 16, 16, 1)
    grava_tira([moeda(v) for v in MOEDAS], "DPIBHArroyoMoedas", MW, MW, len(MOEDAS))
    grava_tira([celula(v, c) for _, v, c in CELULAS], "DPIBHArroyoCelulas", CW, CH, 10)
    grava_tira([gota()], "DPIBHArroyoGota", 14, 18, 1)
    grava_tira([rainha()], "DPIBHArroyoRainha", RW, RW, 1)
    grava_tira([ataque()], "DPIBHArroyoAtaque", 16, 16, 1)
    grava_tira([valor(v) for v in range(1, 9)], "DPIBHArroyoValores", VW, VW, 8)
    grava_tira([cidade(False), cidade(True)], "DPIBHArroyoCidades", CI, CI, 2)
    grava_tira([caixeiro()], "DPIBHArroyoCaixeiro", 24, 24, 1)
