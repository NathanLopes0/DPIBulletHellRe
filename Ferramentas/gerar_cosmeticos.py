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
    # As penas e as pernas da siriema.
    "q": (150, 124, 96, 255), "Q": (108, 86, 68, 255), "s": (238, 124, 104, 255), "S": (190, 88, 78, 255),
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


LETRAS = {
    "2": ["xxx", "..x", "xxx", "x..", "xxx"], "3": ["xxx", "..x", ".xx", "..x", "xxx"], "4": ["x.x", "x.x", "xxx", "..x", "..x"],
    "R": ["xxx", "x.x", "xx.", "x.x", "x.x"], "U": ["x.x", "x.x", "x.x", "x.x", "xxx"],
    "t": ["x.", "xx", "x.", "x.", "xx"], ",": [".", ".", ".", "x", "x"],
}


def escrito(texto, cor, vezes=1):
    """O texto em letras de cinco pixels de altura (vezes 'vezes'), com um pixel entre elas."""
    letras = [ampliado(arte([l.replace("x", cor) for l in LETRAS[c]]), vezes) for c in texto]
    img = vazia(sum(l.width for l in letras) + len(letras) - 1, 5 * vezes)
    x = 0
    for l in letras:
        por(img, l, x, 0)
        x += l.width + 1
    return img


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


def bandeja():
    """O prato do dia, com o copo de suco: visto de frente, tudo em pe na borda."""
    img = vazia(32, 18)
    d = ImageDraw.Draw(img)
    d.rectangle((23, 5, 27, 12), fill=CORES["y"])
    d.line((23, 5, 23, 12), fill=CORES["w"])
    d.line((23, 4, 27, 4), fill=CORES["W"])
    d.pieslice((4, 4, 15, 19), 180, 360, fill=CORES["w"])
    d.pieslice((10, 6, 20, 19), 180, 360, fill=CORES["M"])
    for x, y in ((12, 9), (15, 8), (17, 10), (14, 11), (18, 12)):
        d.point((x, y), fill=CORES["n"])
    d.ellipse((7, 1, 14, 6), fill=CORES["d"])
    d.line((8, 6, 13, 6), fill=CORES["D"])
    d.rectangle((2, 13, 29, 14), fill=CORES["g"])
    d.rectangle((4, 15, 27, 16), fill=CORES["G"])
    return contorno(img)


def palha():
    img = vazia(32, 17)
    d = ImageDraw.Draw(img)
    d.rounded_rectangle((9, 1, 22, 13), 3, fill=CORES["l"])
    d.ellipse((1, 9, 30, 15), fill=CORES["l"])
    d.arc((1, 9, 30, 15), 0, 180, fill=CORES["d"])
    for y in range(2, 9):
        for x in range(10, 22):
            if (x + 2 * y) % 5 == 0:
                d.point((x, y), fill=CORES["d"])
    d.rectangle((9, 8, 22, 10), fill=CORES["r"])
    d.line((9, 10, 22, 10), fill=CORES["R"])
    # O desfiado da aba.
    for x in (3, 28):
        d.point((x, 9), fill=CORES["d"])
    return contorno(img)


def livros():
    img = vazia(32, 25)
    d = ImageDraw.Draw(img)
    for y, x0, x1, capa, lombada in ((1, 8, 23, "u", "k"), (6, 5, 24, "v", "V"), (11, 8, 27, "r", "R"), (17, 5, 26, "b", "B")):
        alto = 5 if y == 17 else 4
        d.rectangle((x0, y, x1, y + alto), fill=CORES[capa])
        d.rectangle((x0 + 4, y + 1, x1, y + alto - 1), fill=CORES["e"])
        d.line((x0 + 4, y + 2, x1, y + 2), fill=CORES["E"])
        d.line((x0 + 1, y + 1, x0 + 1, y + alto - 1), fill=CORES["y" if lombada != "k" else "p"])
    # O marcador, na pagina 4.
    d.line((25, 13, 25, 17), fill=CORES["y"])
    return contorno(img)


def guarda_chuva():
    img = vazia(32, 27)
    d = ImageDraw.Draw(img)
    d.pieslice((1, 2, 30, 27), 180, 360, fill=CORES["r"])
    d.pieslice((7, 2, 24, 27), 180, 360, fill=CORES["w"])
    d.pieslice((12, 2, 19, 27), 180, 360, fill=CORES["r"])
    # As pontas da armacao.
    for x in (4, 10, 16, 21, 27):
        d.ellipse((x - 2, 13, x + 2, 16), fill=(0, 0, 0, 0))
    d.line((15, 0, 15, 2), fill=CORES["G"])
    d.rectangle((15, 13, 16, 25), fill=CORES["G"])
    img = contorno(img)
    d = ImageDraw.Draw(img)
    for x, y in ((3, 19), (8, 22), (23, 20), (28, 18), (27, 24), (4, 25)):
        d.line((x, y, x, y + 1), fill=CORES["c"])
    return img


def lata():
    """A do recorde: 3,4 toneladas, com a escada para chegar na tampa e a bandeira de Minas em cima."""
    img = vazia(32, 35)
    d = ImageDraw.Draw(img)
    d.line((17, 1, 17, 9), fill=CORES["g"])
    por(img, arte(["wwwwwwwww", "wwwwrwwww", "wwwrrrwww", "wwrrrrrww", "wrrrrrrrw", "wwwwwwwww"]), 18, 1)
    d.rectangle((5, 10, 29, 33), fill=CORES["e"])
    d.rectangle((5, 19, 29, 30), fill=CORES["r"])
    d.line((29, 10, 29, 33), fill=CORES["E"])
    d.line((29, 19, 29, 30), fill=CORES["R"])
    d.line((5, 32, 29, 32), fill=CORES["W"])
    d.line((5, 33, 29, 33), fill=CORES["g"])
    # A vaquinha do rotulo.
    por(img, arte(["k......k", "kwwwwwwk", ".wkwwkw.", ".wwwwww.", ".wppppw.", "..pppp.."]), 14, 12)
    por(img, escrito("3,4t", "w", 2), 8, 20)
    d.rectangle((4, 8, 30, 10), fill=CORES["d"])
    d.line((6, 8, 28, 8), fill=CORES["l"])
    for x, y in ((9, 14), (10, 12), (24, 13), (26, 16), (27, 12)):
        d.line((x, 10, x, y), fill=CORES["d"])
    escada = vazia(7, 27)
    d = ImageDraw.Draw(escada)
    for y in range(3, 26, 4):
        d.line((2, y, 4, y), fill=CORES["n"])
    d.line((1, 1, 1, 25), fill=CORES["n"])
    d.line((5, 1, 5, 25), fill=CORES["m"])
    return por(contorno(img), contorno(escada), 0, 8)


