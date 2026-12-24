#!/usr/bin/env python3
"""Arte PROVISORIA dos projeteis novos do Ricardo (INF 250 - Organizacao de
Computadores; ele tambem da Sistemas Logicos e Arquitetura, e pesquisa
hardware).

O cartao do professor (DPIBHRicardo.png, com "10110" na camiseta) e o Arduino
(DPIBHRicardoProjectile.png) sao a arte original do repositorio e NAO sao
gerados aqui: este script so desenha a folha nova, DPIBHRicardoLogica.png. Mesmo
estilo de placeholder dos outros gerar_*.py - trocar o PNG basta, o json de
quadro continua valendo.

OS PROJETEIS SAO AS PECAS DE UM CIRCUITO:

    Bit     um bit de uma palavra de 16, do verde da camiseta dele. O UM e
            nivel alto: a celula acesa, que pulsa. O ZERO e nivel baixo: so o
            contorno apagado - e o que se atravessa.
    Porta   uma porta logica com a entrada B escrita no miolo dela, apontada
            para BAIXO: o dado desce pela tela, entra por cima e sai por baixo.
            AND, OR e XOR com B = 0 e com B = 1, e o NOT, que nao tem B. Cada
            operacao tem a sua cor, alem da forma; nenhuma e vermelha, que e a
            cor do contorno do que se derruba.
    Estagio um estagio do pipeline da fase 3: a moldura com o nome dele em
            cima - IF, ID, EX, MEM, WB.
    Instrucao  um chip com a instrucao de assembly que anda pelo pipeline -
            lw, sw, add, addi, bne, j - e a BOLHA, o estagio vazio.
    Placa   a placa da fase final: o ARDUINO DA ARTE ORIGINAL
            (DPIBHRicardoProjectile.png, lido daqui e ampliado), apagada e com
            o LED do pino 13 aceso.
    Led     o tiro da placa acesa: a luz vermelha do LED.
"""
from PIL import Image, ImageChops, ImageDraw, ImageFilter
import json, math, os

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

VERDE   = (90, 230, 120, 255)    # o verde dos digitos da camiseta
BRILHO  = (190, 255, 200, 255)
ESCURO  = (38, 120, 72, 255)     # o lado de sombra da celula acesa
CELULA  = (14, 44, 36, 240)      # o fundo da celula acesa
APAGADO = (70, 110, 90, 150)     # o zero: so o contorno

FIO     = (150, 160, 175, 255)
B_ZERO  = (150, 160, 175, 255)

# A cor de cada operacao.
COR_AND = (96, 160, 255)
COR_OR  = (184, 134, 255)
COR_XOR = (255, 196, 92)
COR_NOT = (92, 220, 226)

# As letras da folha, de 3x5 pixels (o M, o W e o N tem 5 de largura): sem a suavizacao de uma fonte
# de verdade, que ampliada vira borrao.
LETRAS = {
    "a": "010 101 111 101 101", "b": "110 101 110 101 110", "d": "110 101 101 101 110",
    "e": "111 100 110 100 111", "f": "111 100 110 100 100", "i": "111 010 010 010 111",
    "j": "001 001 001 101 010", "l": "100 100 100 100 111", "m": "10001 11011 10101 10001 10001",
    "n": "10001 11001 10101 10011 10001", "o": "111 101 101 101 111", "p": "110 101 110 100 100",
    "s": "111 100 111 001 111", "w": "10001 10001 10101 11011 10001", "x": "101 101 010 101 101",
}


def largura_do_texto(texto):
    return sum(len(LETRAS[c].split()[0]) + 1 for c in texto.lower()) - 1


def escreve(d, meio, y0, texto, cor):
    """O texto em pixels, com o meio dele em 'meio' e o topo em 'y0'."""
    texto = texto.lower()
    x = meio - largura_do_texto(texto) // 2
    for c in texto:
        linhas = LETRAS[c].split()
        for j, linha in enumerate(linhas):
            for i, ponto in enumerate(linha):
                if ponto == "1":
                    d.point((x + i, y0 + j), fill=cor)
        x += len(linhas[0]) + 1


def mistura(cor, com, u):
    """A cor a caminho de 'com': 0 e ela mesma, 1 e a outra."""
    return tuple(int(round(a + (b - a) * u)) for a, b in zip(cor[:3], com[:3]))


