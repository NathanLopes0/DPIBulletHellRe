#!/usr/bin/env python3
"""OS COSMETICOS DO MODO SEMESTRE: a arte do que as horas complementares compram so de graca
(Assets/cosmeticos.json, Source/Aluno/Cosmeticos.h).

Para cada chave do catalogo, em Assets/Player/Cosmeticos/:
  <chave>-icone.png   24 x 24, o da loja
  <chave>.png         a arte em jogo, conforme o lugar:
    cabeca    32 px de largura, com o meio da cabeca em x = 15,5 e o pe na ultima linha (a mesma
              conta do gorro, Natal::NaTela)
    mascote   os quadros do andar, lado a lado, olhando para a direita
    duvida    a folha de PlayerProjectile1.json: 3 x 3 quadros de 24, dos quais ele usa sete. O
              raio do tiro sai do tamanho do quadro: outro tamanho mudaria a colisao
    rastro    os pedacos que ficam para tras, lado a lado
    fala      nao tem: so o icone
Tudo menos a duvida e desenhado no jogo com o pixel dobrado, como o aluno. Rodar de novo da as
mesmas imagens.

    python3 Ferramentas/gerar_cosmeticos.py
"""
from PIL import Image, ImageDraw
import math
import os

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SAIDA = os.path.join(RAIZ, "Assets", "Player", "Cosmeticos")

ESCURO = (26, 24, 38, 255)
CORES = {
    "k": ESCURO, "K": (54, 52, 68, 255),
    "w": (250, 250, 246, 255), "W": (206, 212, 224, 255),
    "g": (150, 156, 172, 255), "G": (92, 98, 118, 255),
    "o": (246, 122, 32, 255), "O": (196, 80, 18, 255),
    "y": (255, 214, 60, 255), "Y": (224, 164, 28, 255),
    "r": (232, 58, 56, 255), "R": (164, 28, 44, 255),
    "b": (38, 104, 224, 255), "B": (24, 66, 160, 255),
    "c": (110, 200, 255, 255),
    "m": (158, 106, 62, 255), "M": (118, 74, 44, 255), "n": (192, 140, 90, 255),
    "e": (226, 216, 190, 255), "E": (178, 166, 140, 255),
    "v": (72, 190, 96, 255), "V": (40, 132, 66, 255),
    "p": (246, 130, 190, 255), "u": (160, 92, 230, 255),
    "f": (222, 234, 255, 190), "F": (168, 188, 236, 190),
    "d": (226, 156, 62, 255), "D": (178, 108, 34, 255), "l": (246, 192, 104, 255),
}


def arte(linhas, largura=None):
    """Um desenho escrito em letras; o ponto e o espaco sao vazios."""
    w = largura or max(len(l) for l in linhas)
    img = Image.new("RGBA", (w, len(linhas)), (0, 0, 0, 0))
    for y, linha in enumerate(linhas):
        for x, letra in enumerate(linha):
            if letra not in ". ":
                img.putpixel((x, y), CORES[letra])
    return img


def contorno(img, cor=ESCURO):
    """A mesma arte com um pixel escuro em volta, dentro do mesmo tamanho."""
    saida = img.copy()
    for y in range(img.height):
        for x in range(img.width):
            if img.getpixel((x, y))[3]:
                continue
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                a, b = x + dx, y + dy
                if 0 <= a < img.width and 0 <= b < img.height and img.getpixel((a, b))[3]:
                    saida.putpixel((x, y), cor)
                    break
    return saida


def por(tela, img, x, y):
    tela.alpha_composite(img, (x, y))
    return tela


def vazia(w, h):
    return Image.new("RGBA", (w, h), (0, 0, 0, 0))


def lado_a_lado(quadros):
    folha = vazia(sum(q.width for q in quadros), max(q.height for q in quadros))
    x = 0
    for q in quadros:
        folha.paste(q, (x, 0))
        x += q.width
    return folha