def ninho():
    img = vazia(32, 22)
    d = ImageDraw.Draw(img)
    for x, alto in ((7, 5), (15, 2), (23, 5)):
        d.ellipse((x - 3, alto, x + 3, alto + 8), fill=CORES["y"])
        d.point((x - 1, alto + 3), fill=ESCURO)
        d.point((x + 2, alto + 3), fill=ESCURO)
        # De bico aberto: a fila tambem e deles.
        d.polygon([(x - 1, alto + 5), (x + 2, alto + 5), (x, alto + 7)], fill=CORES["o"])
    d.pieslice((2, 4, 29, 20), 0, 180, fill=CORES["m"])
    for x, y, a, b in ((3, 13, 11, 16), (9, 12, 18, 17), (16, 12, 25, 15), (6, 18, 16, 14), (17, 18, 27, 13), (11, 19, 20, 18)):
        d.line((x, y, a, b), fill=CORES["n"])
    for x, y, a, b in ((5, 15, 13, 18), (14, 13, 22, 18), (20, 13, 28, 14)):
        d.line((x, y, a, b), fill=CORES["M"])
    d.line((1, 11, 4, 13), fill=CORES["n"])
    d.line((30, 10, 27, 13), fill=CORES["n"])
    return contorno(img)


def pilastras():
    """As da entrada do campus: Estudar, Saber, Agir, Vencer. As iniciais sao as do nome antigo dela, ESAV."""
    img = vazia(32, 31)
    d = ImageDraw.Draw(img)
    letras = (["yyy", "y..", "yy.", "y..", "yyy"], ["yyy", "y..", "yyy", "..y", "yyy"],
              [".y.", "y.y", "yyy", "y.y", "y.y"], ["y.y", "y.y", "y.y", "y.y", ".y."])
    for k, letra in enumerate(letras):
        x = 1 + 8 * k
        d.rectangle((x, 1, x + 5, 2), fill=CORES["w"])
        d.rectangle((x, 3, x + 5, 25), fill=CORES["e"])
        d.line((x + 5, 3, x + 5, 25), fill=CORES["E"])
        d.line((x, 4, x + 5, 4), fill=CORES["E"])
        d.rectangle((x, 9, x + 4, 15), fill=CORES["B"])
        por(img, arte(letra), x + 1, 10)
    d.rectangle((1, 26, 30, 27), fill=CORES["v"])
    d.rectangle((1, 28, 30, 29), fill=CORES["V"])
    return contorno(img)


def pipoca():
    """O balde do CineCom, com duas que pularam."""
    img = vazia(32, 29)
    d = ImageDraw.Draw(img)
    for x, y, r in ((9, 9, 3), (22, 9, 3), (13, 6, 3), (18, 6, 3), (15, 9, 3), (16, 3, 2), (7, 11, 2), (24, 11, 2)):
        d.ellipse((x - r, y - r, x + r, y + r), fill=CORES["w"])
    d.rectangle((6, 10, 24, 12), fill=CORES["w"])
    for x, y in ((9, 10), (14, 7), (19, 7), (22, 10), (16, 4), (16, 10), (12, 9), (7, 11)):
        d.line((x, y, x + 1, y), fill=CORES["y"])
        d.point((x + 1, y + 1), fill=CORES["l"])
    # As listras fecham para baixo com o balde.
    for y in range(12, 28):
        a, b = 5.5 + (y - 12) / 6, 25.5 - (y - 12) / 6
        for x in range(int(a), int(b) + 1):
            d.point((x, y), fill=CORES["rw"[int((x - a) / (b - a + 0.01) * 7) % 2]])
    d.line((5, 12, 25, 12), fill=CORES["W"])
    for x, y in ((3, 5), (28, 3)):
        d.rectangle((x - 1, y, x + 1, y + 1), fill=CORES["w"])
        d.point((x, y - 1), fill=CORES["w"])
        d.point((x, y + 1), fill=CORES["y"])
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


def siriema():
    """Topete em leque, bico vermelho e perna que nao acaba. A cabeca vai para a frente a cada passo."""
    cabeca = [
        "......................q..q..",
        "....................q.q.q...",
        ".....................qqq....",
        "..................EEEEqq....",
        ".................EEwwEErr...",
        ".................EEEkEErrrr.",
        ".................EEEEEE...r.",
        "..................eEEee.....",
        "..................eEE.......",
        ".................eEE........",
    ]
    corpo = [
        ".................eEE........",
        "................eEEE........",
        ".......qqqqqqqq.eEEE........",
        ".....qqqqqqqqqqqeEEe........",
        "..QQqqqQqqqqqqqqeeee........",
        ".KQQQQqqQQqqqqqeeee.........",
        "wKKQQQQkwkwkwQeeee..........",
        "wwKK.....eeeeeeee...........",
        ".ww........eeee.............",
    ]
    pes = [["...........S..s.............", "...........S..s.............", "...........S..s.............",
            "..........S...s.............", "...........S...s............", "...........S...s............",
            "...........SS..ss..........."],
           ["...........S..s.............", "...........S...s............", "..........S....s............",
            ".........S......s...........", ".........S.....s............", "........S......s............",
            "........SS.....ss..........."]]
    return [contorno(por(por(vazia(30, 28), arte(corpo + p), 1, 11), arte(cabeca), 1 + k, 1)) for k, p in enumerate(pes)]


def icone_da_siriema():
    """So a cabeca, no meio do grito."""
    return contorno(arte([
        "",
        "............q....q......",
        ".........q...q...q..q...",
        "..........q..qq.qq.q....",
        "......q....q..q.q.qq....",
        ".......qq..qq.qqqqq.....",
        ".........EEEqqqqqq......",
        "......EEEEEEEEEqqq......",
        "....EEEEEwwwwwEEE.......",
        "...EEEEEwwkkkwEErrrr....",
        "...EEEEEEkkwkEErrrrrrr..",
        "...EEEEEEEkkkEErRrrrrrr.",
        "...EEEEEEEEEEEEERRR.rrr.",
        "...eEEEEEEEEEEEERR...r..",
        "...eeEEEEEEEEEEE........",
        "...eeEEEEEEEEEE.........",
        "...eeEEEEEEEE...........",
        "..eeEEEEEEE.............",
        "..eeEEEEEE..............",
        "..eeEEEEEE..............",
        ".eeeEEEEEE..............",
        ".eeEEEEEEEE.............",
        ".eeEEEEEEEE.............",
        "eeeEEEEEEEEE............",
    ], 24))