def quadro_json(nome, w, h, quadros=1, lado=None):
    lado = lado or w
    colunas = max(1, w // lado)
    frames = []
    for i in range(quadros):
        x, y = (i % colunas) * lado, (i // colunas) * lado
        frames.append({
            "filename": f"{nome} {i}.placeholder",
            "frame": {"x": x, "y": y, "w": lado, "h": lado},
            "rotated": False, "trimmed": False,
            "spriteSourceSize": {"x": 0, "y": 0, "w": lado, "h": lado},
            "sourceSize": {"w": lado, "h": lado},
            "duration": 160,
        })
    return {
        "frames": frames,
        "meta": {"app": "gerar_ricardo.py", "version": "1.0",
                 "image": f"{nome}.png", "format": "RGBA8888",
                 "size": {"w": w, "h": h}, "scale": "1"},
    }


def um(d, x0, y0, cor, escala=1):
    """O DIGITO 1 em pixels: a haste, a bandeirinha e o pe."""
    e = escala
    d.rectangle([x0 + 3 * e, y0, x0 + 5 * e - 1, y0 + 10 * e - 1], fill=cor)
    d.rectangle([x0 + 1 * e, y0 + 1 * e, x0 + 3 * e - 1, y0 + 3 * e - 1], fill=cor)
    d.rectangle([x0 + 1 * e, y0 + 9 * e, x0 + 7 * e - 1, y0 + 10 * e - 1], fill=cor)


def zero(d, x0, y0, cor, escala=1):
    """O DIGITO 0 em pixels: um oval de traco grosso."""
    e = escala
    d.rectangle([x0 + 1 * e, y0, x0 + 6 * e - 1, y0 + 1 * e - 1], fill=cor)
    d.rectangle([x0 + 1 * e, y0 + 9 * e, x0 + 6 * e - 1, y0 + 10 * e - 1], fill=cor)
    d.rectangle([x0, y0 + 1 * e, x0 + 2 * e - 1, y0 + 9 * e - 1], fill=cor)
    d.rectangle([x0 + 5 * e, y0 + 1 * e, x0 + 7 * e - 1, y0 + 9 * e - 1], fill=cor)


def bit_um(brilha):
    """O UM: a celula acesa, de quina clara em cima e escura embaixo, com o digito verde; no
    quadro de brilho o digito e a quina clareiam - o bit pulsa."""
    im = Image.new("RGBA", (32, 32), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.rounded_rectangle([2, 2, 29, 29], radius=6, fill=CELULA, outline=VERDE, width=2)
    # A sombra da borda: embaixo e a direita, por dentro.
    d.line([8, 29, 23, 29], fill=ESCURO)
    d.line([29, 8, 29, 23], fill=ESCURO)
    # A luz: em cima e a esquerda.
    d.line([8, 2, 23, 2], fill=BRILHO)
    d.line([2, 8, 2, 23], fill=BRILHO)
    # O claro do digito no fundo da celula.
    d.rounded_rectangle([6, 5, 25, 26], radius=4, fill=(24, 74, 52, 240) if brilha else (18, 58, 44, 240))
    um(d, 10, 7, ESCURO, escala=2)   # a sombra do digito
    um(d, 9, 6, BRILHO if brilha else VERDE, escala=2)
    if not brilha:
        d.rectangle([15, 6, 16, 9], fill=BRILHO)
    return im


def bit_zero():
    """O ZERO: nivel baixo. Sem fundo, so o contorno e o digito apagados."""
    im = Image.new("RGBA", (32, 32), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.rounded_rectangle([2, 2, 29, 29], radius=6, outline=APAGADO, width=1)
    zero(d, 9, 6, APAGADO, escala=2)
    return im


def porta(corpo, cor, b, digito, topo=5):
    """Uma porta de 'corpo' (os pontos do contorno): o miolo na cor da operacao, mais claro em cima, a
    borda viva, os fios de entrada e de saida e, se ela tem B, o valor dele no miolo, com o topo em
    'digito'."""
    im = Image.new("RGBA", (32, 32), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    if b is None:
        d.line([16, 0, 16, 10], fill=FIO, width=2)
    else:
        for x in (9, 23):
            d.line([x, 0, x, 10], fill=FIO, width=2)
    d.line([16, 24, 16, 31], fill=FIO, width=2)

    forma = Image.new("L", im.size, 0)
    ImageDraw.Draw(forma).polygon(corpo, fill=255)
    borda = ImageChops.subtract(forma, forma.filter(ImageFilter.MinFilter(3)))
    miolo = Image.new("RGBA", im.size, (0, 0, 0, 0))
    m = ImageDraw.Draw(miolo)
    for y in range(32):
        u = min(1.0, max(0.0, (y - topo) / 22.0))
        m.line([0, y, 31, y], fill=mistura(mistura(cor, (12, 14, 28), 0.58), (12, 14, 28), u * 0.7) + (255,))
    im.paste(miolo, (0, 0), forma)
    im.paste(Image.new("RGBA", im.size, cor + (255,)), (0, 0), borda)
    d = ImageDraw.Draw(im)
    if b is not None:
        (um if b else zero)(d, 13, digito, BRILHO if b else B_ZERO)
    return im


def porta_and(b):
    """AND apontada para baixo: topo reto, lados retos, fundo redondo."""
    corpo = [(4, 5), (28, 5), (28, 14)]
    corpo += [(16 + 12 * math.cos(math.radians(g)), 14 + 12 * math.sin(math.radians(g))) for g in range(0, 181, 10)]
    return porta(corpo, COR_AND, b, 10)


def corpo_or(y0):
    """O escudo do OR apontado para baixo: o topo curvo para dentro e os lados que se encontram numa ponta
    embaixo."""
    topo = [(x, y0 + 3.5 * (1.0 - ((x - 16) / 12.0) ** 2) ** 0.5) for x in range(4, 29)]
    return topo + [(27, y0 + 8), (23, y0 + 14), (16, 27), (9, y0 + 14), (5, y0 + 8)]


def porta_or(b):
    return porta(corpo_or(4), COR_OR, b, 10, topo=4)


def porta_xor(b):
    """O XOR e o OR com o segundo arco por cima."""
    im = porta(corpo_or(7), COR_XOR, b, 12, topo=7)
    d = ImageDraw.Draw(im)
    for x in range(4, 29):
        y = 3 + 3.5 * (1.0 - ((x - 16) / 12.0) ** 2) ** 0.5
        d.point((x, int(round(y))), fill=COR_XOR + (255,))
    return im


def porta_not():
    """NOT: o triangulo apontado para baixo e a bolinha da negacao na ponta."""
    im = porta([(4, 5), (28, 5), (17, 21), (15, 21)], COR_NOT, None, 0)
    d = ImageDraw.Draw(im)
    d.ellipse([13, 21, 19, 27], fill=mistura(COR_NOT, (12, 14, 28), 0.8) + (255,), outline=COR_NOT + (255,), width=1)
    return im


ESTAGIO = (120, 146, 184, 255)   # a moldura do estagio
SOQUETE = (40, 56, 88, 90)       # o fundo dela, translucido
ETIQUETA = (44, 60, 92, 255)
ROTULO  = (222, 234, 250, 255)
CHIP    = (22, 26, 38, 255)
CHIP_CLARO = (52, 60, 80, 255)
PINO    = (176, 188, 204, 255)
BOLHA   = (150, 190, 230, 140)

# A faixa do chip diz o que a instrucao faz: memoria, conta ou desvio.
COR_DA_INSTRUCAO = {"lw": COR_AND, "sw": COR_AND, "add": VERDE[:3], "addi": VERDE[:3], "bne": COR_XOR, "j": COR_XOR}


def estagio(nome):
    """O ESTAGIO: o soquete do chip, de cantos marcados, com o nome numa etiqueta em cima."""
    im = Image.new("RGBA", (32, 32), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.rectangle([1, 5, 30, 30], fill=SOQUETE)
    for x, dx in ((1, 1), (30, -1)):
        for y, dy in ((5, 1), (30, -1)):
            d.line([x, y, x + 6 * dx, y], fill=ESTAGIO)
            d.line([x, y, x, y + 6 * dy], fill=ESTAGIO)
    meia = largura_do_texto(nome) // 2 + 2
    d.rectangle([16 - meia, 0, 16 + meia, 7], fill=ETIQUETA)
    escreve(d, 16, 1, nome, ROTULO)
    return im


def instrucao(texto):
    """A INSTRUCAO: um chip preto, com as perninhas, a marca do pino 1 e a instrucao escrita."""
    im = Image.new("RGBA", (32, 32), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    cor = COR_DA_INSTRUCAO[texto] + (255,)
    for x in (4, 11, 19, 26):
        d.rectangle([x, 7, x + 1, 9], fill=PINO)
        d.rectangle([x, 23, x + 1, 25], fill=PINO)
    d.rectangle([2, 10, 29, 22], fill=CHIP)
    d.line([2, 10, 29, 10], fill=CHIP_CLARO)
    d.line([2, 10, 2, 22], fill=CHIP_CLARO)
    d.rectangle([3, 20, 28, 21], fill=cor)
    d.point((4, 12), fill=PINO)
    escreve(d, 16, 13, texto, mistura(cor, (255, 255, 255), 0.45) + (255,))
    return im


def bolha():
    """A BOLHA: o estagio vazio - uma bolha translucida escrita nop."""
    im = Image.new("RGBA", (32, 32), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.ellipse([5, 6, 26, 27], fill=(90, 130, 190, 36), outline=BOLHA, width=1)
    d.line([9, 12, 12, 9], fill=(220, 236, 255, 170))
    escreve(d, 16, 15, "nop", BOLHA[:3] + (200,))
    return im


LED_ACESO = (255, 70, 60, 255)
LED_BRILHO = (255, 226, 200, 255)


def halo(im, x, y, raio, forca):
    """A luz do LED em volta de (x, y): some com a distancia, em tres degraus."""
    luz = Image.new("RGBA", im.size, (0, 0, 0, 0))
    d = ImageDraw.Draw(luz)
    for k, parte in ((1.0, 0.3), (0.75, 0.6), (0.5, 1.0)):
        r = raio * k
        d.ellipse([x - r, y - r, x + r, y + r], fill=(255, 84, 64, int(forca * parte)))
    im.alpha_composite(luz)


def placa(acesa):
    """A PLACA: o Arduino original, ampliado de 16 para 32 px; acesa, o LED do pino 13 - no canto de cima,
    perto dos pinos digitais - brilha, e a luz dele cai sobre a placa."""
    original = Image.open(os.path.join(RAIZ, "Assets", "Teachers", "Projectiles",
                                       "DPIBHRicardoProjectile.png")).convert("RGBA")
    im = original.resize((32, 32), Image.NEAREST)
    if acesa:
        halo(im, 25.5, 5.5, 6, 190)
    d = ImageDraw.Draw(im)
    if acesa:
        d.rectangle([24, 4, 27, 7], fill=LED_ACESO)
        d.rectangle([25, 4, 26, 6], fill=LED_BRILHO)
    else:
        d.rectangle([24, 4, 27, 7], fill=(90, 30, 30, 255))
        d.point((24, 4), fill=(150, 70, 66, 255))
    return im


def led():
    """O LED: a capsula vermelha, com o ponto de luz e o halo."""
    im = Image.new("RGBA", (32, 32), (0, 0, 0, 0))
    halo(im, 15.5, 15.5, 9, 150)
    d = ImageDraw.Draw(im)
    d.ellipse([10, 10, 21, 21], fill=(196, 34, 40, 255))
    d.ellipse([11, 10, 20, 19], fill=LED_ACESO)
    d.ellipse([12, 11, 16, 15], fill=LED_BRILHO)
    return im


def folha():
    """Quatro quadros por linha, de 32 px. As linhas novas vao sempre no FIM:
    os quadros de antes ficam onde estavam.

        0 Zero   1 Um   2 Um (brilho)   3 AND B=0
        4 AND B=1   5 OR B=0   6 OR B=1   7 XOR B=0
        8 XOR B=1   9 NOT   10 IF   11 ID
        12 EX   13 MEM   14 WB   15 lw
        16 sw   17 add   18 addi   19 bne
        20 j   21 bolha   22 Placa apagada   23 Placa acesa
        24 Led
    """
    desenhos = [bit_zero(), bit_um(False), bit_um(True),
                porta_and(0), porta_and(1), porta_or(0), porta_or(1),
                porta_xor(0), porta_xor(1), porta_not()]
    desenhos += [estagio(n) for n in ("IF", "ID", "EX", "MEM", "WB")]
    desenhos += [instrucao(n) for n in ("lw", "sw", "add", "addi", "bne", "j")]
    desenhos += [bolha()]
    desenhos += [placa(False), placa(True), led()]
    linhas = (len(desenhos) + 3) // 4
    f = Image.new("RGBA", (128, 32 * linhas), (0, 0, 0, 0))
    for i, im in enumerate(desenhos):
        f.alpha_composite(im, ((i % 4) * 32, (i // 4) * 32))
    return f, len(desenhos)


def grava(im, nome, pasta, quadros=1, lado=None):
    destino = os.path.join(RAIZ, pasta)
    os.makedirs(destino, exist_ok=True)
    im.save(os.path.join(destino, nome + ".png"))
    with open(os.path.join(destino, nome + ".json"), "w", encoding="utf-8") as f:
        json.dump(quadro_json(nome, im.width, im.height, quadros, lado), f, indent=1)
    print(f"  {pasta}/{nome}.png  {im.width}x{im.height}  ({quadros} quadro(s))")


if __name__ == "__main__":
    im, n = folha()
    grava(im, "DPIBHRicardoLogica", "Assets/Teachers/Projectiles", quadros=n, lado=32)