def no_icone(img):
    """A arte no meio de um icone de 24 x 24, encolhida (sem suavizar) se nao couber."""
    img = img.crop(img.getbbox())
    maior = max(img.size)
    if maior > 24:
        img = img.resize((max(1, img.width * 24 // maior), max(1, img.height * 24 // maior)), Image.NEAREST)
    return por(vazia(24, 24), img, (24 - img.width) // 2, (24 - img.height) // 2)


# ---- Cabeca ----

def cone():
    img = vazia(32, 23)
    for y in range(1, 19):
        meia = 1 + (y - 1) * 0.36
        for x in range(32):
            if abs(x - 15.5) <= meia:
                faixa = 6 <= y <= 8 or 13 <= y <= 15
                escuro = x - 15.5 > meia * 0.35
                img.putpixel((x, y), CORES["W" if escuro else "w"] if faixa else CORES["O" if escuro else "o"])
    for y in range(19, 22):
        for x in range(5, 27):
            img.putpixel((x, y), CORES["O" if y == 21 else "o"])
    return contorno(img)


def pato():
    corpo = arte([
        "......yyyy......",
        ".....yyyyyy.....",
        ".....yyykyyoo...",
        ".....yyyyyyooo..",
        "......yyyyyOO...",
        ".y....yyyyy.....",
        ".yy.yyyyyyyyy...",
        ".yyyyyyyyyyyyy..",
        ".yyyyYYYYyyyyy..",
        "..yyyyYYYyyyyy..",
        "..Yyyyyyyyyyy...",
        "...YYYYYYYYY....",
    ])
    return contorno(por(vazia(32, 14), corpo, 8, 1))


def tela_azul():
    img = vazia(32, 21)
    d = ImageDraw.Draw(img)
    d.rectangle((5, 1, 26, 17), fill=CORES["e"])
    d.line((5, 17, 26, 17), fill=CORES["E"])
    d.line((26, 1, 26, 17), fill=CORES["E"])
    d.rectangle((7, 3, 24, 14), fill=CORES["b"])
    d.line((7, 3, 24, 3), fill=CORES["B"])
    # A carinha triste, e as linhas que ninguem le.
    for x, y in ((10, 6), (10, 9), (14, 5), (13, 6), (13, 7), (13, 8), (13, 9), (14, 10)):
        d.point((x, y), fill=CORES["w"])
        d.point((x + 1, y), fill=CORES["w"])
    d.line((18, 6, 22, 6), fill=CORES["c"])
    d.line((18, 8, 21, 8), fill=CORES["c"])
    d.line((18, 10, 22, 10), fill=CORES["c"])
    d.line((9, 12, 22, 12), fill=CORES["B"])
    d.point((23, 16), fill=CORES["r"])
    d.rectangle((11, 18, 20, 19), fill=CORES["E"])
    return contorno(img)


def cafe():
    img = vazia(32, 23)
    d = ImageDraw.Draw(img)
    # A fumaca, a xicara, a asa e o pires.
    for x in (11, 16, 20):
        for y, desvio in ((1, 0), (2, 1), (3, 1), (4, 0), (5, 0)):
            d.point((x + desvio, y), fill=CORES["W"])
    d.rectangle((24, 10, 27, 15), outline=CORES["w"], width=2)
    d.rectangle((8, 8, 23, 15), fill=CORES["w"])
    d.rectangle((10, 16, 21, 18), fill=CORES["w"])
    d.rectangle((21, 9, 23, 15), fill=CORES["W"])
    d.rectangle((9, 8, 22, 9), fill=CORES["M"])
    por(img, arte([".r.r.", "rrrrr", ".rrr.", "..r.."]), 13, 11)
    d.rectangle((5, 19, 26, 20), fill=CORES["w"])
    d.line((7, 21, 24, 21), fill=CORES["W"])
    return contorno(img)


def abacaxi():
    img = vazia(32, 32)
    d = ImageDraw.Draw(img)
    for ponta, base in (((8, 4), 13), ((23, 4), 18), ((11, 1), 14), ((20, 1), 17), ((15, 0), 15)):
        d.polygon([ponta, (base - 2, 13), (base + 2, 13)], fill=CORES["V" if base in (13, 18) else "v"])
    d.ellipse((7, 11, 24, 30), fill=CORES["y"])
    corpo = img.copy()
    for y in range(12, 31):
        for x in range(7, 25):
            if corpo.getpixel((x, y)) == CORES["y"]:
                if (x + y) % 5 == 0 or (x - y) % 5 == 0:
                    img.putpixel((x, y), CORES["Y"])
                if (x + y) % 5 == 0 and (x - y) % 5 == 0:
                    img.putpixel((x, y), CORES["M"])
    return contorno(img)


def antena():
    img = vazia(32, 26)
    d = ImageDraw.Draw(img)
    # O prato, virado para um satelite que nunca responde.
    d.polygon([(14, 16), (17, 16), (19, 24), (12, 24)], fill=CORES["G"])
    d.chord((4, -2, 25, 19), 20, 200, fill=CORES["W"])
    d.line((5, 4, 24, 12), fill=CORES["w"], width=3)
    d.line((14, 8, 19, 2), fill=CORES["g"], width=2)
    d.rectangle((18, 1, 20, 3), fill=CORES["r"])
    por(img, arte(["c..c.", ".c..c", ".c..c", ".c..c", "c..c."]), 23, 1)
    d.rectangle((9, 24, 22, 24), fill=CORES["G"])
    return contorno(img)


# ---- Mascote ----

def capivara():
    # A laranja na cabeca e de praxe.
    alto = [
        "................vo......",
        "...............ooo......",
        "...............oOo......",
        "..............nn.n......",
        ".............nmmmmmmm...",
        "....nnnnnnn.nmmkmmmmmm..",
        "...nmmmmmmmnmmmmmmmmMk..",
        "..nmmmmmmmmmmmmmmmmmmm..",
        "..mmmmmmmmmmmmmmMMMMM...",
        "..mmmmmmmmmmmmmmm.......",
        "..mmmmmmmmmmmmmMM.......",
        "..MmmmmmmmmmmmMM........",
        "...MMMMMMMMMMMM.........",
    ]
    pes = [
        ["...MM.MM...MM.MM........", "...MM.MM...MM.MM........", "........................"],
        ["....MMM.....MMM.........", "...MM.MM...MM.MM........", "........................"],
    ]
    return [contorno(arte([""] + alto + p, 24)) for p in pes]


def impressora():
    quadros = []
    for k in range(2):
        img = vazia(24, 23)
        d = ImageDraw.Draw(img)
        # A folha presa em cima, torta, e a que sai embaixo, que nunca acaba de sair.
        d.polygon([(8, 2 + k), (15, 1 + k), (17, 8), (7, 8)], fill=CORES["w"])
        d.line((10, 4 + k, 14, 4 + k), fill=CORES["g"])
        d.rectangle((2, 8, 21, 15), fill=CORES["e"])
        d.rectangle((2, 14, 21, 15), fill=CORES["E"])
        d.rectangle((5, 11, 15, 12), fill=CORES["G"])
        d.rectangle((6, 12, 14, 15 + k), fill=CORES["w"])
        d.line((8, 14, 12, 14), fill=CORES["g"])
        d.rectangle((18, 10, 19, 11), fill=CORES["r"] if k == 0 else CORES["R"])
        # Os pes.
        a, b = (0, 1) if k == 0 else (1, 0)
        d.rectangle((4, 16, 5, 19 - a), fill=CORES["G"])
        d.rectangle((17, 16, 18, 19 - b), fill=CORES["G"])
        d.rectangle((4, 19 - a, 7, 20 - a), fill=CORES["r"])
        d.rectangle((17, 19 - b, 20, 20 - b), fill=CORES["r"])
        quadros.append(contorno(img))
    return quadros


def fantasma():
    alto = [
        "......ffffff......",
        "....ffffffffff....",
        "...ffffffffffff...",
        "..fffkkffffkkfff..",
        "..fffkkffffkkfff..",
        "..ffffffffffffff..",
        "..fffffffkffffff..",
        "..ffffffkkkfffff..",
        "..fffffffkffffff..",
        "..fffwwwwwwwwfff..",
        "..fffwggwgwgwfff..",
        "..fffwwwwwwwwfff..",
        "..ffffffffffffff..",
        "..FffffffffffffF..",
    ]
    baixo = [
        ["..FFfffFFfffFFfF..", "...FFF..FFF..FF...", ".................."],
        ["..FfFFfffFFfffFF..", "...FF..FFF..FFF...", ".................."],
    ]
    return [contorno(arte([""] + alto + b, 18), (70, 84, 140, 200)) for b in baixo]


def cachorro():
    """Branco e preto, e redondo de tanto ganhar resto de bandeja."""
    alto = [
        "..................K.....",
        "................KKKKw...",
        "...............KKKKKww..",
        "K.............KKKKwkww..",
        "KK..wwwwwwww..KKKwwwwkk.",
        ".KwwwKKKKKwwwwKKwwwwwww.",
        ".wwwKKKKKKKwwwKKwwrrrw..",
        "wwwwKKKKKKKKwwwwwwwww...",
        "KwwwwKKKKKKwwwwrrrr.....",
        "KKwwwwKKKKwwwwwwwy......",
        "KKKwwwwwwwwwwwKKw.......",
        "KKwWWWWWWWWWWWKKw.......",
        ".wWWWWWWWWWWWWWw........",
        "..WWWWWWWWWWWWW.........",
    ]
    pes = [["...KK.ww...KK.ww........", "...KK.ww...KK.ww........"],
           ["..KK...ww.KK...ww.......", "..KK...ww.KK...ww......."]]
    return [contorno(por(vazia(26, 19), arte(alto + p, 24), 1, 1)) for p in pes]


def bug():
    quadros = []
    for k in range(2):
        img = vazia(24, 18)
        d = ImageDraw.Draw(img)
        for i, x in enumerate((6, 11, 16)):
            passo = 1 if (i + k) % 2 else -1
            d.line((x, 12, x + passo, 16), fill=CORES["G"], width=2)
        d.ellipse((2, 3, 17, 14), fill=CORES["v"])
        d.line((3, 9, 16, 9), fill=CORES["V"])
        for x, y in ((6, 6), (11, 5), (8, 11), (13, 11)):
            d.rectangle((x, y, x + 1, y + 1), fill=CORES["V"])
        d.ellipse((14, 5, 21, 13), fill=CORES["G"])
        d.rectangle((18, 7, 19, 9), fill=CORES["w"])
        d.point((19, 8), fill=ESCURO)
        d.line((19, 5, 21, 1 + k), fill=CORES["G"])
        d.line((17, 5, 17, 1 + k), fill=CORES["G"])
        quadros.append(contorno(img))
    return quadros


def dinossauro():
    # Azul: verde ja e o bug.
    alto = [
        "..............bbbbbbb...",
        ".............bbbbbbbbb..",
        ".............bbwkbbbbb..",
        ".............bbbbbbbbb..",
        ".............bbbbwwwww..",
        "............obbbbbbb....",
        "b..........obbbbb.......",
        "bb.......oobbbbbbbb.....",
        "bbb...oobbbbbbbbb.b.....",
        ".bbbbbbbbbbbbbbbb.......",
        "..bbbbbbbbbccccb........",
        "...Bbbbbbbccccc.........",
        ".....Bbbbbbcccb.........",
        "......bbbbbbbb..........",
    ]
    pes = [["......BBB..bbb..........", "......BB....bb..........", "......BBB...bbb........."],
           [".......bbb.BBB..........", ".......bb..BB...........", ".......bbb.............."]]
    return [contorno(arte([""] + alto + p + [""], 24)) for p in pes]


# ---- Duvida: 24 x 24, sem dobrar o pixel ----

def coxinha():
    img = vazia(24, 24)
    d = ImageDraw.Draw(img)
    d.ellipse((4, 8, 19, 21), fill=CORES["d"])
    d.polygon([(11, 1), (12, 1), (18, 12), (5, 12)], fill=CORES["d"])
    d.arc((4, 8, 19, 21), 10, 150, fill=CORES["D"], width=2)
    d.line((9, 9, 7, 13), fill=CORES["l"], width=2)
    for x, y in ((12, 6), (14, 11), (10, 14), (14, 16), (8, 17), (12, 19), (16, 14), (11, 10)):
        d.point((x, y), fill=CORES["D"])
    for x, y in ((11, 8), (9, 16), (13, 13), (11, 17), (12, 4)):
        d.point((x, y), fill=CORES["l"])
    return contorno(img)


def email():
    img = vazia(24, 24)
    d = ImageDraw.Draw(img)
    d.rectangle((2, 7, 19, 19), fill=CORES["w"])
    d.line((2, 19, 19, 19), fill=CORES["W"])
    d.line((2, 7, 10, 14), fill=CORES["g"])
    d.line((19, 7, 11, 14), fill=CORES["g"])
    d.line((2, 19, 8, 13), fill=CORES["W"])
    d.line((19, 19, 13, 13), fill=CORES["W"])
    img = contorno(img)
    d = ImageDraw.Draw(img)
    # Uma nao lida, urgente.
    d.ellipse((14, 2, 22, 10), fill=CORES["r"], outline=ESCURO)
    d.line((18, 4, 18, 6), fill=CORES["w"])
    d.point((18, 8), fill=CORES["w"])
    return img


def coracao():
    img = arte([
        "..rrrr....rrrr..",
        ".rrrrrr..rrrrrr.",
        "rrwwrrrrrrrrrrrr",
        "rrwrrrrrrrrrrrrr",
        "rrwrrrrrrrrrrrrr",
        "rrrrrrrrrrrrrrRr",
        "rrrrrrrrrrrrrrRr",
        ".rrrrrrrrrrrrRr.",
        "..rrrrrrrrrrRr..",
        "...rrrrrrrrRr...",
        "....rrrrrrRr....",
        ".....rrrrRr.....",
        "......rrRr......",
        ".......rr.......",
    ])
    return contorno(por(vazia(24, 24), img, 4, 5))


def icone_do_puxa_saco():
    # Um grande e um pequeno: carinho sem medida.
    img = vazia(24, 24)
    por(img, coracao().crop((3, 4, 21, 20)), 0, 7)
    pequeno = arte([".pp.pp.", "ppppppp", "ppppppp", ".ppppp.", "..ppp..", "...p..."])
    return por(img, contorno(por(vazia(9, 8), pequeno, 1, 1)), 15, 1)


def esferografica():
    """De ponta para cima, que e o que vai na frente: a ponta de metal, o corpo azul, o clipe e o botao."""
    return arte([
        "...k...",
        "...g...",
        "..WgG..",
        "..WgG..",
        ".wWgGG.",
        ".bbbbB.",
        ".bcbbB.",
        ".bcbbB.",
        ".bcbbB.",
        ".bcbbB.",
        ".bcbbB.",
        ".bcbbBW",
        ".bcbbBW",
        ".bcbbBW",
        ".bcbbBW",
        ".bbbbBW",
        ".wWWgWW",
        "..bbB..",
        "..bbB..",
        "..WgG..",
        "..WgG..",
    ])


def caneta():
    return contorno(por(vazia(24, 24), esferografica(), 8, 1))


def icone_da_caneta():
    # Inclinada, como quem escreve.
    deitada = por(vazia(30, 30), esferografica(), 11, 4).rotate(140, Image.NEAREST)
    return contorno(por(vazia(24, 24), deitada.crop((3, 3, 27, 27)), 0, 0))


def aviao():
    img = vazia(24, 24)
    d = ImageDraw.Draw(img)
    d.polygon([(12, 1), (2, 20), (9, 17)], fill=CORES["w"])
    d.polygon([(12, 1), (21, 20), (14, 17)], fill=CORES["w"])
    d.polygon([(12, 1), (9, 17), (11, 22)], fill=CORES["g"])
    d.polygon([(12, 1), (14, 17), (12, 22)], fill=CORES["W"])
    # As linhas do caderno.
    for a, b in (((6, 14), (9, 13)), ((4, 18), (8, 16)), ((15, 13), (18, 14)), ((15, 16), (19, 18))):
        d.line(a + b, fill=CORES["c"])
    return contorno(img)


def boleto():
    img = vazia(24, 24)
    d = ImageDraw.Draw(img)
    d.rectangle((3, 2, 20, 21), fill=CORES["w"])
    d.rectangle((3, 2, 20, 5), fill=CORES["y"])
    d.line((5, 8, 14, 8), fill=CORES["g"])
    d.line((5, 10, 11, 10), fill=CORES["g"])
    for y, linha in enumerate((".rrr", "r...", ".rr.", "...r", "rrr.")):
        for x, letra in enumerate(linha):
            if letra == "r":
                d.point((15 + x, 7 + y), fill=CORES["r"])
    for x in (5, 6, 8, 10, 11, 13, 15, 16, 18):
        d.line((x, 14, x, 19), fill=ESCURO)
    return contorno(img)


def folha_do_tiro(quadros):
    """Os quadros na ordem de PlayerProjectile1.json: 3 x 3, da esquerda para a direita."""
    folha = vazia(72, 72)
    for k, q in enumerate(quadros):
        folha.paste(q, (24 * (k % 3), 24 * (k // 3)))
    return folha


def girando(img, angulos):
    return [img.rotate(a, Image.NEAREST) for a in angulos]


BALANCO = (0, 8, 14, 8, 0, -8, -14, -8, 0)


# ---- Rastro ----

def calco():
    """O papel dobrado em oito, que ficou para tras quando a mesa andou."""
    return [contorno(por(vazia(10, 7), arte(["wwwwwwww", "WWWWWWWW", "wwwwwwww", "WWWWWWWW", "gggggggg"]), 1, 1))]


def sono():
    grande = ["ccccccc", "ccccccc", "....cc.", "...cc..", "..cc...", ".cc....", "ccccccc", "ccccccc"]
    medio = ["ccccc..", "...cc..", "..cc...", ".cc....", "ccccc..", "", "", ""]
    pequeno = ["cccc...", "..c....", ".c.....", "cccc...", "", "", "", ""]
    return [contorno(por(vazia(9, 10), arte(z, 7), 1, 1)) for z in (pequeno, medio, grande)]


def formigas():
    """A fila anda para a direita; a segunda leva um pedaco de folha, e a quarta, um grao."""
    corpo = [
        "..........r.r",
        ".rrr.....rr..",
        "rRrrr.rr.rrkr",
        "rrrrrrrrrrrrr",
        ".rrr.rrrr.rr.",
        "...r..r..r...",
        "..r...r...r..",
    ]
    quadros = []
    for carga in (None, "v", None, "y"):
        q = vazia(15, 13)
        por(q, arte(corpo, 13), 1, 5)
        if carga:
            ImageDraw.Draw(q).rectangle((4, 1, 9, 5), fill=CORES[carga])
        quadros.append(contorno(q))
    return quadros


def bola():
    """Um giro de 72 graus em quatro quadros: com cinco gomos em volta, o quinto quadro e o primeiro."""
    quadros = []
    for k in range(4):
        q = vazia(13, 13)
        d = ImageDraw.Draw(q)
        d.ellipse((1, 1, 11, 11), fill=CORES["w"])
        d.rectangle((5, 5, 7, 7), fill=ESCURO)
        for gomo in range(5):
            a = math.radians(72 * gomo + 18 * k)
            x, y = 6 + 4.6 * math.cos(a), 6 + 4.6 * math.sin(a)
            for px in range(13):
                for py in range(13):
                    if (px - x) ** 2 + (py - y) ** 2 <= 1.3 and q.getpixel((px, py))[3]:
                        q.putpixel((px, py), ESCURO)
        # A sombra fica embaixo, por mais que ela gire.
        for x in range(13):
            for y in range(13):
                if q.getpixel((x, y)) == CORES["w"] and (x - 5) ** 2 + (y - 4) ** 2 > 30:
                    q.putpixel((x, y), CORES["W"])
        quadros.append(contorno(q))
    return quadros


def fogo():
    chamas = [
        ["....r....", "....rr...", "..r.rrr..", "..rrror..", ".rrroorr.", ".rrooyor.", ".rooyyor.", "..royyr..", "...rrr..."],
        ["...r.....", "...rr..r.", "..rrr.rr.", "..rorrrr.", ".rrooror.", ".royoorr.", ".royyoor.", "..ryyor..", "...rrr..."],
        [".....r...", "..r.rr...", "..rrrr...", ".rrorrr..", ".rroorrr.", ".rooyorr.", ".royyyor.", "..royyr..", "...rrr..."],
    ]
    return [arte(c, 9) for c in chamas]


def rgb():
    quadros = []
    for letra in "royvbup":
        cor = CORES[letra]
        q = vazia(8, 6)
        d = ImageDraw.Draw(q)
        d.rectangle((0, 0, 7, 5), fill=cor[:3] + (90,))
        d.rectangle((1, 1, 6, 4), fill=cor[:3] + (200,))
        d.rectangle((2, 2, 5, 3), fill=tuple((c + 510) // 3 for c in cor[:3]) + (240,))
        quadros.append(q)
    return quadros


# ---- Os icones que nao sao a propria arte ----

def tenis(cor, sombra):
    c, s = cor, sombra
    return [
        "." * 24,
        "....%s........" % (c * 4),
        "....%s........" % (c * 5),
        "....%s%s......" % (c * 4, "w" * 2),
        "....%s%s%s...." % (c * 5, "w" * 2, c * 2),
        "....%s%s......" % (c * 8, c * 4),
        "....%s%s......" % (s * 3, c * 11),
        "....%s" % ("w" * 15),
        "....%s" % ("W" * 15),
    ]


def icone_da_mesa():
    # A perna mais curta e a do papel.
    img = vazia(24, 24)
    d = ImageDraw.Draw(img)
    d.rectangle((1, 5, 22, 8), fill=CORES["n"])
    d.line((1, 8, 22, 8), fill=CORES["m"])
    d.rectangle((3, 9, 5, 21), fill=CORES["G"])
    d.rectangle((18, 9, 20, 17), fill=CORES["G"])
    contornada = contorno(img)
    return por(contornada, calco()[0], 14, 17)


def icone_do_sono():
    img = vazia(24, 24)
    p, m, g = sono()
    por(img, p, 1, 14)
    por(img, m, 7, 8)
    return por(img, g, 14, 1)


def icone_do_rgb():
    img = por(vazia(24, 24), contorno(arte(tenis("G", "k"), 24)), 0, 5)
    for k, letra in enumerate("royvbu"):
        ImageDraw.Draw(img).rectangle((3 + 3 * k, 16, 5 + 3 * k, 19), fill=CORES[letra])
    return img


def ampliado(img, vezes=2):
    return img.resize((img.width * vezes, img.height * vezes), Image.NEAREST)


def icone_das_formigas():
    img = vazia(24, 24)
    comum, com_folha = formigas()[:2]
    por(img, com_folha, 0, 0)
    return por(img, comum, 9, 11)


def balao(simbolo, x):
    img = vazia(24, 24)
    d = ImageDraw.Draw(img)
    d.rounded_rectangle((1, 2, 22, 16), 3, fill=CORES["w"])
    d.polygon([(6, 16), (12, 16), (6, 21)], fill=CORES["w"])
    return por(contorno(img), arte(simbolo), x, 5)


SIMBOLO_DA_DESCULPA = ["rr..rr..rr"] * 6 + ["", "rr..rr..rr", "rr..rr..rr"]
SIMBOLO_DA_PERGUNTA = [".bbbb.", "bb..bb", "....bb", "...bb.", "..bb..", "..bb..", "......", "..bb..", "..bb.."]
SIMBOLO_DO_COACH = ["....rr....", "...rggr...", "...gccg...", "...gccg...", "...gggg...", "..rggggr..", ".rrggggrr.",
                    "...oyyo...", "....oo...."]

SIMBOLO_DA_REUNIAO = ["..rgggg..r", "..grgggGr.", "..ggrgGrg.", "..gggrrgg.", "G.ggrrGg.G", "G..rrgg..G", ".Gr.gg..G.",
                      ".rGGGGGG..", "r...GG....", "...GGGG..."]
SIMBOLO_DO_VETERANO = ["...kkkk...", ".kkkkkkkk.", "kkkkkkkkkk", ".kkkkkkkky", "..knnnnk.y", "..nknnkn.y", "..WnnnnW..",
                       "..WWWWWW..", "...WWWW...", "....WW...."]
SIMBOLO_DO_VILAO = ["r........r", "rr......rr", ".rrrrrrrr.", ".rrrrrrrr.", ".rkkrrkkr.", ".rrykkyrr.", ".rrrrrrrr.",
                    ".rkwwwwkr.", "..rkkkkr..", "...rrrr..."]


def gravar(nome, img):
    img.save(os.path.join(SAIDA, nome + ".png"))


def main():
    os.makedirs(SAIDA, exist_ok=True)
    for chave, img in (("cone", cone()), ("pato", pato()), ("tela-azul", tela_azul()),
                       ("cafe", cafe()), ("abacaxi", abacaxi()), ("antena", antena())):
        gravar(chave, img)
        gravar(chave + "-icone", no_icone(img))
    for chave, quadros in (("capivara", capivara()), ("impressora", impressora()), ("fantasma", fantasma()),
                           ("cachorro", cachorro()), ("bug", bug()), ("dinossauro", dinossauro())):
        gravar(chave, lado_a_lado(quadros))
        gravar(chave + "-icone", no_icone(quadros[0]))
    for chave, img, giros in (("coxinha", coxinha(), BALANCO), ("email", email(), BALANCO), ("puxa-saco", coracao(), BALANCO),
                              ("caneta", caneta(), BALANCO), ("aviao", aviao(), BALANCO), ("boleto", boleto(), BALANCO)):
        gravar(chave, folha_do_tiro(girando(img, giros)))
        gravar(chave + "-icone", {"puxa-saco": icone_do_puxa_saco, "caneta": icone_da_caneta}.get(chave, lambda: img)())
    for chave, quadros, icone in (("mesa-bamba", calco(), icone_da_mesa()), ("sono", sono(), icone_do_sono()),
                                  ("rgb", rgb(), icone_do_rgb()),
                                  ("formigas", formigas(), icone_das_formigas()),
                                  ("bola", bola(), no_icone(ampliado(bola()[0].crop((1, 1, 12, 12))))),
                                  ("fogo", fogo(), no_icone(ampliado(contorno(por(vazia(11, 11), fogo()[0], 1, 1)))))):
        gravar(chave, lado_a_lado(quadros))
        gravar(chave + "-icone", icone)
    for chave, simbolo, x in (("desculpas", SIMBOLO_DA_DESCULPA, 7), ("cai-na-prova", SIMBOLO_DA_PERGUNTA, 9),
                              ("coach", SIMBOLO_DO_COACH, 7), ("reuniao", SIMBOLO_DA_REUNIAO, 7),
                              ("veterano", SIMBOLO_DO_VETERANO, 7), ("vilao", SIMBOLO_DO_VILAO, 7)):
        gravar(chave + "-icone", balao(simbolo, x))


if __name__ == "__main__":
    main()