def frango():
    """Uma coxa assada, com osso e tudo, que vem andando ate voce."""
    alto = [
        "ww.ww...................",
        "wwwww...................",
        ".wwww....ddddd..........",
        "wwwwww.ddllldddd........",
        "ww..wwdlllddddddd.......",
        ".....dllddddddddddd.....",
        ".....dldddddkddkddd.....",
        ".....dddddddkddkdddd....",
        ".....Ddddddddddddddd....",
        "......Dddddddkkddddd....",
        "......DDdddddddddddD....",
        ".......DDddddddddDD.....",
        ".........DDDDDDDD.......",
    ]
    pes = [["..........oo..oo........", "..........oo..oo........", "..........ooo.ooo......."],
           [".........oo....oo.......", "........oo......oo......", "........ooo.....ooo....."]]
    return [contorno(por(vazia(26, 18), arte(alto + p, 24), 1, 1)) for p in pes]


def cigarra():
    quadros = []
    for k in range(2):
        img = vazia(28, 19)
        d = ImageDraw.Draw(img)
        for i, x in enumerate((11, 15, 19)):
            passo = 1 if (i + k) % 2 else -1
            d.line((x, 12, x + passo, 16), fill=CORES["M"], width=2)
        # O corpo em aneis, o peito, a cabeca larga e o olho vermelho.
        d.ellipse((5, 7, 19, 14), fill=CORES["v"])
        for x in (8, 11, 14):
            d.line((x, 8, x, 13), fill=CORES["V"])
        d.ellipse((14, 4, 23, 14), fill=CORES["V"])
        d.rectangle((21, 6, 24, 11), fill=CORES["v"])
        d.ellipse((21, 4, 25, 8), fill=CORES["r"])
        d.point((23, 5), fill=CORES["w"])
        d.line((25, 3, 26, 1 + k), fill=CORES["G"])
        img = contorno(img)
        # As asas de vidro, que vibram quando ela canta.
        asa = vazia(28, 19)
        d = ImageDraw.Draw(asa)
        d.polygon([(18, 5), (3, 2 + 2 * k), (0, 6 + 2 * k), (2, 9 + k), (15, 9)], fill=(214, 236, 255, 165))
        for a, b in (((17, 6), (2, 5 + 2 * k)), ((14, 8), (3, 8 + k)), ((10, 4 + k), (9, 9))):
            d.line(a + b, fill=(120, 150, 190, 255))
        quadros.append(por(img, contorno(asa), 0, 0))
    return quadros


def vaca():
    alto = [
        ".....................E...E..",
        ".....................EwwwE..",
        "....................pwKKwwp.",
        "...wwwwwKKKKwwwwwwwwwwKwkw..",
        "..wwwwwKKKKKKwwwwwwwwwwwww..",
        "..wKKwwKKKKKKwwwKKKwwwwwwww.",
        ".wwKKKwwKKKKwwwKKKKwwwppppp.",
        ".wwKKKKwwwwwwwwKKKKKwwpkpkp.",
        ".wwwKKKwwwwwwwwwKKKww.ppppp.",
        ".w.wwwwwwwwwwwwwwwwww.......",
        ".K.wwwwwwwwwwwwwwwwyy.......",
        ".K.WWWppppWWWWWWWWW.........",
        "....W.pppp......WW..........",
    ]
    pes = [["...ww..p.p..ww..ww..ww......", "...ww.......ww..ww..ww......", "...KK.......KK..KK..KK......"],
           ["....ww.p.p.ww....wwww.......", "...ww......ww....ww.ww......", "...KK......KK....KK.KK......"]]
    return [contorno(por(vazia(30, 18), arte(alto + p, 28), 1, 1)) for p in pes]


def trem():
    """A maria-fumaca, com um vagao de lenha; a fumaca e as rodas trocam de quadro."""
    quadros = []
    for k in range(2):
        img = vazia(44, 25)
        d = ImageDraw.Draw(img)
        # O vagao.
        d.rectangle((1, 12, 13, 19), fill=CORES["M"])
        for x in (2, 6, 10):
            d.ellipse((x, 9, x + 3, 12), fill=CORES["n"])
        d.line((14, 18, 16, 18), fill=CORES["G"])
        # A cabine, a caldeira e a chamine.
        d.rectangle((17, 7, 25, 19), fill=CORES["R"])
        d.rectangle((16, 5, 26, 7), fill=CORES["K"])
        d.rectangle((19, 9, 23, 13), fill=CORES["c"])
        d.rectangle((26, 11, 38, 19), fill=CORES["G"])
        d.line((26, 12, 38, 12), fill=CORES["g"])
        d.rectangle((29, 11, 30, 19), fill=CORES["y"])
        d.rectangle((33, 6, 36, 10), fill=CORES["K"])
        d.rectangle((32, 5, 37, 6), fill=CORES["G"])
        d.rectangle((38, 13, 39, 15), fill=CORES["y"])
        d.polygon([(39, 17), (42, 21), (38, 21)], fill=CORES["r"])
        d.rectangle((2, 19, 38, 20), fill=CORES["K"])
        for x in (3, 9, 18, 24, 30, 35):
            d.ellipse((x, 18, x + 4, 22), fill=CORES["r"], outline=ESCURO)
            d.point((x + 2, 19 if k else 21), fill=CORES["w"])
        img = contorno(img)
        d = ImageDraw.Draw(img)
        for x, y, r in (((34, 3, 1), (30, 2, 2), (25, 1, 1)) if k == 0 else ((33, 2, 2), (28, 1, 1), (23, 2, 1))):
            d.ellipse((x - r, y - r, x + r, y + r), fill=CORES["f"])
        quadros.append(img)
    return quadros


