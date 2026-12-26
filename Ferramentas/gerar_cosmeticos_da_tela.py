#!/usr/bin/env python3
"""OS COSMETICOS DA TELA DA PROVA: a arte das molduras do campo e das barras da nota (os lugares "moldura" e
"barra" de Assets/cosmeticos.json). Os da personagem estao em gerar_cosmeticos.py.

As medidas sao as de Source/Interface/EnfeitesDaTela.h. Para cada chave, em Assets/Player/Cosmeticos/:
  <chave>-icone.png    24 x 24, o da loja
  moldura
    <chave>.png        os quadros da animacao lado a lado, cada um de 160 x 400: o lado esquerdo e o direito, de
                       80. As 14 colunas perto do campo cobrem o trilho, e sao as unicas que se veem na janela; as
                       outras 66 so aparecem em tela cheia, na faixa ao lado do jogo
    <chave>-rodape.png 11 de altura, repetido de ponta a ponta embaixo da barra da nota
  barra
    <chave>.png        20 de altura, 14 da barra e 3 de folga em cima e embaixo: o ladrilho do cheio, o do vazio,
                       do mesmo tamanho, e os quadros da ponta. O cheio vai por cima da cor da nota, que e quem diz
                       se o aluno esta passando: por isso ele e so luz, sombra e enfeite, com a cor aparecendo
Tudo e desenhado no jogo com o pixel dobrado. Rodar de novo da as mesmas imagens.

    python3 Ferramentas/gerar_cosmeticos_da_tela.py
"""
from PIL import Image, ImageDraw, ImageOps
import colorsys
import math
import random

from gerar_cosmeticos import CORES, ESCURO, ampliado, arte, contorno, gravar, lado_a_lado, por, vazia

TRILHO, FORA, ALTO, RODAPE = 14, 66, 400, 11
LADO = TRILHO + FORA
FOLGA, BARRA = 3, 14


def cor(texto, alfa=255):
    return tuple(int(texto[i:i + 2], 16) for i in (0, 2, 4)) + (alfa,)


def mistura(a, b, t):
    return tuple(round(a[i] + (b[i] - a[i]) * t) for i in range(4))


def pintado(linhas, **cores):
    """arte(), com letras a mais (ou trocadas) so para este desenho."""
    antes = dict(CORES)
    CORES.update(cores)
    img = arte(linhas)
    CORES.clear()
    CORES.update(antes)
    return img


def encaixar(tela, img, x, y):
    """por(), com a arte podendo comecar fora da tela."""
    return por(tela, img.crop((max(0, -x), max(0, -y), img.width, img.height)), max(0, x), max(0, y)) if x > -img.width and y > -img.height else tela


def degrade(w, h, topo, base):
    img = Image.new("RGBA", (w, h))
    d = ImageDraw.Draw(img)
    for y in range(h):
        d.line((0, y, w, y), fill=mistura(topo, base, y / max(1, h - 1)))
    return img


def coluna(direita, k, passo):
    """O x do meio da coluna 'k' de um lado, contada de dentro para fora; a 0 e a do trilho."""
    return TRILHO // 2 + k * passo if direita else LADO - TRILHO // 2 - 1 - k * passo


# ---- As letras das pilastras e das placas ----

LETRAS = {
    "A": ["..x..", ".x.x.", "x...x", "xxxxx", "x...x", "x...x", "x...x"], "C": [".xxx.", "x...x", "x....", "x....", "x....", "x...x", ".xxx."],
    "D": ["xxxx.", "x...x", "x...x", "x...x", "x...x", "x...x", "xxxx."], "E": ["xxxxx", "x....", "x....", "xxxx.", "x....", "x....", "xxxxx"],
    "G": [".xxx.", "x...x", "x....", "x.xxx", "x...x", "x...x", ".xxx."], "I": ["xxxxx", "..x..", "..x..", "..x..", "..x..", "..x..", "xxxxx"],
    "N": ["x...x", "xx..x", "x.x.x", "x..xx", "x...x", "x...x", "x...x"], "R": ["xxxx.", "x...x", "x...x", "xxxx.", "x.x..", "x..x.", "x...x"],
    "S": [".xxxx", "x....", "x....", ".xxx.", "....x", "....x", "xxxx."], "V": ["x...x", "x...x", "x...x", "x...x", ".x.x.", ".x.x.", "..x.."],
}

MIUDAS = {
    "A": [".x.", "x.x", "xxx", "x.x", "x.x"], "B": ["xx.", "x.x", "xx.", "x.x", "xx."], "C": [".xx", "x..", "x..", "x..", ".xx"], "D": ["xx.", "x.x", "x.x", "x.x", "xx."],
    "E": ["xxx", "x..", "xx.", "x..", "xxx"], "F": ["xxx", "x..", "xx.", "x..", "x.."], "G": [".xx", "x..", "x.x", "x.x", ".xx"], "H": ["x.x", "x.x", "xxx", "x.x", "x.x"],
    "I": ["x", "x", "x", "x", "x"], "L": ["x..", "x..", "x..", "x..", "xxx"], "M": ["x...x", "xx.xx", "x.x.x", "x...x", "x...x"], "N": ["x..x", "xx.x", "x.xx", "x..x", "x..x"],
    "O": ["xxx", "x.x", "x.x", "x.x", "xxx"], "P": ["xx.", "x.x", "xx.", "x..", "x.."], "Q": ["xxx", "x.x", "x.x", "xxx", "..x"], "R": ["xx.", "x.x", "xx.", "x.x", "x.x"],
    "S": [".xx", "x..", ".x.", "..x", "xx."], "T": ["xxx", ".x.", ".x.", ".x.", ".x."], "U": ["x.x", "x.x", "x.x", "x.x", "xxx"], "V": ["x.x", "x.x", "x.x", "x.x", ".x."],
    "X": ["x.x", "x.x", ".x.", "x.x", "x.x"], "Z": ["xxx", "..x", ".x.", "x..", "xxx"], "/": ["..x", "..x", ".x.", "x..", "x.."], ".": [".", ".", ".", ".", "x"],
    ",": ["..", "..", "..", ".x", "x."], ":": [".", "x", ".", "x", "."], "!": ["x", "x", "x", ".", "x"], "?": ["xx.", "..x", ".x.", "...", ".x."], " ": ["..", "..", "..", "..", ".."],
}
ACENTOS = {"\u00c3": ("A", [".x.x", "x.x."]), "\u00c9": ("E", ["..x", ".x."]), "\u00ca": ("E", [".x.", "x.x"]), "\u00d3": ("O", ["..x", ".x."]), "\u00da": ("U", ["..x", ".x."])}


def miudo(texto, c):
    """O texto em maiusculas de cinco pixels, e dois em cima para o acento."""
    partes = []
    for letra in texto:
        base, acento = ACENTOS.get(letra, (letra, None))
        q = vazia(len(MIUDAS[base][0]), 7)
        por(q, pintado(MIUDAS[base], x=c), 0, 2)
        if acento:
            por(q, pintado(acento, x=c).crop((0, 0, q.width, 2)), 0, 0)
        partes.append(q)
    img = vazia(sum(q.width + 1 for q in partes) - 1, 7)
    x = 0
    for q in partes:
        por(img, q, x, 0)
        x += q.width + 1
    return img



# ---- As molduras ----

