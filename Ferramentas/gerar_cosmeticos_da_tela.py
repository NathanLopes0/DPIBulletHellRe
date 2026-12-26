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
import math
import random

from gerar_cosmeticos import CORES, ESCURO, arte, contorno, gravar, lado_a_lado, por, vazia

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


def moldura(chave, quadros, rodape, icone):
    """'quadros': pares (esquerda, direita). 'icone': o canto do pedaco de 22 px que vai para a loja, no primeiro par."""
    folha = lado_a_lado([lado_a_lado(par) for par in quadros])
    gravar(chave, folha)
    gravar(chave + "-rodape", rodape)
    x, y = icone
    img = vazia(24, 24)
    ImageDraw.Draw(img).rectangle((0, 0, 23, 23), fill=cor("6A4424"))
    d = ImageDraw.Draw(img)
    d.line((0, 0, 23, 0), fill=cor("C08C4E"))
    d.line((0, 0, 0, 23), fill=cor("C08C4E"))
    por(img, folha.crop((x, y, x + 20, y + 20)), 2, 2)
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
    moldura("varal", [(varal(False), varal(True))], rodape_do_varal(), (60, 200))
    moldura("plateia", [(plateia(False, k), plateia(True, k)) for k in (False, True)], rodape_da_plateia(), (60, 128))
    moldura("portal", [(portal(False), portal(True))], rodape_do_portal(), (60, 0))
    moldura("volta-na-fila", [(fila(False, k), fila(True, k)) for k in (0, 1)], rodape_da_fila(), (60, 8))
    barra("barra-de-supino", barra_de_supino(), ("8890A6", "363A4C"), alem=3)
    barra("barra-de-doce", barra_de_doce(), ("F0E4C8", "B4282C"))
    barra("barra-da-tijuca", barra_da_tijuca(), ("F0DCA8", "2A6FB0"), alem=6)
    barra("barra-de-ouro", barra_de_ouro(), ("FFE48A", "A8701A"), alem=4, nota="FFC81E")


if __name__ == "__main__":
    main()