def onibus():
    """O Capivarao, pela foto da UFV: branco, de para-choque azul, com as faixas coloridas atras e a capivara
    no circulo. A do volante e invencao nossa."""
    vidro, tijolo, ouro = (78, 98, 136, 255), (232, 82, 48, 255), (246, 186, 60, 255)
    azul, claro = CORES["b"], CORES["c"]
    quadros = []
    for k in range(2):
        img = vazia(52, 26)
        d = ImageDraw.Draw(img)
        # Tudo balanca, menos as rodas.
        y = 1 - k
        # O ar condicionado e a lataria, inclinada na frente.
        d.rectangle((9, 1 + y, 20, 2 + y), fill=CORES["W"])
        d.polygon([(2, 3 + y), (45, 3 + y), (48, 6 + y), (50, 13 + y), (50, 20 + y), (1, 20 + y), (1, 4 + y)], fill=CORES["w"])
        # As faixas: arcos na lataria, e em pe na beirada do teto.
        arcos = (claro, azul, ouro, azul, tijolo, claro, azul, tijolo, ouro)
        for px in range(1, 34):
            for py in range(13, 21):
                n = int((30.5 - math.hypot(px - 1, py - 24)) // 3)
                if n >= 0:
                    d.point((px, py + y), fill=arcos[n])
        for n, cor in enumerate((ouro, azul, tijolo, azul, claro, tijolo, azul, claro, ouro)):
            d.rectangle((2 + 3 * n, 4 + y, 4 + 3 * n, 5 + y), fill=cor)
        # As janelas, com a turma e quem dirige.
        d.rectangle((1, 6 + y, 40, 12 + y), fill=CORES["K"])
        for x, pele, cabelo in ((3, "n", "k"), (10, "M", "k"), (17, "e", "o"), (24, "n", "M")):
            d.rectangle((x, 7 + y, x + 5, 11 + y), fill=vidro)
            d.rectangle((x + 1, 8 + y, x + 4, 11 + y), fill=CORES[pele])
            d.line((x + 1, 8 + y, x + 4, 8 + y), fill=CORES[cabelo])
            d.line((x + 1, 8 + y, x + 1, 10 + y), fill=CORES[cabelo])
            d.point([(x + 2, 10 + y), (x + 4, 10 + y)], fill=ESCURO)
        d.rectangle((32, 7 + y, 38, 12 + y), fill=claro)
        por(img, arte([".m....", "mmmmm.", "mmkmmm", "mmmmmm", "mmmmM."]), 32, 8 + y)
        d.polygon([(43, 5 + y), (47, 5 + y), (49, 12 + y), (43, 12 + y)], fill=claro)
        d.line((45, 6 + y, 46, 9 + y), fill=CORES["w"])
        # O nome vira um rabisco: quando ele anda para a esquerda, a arte sai espelhada.
        d.rounded_rectangle((23, 13 + y, 34, 17 + y), 1, fill=tijolo)
        por(img, arte(["w.ww.www.w", "wwww.w.www", "ww.www.w.w"]), 24, 14 + y)
        por(img, arte(["..YYYYY..", ".YwwwwwY.", "YwwwwmwwY", "YwwmmmmmY", "YwmmmkmmY", "YmmmmmmmY", "YmmmmmMMY", ".YmmmmwY.",
                       "..YYYYY.."]), 14, 12 + y)
        d.polygon([(43, 18 + y), (50, 16 + y), (50, 20 + y), (43, 20 + y)], fill=azul)
        d.rectangle((48, 14 + y, 49, 15 + y), fill=CORES["y"])
        for x in (5, 35):
            d.pieslice((x - 1, 15 + y, x + 8, 24 + y), 180, 360, fill=ESCURO)
            d.ellipse((x, 17, x + 7, 24), fill=CORES["K"])
            d.rectangle((x + 2, 19, x + 5, 22), fill=CORES["W"])
            d.point([(x + (2 if k else 5), 19), (x + (5 if k else 2), 22)], fill=CORES["G"])
        quadros.append(contorno(img))
    return quadros


def piscina():
    """A do DCE, de azulejo, com o trampolim, a boia e os pezinhos dela."""
    quadros = []
    for k in range(2):
        img = vazia(44, 27)
        d = ImageDraw.Draw(img)
        d.rectangle((3, 12, 40, 20), fill=CORES["c"])
        d.rectangle((3, 19, 40, 20), fill=CORES["b"])
        for x in range(3, 41, 4):
            d.line((x, 15, x, 18), fill=CORES["w"])
        d.line((3, 17, 40, 17), fill=CORES["w"])
        d.rectangle((2, 10, 41, 13), fill=CORES["b"])
        for x in range(3, 40, 6):
            d.line((x + 2 * k, 11, x + 2 + 2 * k, 11), fill=CORES["c"])
        d.rectangle((1, 13, 42, 14), fill=CORES["w"])
        # O trampolim.
        d.rectangle((2, 4, 4, 12), fill=CORES["g"])
        d.rectangle((1, 3, 12, 4), fill=CORES["w"])
        # Uma cabeca de oculos escuros na boia de pato.
        y = k
        d.ellipse((18, 7 + y, 32, 12 + y), fill=CORES["y"])
        d.rectangle((30, 3 + y, 34, 8 + y), fill=CORES["y"])
        d.rectangle((35, 5 + y, 36, 6 + y), fill=CORES["o"])
        d.point((33, 4 + y), fill=ESCURO)
        d.ellipse((21, 2 + y, 27, 9 + y), fill=CORES["n"])
        d.rectangle((21, 1 + y, 27, 3 + y), fill=CORES["M"])
        d.rectangle((22, 5 + y, 28, 6 + y), fill=ESCURO)
        d.rectangle((2, 12, 41, 12), fill=CORES["b"])
        a, b = (0, 1) if k == 0 else (1, 0)
        for x, levanta in ((8, a), (31, b)):
            d.rectangle((x, 21, x + 1, 24 - levanta), fill=CORES["n"])
            d.rectangle((x, 24 - levanta, x + 4, 25 - levanta), fill=CORES["r"])
        quadros.append(contorno(img))
    return quadros


def mapa():
    """Quem acabou de chegar, atras de um mapa aberto, procurando para os dois lados."""
    quadros = []
    for k in range(2):
        img = vazia(28, 27)
        d = ImageDraw.Draw(img)
        a, b = (0, 1) if k == 0 else (1, 0)
        for x, levanta in ((9, a), (16, b)):
            d.rectangle((x, 20, x + 2, 23 - levanta), fill=CORES["B"])
            d.rectangle((x, 24 - levanta, x + 3, 25 - levanta), fill=CORES["w"])
        d.rounded_rectangle((8, 2, 19, 12), 2, fill=CORES["n"])
        d.rectangle((8, 1, 19, 4), fill=CORES["y"])
        d.rectangle((17, 4, 22, 5), fill=CORES["Y"])
        for x in (12, 17):
            d.rectangle((x, 6, x + 1, 8), fill=CORES["w"])
            d.point((x + 1 - k, 7), fill=ESCURO)
        # As dobras, o gramado, a lagoa e o caminho ate o X.
        for n in range(4):
            x, y = 2 + 6 * n, 10 + n % 2
            d.rectangle((x, y, x + 5, y + 10), fill=CORES["we"[n % 2]])
        d.ellipse((4, 13, 8, 16), fill=CORES["v"])
        d.ellipse((18, 15, 23, 19), fill=CORES["c"])
        for x, y in ((5, 18), (8, 17), (10, 18), (13, 17), (14, 15), (16, 14)):
            d.line((x, y, x + 1, y), fill=CORES["r"])
        por(img, arte(["r.r", ".r.", "r.r"]), 19, 11)
        d.rectangle((1, 14, 2, 16), fill=CORES["n"])
        d.rectangle((25, 14, 26, 16), fill=CORES["n"])
        quadros.append(contorno(img))
    return quadros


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


def pao_de_queijo():
    img = vazia(24, 24)
    d = ImageDraw.Draw(img)
    d.ellipse((2, 5, 21, 20), fill=CORES["l"])
    d.chord((2, 5, 21, 20), 20, 160, fill=CORES["d"])
    d.ellipse((4, 6, 17, 14), fill=(255, 224, 150, 255))
    for x, y in ((7, 8), (12, 7), (15, 11), (9, 12), (5, 13), (17, 14), (12, 15)):
        d.rectangle((x, y, x + 1, y), fill=CORES["d"])
    d.line((8, 17, 10, 18), fill=CORES["D"])
    d.line((14, 18, 17, 17), fill=CORES["D"])
    return contorno(img)


def laranja():
    img = vazia(24, 24)
    d = ImageDraw.Draw(img)
    d.ellipse((3, 4, 20, 21), fill=CORES["o"])
    d.ellipse((5, 6, 18, 19), fill=(255, 236, 190, 255))
    d.ellipse((6, 7, 17, 18), fill=CORES["y"])
    for a in range(0, 180, 45):
        x, y = 6 * math.cos(math.radians(a + 20)), 6 * math.sin(math.radians(a + 20))
        d.line((11.5 - x, 12.5 - y, 11.5 + x, 12.5 + y), fill=(255, 236, 190, 255))
    d.rectangle((11, 1, 12, 3), fill=CORES["V"])
    d.polygon([(13, 3), (18, 1), (16, 4)], fill=CORES["v"])
    return contorno(img)


def suco():
    img = vazia(24, 24)
    d = ImageDraw.Draw(img)
    d.line((14, 1, 12, 8), fill=CORES["r"], width=2)
    d.polygon([(4, 5), (19, 5), (17, 21), (6, 21)], fill=CORES["f"])
    d.polygon([(5, 9), (18, 9), (17, 21), (6, 21)], fill=CORES["y"])
    d.line((5, 9, 18, 9), fill=(255, 240, 160, 255))
    d.line((7, 11, 8, 18), fill=CORES["w"])
    d.line((16, 11, 15, 20), fill=CORES["Y"])
    return contorno(img)


def carteirinha():
    img = vazia(24, 24)
    d = ImageDraw.Draw(img)
    d.rounded_rectangle((1, 5, 22, 19), 2, fill=CORES["w"])
    d.rectangle((1, 6, 22, 8), fill=CORES["R"])
    d.rectangle((3, 10, 8, 16), fill=CORES["c"])
    d.rectangle((5, 11, 6, 13), fill=CORES["n"])
    d.rectangle((4, 14, 7, 16), fill=CORES["b"])
    d.line((10, 10, 19, 10), fill=CORES["g"])
    d.line((10, 12, 16, 12), fill=CORES["g"])
    # O saldo, no vermelho.
    por(img, arte(["rrr.rrr", "r.r...r", "r.r..r.", "rrr..r."]), 13, 14)
    return contorno(img)


def queijo():
    """Um queijo inteiro menos uma fatia."""
    img = vazia(24, 24)
    d = ImageDraw.Draw(img)
    topo, casca, dentro = (255, 246, 208, 255), (238, 206, 124, 255), (255, 252, 238, 255)
    d.ellipse((1, 11, 22, 21), fill=casca)
    d.rectangle((1, 9, 22, 16), fill=casca)
    d.ellipse((1, 4, 22, 14), fill=topo)
    d.arc((1, 4, 22, 14), 0, 180, fill=CORES["l"])
    # O vao: as duas paredes de dentro.
    d.polygon([(11, 9), (22, 9), (23, 22), (15, 22)], fill=(0, 0, 0, 0))
    d.polygon([(11, 9), (15, 14), (15, 21), (11, 16)], fill=dentro)
    d.polygon([(11, 9), (22, 9), (22, 15), (11, 16)], fill=CORES["e"])
    for x, y in ((14, 11), (18, 12), (13, 15), (5, 8), (8, 11)):
        d.point((x, y), fill=CORES["E"])
    return contorno(img)


def colher():
    """De lado, cheia, com o fio que ainda nao caiu."""
    return contorno(por(vazia(24, 24), arte([
        "....................WW",
        "...................WWg",
        "..................WWg.",
        ".................WWg..",
        "................WWg...",
        "...............WWg....",
        "....dddd......WWg.....",
        "..ddlldddd...WWg......",
        ".dlllddddddWWWg.......",
        "ddllddddddddWg........",
        "dddddddddddDWg........",
        "WdddddddddDDg.........",
        "WWdddDDDDDWWg.........",
        ".WWWWdWWWWWg..........",
        "..gWWdWWWgg...........",
        "....gdggg.............",
        ".....d................",
        ".....d................",
        "......................",
        ".....d................",
    ]), 1, 2))


def vaga():
    """Um bilhete dourado, com o "1" da vaga que sobrou."""
    img = vazia(24, 24)
    d = ImageDraw.Draw(img)
    d.rectangle((1, 6, 22, 18), fill=CORES["y"])
    d.rectangle((3, 8, 20, 16), outline=CORES["Y"])
    for x in (1, 22):
        d.ellipse((x - 2, 10, x + 2, 14), fill=(0, 0, 0, 0))
    por(img, arte([".rr.", "rrr.", ".rr.", ".rr.", "rrrr"]), 10, 10)
    d.line((6, 10, 7, 10), fill=CORES["w"])
    img = contorno(img)
    d = ImageDraw.Draw(img)
    for x, y in ((4, 3), (19, 21)):
        d.line((x - 2, y, x + 2, y), fill=CORES["w"])
        d.line((x, y - 2, x, y + 2), fill=CORES["w"])
    return img


def pastel():
    """O da feira: retangular, fechado a garfo, com as bolhas da fritura e uma mordida."""
    img = vazia(24, 24)
    d = ImageDraw.Draw(img)
    d.rectangle((1, 5, 22, 19), fill=CORES["d"])
    for x in range(1, 23, 2):
        d.line((x, 5, x, 6), fill=CORES["D"])
        d.line((x, 18, x, 19), fill=CORES["D"])
    for y in range(6, 19, 2):
        d.line((1, y, 2, y), fill=CORES["D"])
        d.line((21, y, 22, y), fill=CORES["D"])
    d.rounded_rectangle((4, 8, 19, 16), 3, fill=CORES["l"])
    for caixa in ((5, 9, 9, 12), (8, 13, 11, 15), (12, 12, 17, 15)):
        d.ellipse(caixa, fill=(255, 224, 150, 255))
        d.line((caixa[0] + 1, caixa[3], caixa[2] - 1, caixa[3]), fill=CORES["d"])
    # A mordida mostra o queijo.
    for sobra, cor in ((1, CORES["y"]), (0, (0, 0, 0, 0))):
        for x, y, r in ((22, 5, 4), (18, 4, 3), (23, 10, 3)):
            d.ellipse((x - r - sobra, y - r - sobra, x + r + sobra, y + r + sobra), fill=cor)
    d.rectangle((0, 0, 23, 4), fill=(0, 0, 0, 0))
    d.line((23, 0, 23, 23), fill=(0, 0, 0, 0))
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


def barro():
    """Uma pegada de cada pe."""
    pe = ["mmm.", "mmmm", "mMmm", "mmmm", ".mm.", "....", "mmm.", "mMm."]
    quadros = []
    for k in range(2):
        q = vazia(10, 10)
        por(q, arte([l[::-1] for l in pe] if k else pe), 5 * k + (0 if k else 1), 1)
        quadros.append(q)
    return quadros


def molhadas():
    """Um pe descalco, o outro e uma poca."""
    pe = [".c.c..", "c.c.c.", "......", ".cccc.", ".ccccc", "..cccc", "..ccc.", ".cccc.", ".cwcc.", "..cc.."]
    poca = [".......", ".......", "..ccc..", ".cwcccc", "ccccccc", ".ccccc.", "...c...", ".......", ".....c."]
    return [por(vazia(9, 12), arte(linhas), 1, 1) for linhas in (pe, [l[::-1] for l in pe], poca)]


def copinho():
    return [contorno(por(vazia(11, 12), arte([".wwwwwww.", ".wMMMMMw.", ".wwwwwww.", "..wwwwW..", "..wwwwW..", "..wwwwW..",
                                              "...wwW...", "...WWW..."]), 1, 2)),
            contorno(por(vazia(11, 12), arte([".........", ".........", ".........", "wwWW.....", "wwwwWWW..", "MwwwwwW..",
                                              "wwwwWWWMM", "wwWW.MMM."]), 1, 2))]


def neblina():
    quadros = []
    for bolhas in (((1, 5, 9, 11), (6, 2, 15, 11), (12, 5, 20, 11)), ((2, 3, 11, 11), (8, 5, 16, 11), (13, 6, 21, 11)),
                   ((1, 6, 8, 11), (5, 4, 13, 11), (10, 2, 19, 11))):
        q = vazia(22, 13)
        for caixa in bolhas:
            ImageDraw.Draw(q).ellipse(caixa, fill=(214, 224, 240, 105))
        ImageDraw.Draw(q).rectangle((4, 9, 17, 11), fill=(214, 224, 240, 105))
        quadros.append(q)
    return quadros


def notas():
    desenhos = ((["..kk", "..kkk", "..k.k", "..k", "..k", "kkk", "kkk"], "y"),
                ([".kkkkk", ".k...k", ".k...k", ".k...k", "kk..kk", "kk..kk"], "c"),
                (["..k", "..k", "..k", "..k", "kkk", "kkk"], "p"))
    return [contorno(por(vazia(8, 9), arte([l.replace("k", cor) for l in linhas]), 1, 1)) for linhas, cor in desenhos]


def pingos():
    """Gotas claras e brilhantes, em forma de gota."""
    return [contorno(por(vazia(9, 11), arte(linhas), 1, 1)) for linhas in (
        ["...l...", "...l...", "..lld..", "..ldd..", ".lwldd.", ".lwddd.", ".lldddD", "..dddD.", "...DD.."],
        [".......", ".......", ".......", "...l...", "..ld...", ".lwdd..", ".lddD..", "..DD...", "......."],
        [".......", "....l..", "...ld..", "..lwdd.", "..lddD.", "...DD..", ".l.....", "ldD....", ".D....."])]


def contas():
    """O que passa pela cabeca de quem faz a conta da nota que falta."""
    sinais = dict(LETRAS)
    sinais.update({"9": ["xxx", "x.x", "xxx", "..x", "xxx"], "7": ["xxx", "..x", ".x.", ".x.", ".x."], "5": ["xxx", "x..", "xxx", "..x", "xxx"],
                   "3": ["xxx", "..x", "xxx", "..x", "xxx"], "6": ["xxx", "x..", "xxx", "x.x", "xxx"], "0": ["xxx", "x.x", "x.x", "x.x", "xxx"],
                   ",": [".", ".", ".", "x", "x"], "/": ["...", ".x.", "xxx", ".x.", "..."], ":": [".x.", "...", "xxx", "...", ".x."],
                   "=": ["...", "xxx", "...", "xxx", "..."], "?": ["xxx", "..x", ".xx", "...", ".x."], "x": ["...", "x.x", ".x.", "x.x", "..."],
                   "r": ["..xx", "..x.", "..x.", "x.x.", ".x.."]})
    quadros = []
    for texto, cor in (("97?", "r"), (":3", "c"), ("59,9", "y"), ("x=?", "v"), ("r60", "p")):
        partes = [arte([l.replace("x", cor) for l in sinais[c]]) for c in texto]
        q = vazia(18, 9)
        x = (18 - sum(p.width + 1 for p in partes) + 1) // 2
        for p in partes:
            por(q, p, x, 2)
            x += p.width + 1
        quadros.append(contorno(q))
    return quadros


def memorias():
    """As fotos da marcha no meio do confete: a da turma, a borrada, a do dedo na lente e a que ninguem lembra."""
    fotos = (["ccccccc", "cyccrcc", "cnccmcc", "bbrrvvv", "bbrrvvv"], ["uuppppu", "upppuuu", "pppuucc", "ppuuccc", "puucccc"], None,
             ["cccccnn", "cccnnnn", "ccnnnnn", "cnnnnnn", "cnnnnnn"], ["KKyyKKK", "KKKKyKK", "KKKyKKK", "KKKKKKK", "KKKyKKK"], None)
    quadros = []
    for k, foto in enumerate(fotos):
        q = vazia(15, 13)
        for i in range(9 if foto is None else 5):
            cor = CORES["ryvcpuo"[(i + k) % 7]]
            x, y = (2 + 5 * i + 7 * k) % 13, (1 + 7 * i + 4 * k) % 11
            q.putpixel((x, y), cor)
            q.putpixel((x + 1, y + (i + k) % 2), cor)
        if foto:
            papel = arte(["w" * 9] + ["w" + linha + "w" for linha in foto] + ["w" * 9, "W" * 9])
            por(q, contorno(por(vazia(11, 10), papel, 1, 1)), 2, 1 + k % 2)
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


def espalhados(*partes):
    """Um icone de varios pedacos: (arte, x, y)."""
    img = vazia(24, 24)
    for parte, x, y in partes:
        por(img, parte, x, y)
    return img


def icone_das_pilastras():
    # As letras nao cabem: so as placas.
    img = vazia(24, 24)
    d = ImageDraw.Draw(img)
    for x in (1, 7, 13, 19):
        d.rectangle((x, 1, x + 3, 19), fill=CORES["e"])
        d.line((x, 1, x + 3, 1), fill=CORES["w"])
        d.line((x + 3, 2, x + 3, 19), fill=CORES["E"])
        d.rectangle((x, 6, x + 2, 11), fill=CORES["B"])
        d.rectangle((x + 1, 7, x + 1, 10), fill=CORES["y"])
    d.rectangle((1, 20, 22, 22), fill=CORES["v"])
    return contorno(img)


def icone_da_lata():
    # Sem a escada e a vaquinha, para o peso caber.
    img = vazia(24, 24)
    d = ImageDraw.Draw(img)
    d.line((12, 1, 12, 7), fill=CORES["g"])
    por(img, arte(["wwwwwww", "wwwrwww", "wwrrrww", "wrrrrrw", "wwwwwww"]), 13, 1)
    d.rectangle((3, 8, 20, 22), fill=CORES["e"])
    d.rectangle((3, 12, 20, 20), fill=CORES["r"])
    d.line((20, 12, 20, 20), fill=CORES["R"])
    d.line((3, 22, 20, 22), fill=CORES["g"])
    d.rectangle((2, 6, 21, 8), fill=CORES["d"])
    d.line((4, 6, 19, 6), fill=CORES["l"])
    for x, y in ((4, 11), (5, 9), (17, 10), (18, 12)):
        d.line((x, 8, x, y), fill=CORES["d"])
    return contorno(por(img, escrito("3,4t", "w"), 6, 14))


def icone_do_capivarao():
    # De frente, com o letreiro, e a capivara no volante.
    img = vazia(24, 24)
    d = ImageDraw.Draw(img)
    for x in (4, 16):
        d.rectangle((x, 20, x + 3, 22), fill=CORES["K"])
    d.rounded_rectangle((2, 1, 21, 20), 3, fill=CORES["w"])
    d.rectangle((3, 2, 20, 14), fill=ESCURO)
    por(img, escrito("RU2", "y"), 6, 3)
    d.rectangle((4, 9, 19, 14), fill=CORES["c"])
    por(img, arte([".m....m.", "mmmmmmmm", "mkmmmmkm", "mmmmmmmm", "mMMkkMMm", "mMMMMMMm"]), 8, 9)
    d.rectangle((2, 18, 21, 20), fill=CORES["b"])
    d.rectangle((8, 18, 15, 19), fill=CORES["K"])
    for x in (3, 18):
        d.rectangle((x, 16, x + 2, 17), fill=CORES["y"])
    return contorno(img)


def icone_da_neblina():
    # O mesmo ar do rastro, mais claro, tapando um predio.
    img = vazia(24, 24)
    d = ImageDraw.Draw(img)
    d.rectangle((6, 3, 17, 20), fill=CORES["G"])
    for y in (5, 9):
        for x in (8, 11, 14):
            d.rectangle((x, y, x + 1, y + 1), fill=CORES["y"])
    img = contorno(img)
    for q, x, y in ((0, 2, 8), (1, 1, 11), (2, 0, 9)):
        nuvem = neblina()[q]
        nuvem.putalpha(nuvem.getchannel("A").point(lambda a: 215 if a else 0))
        por(img, nuvem, x, y)
    return img


def icone_do_violao():
    # De pe: a mao, o braco e o corpo.
    deitado = arte([
        "...MM...", "..yMMy..", "...MM...", "..yMMy..", "...KK...", "...KK...", "...KK...", "...KK...", "...KK...",
        "..dKKd..", ".ddKKdd.", ".ddKKdd.", "..dKKd..", ".dkkkkd.", "ddkkkkdd", "ddkkkkdd", "dddMMddd", "dddddddd",
        ".DDDDDD.", "..DDDD..",
    ])
    img = contorno(por(vazia(24, 24), deitado, 3, 2))
    por(img, notas()[1], 14, 2)
    return por(img, notas()[0], 15, 12)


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


SIMBOLO_DO_CARDAPIO = ["g.g.g..gg.", "g.g.g..ggg", "g.g.g..ggg", ".ggg...ggg", "..g....gg.", "..g....g..", "..g....g..",
                       "..g....g..", "..g....g.."]
SIMBOLO_DA_CARONA = ["...nn.....", "...nn.....", "...nn.....", "..nnnnnn..", "bbnnnnnnn.", "bbnnmmmmn.", "bbnnnnnnn.",
                     "bbnnmmmm..", "bb.nnnnn.."]
SIMBOLO_DA_LOUCA = ["...cc.....", "..cwc..c..", "...c......", ".gggggggg.", "..WWWWWW..", "gggggggggg", ".WWWWWWWW.",
                    "GGGGGGGGGG", "..GGGGGG.."]
SIMBOLO_DO_UAI = ["b.b..b..b.", "b.b.b.b.b.", "b.b.bbb.b.", "b.b.b.b.b.", "bbb.b.b.b.", "..........", ".vvvvvvvv.",
                  "vvvVvvvVvv", "vvVVVvVVVv"]
SIMBOLO_DO_SAPIENS = ["GGGGGGGGGG", "GrrrrrrrrG", "GwwwwwwwwG", "GwrwwwwrwG", "GwwrwwrwwG", "GwwwrrwwwG", "GwwrwwrwwG",
                      "GwrwwwwrwG", "GGGGGGGGGG", "...gggg..."]
SIMBOLO_DO_RODEIO = ["...gggg...", "..gGgGgg..", "..ggGgGg..", "..gGgGgg..", "...gggg...", "r..KKKK..r", "...KKKK...",
                     "r...KK...r", "....KK....", "...KKKK..."]
SIMBOLO_DO_DISCURSO = [".eeeeeeee.", ".ekkkkkee.", ".eeeeeeee.", ".ekkkkkke.", ".eeeeeeee.", ".ekkkkeee.", ".eeeeerre.",
                       ".ekkkerre.", ".eeeeer.r."]
# Uma latinha com a colher espetada, e a nota dela.
SIMBOLO_DO_DOCE = [".......gW.", "......gW..", ".llllgWdd.", "dddddddddd", "rdrrrrrdrd", "rrwrrwwwrr", "rwwrrwrwrr", "rrwrrwrwrr",
                   "rrwrrwwwrr", "eeeeeeeeee"]


def gravar(nome, img):
    img.save(os.path.join(SAIDA, nome + ".png"))


def main():
    os.makedirs(SAIDA, exist_ok=True)
    for chave, img in (("cone", cone()), ("pato", pato()), ("tela-azul", tela_azul()),
                       ("cafe", cafe()), ("abacaxi", abacaxi()), ("antena", antena()),
                       ("bandeja", bandeja()), ("palha", palha()), ("livros", livros()), ("guarda-chuva", guarda_chuva()),
                       ("lata", lata()), ("ninho", ninho()), ("pilastras", pilastras()), ("pipoca", pipoca())):
        gravar(chave, img)
        gravar(chave + "-icone", {"pilastras": icone_das_pilastras, "lata": icone_da_lata}.get(chave, lambda: no_icone(img))())
    for chave, quadros in (("capivara", capivara()), ("impressora", impressora()), ("fantasma", fantasma()),
                           ("cachorro", cachorro()), ("bug", bug()), ("dinossauro", dinossauro()),
                           ("siriema", siriema()), ("frango", frango()), ("cigarra", cigarra()),
                           ("vaca", vaca()), ("trem", trem()), ("onibus", onibus()), ("piscina", piscina()),
                           ("mapa", mapa())):
        gravar(chave, lado_a_lado(quadros))
        gravar(chave + "-icone", {"onibus": icone_do_capivarao, "siriema": icone_da_siriema}.get(chave, lambda: no_icone(quadros[0]))())
    for chave, img, giros in (("coxinha", coxinha(), BALANCO), ("email", email(), BALANCO), ("puxa-saco", coracao(), BALANCO),
                              ("caneta", caneta(), BALANCO), ("aviao", aviao(), BALANCO), ("boleto", boleto(), BALANCO),
                              ("pao-de-queijo", pao_de_queijo(), BALANCO), ("laranja", laranja(), BALANCO), ("suco", suco(), BALANCO),
                              ("carteirinha", carteirinha(), BALANCO), ("queijo", queijo(), BALANCO), ("colher", colher(), BALANCO),
                              ("vaga", vaga(), BALANCO), ("pastel", pastel(), BALANCO)):
        gravar(chave, folha_do_tiro(girando(img, giros)))
        gravar(chave + "-icone", {"puxa-saco": icone_do_puxa_saco, "caneta": icone_da_caneta}.get(chave, lambda: img)())
    for chave, quadros, icone in (("mesa-bamba", calco(), icone_da_mesa()), ("sono", sono(), icone_do_sono()),
                                  ("rgb", rgb(), icone_do_rgb()),
                                  ("formigas", formigas(), icone_das_formigas()),
                                  ("bola", bola(), no_icone(ampliado(bola()[0].crop((1, 1, 12, 12))))),
                                  ("fogo", fogo(), no_icone(ampliado(contorno(por(vazia(11, 11), fogo()[0], 1, 1))))),
                                  ("barro", barro(), espalhados((ampliado(barro()[0]), 0, 4), (ampliado(barro()[1]), 6, 0))),
                                  ("cafezinho", copinho(), espalhados((copinho()[1], 12, 12), (ampliado(copinho()[0]), 0, 0))),
                                  ("neblina", neblina(), icone_da_neblina()),
                                  ("violao", notas(), icone_do_violao()),
                                  ("pingos", pingos(), espalhados((ampliado(pingos()[0]), 0, 0), (pingos()[1], 15, 2), (pingos()[2], 15, 12))),
                                  ("contas", contas(), espalhados((contas()[0], 3, 0), (contas()[2], 3, 8), (contas()[1], 3, 16))),
                                  ("memorias", memorias(), espalhados((memorias()[2], 9, 11), (memorias()[5], 0, 0),
                                                                      (memorias()[0], 0, 0), (memorias()[4], 9, 10))),
                                  ("sem-toalha", molhadas(), espalhados((ampliado(molhadas()[0]), 0, 0), (molhadas()[1], 14, 1),
                                                                        (molhadas()[2], 14, 12)))):
        gravar(chave, lado_a_lado(quadros))
        gravar(chave + "-icone", icone)
    for chave, simbolo, x in (("desculpas", SIMBOLO_DA_DESCULPA, 7), ("cai-na-prova", SIMBOLO_DA_PERGUNTA, 9),
                              ("coach", SIMBOLO_DO_COACH, 7), ("reuniao", SIMBOLO_DA_REUNIAO, 7),
                              ("veterano", SIMBOLO_DO_VETERANO, 7), ("vilao", SIMBOLO_DO_VILAO, 7),
                              ("cardapio", SIMBOLO_DO_CARDAPIO, 7), ("carona", SIMBOLO_DA_CARONA, 7),
                              ("republica", SIMBOLO_DA_LOUCA, 7), ("mineires", SIMBOLO_DO_UAI, 7),
                              ("sapiens", SIMBOLO_DO_SAPIENS, 7), ("rodeio", SIMBOLO_DO_RODEIO, 7),
                              ("discurso", SIMBOLO_DO_DISCURSO, 7), ("prova-do-doce", SIMBOLO_DO_DOCE, 7)):
        gravar(chave + "-icone", balao(simbolo, x))


if __name__ == "__main__":
    main()