def camiseta(c, s, estampa=None):
    img = pintado(["..xx...xx..", ".xxxxxxxxx.", "xxxxxxxxxxx", "xxxxxxxxxxx", "Xxxxxxxxx.X".replace(".", "x"), "..xxxxxxx..", "..xxxxxxx..",
                   "..xxxxxxx..", "..xxxxxxx..", "..xxxxxxx..", "..XXXXXXX.."], x=c, X=s)
    if estampa:
        por(img, estampa, (11 - estampa.width) // 2, 4)
    return img


def calca(c, s):
    return pintado(["yyyyyyyyy", "xxxxxxxxx", "xxxxXxxxx"] + ["xxxX.xxxX"] * 12 + ["XXXX.XXXX"], x=c, X=s, y=s)


def meias(c, s):
    pe = ["xx.", "xx.", "ss.", "xx.", "xx.", "xxx", "xxx"]
    return pintado([a + "." + b for a, b in zip(pe, pe)], x=c, s=s)


def cueca(c, s):
    return pintado(["ssssssssss", "xxxxxxxxxx", "xxrxrxxxxx", "xxrrrxxrxr", ".xxrxxxrrr", "..xxx.xxr.", "...x...x.."], x=c, s=s)


def toalha(c, s):
    return pintado(["xxxxxxxxxx"] * 3 + ["ssssssssss"] + ["xxxxxxxxxx"] * 8 + ["ssssssssss"] + ["xxxxxxxxxx"] + ["x.x.x.x.x."], x=c, s=s)


def jaleco():
    return pintado(["...ww.ww...", "..wwwwwww..", ".wwwwWwwww.", "wwwwwWwwwww", "wwwwwkwwwww", "ww.wwWww.ww", "ww.wwkww.ww", "nn.wwWbb.nn", "...wwkbb...",
                    "...wwWww...", "...wwWww...", "...wwWww...", "...WW.WW..."])


def varal(direita):
    """A roupa da republica, de uma janela a outra do predio."""
    sorte = random.Random(7 if direita else 3)
    img = degrade(LADO, ALTO, cor("2A2F4C"), cor("1A1D30"))
    d = ImageDraw.Draw(img)
    # A parede de tijolos, quase apagada.
    for y in range(0, ALTO, 6):
        d.line((0, y, LADO, y), fill=cor("232741"))
        for x in range((y // 6 % 2) * 6, LADO, 12):
            d.line((x, y, x, y + 5), fill=cor("232741"))
    pecas = [camiseta(cor("E84A46"), cor("A82A34")), meias(CORES["w"], cor("2668E0")), calca(cor("4A78C8"), cor("2F4F92")), cueca(CORES["w"], cor("F682BE")),
             toalha(cor("48BE8C"), cor("E8F4EC")), camiseta(cor("FFD63C"), cor("C89418")), jaleco(), meias(cor("F67A20"), cor("36344A")),
             camiseta(cor("6EC8FF"), cor("3A86C4")), cueca(cor("9CE0FF"), cor("2668E0")), calca(cor("8A6A4A"), cor("5E452E")), toalha(cor("A05CE6"), cor("E4D0FA"))]
    sorte.shuffle(pecas)
    for linha in range(12):
        y = 6 + 33 * linha
        fio = [y + round(1.6 * math.sin(math.pi * ((x / 26.0) % 1.0))) for x in range(LADO)]
        for x in range(LADO):
            img.putpixel((x, fio[x]), cor("C8C4B4"))
        for k in range(5):
            peca = pecas[(linha * 5 + k * 7) % len(pecas)]
            meio = coluna(direita, k, 16)
            x = meio - peca.width // 2
            if x < 0 or x + peca.width > LADO:
                continue
            alto = fio[min(LADO - 1, max(0, meio))]
            por(img, contorno(por(vazia(peca.width + 2, peca.height + 2), peca, 1, 1), cor("14162A")), max(0, min(LADO - peca.width - 2, x - 1)), alto)
            for px in (x + 1, x + peca.width - 2):
                d.rectangle((px, alto - 1, px, alto + 1), fill=CORES["yrcv"[(linha + k) % 4]])
    return img


def rodape_do_varal():
    """O cesto de roupa que ainda falta pendurar."""
    img = vazia(72, RODAPE)
    d = ImageDraw.Draw(img)
    for k, c in enumerate(("E84A46", "6EC8FF", "FFD63C", "F2F4F4", "48BE8C", "F67A20", "A05CE6", "F682BE", "4A78C8")):
        d.ellipse((k * 8 - 1, 2 + k % 3, k * 8 + 10, 16), fill=cor(c))
        d.arc((k * 8 - 1, 2 + k % 3, k * 8 + 10, 16), 180, 330, fill=mistura(cor(c), cor("FFFFFF"), 0.45))
    d.ellipse((-7, 2, 4, 16), fill=cor("4A78C8"))
    for x in range(72):
        for y in range(8, RODAPE):
            img.putpixel((x, y), cor("8A5E34") if (x + y) % 4 < 2 else cor("6A4424"))
    return img


VACA = ["E...........E", "EE.wwwwwww.EE", "ppwwKKwwwwwpp", ".pwKKKwwwwwp.", "..wKkKwwkww..", "..wKKwwwwww..", "...wwwwwww...", "..ppppppppp..", "..pPpppppPp..",
        "..ppppppppp.."]


def cabeca_de_vaca(tipo, mastiga):
    cores = {"w": CORES["w"], "K": CORES["K"]}
    if tipo == 1:
        cores = {"w": cor("B0703C"), "K": cor("F0E4D0")}
    elif tipo == 2:
        cores = {"w": cor("4A4658"), "K": cor("4A4658")}
    linhas = VACA + (["....ppppp....", "............."] if not mastiga else [".....ppppp...", ".....vv......"])
    return contorno(por(vazia(15, 14), pintado(linhas, P=cor("B4487E"), **cores), 1, 1), cor("181A24"))


def cabeca_de_capivara(mastiga):
    linhas = ["..MM.....MM..", "..mmmmmmmmm..", ".mmmmmmmmmmm.", ".mmkmmmmmkmm.", ".mmmmmmmmmmm.", ".mmMMMMMMMmm.", ".mMMkMMMkMMm.", ".mMMMMMMMMMm.",
              "..mMMMMMMMm..", "...mmmmmmm..." if not mastiga else "...mmmmmmmv.."]
    return contorno(por(vazia(15, 14), arte(linhas), 1, 2), cor("181A24"))


def plateia(direita, mastiga):
    """O pasto atras da cerca, com as vacas olhando."""
    sorte = random.Random(5 if direita else 9)
    img = degrade(LADO, ALTO, cor("2F5E3A"), cor("1F4229"))
    d = ImageDraw.Draw(img)
    for _ in range(420):
        x, y = sorte.randrange(LADO), sorte.randrange(ALTO)
        d.line((x, y, x + sorte.choice((-1, 0, 1)), y - 2), fill=cor(sorte.choice(("3C7848", "28532F", "4C8C54"))))
    for y in range(-6, ALTO, 34):
        for k in range(5):
            quem = sorte.random()
            meio = coluna(direita, k, 17)
            alto = y + 6 + (k * 11) % 9
            boca = mastiga if (k + y // 34) % 2 == 0 else not mastiga
            # Uma capivara se misturou.
            cabeca = cabeca_de_capivara(boca) if quem < 0.12 else cabeca_de_vaca(0 if quem < 0.62 else 1 if quem < 0.86 else 2, boca)
            if 0 <= meio - 7 and meio + 8 <= LADO:
                por(img, cabeca, meio - 7, alto)
        # A tabua da cerca, na frente do queixo delas.
        d.rectangle((0, y + 21, LADO, y + 25), fill=cor("8E6238"))
        d.line((0, y + 21, LADO, y + 21), fill=cor("B4844E"))
        d.line((0, y + 25, LADO, y + 25), fill=cor("4E3420"))
        for x in range((y * 7) % 23, LADO, 23):
            d.line((x, y + 23, x + 6, y + 23), fill=cor("74502C"))
    return img


def rodape_da_plateia():
    sorte = random.Random(2)
    img = vazia(64, RODAPE)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 5, 64, RODAPE), fill=cor("28532F"))
    for x in range(64):
        alto = sorte.randrange(1, 6)
        d.line((x, alto, x, 6), fill=cor(sorte.choice(("3C7848", "4C8C54", "2F5E3A"))))
    for x, c in ((8, "FFD63C"), (27, "FAFAF6"), (45, "F682BE"), (58, "FFD63C")):
        por(img, pintado([".x.", "xyx", ".x."], x=cor(c), y=cor("C47A1C")), x, 3)
    return img


PEDRA, PEDRA_ESCURA, OCRE, OCRE_ESCURO = cor("E8E2EC"), cor("A8A2BC"), cor("C48E48"), cor("9A6A32")


def pilastra(largura, altura, palavra):
    """Uma das da entrada do campus: a luminaria, a pedra branca, o painel ocre e a palavra em pe."""
    img = vazia(largura, altura)
    d = ImageDraw.Draw(img)
    m = largura // 2
    a = largura // 7 + 1
    # A luminaria acesa.
    d.polygon([(m - a - 1, 1), (m + a, 1), (m + a - 2, 7), (m - a + 1, 7)], fill=cor("FFF4C8"))
    d.line((m - a - 1, 1, m + a, 1), fill=cor("FFFFFF"))
    # O capitel, em degraus.
    for recuo, y0, y1 in ((a, 8, 11), (a // 2, 12, 15), (0, 16, 20)):
        d.rectangle((recuo, y0, largura - 1 - recuo, y1), fill=PEDRA)
        d.line((recuo, y1, largura - 1 - recuo, y1), fill=PEDRA_ESCURA)
    # O corpo, com o painel.
    base = altura - 46
    d.rectangle((1, 21, largura - 2, base), fill=PEDRA)
    d.line((largura - 2, 21, largura - 2, base), fill=PEDRA_ESCURA)
    borda = 2 if largura < 20 else 4
    d.rectangle((1 + borda, 25, largura - 2 - borda, base - 4), fill=OCRE)
    sorte = random.Random(altura + largura)
    for _ in range(largura * altura // 9):
        x, y = sorte.randrange(1 + borda, largura - 1 - borda), sorte.randrange(26, base - 4)
        img.putpixel((x, y), sorte.choice((cor("D09C56"), cor("B27E3C"), OCRE_ESCURO)))
    d.line((1 + borda, 25, largura - 2 - borda, 25), fill=OCRE_ESCURO)
    d.line((1 + borda, 25, 1 + borda, base - 4), fill=OCRE_ESCURO)
    # O pe.
    d.rectangle((0, base + 1, largura - 1, base + 6), fill=PEDRA)
    d.line((0, base + 6, largura - 1, base + 6), fill=PEDRA_ESCURA)
    d.rectangle((1, base + 7, largura - 2, altura - 9), fill=OCRE_ESCURO)
    d.rectangle((0, altura - 8, largura - 1, altura - 1), fill=PEDRA)
    d.line((0, altura - 5, largura - 1, altura - 5), fill=PEDRA_ESCURA)
    for k, letra in enumerate(palavra):
        por(img, pintado(LETRAS[letra], x=cor("2A1A10")), m - 3 + largura % 2, 36 + 11 * k)
    return img


def portal(direita):
    """As quatro na entrada, de noite: uma no trilho e outra do lado de fora."""
    img = degrade(LADO, ALTO, cor("141A3A"), cor("3A2E58"))
    d = ImageDraw.Draw(img)
    sorte = random.Random(4 if direita else 1)
    for _ in range(60):
        x, y = sorte.randrange(LADO), sorte.randrange(230)
        img.putpixel((x, y), cor(sorte.choice(("8E98D8", "C8D0FF", "5A64A0"))))
    # As arvores da avenida, e o gramado.
    for x, y, r in ((4, 300, 26), (30, 316, 20), (58, 304, 24), (78, 320, 20)):
        x = LADO - x if direita else x
        d.ellipse((x - r, y - r, x + r, y + r), fill=cor("1E3A34"))
        d.ellipse((x - r + 5, y - r + 3, x + r - 12, y + r - 14), fill=cor("28503E"))
    d.rectangle((0, 336, LADO, ALTO), fill=cor("234A34"))
    for _ in range(140):
        x, y = sorte.randrange(LADO), sorte.randrange(338, ALTO)
        d.line((x, y, x, y - 2), fill=cor(sorte.choice(("2F6244", "1C3C2C"))))
    dentro, fora = ("AGERE", "VINCERE") if direita else ("SCIRE", "EDISCERE")
    longe = pilastra(26, 250, fora)
    x = LADO - 22 - 26 if direita else 22
    for raio, luz in ((22, 22), (15, 34), (9, 60)):
        halo = vazia(LADO, ALTO)
        ImageDraw.Draw(halo).ellipse((x + 13 - raio, 124 - raio, x + 13 + raio, 124 + raio), fill=cor("FFE9A0", luz))
        img.alpha_composite(halo)
    por(img, longe, x, 118)
    halo = vazia(LADO, ALTO)
    meio = coluna(direita, 0, 0)
    ImageDraw.Draw(halo).ellipse((meio - 14, -8, meio + 14, 20), fill=cor("FFE9A0", 60))
    img.alpha_composite(halo)
    por(img, pilastra(TRILHO, ALTO - 2, dentro), 0 if direita else FORA, 2)
    return img


def rodape_do_portal():
    """O calcamento da entrada."""
    sorte = random.Random(8)
    img = vazia(60, RODAPE)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 1, 60, RODAPE), fill=cor("2C2A3C"))
    for linha in range(3):
        for k in range(-1, 8):
            x, y = k * 8 + (linha % 2) * 4, 2 + linha * 3
            c = cor(sorte.choice(("6E6A84", "5E5A74", "7C7892")))
            for px in range(x, x + 7):
                for py in range(y, y + 2):
                    if py < RODAPE:
                        img.putpixel((px % 60, py), c)
    return img


FRENTE = ["..hhhhhh..", ".hhhhhhhh.", ".hhsssshh.", ".hskssksh.", ".hssssssh.", "..ssssss..", ".cccccccc.", "cccccccccc", "sccccccccs", "..PPPPPP..", "..PP..PP..",
          "..tt..tt.."]
COSTAS = ["..hhhhhh..", ".hhhhhhhh.", ".hhhhhhhh.", ".hhhhhhhh.", ".hhhhhhhh.", "..hhhhhh..", ".cxxxxxxc.", "ccxxxxxxcc", "scxXXXXxcs", "..PPPPPP..", "..PP..PP..",
          "..tt..tt.."]
PELES = ("E8B48C", "C08C5A", "8A5A3A", "F2CDA8", "6A4430")
CABELOS = ("241C28", "5A3420", "8A5228", "E0B050", "C8482C", "30304A", "9AA0B4")
ROUPAS = ("E84A46", "2668E0", "48BE60", "FFD63C", "F67A20", "A05CE6", "F2F4F4", "3AB8C8", "F682BE")


def pessoa(sorte, desenho):
    roupa = cor(sorte.choice(ROUPAS))
    mochila = cor(sorte.choice(ROUPAS))
    img = pintado(desenho, h=cor(sorte.choice(CABELOS)), s=cor(sorte.choice(PELES)), c=roupa, P=cor(sorte.choice(("2F4F92", "36344A", "5E452E"))),
                  t=cor("E6E6EE"), x=mochila, X=mistura(mochila, ESCURO, 0.4))
    return contorno(por(vazia(12, 14), img, 1, 1), cor("12141E"))


def fila(direita, passo):
    """A fila sobe pelo lado esquerdo ate a porta do RU, e chega nele descendo pelo direito."""
    sorte = random.Random(21 if direita else 12)
    img = degrade(LADO, ALTO, cor("3A3E50"), cor("2A2D3C"))
    d = ImageDraw.Draw(img)
    for y in range(0, ALTO, 10):
        d.line((0, y, LADO, y), fill=cor("313546"))
        for x in range((y // 10 % 2) * 8, LADO, 16):
            d.line((x, y, x, y + 9), fill=cor("313546"))
    for k in range(5):
        meio = coluna(direita, k, 17)
        # As voltas da fila: uma coluna sobe, a outra desce.
        sobe = (k % 2 == 0) != direita
        for n, y in enumerate(range(-8, ALTO, 17)):
            quem = pessoa(sorte, COSTAS if sobe else FRENTE)
            if meio - 6 >= 0 and meio + 6 <= LADO and (k > 0 or direita or y > 44):
                por(img, quem, meio - 6, max(0, min(ALTO - 14, y + (1 if (n + k) % 2 == passo else 0))))
        # A cordinha entre uma volta e outra.
        x = meio + (8 if direita else -9)
        if 0 < x < LADO:
            d.line((x, 0, x, ALTO), fill=cor("B42A36"))
            for y in range(14, ALTO, 40):
                d.rectangle((x - 1, y, x + 1, y + 2), fill=cor("FFD63C"))
    if not direita:
        # A porta do RU, com a placa.
        d.rectangle((FORA, 0, LADO, 42), fill=cor("6A3A2A"))
        d.rectangle((FORA + 1, 1, LADO - 1, 12), fill=cor("F2F4F4"))
        por(img, pintado(["xxx.x.x", "x.x.x.x", "xx..x.x", "x.x.x.x", "x.x.xxx"], x=cor("C42A36")), FORA + 4, 4)
        d.rectangle((FORA + 2, 15, LADO - 3, 42), fill=cor("FFE08A"))
        d.line((FORA + 7, 15, FORA + 7, 42), fill=cor("6A3A2A"))
        d.rectangle((FORA + 2, 36, LADO - 3, 42), fill=cor("E0B050"))
    return img


def rodape_da_fila():
    """As cabecas de quem esta na volta de baixo."""
    sorte = random.Random(31)
    img = vazia(112, RODAPE)
    for k in range(8):
        cabeca = pintado([".hhhhhh.", "hhhhhhhh", "hhhhssss", "hhhsskss", "hhhsssss", ".hhssss.", "cccccccc", "cccccccc", "cccccccc"], h=cor(sorte.choice(CABELOS)),
                         s=cor(sorte.choice(PELES)), c=cor(sorte.choice(ROUPAS)))
        por(img, ImageOps.mirror(contorno(por(vazia(10, 11), cabeca, 1, 1 + k % 2), cor("12141E"))), 14 * k + 2, 0)
    return img


def saco():
    return pintado([".eeeeeeee.", "eeeeeeeeee", "eeeeeeeeEE", "eeGGGGGeEE", "eeGeeeGeEE", "eeGGGGGeEE", "eeeeeeeeEE", "eeeeeeeEEE", ".EEEEEEEE."])


def coisas_da_obra():
    """O que fica nos andares do andaime, do que mais aparece ao que so aparece uma vez."""
    cone = arte([".....oo.....", ".....oo.....", "....wwww....", "....wwww....", "...oooooo...", "...ooooOO...", "..wwwwwwWW..", "..wwwwwwWW..", ".ooooooooOO.",
                 "oooooooooooo", "OOOOOOOOOOOO"])
    tijolos = pintado([".xxxXxxxX...", ".xxxXxxxX...", ".zzzzzzzz...", "xxxXxxxXxxxX", "xxxXxxxXxxxX", "zzzzzzzzzzzz", "xXxxxXxxxXxx", "xXxxxXxxxXxx"],
                      x=cor("C8583A"), X=cor("9A3C2A"), z=cor("D8C8B4"))
    placa = arte([".....yy.....", "....yyyy....", "...yykkyy...", "..yyykkyyy..", ".yyyykkyyyy.", "yyyyykkyyyyy", ".yyyyyyyyyy.", "..yyykkyyy..", "...yyyyyy...",
                  "....yyyy....", ".....gg.....", ".....gg.....", ".....gg.....", ".....gg....."])
    balde = arte(["..gggggg..", ".g......g.", "bbbbbbbbbb", "bcbbbbbbBb", ".bbbbbbBB.", ".bcbbbbBB.", ".bbbbbbBB.", "..bbbbBB.."])
    # Quem devia estar trabalhando dorme de capacete.
    capivara = arte(["....yyyyy....", "...yyyyyyy...", "..YYYYYYYYY..", ".mmmmmmmmmmm.", ".mkkmmmmmkkm.", ".mmMMMMMMMmm.", ".mMMkMMMkMMm.", ".mMMMMMMMMMm.",
                     "..mMMMMMMMm..", "..mmmmmmmmm.."])
    return [cone, tijolos, placa, balde, saco(), cone, tijolos, capivara]


def obra(direita):
    """O andaime na frente do predio, com a tela laranja e ninguem trabalhando."""
    sorte = random.Random(17 if direita else 11)
    img = degrade(LADO, ALTO, cor("4A4652"), cor("35323E"))
    d = ImageDraw.Draw(img)
    for y in range(ALTO):
        for x in range(LADO):
            if (x + y) % 5 == 0 or (x - y) % 5 == 0:
                img.putpixel((x, y), cor("8A5230"))
    coisas = coisas_da_obra()
    for andar, piso in enumerate(range(33, ALTO + 40, 40)):
        for k in range(5):
            coisa = coisas[(andar * 3 + k * 5 + (4 if direita else 0)) % len(coisas)]
            meio = coluna(direita, k, 17)
            if 0 <= meio - 7 and meio + 7 <= LADO:
                por(img, contorno(por(vazia(14, 20), coisa, (14 - coisa.width) // 2, 19 - coisa.height)), meio - 6, piso - 20)
        # O piso, com a fita na beirada.
        d.rectangle((0, piso, LADO, piso + 1), fill=cor("B4844E"))
        for x in range(LADO):
            for y in range(piso + 2, piso + 6):
                if y < ALTO:
                    img.putpixel((x, y), cor("F2C01E") if (x + y) % 8 < 4 else cor("1E1C24"))
        d.line((0, piso + 6, LADO, piso + 6), fill=ESCURO)
    for k in range(5):
        x = coluna(direita, k, 17) + (8 if direita else -9)
        if 0 < x < LADO - 1:
            d.line((x, 0, x, ALTO), fill=cor("A8B0C0"))
            d.line((x + 1, 0, x + 1, ALTO), fill=cor("5C6278"))
            for y in range(sorte.randrange(12), ALTO, 40):
                d.rectangle((x - 1, y, x + 2, y + 2), fill=cor("D8A020"))
    return img


def rodape_da_obra():
    """A fita de isolamento, que ja faz parte da paisagem."""
    img = vazia(16, RODAPE)
    for x in range(16):
        for y in range(2, 9):
            img.putpixel((x, y), cor("E8B41C") if (x + y) % 16 < 8 else cor("1E1C24"))
        img.putpixel((x, 1), cor("6A5414"))
        img.putpixel((x, 9), cor("6A5414"))
    return img


def aviso(tipo, sorte):
    """Um papel do mural, com a tachinha."""
    fundo, traco = (("F4F2E8", "8C90A4"), ("FFE46A", "A8822A"), ("F8A8CC", "A03C74"), ("A8DCF8", "2F6EA0"), ("C4F0B0", "3E7E3A"))[tipo % 5]
    alto = 15 + sorte.randrange(4)
    img = vazia(12, 21)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 2, 11, alto), fill=cor(fundo))
    d.line((0, alto, 11, alto), fill=mistura(cor(fundo), ESCURO, 0.25))
    if tipo == 0:
        # Vende-se: o telefone nas tirinhas, algumas ja levadas.
        d.line((2, 5, 9, 5), fill=cor("C42A36"))
        d.line((2, 6, 9, 6), fill=cor("C42A36"))
        d.line((2, 8, 8, 8), fill=cor(traco))
        for x in range(0, 12, 3):
            d.rectangle((x, 11, x + 1, alto), fill=cor(fundo) if sorte.random() < 0.6 else (0, 0, 0, 0))
            d.line((x + 2, 11, x + 2, alto), fill=(0, 0, 0, 0))
    elif tipo == 1:
        for y in range(6, alto - 1, 2):
            d.line((2, y, 2 + sorte.randrange(4, 8), y), fill=cor(traco))
    elif tipo == 2:
        por(img, pintado(["...x...", "...x...", "xxxxxxx", ".xxxxx.", "..xxx..", ".xx.xx.", ".x...x."], x=cor("FFF4C8")), 3, 5)
    elif tipo == 3:
        por(img, pintado(["..xx", "..x.x", "..x..", "xxx..", "xxx.."], x=cor(traco)), 4, 5)
        d.line((2, 12, 9, 12), fill=cor(traco))
    else:
        # Procura-se.
        d.rectangle((2, 5, 9, 11), fill=cor("F4F2E8"))
        por(img, arte(["m...m", "mmmmm", "mkmkm", "mMMMm", ".MMM."]), 4, 6)
        d.line((2, 13, 9, 13), fill=cor(traco))
    alfinete = cor(sorte.choice(("E83A38", "2668E0", "48BE60", "FFD63C")))
    d.rectangle((5, 1, 6, 2), fill=alfinete)
    d.point((5, 1), fill=mistura(alfinete, luz(255), 0.6))
    return img


def mural(direita):
    sorte = random.Random(41 if direita else 14)
    img = degrade(LADO, ALTO, cor("8E6238"), cor("7A5230"))
    for _ in range(4200):
        img.putpixel((sorte.randrange(LADO), sorte.randrange(ALTO)), cor(sorte.choice(("A87848", "6A4626", "9C6E40", "5E3E22"))))
    ultimo = -1
    for k in range(5):
        y = 3 + (k * 9) % 14
        while y < ALTO - 20:
            tipo = sorte.randrange(5)
            tipo = (tipo + 1) % 5 if tipo == ultimo else tipo
            ultimo = tipo
            papel = aviso(tipo, sorte)
            meio = coluna(direita, k, 16)
            if 0 <= meio - 6 and meio + 6 <= LADO:
                sombra_dele = vazia(12, 21)
                sombra_dele.paste(sombra(90), (0, 0), papel)
                por(img, sombra_dele, min(LADO - 12, meio - 5), y + 1)
                por(img, papel, meio - 6, y)
            y += 21 + sorte.randrange(5)
    return img


def rodape_do_mural():
    """O giz e a moldura de madeira."""
    img = vazia(48, RODAPE)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 5, 48, RODAPE), fill=cor("6A4424"))
    d.line((0, 5, 48, 5), fill=cor("B4844E"))
    d.line((0, 10, 48, 10), fill=cor("3E2614"))
    for x, c in ((4, "F4F2E8"), (18, "FFE46A"), (30, "F8A8CC")):
        d.rectangle((x, 3, x + 6, 4), fill=cor(c))
    por(img, pintado(["xxxxxx", "yyyyyy", "yyyyyy"], x=cor("4A78C8"), y=cor("D8D4C4")), 40, 2)
    return img


GLIFOS = [["xxx", "..x", "xxx", "x..", "xxx"], ["x.x", "x.x", "xxx", "..x", "..x"], ["xxx", "x.x", "x.x", "x.x", "xxx"], [".x.", ".x.", ".x.", ".x.", ".x."],
          [".xx", ".x.", "x..", ".x.", ".xx"], ["xx.", ".x.", "..x", ".x.", "xx."], ["...", ".x.", "...", ".x.", "x.."], ["..x", ".x.", "x..", ".x.", "..x"],
          ["x..", ".x.", "..x", ".x.", "x.."], ["...", "xxx", "...", "xxx", "..."], ["x.x", "xxx", "x.x", "xxx", "x.x"], [".x.", "xxx", ".x.", "...", "xxx"]]


def codigo(direita, passo):
    """O codigo caindo: a cabeca clara, e o rastro que vai se apagando. Em oito passos ele se repete."""
    img = degrade(LADO, ALTO, cor("0A1612"), cor("07100E"))
    volta = 16
    for k in range(20):
        sorte = random.Random(100 + k + (50 if direita else 0))
        x = (1 + k * 4) if direita else LADO - 4 - k * 4
        if not 0 <= x <= LADO - 3:
            continue
        fase, tamanho = sorte.randrange(volta), sorte.randrange(8, 13)
        for linha in range(ALTO // 6 + 1):
            glifo = GLIFOS[random.Random(linha * 31 + k * 7 + (3 if direita else 0)).randrange(len(GLIFOS))]
            atras = (fase + 2 * passo - linha) % volta
            if atras >= tamanho:
                continue
            c = cor("D8FFE4") if atras == 0 else mistura(cor("3CDC78"), cor("0C2A1C"), min(1.0, atras / tamanho))
            por(img, pintado(glifo, x=c), x, linha * 6)
    return img


def rodape_do_codigo():
    texto = miudo("// N\u00c3O MEXER. FUNCIONA, E NINGU\u00c9M SABE POR QU\u00ca.", cor("4C9C68"))
    img = vazia(texto.width + 26, RODAPE)
    ImageDraw.Draw(img).rectangle((0, 0, img.width, RODAPE), fill=cor("07100E"))
    return por(img, texto, 13, 2)


LOMBADAS = ("A83A3A", "2F5C9C", "3E7E4A", "C08A2C", "6A4A8C", "2E7C80", "B45A2C", "D8CCB0", "4A4658", "8C3A62")


def livro(sorte, alto, largo):
    c = cor(sorte.choice(LOMBADAS))
    img = vazia(largo, alto)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 0, largo, alto), fill=c)
    d.line((0, 0, 0, alto), fill=mistura(c, luz(255), 0.3))
    d.line((largo - 1, 0, largo - 1, alto), fill=mistura(c, ESCURO, 0.45))
    faixa = mistura(c, luz(255), 0.65) if sorte.random() < 0.7 else cor("FFD63C")
    d.line((1, 3, largo - 2, 3), fill=faixa)
    if alto > 14:
        d.line((1, alto - 4, largo - 2, alto - 4), fill=faixa)
    return img


def estante(direita):
    """Livro em toda parte, menos onde devia estar o que voce precisa."""
    sorte = random.Random(77 if direita else 7)
    img = degrade(LADO, ALTO, cor("2E1E16"), cor("22160F"))
    d = ImageDraw.Draw(img)
    for n, base in enumerate(range(22, ALTO + 26, 25)):
        # De dentro para fora, para o trilho ter sempre a prateleira arrumada.
        x, vago = 0, (n * 3 + (1 if direita else 0)) % 4
        k = 0
        while x < LADO:
            largo, alto = sorte.randrange(3, 6), sorte.randrange(14, 21)
            if x < 14 and k == 1 and vago == 0:
                # O emprestado: a teia ja tomou o lugar.
                teia = pintado(["x....x....x", ".x...x...x.", "..xxxxxxx..", "...x.x.x...", "....xxx....", ".....x.....", ".....x.....", ".....x.....", "....kxk....", "....kkk....",
                                "...k.k.k..."], x=cor("8C8A94"), k=cor("0C0A0E"))
                px = x if direita else LADO - x - 11
                por(img, teia, max(0, min(LADO - 11, px)), base - 20)
                x += 11
                k += 1
                continue
            if x + largo > LADO:
                break
            um = livro(sorte, alto, largo)
            px = x if direita else LADO - x - largo
            encaixar(img, um, px, base - alto)
            x += largo + (1 if sorte.random() < 0.18 else 0)
            k += 1
        d.rectangle((0, base, LADO, base + 2), fill=cor("8A5E34"))
        d.line((0, base, LADO, base), fill=cor("B4844E"))
        d.line((0, base + 3, LADO, base + 3), fill=cor("140C08"))
    return img


def rodape_da_estante():
    sorte = random.Random(3)
    img = vazia(120, RODAPE)
    x = 0
    while x < 120:
        largo, alto = min(120 - x, sorte.randrange(4, 7)), sorte.randrange(7, 11)
        por(img, livro(sorte, alto, largo), x, RODAPE - alto)
        x += largo
    return img


def arco_iris(matiz, forca=1.0):
    r, g, b = colorsys.hsv_to_rgb(matiz % 1.0, 0.82, forca)
    return (round(255 * r), round(255 * g), round(255 * b), 255)


CARTAZES = [
    # O controle, o disquete, o "1337" de quem ainda usa, e o gato.
    ["..xxx....xxx..", ".xxxxxxxxxxxx.", ".x.xxxxxxx.xx.", "x...xx.xx.x.xx", "xx.xxxxxxx.xxx", "xxxxxxxxxxxxxx", "xxx.......xxxx", "xx.........xxx", "x...........xx"],
    ["xxxxxxxxxxx.", "xx.......xxx", "xx.....x.xxx", "xx.....x.xxx", "xx.......xxx", "xxxxxxxxxxxx", "xx........xx", "xx.xxxxxx.xx", "xx........xx", "xxxxxxxxxxxx"],
    ["x........x..", "xx......xx..", "xxxxxxxxxx..", "xx.xxxx.xx..", "xxxxxxxxxx..", "xxxx..xxxx.x", ".xxxxxxxx..x", ".xxxxxxxxxxx", ".xxxxxxxxxx.", ".xx.x..x.xx."],
]


def led(direita, passo):
    """O quarto de madrugada, com a fita acesa rente ao campo. A cor desce a fita em oito passos."""
    img = vazia(LADO, ALTO)
    fita = coluna(direita, 0, 0)
    for y in range(ALTO):
        matiz = y / 200.0 - passo / 8.0
        forte = arco_iris(matiz)
        for x in range(LADO):
            longe = abs(x - fita)
            brilho = 0.62 * math.exp(-longe / 5.0) + 0.2 * math.exp(-longe / 34.0)
            img.putpixel((x, y), mistura(cor("12101E"), forte, brilho))
        if y % 5 < 3:
            for x in (fita, fita + 1):
                img.putpixel((x, y), mistura(forte, luz(255), 0.55 if y % 5 == 1 else 0.25))
    d = ImageDraw.Draw(img)
    for n, y in enumerate((38, 150, 262)):
        x0 = 22 if direita else LADO - 22 - 34
        matiz = (y + 20) / 200.0 - passo / 8.0
        d.rectangle((x0, y, x0 + 34, y + 44), fill=mistura(cor("0C0A16"), arco_iris(matiz), 0.12), outline=mistura(cor("12101E"), arco_iris(matiz), 0.5))
        desenho = pintado(CARTAZES[(n + (1 if direita else 0)) % 3], x=mistura(cor("12101E"), arco_iris(matiz + 0.5), 0.75))
        por(img, ampliado(desenho), x0 + 17 - desenho.width, y + 22 - desenho.height)
    return img


def rodape_do_led():
    img = vazia(96, RODAPE)
    for x in range(96):
        forte = arco_iris(x / 96.0)
        for y in range(RODAPE):
            img.putpixel((x, y), mistura(cor("12101E"), forte, 0.75 * math.exp(-abs(y - 7) / 2.2)))
        if x % 5 < 3 and x < 95:
            img.putpixel((x, 7), mistura(forte, luz(255), 0.5))
    return img


def icone_do_led():
    """No pedaco de verdade so cabe uma cor."""
    img = vazia(20, 20)
    for y in range(20):
        forte = arco_iris(y / 21.0)
        for x in range(20):
            img.putpixel((x, y), mistura(cor("12101E"), forte, 0.85 * math.exp(-abs(x - 9.5) / 5.0)))
        if y % 4 < 2:
            for x in (9, 10):
                img.putpixel((x, y), mistura(forte, luz(255), 0.7))
    return img


def janela(sorte, acesa=None, passo=0):
    """Uma do alojamento. 'acesa': quem ainda esta acordado."""
    img = vazia(12, 17)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 0, 11, 14), fill=cor("6A6E88"))
    d.rectangle((1, 1, 10, 13), fill=cor("171A2E") if acesa is None else cor("FFD878"))
    if acesa is None:
        if sorte.random() < 0.5:
            c = cor(sorte.choice(("2A2E4C", "33283E", "24364A")))
            d.rectangle((1, 1, sorte.choice((3, 5)), 13), fill=c)
        else:
            d.line((2, 6, 5, 3), fill=cor("2C3252"))
            d.line((7, 11, 9, 9), fill=cor("2C3252"))
        d.line((6, 1, 6, 13), fill=cor("4A4E68"))
    elif acesa == 0:
        # Quem estuda, com a xicara fumegando.
        por(img, arte(["..kkkk.", ".kkkkkk", ".kkkkkk", "..kkkk.", ".kkkkkk", "kkkkkkk", "kkkkkkk"]), 1, 6 + passo)
        d.rectangle((8, 11, 9, 13), fill=CORES["w"])
        d.point((8 + passo, 9), fill=CORES["w"])
        d.point((9 - passo, 7), fill=CORES["w"])
    elif acesa == 1:
        # Quem dormiu em cima do caderno.
        por(img, arte(["...kkkk...", "..kkkkkkk.", ".wwkkkkkkk", "wwwwkkkkkk"]), 1, 10)
        por(img, pintado(["xxx", ".x.", "xxx"] if passo else ["xx", "xx"], x=cor("8A5A18")), 2 + 4 * passo, 6 - 3 * passo)
    else:
        # Quem ainda procura o erro, no brilho do monitor.
        d.rectangle((1, 1, 10, 13), fill=cor("8CC8F0") if passo else cor("7AB6E4"))
        por(img, arte([".kkkk.", "kkkkkk", "kkkkkk", ".kkkk.", "kkkkkk", "kkkkkk"]), 3, 8)
        d.rectangle((2, 3, 9, 6), fill=cor("DCF2FF"))
        d.line((3, 4, 7 - passo, 4), fill=cor("E83A38"))
        d.line((3, 5, 5 + passo, 5), fill=cor("3E7E4A"))
    d.rectangle((0, 14, 11, 15), fill=cor("9498B0"))
    d.line((0, 16, 11, 16), fill=cor("20223A"))
    return img


def madrugada(direita, passo):
    """O predio as tres da manha: so tres janelas acesas em todo ele."""
    sorte = random.Random(23 if direita else 32)
    img = degrade(LADO, ALTO, cor("34365A"), cor("272945"))
    d = ImageDraw.Draw(img)
    acesas = {3: 1, 10: 2} if direita else {6: 0}
    for andar in range(14):
        y = 34 + andar * 27
        d.line((0, y - 6, LADO, y - 6), fill=cor("3E4168"))
        d.line((0, y - 5, LADO, y - 5), fill=cor("20223A"))
        for k in range(5):
            meio = coluna(direita, k, 17)
            if meio - 6 < 0 or meio + 6 > LADO:
                continue
            quem = acesas.get(andar) if k == 0 else None
            if quem is not None:
                claro = vazia(LADO, ALTO)
                ImageDraw.Draw(claro).ellipse((meio - 12, y - 5, meio + 11, y + 20), fill=cor("FFD878", 46) if quem < 2 else cor("8CC8F0", 46))
                img.alpha_composite(claro)
            por(img, janela(sorte, quem, passo), meio - 6, y)
            if quem is None and sorte.random() < 0.16 and y + 24 < ALTO:
                # A toalha que ficou para fora.
                c = cor(sorte.choice(("8C4A5E", "4A6E8C", "7A7A4A")))
                d.rectangle((meio - 3, y + 14, meio + 2, y + 21), fill=c)
                d.line((meio - 3, y + 19, meio + 2, y + 19), fill=mistura(c, luz(255), 0.3))
    # O telhado e a lua.
    d.rectangle((0, 0, LADO, 20), fill=cor("10122A"))
    for _ in range(16):
        img.putpixel((sorte.randrange(LADO), sorte.randrange(18)), cor(sorte.choice(("C8D0FF", "7A84C0"))))
    if direita:
        d.ellipse((30, 2, 44, 16), fill=cor("F4EFD0"))
        d.ellipse((34, 0, 47, 13), fill=cor("10122A"))
    # O gato, no trilho do outro lado.
    else:
        por(img, arte(["k.k......", "kkk......", "kkk.....k", ".kkkkkk.k", ".kkkkkkkk", ".kkkkkkk.", ".k.k.k.k."]), FORA + 3, 14)
        img.putpixel((FORA + 3, 15), cor("FFE48A"))
        img.putpixel((FORA + 5, 15), cor("FFE48A") if passo == 0 else ESCURO)
    d.rectangle((0, 21, LADO, 24), fill=cor("5A5E80"))
    d.line((0, 24, LADO, 24), fill=cor("20223A"))
    return img


def rodape_da_madrugada():
    """As bicicletas na porta."""
    img = vazia(56, RODAPE)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 9, 56, RODAPE), fill=cor("2C2E48"))
    d.line((0, 9, 56, 9), fill=cor("4A4E70"))
    for x, c in ((3, "E84A46"), (22, "48BE8C"), (41, "FFD63C")):
        for roda in (x, x + 8):
            d.ellipse((roda, 4, roda + 5, 9), outline=cor("9498B0"))
        d.line((x + 2, 6, x + 5, 3), fill=cor(c))
        d.line((x + 5, 3, x + 9, 3), fill=cor(c))
        d.line((x + 9, 3, x + 10, 6), fill=cor(c))
        d.line((x + 5, 6, x + 9, 3), fill=cor(c))
        d.line((x + 9, 1, x + 11, 1), fill=cor("9498B0"))
        d.line((x + 3, 2, x + 6, 2), fill=cor("9498B0"))
    return img


def bandeirinha(c):
    return pintado(["xxxxx", "xxxxx", "xxxxx", "xx.xx", "x...x"], x=c)


def fogueira(passo):
    chama = [["....y....", "...yy....", "...yyo...", "..yyyo...", ".oyyyyo..", ".oywwyo..", ".oywwyoo.", "..oyyoo.."],
             [".....y...", "....yy...", "..yoyy...", "..yyyyo..", ".ooyyyo..", ".oywwyyo.", ".oywwyo..", "..ooyyo.."]][passo]
    return contorno(por(vazia(13, 14), arte([l.center(11, ".") for l in chama] + ["MMm...mMM..", ".mMMmmMMm..", "MMmMMMMmMM.", "mm.mMMm.mm."], 11), 1, 1))


def arraia(direita, passo):
    """As bandeirinhas de ponta a ponta, e a fogueira embaixo."""
    sorte = random.Random(24 if direita else 6)
    img = degrade(LADO, ALTO, cor("1C1A42"), cor("4A2438"))
    for _ in range(90):
        img.putpixel((sorte.randrange(LADO), sorte.randrange(ALTO - 60)), cor(sorte.choice(("6A6AB0", "A8A8E0", "4A4A80"))))
    cores = ("E84A46", "FFD63C", "48BE60", "4A9CF0", "F67A20", "F682BE", "F2F4F4")
    milho = arte(["...yy...", "..yyyy..", "..yoyy..", "..yyoy..", "v.yoyy.v", "vvyyoyvv", ".vvyyvv.", "..vvvv..", "...VV..."])
    chapeu = arte(["...nnnnn...", "..nnnnnnn..", "..rrrrrrr..", "nnnnnnnnnnn", ".mmmmmmmmm."])
    balao = arte(["..rrrrr..", ".rryyyrr.", "bbbyyybbb", "bbbyyybbb", "yyyrrryyy", ".yyrrryy.", "..yrrry..", "...yyy...", "...ooo..."])
    sanfona = arte(["rrwRwRwrrr", "rkwRwRwrwr", "rrwRwRwrrr", "rkwRwRwrwr", "rrwRwRwrrr", "rkwRwRwrwr"])
    coisas = (balao, milho, chapeu, sanfona)
    for n, y in enumerate(range(4, ALTO - 24, 22)):
        fio = [y + round(2.4 * math.sin(math.pi * ((x % 27) / 27.0))) for x in range(LADO)]
        for x in range(LADO):
            img.putpixel((x, fio[x]), cor("B8B0A0"))
        if n % 3 == 2:
            for k in range(5):
                coisa = contorno(por(vazia(13, 12), c := coisas[(n // 3 + k + (2 if direita else 0)) % 4], (13 - c.width) // 2, 2))
                meio = coluna(direita, k, 17)
                if 0 <= meio - 6 and meio + 7 <= LADO:
                    por(img, coisa, meio - 6, y + 3 + (1 if (k + passo) % 2 else 0))
            continue
        for k in range(12):
            x = 1 + 7 * k if direita else LADO - 6 - 7 * k
            if 0 <= x <= LADO - 5:
                por(img, bandeirinha(cor(cores[(k + 2 * n) % len(cores)])), x, fio[x + 2] + 1 + (1 if (k + n + passo) % 3 == 0 else 0))
    d = ImageDraw.Draw(img)
    d.rectangle((0, ALTO - 9, LADO, ALTO), fill=cor("5E3A24"))
    for k in (0, 3):
        meio = coluna(direita, k, 17)
        for raio, forca in ((24, 26), (15, 40)):
            claro = vazia(LADO, ALTO)
            ImageDraw.Draw(claro).ellipse((meio - raio, ALTO - 16 - raio, meio + raio, ALTO - 16 + raio), fill=cor("FF9A30", forca))
            img.alpha_composite(claro)
        por(img, fogueira((passo + k) % 2), meio - 6, ALTO - 20)
    return img


def rodape_do_arraia():
    img = vazia(49, RODAPE)
    ImageDraw.Draw(img).line((0, 1, 49, 1), fill=cor("B8B0A0"))
    for k, c in enumerate(("E84A46", "FFD63C", "48BE60", "4A9CF0", "F67A20", "F682BE", "F2F4F4")):
        por(img, pintado(["xxxxxx", "xxxxxx", "xxxxxx", "xxxxxx", "xx..xx", "x....x"], x=cor(c)), 7 * k, 2)
    return img


def cascata(direita, passo):
    """O doce de leite descendo sem pressa, uma cortina por cima da outra. Em oito passos o desenho se repete."""
    altura, salto = 48, 12
    sorte = random.Random(88 if direita else 8)
    # As pontas que escorrem de cada cortina: onde, quanto descem, e a meia largura.
    pontas = [[(k * 11 + sorte.randrange(5), sorte.randrange(4, 24), sorte.choice((3, 4, 4, 5))) for k in range(8)] for _ in range(2)]

    def beirada(qual, x):
        fundo, brilho = 1.5 + 1.5 * math.sin(2 * math.pi * x / 27.0 + qual), False
        for meio, desce, meia in pontas[qual % 2]:
            longe = abs(x - meio)
            if longe <= meia:
                desta = desce - 1.1 * longe * longe / meia
                if desta > fundo:
                    fundo, brilho = desta, x == meio - 1 or (meia > 4 and x == meio - 2)
        return round(fundo), brilho

    img = vazia(LADO, ALTO)
    for x in range(LADO):
        beiradas = [beirada(0, x), beirada(1, x)]
        for qual in range(-3, ALTO // altura + 2):
            de = altura * (qual - 1) + salto * passo + beiradas[(qual - 1) % 2][0]
            ate, brilho = altura * qual + salto * passo + beiradas[qual % 2][0], beiradas[qual % 2][1]
            for y in range(max(0, de), min(ALTO, ate)):
                falta, passou = ate - 1 - y, y - de
                if falta == 0:
                    c = cor("8E5218")
                elif passou < 3:
                    c = cor("9A5C1E")
                elif falta < 3 or passou < 6:
                    c = CORES["D"]
                elif brilho and 4 <= falta <= 13:
                    c = luz(255) if falta in (5, 6) else CORES["l"]
                else:
                    c = CORES["d"]
                # Um tom abaixo do doce das outras artes: aqui ele e uma parede inteira ao lado do campo.
                img.putpixel((x, y), mistura(c, ESCURO, 0.2))
    d = ImageDraw.Draw(img)
    # As latas que vieram junto.
    lata = contorno(por(vazia(14, 16), arte(["..WWWWWWWW..", ".WggggggggW.", "eWWWWWWWWWWE", "eeeeeeeeeeeE", "erwwrrrrrrrR", "erwkwwkwrrrR", "erwwwwwwrrrR", "errppppprrrR", "errrpprrrrrR",
                                              "eeeeeeeeeeeE", "WWWWWWWWWWWg", ".gggggggggg."]), 1, 2))
    for k, y in ((0, 96 if direita else 214), (2, 40), (3, 252), (1, 318), (0, 330 if direita else 356)):
        meio = coluna(direita, k, 17)
        if 0 <= meio - 7 and meio + 7 <= LADO:
            boia = y + 2 * ((passo + k) % 4 in (1, 2))
            por(img, lata, meio - 7, boia)
            d.line((meio - 5, boia + 14, meio + 4, boia + 14), fill=CORES["l"])
            d.line((meio - 6, boia + 15, meio + 5, boia + 15), fill=CORES["d"])
    # A boca do tacho, em cima.
    d.rectangle((0, 0, LADO, 7), fill=cor("B06A3A"))
    d.line((0, 1, LADO, 1), fill=cor("E8A878"))
    d.line((0, 6, LADO, 6), fill=cor("7E4422"))
    d.line((0, 7, LADO, 7), fill=ESCURO)
    for x in range(3, LADO, 13):
        d.rectangle((x, 3, x + 1, 4), fill=cor("F0C09C"))
    return img


def rodape_da_cascata():
    w = 66
    img = vazia(w, RODAPE)
    for x in range(w):
        a = 2 * math.pi * x / w
        topo = 3 + round(1.2 * math.sin(3 * a) + 0.9 * math.sin(5 * a + 1))
        for y in range(max(0, topo), RODAPE):
            img.putpixel((x, y), CORES["l"] if y == topo else CORES["d"] if y < topo + 4 else CORES["D"])
        if x % 11 < 5:
            img.putpixel((x, min(RODAPE - 1, topo + 3)), CORES["l"])
    por(img, arte([".l.", "lwl", ".l."]), 18, 4)
    por(img, arte([".l.", "lwl", ".l."]), 49, 5)
    return img


def capivara_na_agua(em_cima, passo):
    """De frente, so a cabeca de fora, com o que resolveram por em cima dela."""
    img = vazia(17, 25)
    cabeca = arte(["..MM.....MM..", "..mmmmmmmmm..", ".mmmmmmmmmmm.", ".mkkmmmmmkkm.", ".mmmmmmmmmmm.", ".mmMMMMMMMmm.", ".mMMkMMMkMMm.", ".mMMMMMMMMMm.", ".mMMMMMMMMMm."])
    por(img, cabeca, 2, 12)
    if em_cima == 0:
        por(img, arte(["..v..", ".ooo.", "oooOo", ".oOo."]), 6, 9)
    elif em_cima == 1:
        por(img, arte(["..yy...", ".yyyy..", "ooyky..", "..yyyyy", "..yyyyy", "..yyyY."]), 5, 7)
    elif em_cima == 2:
        # O quero-quero, que nao larga do pe de ninguem.
        por(img, pintado(["..k....", ".wkw...", "rkkw...", "..kgggg", "..wwggk", "..www..", "..r.r.."], k=cor("24242E")), 5, 6)
    img = contorno(img)
    d = ImageDraw.Draw(img)
    abre = passo
    d.line((2 - abre, 21, 14 + abre, 21), fill=cor("BCE8F4"))
    d.line((1, 22 + abre, 15, 22 + abre), fill=cor("5AA0BC"))
    return img


def lagoa(direita, passo):
    """A agua, as vitorias-regias e as donas do lugar, que olham e nao comentam."""
    sorte = random.Random(15 if direita else 51)
    img = degrade(LADO, ALTO, cor("1F5468"), cor("173E54"))
    d = ImageDraw.Draw(img)
    for _ in range(150):
        x, y = sorte.randrange(-4, LADO), sorte.randrange(ALTO)
        x += passo * (1 if y % 2 else -1)
        d.line((x, y, x + sorte.randrange(3, 8), y), fill=cor(sorte.choice(("2A6A80", "347C92", "1A4A60"))))
    folha = contorno(por(vazia(13, 8), arte(["...vvvvv...", ".vvvvVvvvv.", "vvvvVvvv...", "vvvVvvvvvvv", ".vvvvvvvvv.", "...VVVVV..."]), 1, 1), cor("143A44"))
    flor = arte([".p.p.", "ppwpp", ".pyp."])
    for k in range(5):
        meio = coluna(direita, k, 17)
        if meio - 8 < 0 or meio + 9 > LADO:
            meio = min(LADO - 9, max(8, meio))
            if k:
                continue
        for n, y in enumerate(range(-2 + (k * 19) % 36, ALTO - 12, 38)):
            if (n + k) % 3 == 2:
                por(img, folha, meio - 6, y + 12 + passo % 2)
                if (n + k) % 2 == 0:
                    por(img, flor, meio - 2, y + 10 + passo % 2)
                continue
            bicho = capivara_na_agua((n * 2 + k + (1 if direita else 0)) % 4, passo if (n + k) % 2 else 1 - passo)
            encaixar(img, bicho, meio - 8, y)
    return img


def rodape_da_lagoa():
    sorte = random.Random(12)
    img = vazia(80, RODAPE)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 6, 80, RODAPE), fill=cor("1F5468"))
    for x in range(0, 80, 9):
        d.line((x, 8 + x % 2, x + 5, 8 + x % 2), fill=cor("347C92"))
    for _ in range(46):
        x, alto = sorte.randrange(80), sorte.randrange(2, 7)
        d.line((x, 10 - alto, x, 10), fill=cor(sorte.choice(("3C7848", "4C8C54", "28532F"))))
    for x in (14, 47, 71):
        d.line((x, 2, x, 9), fill=cor("4C8C54"))
        d.rectangle((x, 1, x + 1, 4), fill=cor("8A5A34"))
    return img


def caixa(largo, alto, falantes, neon, passo):
    """Uma caixa de som: 'falantes' sao (x, y, raio), e o cone entra e sai com a batida."""
    img = vazia(largo, alto)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 0, largo - 1, alto - 1), fill=cor("16151F"), outline=cor("0A0910"))
    d.line((1, 1, largo - 2, 1), fill=cor("34323F"))
    d.line((1, 1, 1, alto - 2), fill=cor("2A2834"))
    for x, y, r in falantes:
        d.ellipse((x - r, y - r, x + r, y + r), fill=neon)
        d.ellipse((x - r + 1, y - r + 1, x + r - 1, y + r - 1), fill=cor("3A3846"))
        m = max(1, r - 2 - passo)
        d.ellipse((x - m, y - m, x + m, y + m), fill=cor("211F2B"))
        m = max(1, r // 3 + passo)
        d.ellipse((x - m, y - m, x + m, y + m), fill=cor("6A6880"))
        d.point((x - m // 2, y - m // 2), fill=cor("B4B2CC"))
    return img


def paredao(direita, passo):
    """As caixas de som ate o ceu. Com a batida so o cone se mexe: luz piscando no canto do olho cansa."""
    img = vazia(LADO, ALTO)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 0, LADO, ALTO), fill=cor("0C0B12"))
    cores = [cor(c) for c in ("D83C90", "36B4C8", "D8B43C", "6CC854")]
    y, n = 0, 0
    while y < ALTO:
        # No trilho: uma corneta dupla e um medio, um depois do outro.
        neon = cores[n % 4]
        if n % 2 == 0:
            um = caixa(TRILHO, 22, ((7, 6, 4), (7, 15, 4)), neon, passo)
        else:
            um = caixa(TRILHO, 18, ((7, 9, 6),), neon, passo)
        por(img, um, 0 if direita else FORA, y)
        y += um.height
        d.rectangle((0 if direita else FORA, y, (0 if direita else FORA) + TRILHO - 1, y + 1), fill=neon)
        y += 2
        n += 1
    y, n = 0, 0
    while y < ALTO:
        # Do lado de fora, os graves.
        neon = cores[(n + 1) % 4]
        if n % 3 == 2:
            um = caixa(FORA, 20, tuple((8 + 12 * k, 10, 5) for k in range(5)), neon, passo)
        else:
            um = caixa(FORA, 40, ((17, 20, 15), (49, 20, 15)), neon, passo)
        por(img, um, TRILHO if direita else 0, y)
        y += um.height
        x0 = TRILHO if direita else 0
        d.rectangle((x0, y, x0 + FORA - 1, y + 1), fill=neon)
        y += 2
        n += 1
    return img


def rodape_do_paredao():
    """A multidao da marcha, de costas e de bracos para cima."""
    sorte = random.Random(29)
    jeitos = (["s......s", "s......s", "s.hhhh.s", "cchhhhcc", ".chhhhc.", ".cccccc.", ".cccccc.", ".cccccc.", ".cccccc."],
              ["ww......", "ww......", "s.hhhh..", "cchhhh..", ".chhhhc.", ".cccccc.", ".cccccc.", ".cccccc.", ".cccccc."],
              ["........", ".ss..ss.", ".shhhhs.", ".chhhhc.", ".chhhhc.", ".cccccc.", ".cccccc.", ".cccccc.", ".cccccc."],
              [".......s", ".......s", "..hhhh.s", "..hhhhcc", ".chhhhc.", ".cccccc.", ".cccccc.", ".cccccc.", ".cccccc."])
    img = vazia(108, RODAPE)
    for k in range(12):
        quem = pintado(jeitos[(k * 3 + k // 4) % 4], h=cor(sorte.choice(CABELOS)), s=cor(sorte.choice(PELES)), c=cor(sorte.choice(ROUPAS)))
        por(img, contorno(por(vazia(10, 12), quem, 1, 1 + (k * 5) % 3)), 9 * k, 0)
    return img


def moldura(chave, quadros, rodape, icone):
    """'quadros': pares (esquerda, direita). 'icone': a altura do pedaco do trilho esquerdo que vai para a loja, num
    quadro de madeira; ou a arte dele, de 20 x 20."""
    folha = lado_a_lado([lado_a_lado(par) for par in quadros])
    gravar(chave, folha)
    gravar(chave + "-rodape", rodape)
    if not isinstance(icone, Image.Image):
        icone = folha.crop((LADO - 20, icone, LADO, icone + 20))
    img = vazia(24, 24)
    ImageDraw.Draw(img).rectangle((0, 0, 23, 23), fill=cor("6A4424"))
    d = ImageDraw.Draw(img)
    d.line((0, 0, 23, 0), fill=cor("C08C4E"))
    d.line((0, 0, 0, 23), fill=cor("C08C4E"))
    por(img, icone, 2, 2)
    gravar(chave + "-icone", img)


# ---- As barras ----

def luz(a):
    return (255, 255, 255, a)


def sombra(a):
    return (0, 0, 0, a)


def ladrilho(w):
    img = vazia(w, BARRA + 2 * FOLGA)
    return img, ImageDraw.Draw(img)


def misturar_ponto(img, x, y, c):
    if 0 <= x < img.width and 0 <= y < img.height:
        ponto = Image.new("RGBA", (1, 1), c)
        img.alpha_composite(ponto, (x, y))


def barra_de_doce():
    """O doce por cima, escorrendo: embaixo dele ainda se ve a cor da nota."""
    w = 44
    cheio, _ = ladrilho(w)
    for x in range(w):
        a = 2 * math.pi * x / w
        ate = 8.6 + 1.4 * math.sin(2 * a + 0.6) + 1.2 * math.sin(5 * a)
        for meio, fundo, raio in ((9, 14, 2.6), (26, 12, 2.4), (38, 15, 2.2)):
            if abs(x - meio) <= raio:
                ate = max(ate, fundo - abs(x - meio) ** 2 / 3)
        de = 2 if 1.0 < math.sin(3 * a + 1.0) + 1.0 else 3
        for y in range(de, int(ate) + 1):
            cheio.putpixel((x, y), CORES["l"] if y == de + 1 else CORES["D"] if y >= int(ate) else CORES["d"])
    for x, y in ((9, 11), (26, 9), (38, 12)):
        cheio.putpixel((x - 1, y), CORES["l"])
    vazio, d = ladrilho(w)
    for x in range(0, w, 4):
        d.line((x, 4, x, 15), fill=luz(16))
    # A frente do doce, gorda e lisa, que engole a barra.
    ponta = contorno(por(vazia(13, 20), arte([
        "dddddd.....", "dllllddd...", "dlwwlldddd.", "ddlllddddd.", "ddddddddddd", "ddddddddddd", "ddddddddddd", "ddddddddddd", "ddddddddddD", "ddddddddddD",
        "dddddddddD.", "dddddddddD.", "ddDDddddD..", "dD..DDdD...", "D.....D...."]), 0, 2))
    return cheio, vazio, [ponta]


def barra_de_supino():
    w = 32
    cheio, d = ladrilho(w)
    for x in range(w):
        for y in range(3, 17):
            if (x + y) % 4 == 0 or (x - y) % 4 == 0:
                cheio.putpixel((x, y), sombra(70))
    d.rectangle((0, 3, 2, 16), fill=sombra(120))
    d.line((1, 3, 1, 16), fill=luz(120))
    vazio, d = ladrilho(w)
    for y, c in ((8, "D8DEEA"), (9, "A6AEC0"), (10, "8890A6"), (11, "5C6278")):
        d.line((0, y, w, y), fill=cor(c))
    for x in range(0, w, 3):
        d.point((x, 9), fill=cor("7A8298"))
        d.point((x + 1, 10), fill=cor("6A7288"))
    ponta = vazia(17, 20)
    d = ImageDraw.Draw(ponta)
    for x, larg, y0, y1, c, claro in ((0, 4, 0, 19, "C42A36", "F06A6A"), (5, 4, 1, 18, "2450B4", "6E9CF0"), (10, 3, 4, 15, "E0A81C", "FFE48A")):
        d.rectangle((x, y0, x + larg - 1, y1), fill=ESCURO)
        d.rectangle((x, y0 + 1, x + larg - 1, y1 - 1), fill=cor(c))
        d.line((x, y0 + 1, x, y1 - 1), fill=cor(claro))
        d.line((x + larg, y0 + 1, x + larg, y1 - 1), fill=ESCURO)
    d.rectangle((14, 7, 16, 12), fill=cor("D8DEEA"))
    d.line((14, 12, 16, 12), fill=cor("5C6278"))
    return cheio, vazio, [ponta]


def barra_da_tijuca():
    """O mar na cor da nota, a areia no que falta, e quem surfa e uma capivara."""
    w = 48
    cheio, _ = ladrilho(w)
    for x in range(w):
        a = 2 * math.pi * x / w
        crista = 3 + round(1.2 + 1.2 * math.sin(2 * a))
        for y in range(3, crista):
            cheio.putpixel((x, y), luz(90))
        cheio.putpixel((x, crista), luz(235))
        for base, forca, fase in ((8, 90, 0.8), (12, 60, 2.4)):
            misturar_ponto(cheio, x, base + round(1.1 * math.sin(3 * a + fase)), luz(forca))
        for y in range(13, 17):
            misturar_ponto(cheio, x, y, sombra(22 * (y - 12)))
    vazio, d = ladrilho(w)
    d.rectangle((0, 3, w, 16), fill=cor("6E5A40"))
    sorte = random.Random(6)
    for _ in range(70):
        vazio.putpixel((sorte.randrange(w), sorte.randrange(3, 17)), cor(sorte.choice(("7E684A", "5E4C36", "8A7452"))))
    por(vazio, arte(["..rwr..", ".rrwrr.", "rrwwwrr", "...E...", "...E...", "...E...", "...E..."]), 8, 6)
    por(vazio, arte(["o.o.o", ".ooo.", "ooooo", ".o.o."]), 26, 10)
    por(vazio, arte([".vv.", "vvvv", "vwwv", ".vv."]), 38, 8)
    pontas = []
    for k in range(2):
        img = vazia(24, 20)
        d = ImageDraw.Draw(img)
        y = 1 - k
        # A onda quebrando na frente.
        d.arc((10, 3, 27, 18), 180, 290, fill=luz(255), width=2)
        for px, py in ((12, 5 + k), (15, 3), (18, 3 + k), (20, 6), (22, 9 - k), (21, 12 + k), (23, 14)):
            d.rectangle((px, py, px + 1, py + 1), fill=luz(255))
        por(img, contorno(por(vazia(15, 14), arte([".......m.m...", ".......mmmmm.", ".......mmkmmm", "..mmmmmmmmMMM", ".mmmmmmmmmMM.", ".mmmmmmmmm...", ".mMmmmmMm....", ".mM....Mm....",
                                                    "yyyyyyyyyyyyy", ".rrrrrrrrrrr."]), 1, 1)), 0, 3 + y)
        pontas.append(img)
    return cheio, vazio, pontas


def barra_de_ouro():
    """Os lingotes, com a cor da nota na chapa do meio."""
    w = 36
    cheio, d = ladrilho(w)
    for y in range(3, 17):
        d.line((0, y, w - 1, y), fill=mistura(cor("FFE07A"), cor("B87A1C"), (y - 3) / 13))
    d.line((0, 3, w - 2, 3), fill=cor("FFF8D0"))
    d.line((0, 3, 0, 16), fill=cor("FFF0A8"))
    d.line((1, 16, w - 1, 16), fill=cor("7A4A12"))
    d.line((w - 1, 3, w - 1, 16), fill=cor("5A3410"))
    d.line((w - 2, 4, w - 2, 15), fill=cor("9A6418"))
    d.rectangle((5, 5, w - 7, 14), fill=(0, 0, 0, 0), outline=cor("7A4A12"))
    d.line((6, 6, w - 8, 6), fill=sombra(90))
    d.line((6, 13, w - 8, 13), fill=luz(110))
    por(cheio, pintado(["xxx.xxx.xxx", "x.x.x.x.x.x", "xxx.xxx.xxx", "..x...x...x", "xxx.xxx.xxx"], x=cor("3A220C")), 12, 7)
    vazio, d = ladrilho(w)
    d.rectangle((0, 3, w, 16), fill=cor("1A1C44"))
    for x in range(w):
        for y in range(3, 17):
            if (x + y) % 12 == 0 or (x - y) % 12 == 0:
                vazio.putpixel((x, y), cor("2C3070"))
    for x in range(0, w, 12):
        vazio.putpixel((x % w, 12), cor("E0B040"))
        vazio.putpixel(((x + 6) % w, 6), cor("E0B040"))
    brilhos = []
    for tamanho in (0, 2, 4, 2):
        img = vazia(13, 20)
        for t in range(tamanho + 1):
            for x, y in ((6 + t, 8), (6 - t, 8), (6, 8 + t), (6, 8 - t)):
                img.putpixel((x, y), luz(255 if t < 3 else 170))
        if tamanho == 4:
            for x, y in ((5, 7), (7, 7), (5, 9), (7, 9)):
                img.putpixel((x, y), luz(200))
        brilhos.append(img)
    return cheio, vazio, brilhos


def barra_barra():
    """O que passou e codigo; o que falta e comentario."""
    w = 70
    cheio, _ = ladrilho(w)
    for x in range(w):
        for y in range(3, 17):
            if (x + y) % 14 in (0, 1, 5, 6):
                cheio.putpixel((x, y), luz(120) if (x + y) % 14 in (0, 5) else luz(60))
    vazio, d = ladrilho(w)
    d.rectangle((0, 3, w, 16), fill=cor("121A18"))
    por(vazio, miudo("// TODO: ESTUDAR", cor("5C9468")), 4, 6)
    cursor = vazia(7, 20)
    ImageDraw.Draw(cursor).rectangle((1, 4, 5, 15), fill=luz(255), outline=ESCURO)
    return cheio, vazio, [cursor, vazia(7, 20)]


def barra_de_sabao():
    w = 42
    sorte = random.Random(4)
    cheio, d = ladrilho(w)
    bolhas = [(sorte.randrange(w), sorte.randrange(4, 14), sorte.choice((1, 1, 2, 2, 3))) for _ in range(17)]
    for x, y, r in bolhas:
        for volta in (-w, 0, w):
            d.ellipse((x + volta - r, y - r, x + volta + r, y + r), fill=luz(60), outline=luz(190))
            d.point((x + volta - r // 2, y - r // 2), fill=luz(255))
    for x in range(w):
        # A espuma, em cima.
        if (x * 5) % 7 < 4:
            cheio.putpixel((x, 3), luz(230))
        if (x * 3) % 7 < 3:
            cheio.putpixel((x, 4), luz(200))
    d.rectangle((0, 0, w, 2), fill=(0, 0, 0, 0))
    d.rectangle((0, 17, w, 19), fill=(0, 0, 0, 0))
    vazio, d = ladrilho(w)
    d.rectangle((0, 3, w, 16), fill=cor("1C2C3C"))
    for x in range(0, w, 14):
        d.line((x, 3, x, 16), fill=cor("2E465C"))
    d.line((0, 10, w, 10), fill=cor("2E465C"))
    for x, y in ((5, 6), (19, 12), (24, 5), (33, 13), (37, 7)):
        d.line((x, y, x, y + 1), fill=cor("8CC8F0"))
    pontas = []
    for k in range(2):
        img = vazia(27, 20)
        por(img, contorno(por(vazia(23, 14), pintado([".xxxxxxxxxxxxxxxxxxx.", "xlllllllllllllllllxx", "xlxxxxxxxxxxxxxxxxxXx", "xlxx.xxx.xx.xxx.xxxXx".replace(".", "X"), "xlxxXXXXXXXXXXXxxxxXx",
                                                         "xlxxXxxxxxxxxxXxxxxXx", "xlxxXXXXXXXXXXXxxxxXx", "xlxxxxxxxxxxxxxxxxxXx", "xxxxxxxxxxxxxxxxxxXXx", "xXXXXXXXXXXXXXXXXXXXx", ".XXXXXXXXXXXXXXXXXXX."],
                                                        x=cor("7CC4F4"), X=cor("4A8CC8"), l=cor("D8F2FF")), 1, 1)), 0, 4)
        d = ImageDraw.Draw(img)
        for x, y, r in ((3, 15 - k, 2), (8, 16, 1), (13, 15 + k, 2), (18, 16, 1), (24, 5 - k, 2), (23, 11 + k, 1), (20, 2 + k, 1)):
            d.ellipse((x - r, y - r, x + r, y + r), fill=luz(235), outline=cor("9CD4F4"))
        pontas.append(img)
    return cheio, vazio, pontas


def barra_de_cereal():
    w = 40
    sorte = random.Random(13)
    cheio, d = ladrilho(w)
    for _ in range(46):
        x, y = sorte.randrange(w), sorte.randrange(3, 16)
        c = cor(sorte.choice(("E8C88A", "E8C88A", "D0A05C", "B8803C", "F4E0B0")))
        largo = sorte.choice((1, 2, 3))
        for px in range(x, x + largo + 1):
            cheio.putpixel((px % w, y), c)
        for px in range(x, x + largo):
            cheio.putpixel((px % w, min(16, y + 1)), mistura(c, ESCURO, 0.3))
    for x, y, c in ((5, 6, "4A2438"), (17, 11, "4A2438"), (28, 5, "4A2438"), (35, 12, "4A2438"), (11, 13, "8A5A2E"), (23, 8, "8A5A2E")):
        d.rectangle((x, y, x + 2, y + 1), fill=cor(c))
        d.point((x, y), fill=mistura(cor(c), luz(255), 0.4))
    vazio, d = ladrilho(w)
    d.rectangle((0, 3, w, 16), fill=cor("7A2434"))
    d.rectangle((0, 3, w, 5), fill=cor("9A3444"))
    d.rectangle((0, 14, w, 16), fill=cor("5A1826"))
    por(vazio, miudo("LIGHT", cor("F4E0B0")), 11, 5)
    ponta = vazia(9, 20)
    # A embalagem rasgada.
    for y in range(3, 17):
        ate = 5 + (y % 4 if y % 4 < 3 else 1)
        for x in range(9):
            if x >= 8 - ate:
                ponta.putpixel((x, y), cor("D8DEEA") if (x + y) % 3 else cor("8C94A8"))
    return cheio, vazio, [contorno(ponta)]


def barra_de_rolagem():
    w = 16
    cheio, _ = ladrilho(w)
    vazio, _ = ladrilho(w)
    for x in range(w):
        for y in range(3, 17):
            if (x + y) % 2 == 0:
                cheio.putpixel((x, y), luz(70))
            vazio.putpixel((x, y), cor("4A4E5E") if (x + y) % 2 else cor("363A48"))
    pontas = []
    seta = contorno(por(vazia(9, 13), arte(["w......", "ww.....", "www....", "wwww...", "wwwww..", "wwwwww.", "wwww...", "w.ww...", "...ww..", "...ww.."]), 1, 1))
    for k in range(2):
        img = vazia(26, 20)
        d = ImageDraw.Draw(img)
        d.rectangle((0, 2, 21, 17), fill=ESCURO)
        d.rectangle((1, 3, 20, 16), fill=cor("C4C8D4"))
        d.line((1, 3, 20, 3), fill=luz(255))
        d.line((1, 3, 1, 16), fill=luz(255))
        d.line((1, 16, 20, 16), fill=cor("747A8C"))
        d.line((20, 3, 20, 16), fill=cor("747A8C"))
        for x in (8, 11, 14):
            d.line((x, 7, x, 12), fill=cor("747A8C"))
            d.line((x + 1, 7, x + 1, 12), fill=luz(255))
        por(img, seta, 15 + k, 7)
        pontas.append(img)
    return cheio, vazio, pontas


def codigo_de_barras():
    larguras = (2, 1, 1, 3, 1, 2, 3, 1, 1, 1, 2, 2, 1, 3, 2, 1, 1, 2, 3, 2, 1, 1, 2, 1, 1, 2, 3, 1)
    w = sum(larguras)
    cheio, d = ladrilho(w)
    vazio, e = ladrilho(w)
    d.rectangle((0, 3, w, 16), fill=luz(120))
    e.rectangle((0, 3, w, 16), fill=cor("2A2C38"))
    x = 0
    for k, largo in enumerate(larguras):
        if k % 2 == 0:
            d.rectangle((x, 3, x + largo - 1, 16), fill=cor("14121C"))
            e.rectangle((x, 3, x + largo - 1, 16), fill=cor("16161E"))
        x += largo
    pontas = []
    for forca in (255, 150):
        img = vazia(11, 20)
        d = ImageDraw.Draw(img)
        for longe, a in ((5, 26), (4, 44), (3, 70), (2, 104), (1, 150)):
            d.rectangle((5 - longe, 1, 5 + longe, 18), fill=cor("FF2A2A", a * forca // 255))
        d.line((5, 0, 5, 19), fill=cor("FFD8D0", forca))
        pontas.append(img)
    return cheio, vazio, pontas


def barra_da_calca():
    w = 32
    cheio, d = ladrilho(w)
    for x in range(w):
        for y in range(3, 17):
            if (x + 2 * y) % 4 == 0:
                cheio.putpixel((x, y), sombra(74))
            elif (x + 2 * y) % 4 == 2:
                cheio.putpixel((x, y), luz(40))
    d.rectangle((0, 3, w, 3), fill=luz(110))
    # A dobra, e a costura dupla.
    d.line((0, 6, w, 6), fill=sombra(150))
    for x in range(0, w, 4):
        d.line((x, 8, x + 2, 8), fill=cor("F6A23C"))
        d.line((x, 9, x + 2, 9), fill=cor("8E5218", 160))
        d.line((x, 13, x + 2, 13), fill=cor("F6A23C"))
        d.line((x, 14, x + 2, 14), fill=cor("8E5218", 160))
    vazio, d = ladrilho(w)
    d.rectangle((0, 3, w, 16), fill=cor("26304C"))
    for x in range(w):
        for y in range(3, 17):
            if (x + 2 * y) % 4 == 0:
                vazio.putpixel((x, y), cor("303C5C"))
    d.line((0, 6, w, 6), fill=cor("161C30"))
    # O giz e os alfinetes de quem marcou.
    for x in range(0, w, 6):
        d.line((x, 11, x + 2, 11), fill=cor("B8C0D8"))
    for x, c in ((8, "E84A46"), (24, "FFD63C")):
        d.line((x, 8, x + 5, 13), fill=cor("D8DEEA"))
        d.rectangle((x - 2, 6, x, 8), fill=cor(c))
        d.point((x - 2, 6), fill=luz(255))
    pontas = []
    for k in range(2):
        img = vazia(26, 20)
        d = ImageDraw.Draw(img)
        y = 9 + 2 * k
        d.line([(0, 8), (3, 5 + 3 * k), (6, 8 + 2 * k), (9, y)], fill=cor("F6A23C"), width=1)
        d.rectangle((8, y - 1, 13, y + 1), fill=cor("D8DEEA"))
        d.line((9, y, 11, y), fill=ESCURO)
        d.line((13, y, 24, y), fill=cor("F4F6FF"))
        d.line((13, y + 1, 20, y + 1), fill=cor("8C94A8"))
        pontas.append(contorno(img))
    return cheio, vazio, pontas


def barra_de_chocolate():
    """O recheio e a cor da nota."""
    w = 16
    claro, meio, escuro, fundo = cor("A8683C"), cor("7A4424"), cor("532A14"), cor("341808")
    cheio, d = ladrilho(w)
    d.rectangle((0, 3, w - 1, 16), fill=meio)
    d.line((0, 3, w - 2, 3), fill=claro)
    d.line((0, 3, 0, 16), fill=claro)
    d.line((0, 16, w - 1, 16), fill=fundo)
    d.line((w - 1, 3, w - 1, 16), fill=fundo)
    d.rectangle((3, 6, w - 5, 13), fill=(0, 0, 0, 0), outline=escuro)
    d.line((4, 7, w - 6, 7), fill=sombra(80))
    d.line((4, 12, w - 6, 12), fill=luz(90))
    d.line((w - 4, 6, w - 4, 14), fill=claro)
    d.line((3, 14, w - 4, 14), fill=claro)
    vazio, d = ladrilho(w)
    # O papel-aluminio amassado.
    d.rectangle((0, 3, w, 16), fill=cor("3E4356"))
    for a, b, c in (((0, 3), (7, 3), (3, 10)), ((8, 16), (15, 16), (12, 8)), ((10, 3), (15, 7), (8, 9))):
        d.polygon([a, b, c], fill=cor("50566A"))
    d.line((3, 10, 0, 16), fill=cor("2C3040"))
    d.line((3, 10, 12, 8), fill=cor("2C3040"))
    d.line((7, 3, 3, 10), fill=cor("767C92"))
    d.line((12, 8, 8, 16), fill=cor("767C92"))
    # A mordida: ninguem parou no primeiro.
    ponta = vazia(11, 20)
    d = ImageDraw.Draw(ponta)
    for y in range(3, 17):
        ate = (5, 7, 8, 7, 5, 4, 6, 8, 9, 8, 6, 4, 6, 7)[y - 3]
        d.line((0, y, ate, y), fill=meio)
        d.point((ate, y), fill=claro if y % 5 else escuro)
        d.point((max(0, ate - 1), y), fill=escuro)
    d.line((0, 3, 4, 3), fill=claro)
    d.line((0, 16, 6, 16), fill=fundo)
    return cheio, vazio, [contorno(ponta)]


CORACAO = [".xxx...xxx.", "xxxxx.xxxxx", "xxxxxxxxxxx", "xxxxxxxxxxx", "xxxxxxxxxxx", ".xxxxxxxxx.", "..xxxxxxx..", "...xxxxx...", "....xxx....", ".....x....."]


def barra_de_vida():
    """Os coracoes sao buracos no escuro: a cor deles e a da nota."""
    w = 15
    cheio, d = ladrilho(w)
    d.rectangle((0, 3, w, 16), fill=cor("16141F"))
    vazio, d = ladrilho(w)
    d.rectangle((0, 3, w, 16), fill=cor("16141F"))
    for y, linha in enumerate(CORACAO):
        for x, c in enumerate(linha):
            if c == "x":
                cheio.putpixel((2 + x, 5 + y), (0, 0, 0, 0))
                vazio.putpixel((2 + x, 5 + y), cor("2A2836"))
    for x, y in ((4, 6), (5, 6), (4, 7)):
        cheio.putpixel((x, y), luz(230))
        vazio.putpixel((x, y), cor("4A4860"))
    for x, y in ((11, 9), (10, 10), (9, 11), (8, 12), (11, 8)):
        cheio.putpixel((x, y), sombra(80))
    pontas = []
    for k in range(2):
        img = vazia(19, 20)
        maior = pintado(CORACAO, x=CORES["r"])
        maior = maior.resize((13 + 2 * k, 12 + 2 * k), Image.NEAREST)
        x, y = (19 - maior.width) // 2, (20 - maior.height) // 2
        por(img, maior, x, y)
        d = ImageDraw.Draw(img)
        d.rectangle((x + 2, y + 2, x + 3, y + 3), fill=cor("FFC8C8"))
        # O curativo da aula de hoje.
        por(img, pintado([".xx....", "xxxx...", ".xxyx..", "..xyxx.", "...xxxx", "....xx."], x=cor("F2CDA8"), y=cor("C08C5A")), 7, 7)
        pontas.append(contorno(img))
    return cheio, vazio, pontas


def barra_de_progresso():
    texto = miudo("CARREGANDO...", cor("6E748C"))
    w = 70
    cheio, d = ladrilho(w)
    vazio, e = ladrilho(w)
    e.rectangle((0, 3, w, 16), fill=cor("1C1E2A"))
    por(vazio, texto, (w - texto.width) // 2, 6)
    for x in range(0, w, 10):
        d.rectangle((x + 8, 3, x + 9, 16), fill=cor("1C1E2A"))
        d.line((x, 3, x + 7, 3), fill=cor("1C1E2A"))
        d.line((x, 16, x + 7, 16), fill=cor("1C1E2A"))
        d.rectangle((x, 5, x + 7, 7), fill=luz(120))
        d.rectangle((x, 13, x + 7, 15), fill=sombra(60))
    pontas = []
    for k in range(8):
        img = vazia(19, 20)
        d = ImageDraw.Draw(img)
        d.ellipse((1, 1, 17, 17), fill=cor("1C1E2A"), outline=ESCURO)
        for n in range(8):
            a = 2 * math.pi * n / 8 - math.pi / 2
            x, y = 9 + 5.4 * math.cos(a), 9 + 5.4 * math.sin(a)
            forca = 1.0 - ((k - n) % 8) / 8.0
            d.rectangle((round(x) - 1, round(y) - 1, round(x) + 1, round(y) + 1), fill=mistura(cor("2C3044"), luz(255), forca * forca))
        pontas.append(img)
    return cheio, vazio, pontas


def forcando():
    """Quem empurra a barra na marra, com a mola do outro lado."""
    w = 24
    cheio, _ = ladrilho(w)
    for x in range(w):
        for y in range(3, 17):
            onda = (x + abs(y - 9.5)) % 12
            if onda < 3:
                cheio.putpixel((x, y), luz(70))
            elif onda < 4:
                cheio.putpixel((x, y), sombra(60))
    vazio, d = ladrilho(w)
    d.rectangle((0, 3, w, 16), fill=cor("1E2030"))
    for x in range(0, w, 6):
        d.line((x, 14, x + 3, 5), fill=cor("5C6278"))
        d.line((x + 3, 5, x + 6, 14), fill=cor("A8B0C4"))
        d.line((x + 1, 14, x + 4, 5), fill=cor("444A5C"))
    pontas = []
    corpos = (
        ["......hhh...", ".....hhhhs..", ".....hhsks..", ".....hssss..", "...ccccs.sss", "..ccccccsss.", ".ccccccc.sss", ".cccccccss..", "..cccc......", ".PPPP.......", "PPPPPP......", "PP..PPP.....", "tt....tt...."],
        ["............", "......hhh...", ".....hhhhs..", ".....hhsks..", "....chssss.s", "..cccccsssss", ".cccccccs.ss", "ccccccccssss", ".ccccc......", "PPPPP.......", "PP.PPPP.....", "tt...PPP....", "......tt...."])
    for k, corpo in enumerate(corpos):
        img = vazia(26, 20)
        por(img, contorno(por(vazia(17, 17), pintado(corpo, h=cor("5A3420"), s=cor("E8B48C"), c=CORES["y"], P=cor("2F4F92"), t=CORES["w"]), 2, 2)), 1, 2)
        d = ImageDraw.Draw(img)
        # A chapa, que entorta um pouco.
        d.rectangle((17 + k, 1, 21 + k, 18), fill=ESCURO)
        d.rectangle((18 + k, 2, 20 + k, 17), fill=cor("C4C8D4"))
        d.line((18 + k, 2, 18 + k, 17), fill=luz(255))
        d.line((20 + k, 2, 20 + k, 17), fill=cor("747A8C"))
        for x, y in (((4, 3), (2, 6)) if k == 0 else ((5, 1), (1, 5))):
            d.line((x, y, x, y + 1), fill=CORES["c"])
        pontas.append(img)
    return cheio, vazio, pontas


def barra(chave, pecas, metal, alem=0, nota="4CD98C"):
    """A folha da barra, e o icone: um pedaco dela, com a ponta."""
    cheio, vazio, pontas = pecas
    gravar(chave, lado_a_lado([cheio, vazio] + pontas))
    img = vazia(24, 24)
    d = ImageDraw.Draw(img)
    topo, base = (cor(m) for m in metal)
    for y in range(16):
        d.line((0, 4 + y, 23, 4 + y), fill=mistura(topo, base, y / 15))
    d.rectangle((0, 5, 23, 18), fill=cor("14161F"))
    ate = 17 - alem // 2
    claro, escuro = mistura(cor(nota), luz(255), 0.45), mistura(cor(nota), ESCURO, 0.35)
    for y in range(14):
        d.line((0, 5 + y, ate - 1, 5 + y), fill=mistura(claro, cor(nota), y / 5) if y < 5 else mistura(cor(nota), escuro, (y - 5) / 8))
    por(img, vazio.crop((0, 0, 24 - ate, 20)), ate, 2)
    por(img, cheio.crop((0, 0, ate, 20)), 0, 2)
    if pontas:
        p = pontas[len(pontas) // 2]
        x = ate + alem - p.width
        por(img, p.crop((max(0, -x), 0, p.width, 20)), max(0, x), 2)
    for y in (3, 20):
        for x in range(24):
            if img.getpixel((x, y))[3] == 0:
                img.putpixel((x, y), ESCURO)
    gravar(chave + "-icone", img)


def main():
    def lados(desenho, quadros=1):
        """O esquerdo e o direito de cada quadro."""
        return [(desenho(False, k), desenho(True, k)) for k in range(quadros)] if quadros > 1 else [(desenho(False), desenho(True))]

    moldura("obra", lados(obra), rodape_da_obra(), 19)
    moldura("mural", lados(mural), rodape_do_mural(), 40)
    moldura("varal", lados(varal), rodape_do_varal(), 200)
    moldura("volta-na-fila", lados(fila, 2), rodape_da_fila(), 8)
    moldura("codigo", lados(codigo, 8), rodape_do_codigo(), 60)
    moldura("estante", lados(estante), rodape_da_estante(), 28)
    moldura("led", lados(led, 8), rodape_do_led(), icone_do_led())
    moldura("plateia", lados(plateia, 2), rodape_da_plateia(), 66)
    moldura("madrugada", lados(madrugada, 2), rodape_da_madrugada(), 193)
    moldura("arraia", lados(arraia, 2), rodape_do_arraia(), 26)
    moldura("cascata", lados(cascata, 8), rodape_da_cascata(), 212)
    moldura("lagoa", lados(lagoa, 2), rodape_da_lagoa(), 40)
    moldura("paredao", lados(paredao, 2), rodape_do_paredao(), 22)
    moldura("portal", lados(portal), rodape_do_portal(), 0)

    barra("barra-barra", barra_barra(), ("4C6A58", "22302A"), alem=3)
    barra("barra-de-sabao", barra_de_sabao(), ("D8F2FF", "5A9CD0"), alem=8)
    barra("barra-de-cereal", barra_de_cereal(), ("D8A860", "7A2434"), alem=6)
    barra("barra-de-rolagem", barra_de_rolagem(), ("D8DCE8", "747A8C"), alem=13)
    barra("codigo-de-barras", codigo_de_barras(), ("F2F4F4", "8C94A8"), alem=5)
    barra("barra-da-calca", barra_da_calca(), ("6E9CE0", "26304C"), alem=13)
    barra("barra-de-chocolate", barra_de_chocolate(), ("C89A5C", "532A14"), alem=0)
    barra("barra-de-supino", barra_de_supino(), ("8890A6", "363A4C"), alem=3)
    barra("barra-de-vida", barra_de_vida(), ("F0A0A8", "7A1C30"), alem=9)
    barra("barra-de-progresso", barra_de_progresso(), ("8CB4F0", "2F4F92"), alem=9)
    barra("barra-de-doce", barra_de_doce(), ("F0E4C8", "B4282C"))
    barra("barra-da-tijuca", barra_da_tijuca(), ("F0DCA8", "2A6FB0"), alem=6)
    barra("forcando-a-barra", forcando(), ("C4C8D4", "5C6278"), alem=5)
    barra("barra-de-ouro", barra_de_ouro(), ("FFE48A", "A8701A"), alem=4, nota="FFC81E")


if __name__ == "__main__":
    main()
