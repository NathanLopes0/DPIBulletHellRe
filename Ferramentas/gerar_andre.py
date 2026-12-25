#!/usr/bin/env python3
"""Arte do Andre (INF 110 - Programacao 1).

O balao de DPIBHAndreBaloon.png nasceu no Aseprite (o .ase e o desenho antigo) e
foi redesenhado aqui, com volume, no mesmo quadro e do mesmo tamanho. O que sai
daqui:

  DPIBHAndreBaloon   o balao do BOCA que sobe em cacho, com o barbante ondulando
                     (so o .png: o .json continua o do Aseprite)
  DPIBHAndreBaloes   o balao do BOCA com um numero pintado - o dado da fase 1
                     (Condicional.h), em quatro cores
  DPIBHAndreConfete  o confete do balao que estoura, girando
  DPIBHAndreRotulos  o cabecalho de cada ramo do fluxograma da fase 1, como
                     uma linha de codigo num editor - apagado e aceso
  DPIBHAndreIndices  o indice de cada casa do vetor no chao da fase 2
                     (Laco.h): apagado, aceso (o i esta nela), pulado (o
                     continue) e vermelho (o segfault)
  DPIBHAndreBytes    a memoria despejada do segfault: um byte em hexa
  DPIBHAndreCartoes  o cartao de cada funcao da fase 3 (Funcao.h), com a
                     assinatura dela - apagado e aceso (executando)
  DPIBHAndreValores  o valor que voa de quem chama ate a funcao, e o retorno
                     que volta
  DPIBHAndrePonto    o ponto-e-virgula que o leque atira

Os nomes das animacoes estao em Assets/Attacks/andre/projeteis.json, e um teste
confere que toda cara que o Andre pede existe la.
"""
from PIL import Image, ImageDraw, ImageFont
import json, math, os

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CARLITO = os.path.join(RAIZ, "Assets", "Fonts", "Carlito-Regular.ttf")

# As cores do confete do balao: claro, meio, escuro.
CORES = {
    "Vermelho": ((246, 86, 71), (214, 47, 47), (200, 38, 52)),
    "Azul":     ((66, 122, 228), (50, 72, 205), (47, 34, 182)),
    "Amarelo":  ((255, 247, 85), (223, 215, 36), (193, 200, 23)),
    "Verde":    ((96, 222, 112), (44, 176, 72), (30, 140, 60)),
}
ORDEM_DAS_CORES = ["Vermelho", "Azul", "Amarelo", "Verde"]   # a de Condicional.h
BRANCO = (255, 255, 255, 255)
CINZA = (205, 205, 205, 255)

# Os algarismos em 5 x 7, de pixel.
DIGITOS = {
    "0": ["01110", "10001", "10011", "10101", "11001", "10001", "01110"],
    "1": ["00100", "01100", "00100", "00100", "00100", "00100", "01110"],
    "2": ["01110", "10001", "00001", "00010", "00100", "01000", "11111"],
    "3": ["11110", "00001", "00001", "01110", "00001", "00001", "11110"],
    "4": ["00010", "00110", "01010", "10010", "11111", "00010", "00010"],
    "5": ["11111", "10000", "11110", "00001", "00001", "10001", "01110"],
    "6": ["00110", "01000", "10000", "11110", "10001", "10001", "01110"],
    "7": ["11111", "00001", "00010", "00100", "01000", "01000", "01000"],
    "8": ["01110", "10001", "10001", "01110", "10001", "10001", "01110"],
    "9": ["01110", "10001", "10001", "01111", "00001", "00010", "01100"],
    # as letras dos problemas do BOCA, para o balao da repescagem (Prova.h)
    "A": ["01110", "10001", "10001", "11111", "10001", "10001", "10001"],
    "B": ["11110", "10001", "10001", "11110", "10001", "10001", "11110"],
    "C": ["01110", "10001", "10000", "10000", "10000", "10001", "01110"],
    "D": ["11110", "10001", "10001", "10001", "10001", "10001", "11110"],
}

# O balao com volume: do mais claro ao mais escuro. A sombra puxa para a cor
# vizinha (o amarelo para o laranja, o vermelho para o vinho), e nao para o preto.
TONS = {
    "Cinza":    ((236, 238, 244), (204, 206, 214), (166, 168, 180), (122, 124, 142)),
    "Vermelho": ((255, 122, 98), (236, 58, 54), (204, 34, 50), (150, 20, 54)),
    "Azul":     ((104, 172, 255), (58, 104, 236), (44, 66, 200), (42, 36, 146)),
    "Amarelo":  ((255, 250, 150), (252, 226, 48), (232, 188, 28), (196, 134, 26)),
    "Verde":    ((142, 240, 140), (56, 194, 84), (30, 154, 72), (18, 106, 70)),
}

# A meia largura de cada linha do balao: redondo em cima, afinando ate o no.
SILHUETA = [2, 4, 5, 5, 6, 6, 6, 6, 6, 5, 5, 4, 4, 3, 2]
SILHUETA_GRANDE = [3, 5, 7, 8, 9, 9, 10, 10, 10, 10, 10, 10, 10, 9, 9, 8, 8, 7, 6, 5, 4, 3, 2]

BW, BH = 24, 34   # o quadro do balao numerado
OW, OH = 32, 32   # o quadro do balao do cacho


def corpo_do_balao(largura, altura, meio_x, silhueta, cor, brilho, barbante):
    """O balao sem numero: o corpo com a luz do alto a esquerda, o contorno
    claro, o no e o barbante. O corpo comeca na linha 1; meio_x e a primeira
    coluna a direita do eixo; brilho sao os pixels brancos do reflexo; barbante
    e o desvio de cada linha dele em relacao a meio_x."""
    claro, meio, escuro, sombra = (c + (255,) for c in TONS[cor])
    im = Image.new("RGBA", (largura, altura), (0, 0, 0, 0))
    px = im.load()
    raio, n = max(silhueta), len(silhueta)
    corpo = {(x, 1 + j) for j, m in enumerate(silhueta) for x in range(meio_x - m, meio_x + m)}
    for x, y in corpo:
        u, v = (x + 0.5 - meio_x) / raio, (y - 0.5 - n * 0.45) / (n * 0.5)
        d = ((u + 0.35) ** 2 + (v + 0.4) ** 2) ** 0.5   # a distancia ate a luz
        px[x, y] = claro if d < 0.42 else meio if d < 0.95 else escuro if d < 1.28 else sombra
    # o no: um pescoco e a saia, na cor do balao
    no = 1 + n
    pes = {(x, no) for x in (meio_x - 1, meio_x)} | {(x, no + 1) for x in range(meio_x - 2, meio_x + 2)}
    for x, y in pes:
        px[x, y] = sombra if y == no else meio if x < meio_x else escuro
    # o contorno claro, que separa o balao do fundo escuro; mais apagado na sombra
    for x, y in corpo:
        for a, b in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            if (a, b) not in corpo and (a, b) not in pes:
                px[a, b] = CINZA if a >= meio_x and b > n * 0.6 else BRANCO
    for x, y in brilho:
        px[x, y] = BRANCO
    for y, desvio in zip(range(no + 2, altura), barbante):
        px[meio_x + desvio, y] = CINZA if (y - no) % 4 == 0 else BRANCO
    return im


def cacho():
    """O balao do while (1) e das funcoes (o "Baloes" de projeteis.json): seis
    quadros por cor, com o barbante ondulando preso ao no. O JSON da folha e o do Aseprite,
    e nao muda."""
    brilho = [(12, 4), (13, 3), (12, 5), (13, 4), (12, 6), (15, 3)]
    quadros = []
    for cor in ("Cinza", "Vermelho", "Azul", "Amarelo"):
        for q in range(6):
            fase = 2 * math.pi * q / 6
            onda = [round(min(1.0, k / 4) * 1.6 * math.sin(k * 0.62 - fase) - 0.5) for k in range(OH - 18)]
            quadros.append(corpo_do_balao(OW, OH, 16, SILHUETA, cor, brilho, onda))
    return folha(quadros, OW, OH, len(quadros))


def balao(cor, texto):
    """O balao numerado: o mesmo do cacho, maior, com o numero no meio, branco
    com contorno escuro."""
    brilho = [(5, 6), (5, 7), (6, 5), (6, 6), (6, 4), (7, 4), (7, 3), (7, 5), (8, 3), (11, 3), (12, 3)]
    im = corpo_do_balao(BW, BH, 12, SILHUETA_GRANDE, cor, brilho, [0, 0, 1, 1, 0, -1, -1, 0])
    px = im.load()
    # o numero, com contorno escuro para ler sobre qualquer cor
    largura = 6 * len(texto) - 1
    x0, y0 = int(round(12 - largura / 2)), 8
    contorno = (30, 24, 40, 255)
    pontos = []
    for i, ch in enumerate(texto):
        for j, linha in enumerate(DIGITOS[ch]):
            for k, b in enumerate(linha):
                if b == "1":
                    pontos.append((x0 + 6 * i + k, y0 + j))
    for (x, y) in pontos:
        for a in (-1, 0, 1):
            for b in (-1, 0, 1):
                if 0 <= x + a < BW and 0 <= y + b < BH and (x + a, y + b) not in pontos:
                    px[x + a, y + b] = contorno
    for (x, y) in pontos:
        px[x, y] = BRANCO
    return im


def baloes():
    """Os quadros na ordem de Condicional::CaraDoBalao: cor por cor, e em cada
    cor os numeros de 0 a 9 - e depois, do 40 em diante, o balao de cada
    problema da prova no BOCA, com a letra dele, na cor dele (Prova.h)."""
    quadros = [balao(cor, str(n)) for cor in ORDEM_DAS_CORES for n in range(10)]
    quadros += [balao(cor, letra) for cor, letra in zip(ORDEM_DAS_CORES, "ABCD")]
    return folha(quadros, BW, BH, 10), len(quadros)


def confetes():
    """O confete: um papelzinho de 8 x 8 que gira - deitado e em pe -, em cada
    cor do balao."""
    quadros = []
    for cor in ORDEM_DAS_CORES:
        claro, meio, _ = (c + (255,) for c in CORES[cor])
        for deitado in (True, False):
            im = Image.new("RGBA", (8, 8), (0, 0, 0, 0))
            d = ImageDraw.Draw(im)
            if deitado:
                d.rectangle([0, 2, 7, 5], fill=meio)
                d.line([0, 2, 7, 2], fill=claro)
            else:
                d.rectangle([2, 0, 5, 7], fill=meio)
                d.line([2, 0, 2, 7], fill=claro)
            quadros.append(im)
    return folha(quadros, 8, 8, 8), len(quadros)


# Os cabecalhos dos ramos, na ordem dos quadros: (nome da animacao, texto).
# Os nomes e os textos sao os de Condicional::CaraDoRotulo e Rotulo.
ROTULOS = (
    [(f"Maior{a}", f"if (n > {a})") for a in (3, 4, 5, 6)]
    + [(f"Entre{a}e{b}", f"if (n > {a} && n < {b})") for a, b in ((2, 7), (3, 8), (1, 6))]
    + [("Par", "if (n % 2 == 0)"), ("Impar", "if (n % 2 == 1)")]
    + [(f"Menor{a}", f"if (n < {a})") for a in (3, 4)]
    + [(f"SenaoMenor{b}", f"else if (n < {b})") for b in (6, 7)]
    + [("Senao", "else")]
    + [(f"Caso{k}", f"case {k}:") for k in range(4)]
    + [(f"Atribui{a}", f"if (n = {a})") for a in (0, 7)]
)
RW, RH = 210, 30


def rotulo(texto, aceso):
    """Uma linha de codigo num editor escuro; acesa, com a moldura amarela de
    quando o confete daquele ramo cai."""
    s = 4
    im = Image.new("RGBA", (RW * s, RH * s), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    fonte = ImageFont.truetype(CARLITO, 19 * s)
    largura = d.textlength(texto, font=fonte) / s + 24
    x0 = (RW - largura) / 2
    fundo = (70, 62, 24, 235) if aceso else (28, 32, 46, 225)
    borda = (255, 214, 72, 255) if aceso else (120, 140, 180, 230)
    d.rounded_rectangle([x0 * s, 1 * s, (RW - x0) * s, (RH - 2) * s], radius=5 * s,
                        fill=fundo, outline=borda, width=2 * s)
    tinta = (255, 240, 190, 255) if aceso else (214, 226, 250, 255)
    d.text((RW * s // 2, RH * s // 2), texto, fill=tinta, font=fonte, anchor="mm")
    return im.resize((RW, RH), Image.LANCZOS)


def rotulos():
    quadros = [rotulo(t, False) for _, t in ROTULOS] + [rotulo(t, True) for _, t in ROTULOS]
    return folha(quadros, RW, RH, 4), len(quadros)


IW, IH = 96, 28


def indice(i, estado):
    """O indice da casa i do vetor do chao: "v[5]" numa plaquinha."""
    s = 4
    im = Image.new("RGBA", (IW * s, IH * s), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    fundo, borda, tinta = {
        "apagado": ((28, 32, 46, 200), (90, 104, 140, 220), (170, 184, 214, 255)),
        "aceso":   ((92, 78, 20, 240), (255, 214, 72, 255), (255, 244, 200, 255)),
        "pulado":  ((24, 40, 58, 220), (90, 170, 220, 255), (150, 210, 250, 255)),
        "erro":    ((110, 20, 24, 240), (255, 90, 80, 255), (255, 220, 214, 255)),
    }[estado]
    d.rounded_rectangle([2 * s, 2 * s, (IW - 3) * s, (IH - 3) * s], radius=5 * s,
                        fill=fundo, outline=borda, width=2 * s)
    d.text((IW * s // 2, IH * s // 2), f"v[{i}]", fill=tinta,
           font=ImageFont.truetype(CARLITO, 17 * s), anchor="mm")
    return im.resize((IW, IH), Image.LANCZOS)


ESTADOS_DO_INDICE = ["apagado", "aceso", "pulado", "erro"]   # a ordem dos quadros


def indices():
    """Os quadros: os doze indices apagados, depois os doze acesos, os doze
    pulados e os doze do segfault."""
    quadros = [indice(i, e) for e in ESTADOS_DO_INDICE for i in range(12)]
    return folha(quadros, IW, IH, 12), len(quadros)


BYTES = ["DE", "AD", "BE", "EF", "00", "FF"]   # a ordem de Laco::CaraDoByte


def bytes_():
    """Um byte da memoria despejada: dois digitos hexa num chip vermelho."""
    quadros = []
    for b in BYTES:
        s = 4
        im = Image.new("RGBA", (22 * s, 16 * s), (0, 0, 0, 0))
        d = ImageDraw.Draw(im)
        d.rounded_rectangle([1 * s, 1 * s, 20 * s, 14 * s], radius=3 * s,
                            fill=(150, 28, 34, 240), outline=(255, 120, 100, 255), width=1 * s)
        d.text((11 * s, 8 * s), b, fill=(255, 236, 220, 255),
               font=ImageFont.truetype(CARLITO, 11 * s), anchor="mm")
        quadros.append(im.resize((22, 16), Image.LANCZOS))
    return folha(quadros, 22, 16, 6), len(quadros)


# Os cartoes das funcoes, na ordem de Funcao::Nome: (animacao, assinatura).
CARTOES = [("Baloes", "void baloes(int de, int ate)"), ("Leque", "void leque(int n)"),
           ("Dobro", "int dobro(int x)"), ("Meio", "int meio(int a, int b)"),
           ("Segue", "void segue(int *p)")]
CW, CH = 270, 38


def cartao(texto, aceso):
    """O cartao da funcao: a assinatura dela, como a primeira linha de uma
    definicao, com as chaves embaixo; aceso enquanto ela executa."""
    s = 4
    im = Image.new("RGBA", (CW * s, CH * s), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    fundo = (34, 70, 52, 240) if aceso else (30, 36, 54, 230)
    borda = (130, 240, 160, 255) if aceso else (140, 160, 210, 235)
    d.rounded_rectangle([1 * s, 1 * s, (CW - 2) * s, (CH - 2) * s], radius=7 * s,
                        fill=fundo, outline=borda, width=2 * s)
    tinta = (226, 255, 232, 255) if aceso else (222, 232, 252, 255)
    d.text((CW * s // 2, CH * s // 2), texto + " { }", fill=tinta,
           font=ImageFont.truetype(CARLITO, 19 * s), anchor="mm")
    return im.resize((CW, CH), Image.LANCZOS)


def cartoes():
    quadros = [cartao(t, False) for _, t in CARTOES] + [cartao(t, True) for _, t in CARTOES]
    return folha(quadros, CW, CH, 5), len(quadros)


VALORES = list(range(-1, 23))   # Funcao::kMenorValor a kMaiorValor
VW, VH = 34, 24


def valores():
    """O valor que voa: o numero num chip, como uma variavel."""
    quadros = []
    for v in VALORES:
        s = 4
        im = Image.new("RGBA", (VW * s, VH * s), (0, 0, 0, 0))
        d = ImageDraw.Draw(im)
        d.rounded_rectangle([1 * s, 1 * s, (VW - 2) * s, (VH - 2) * s], radius=5 * s,
                            fill=(240, 236, 214, 245), outline=(120, 96, 40, 255), width=2 * s)
        d.text((VW * s // 2, VH * s // 2 + 1 * s), str(v), fill=(40, 30, 10, 255),
               font=ImageFont.truetype(CARLITO, 17 * s), anchor="mm")
        quadros.append(im.resize((VW, VH), Image.LANCZOS))
    return folha(quadros, VW, VH, 8), len(quadros)


def ponto():
    """O ponto-e-virgula que o leque atira - o que sempre falta."""
    s = 4
    im = Image.new("RGBA", (16 * s, 16 * s), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.ellipse([1 * s, 1 * s, 14 * s, 14 * s], fill=(96, 46, 150, 240), outline=(214, 180, 255, 255), width=1 * s)
    d.text((8 * s, 8 * s), ";", fill=(255, 255, 255, 255),
           font=ImageFont.truetype(CARLITO, 15 * s), anchor="mm")
    return folha([im.resize((16, 16), Image.LANCZOS)], 16, 16, 1), 1


def folha(quadros, largo, alto, colunas):
    linhas = (len(quadros) + colunas - 1) // colunas
    im = Image.new("RGBA", (largo * colunas, alto * linhas), (0, 0, 0, 0))
    for i, q in enumerate(quadros):
        im.alpha_composite(q, ((i % colunas) * largo, (i // colunas) * alto))
    return im


def folha_json(nome, w, h, largo, alto, quadros):
    frames = []
    colunas = w // largo
    for i in range(quadros):
        x, y = (i % colunas) * largo, (i // colunas) * alto
        frames.append({
            "filename": f"{nome} {i}.placeholder",
            "frame": {"x": x, "y": y, "w": largo, "h": alto},
            "rotated": False, "trimmed": False,
            "spriteSourceSize": {"x": 0, "y": 0, "w": largo, "h": alto},
            "sourceSize": {"w": largo, "h": alto},
            "duration": 120,
        })
    return {"frames": frames,
            "meta": {"app": "gerar_andre.py", "version": "1.0", "image": f"{nome}.png",
                     "format": "RGBA8888", "size": {"w": w, "h": h}, "scale": "1"}}


def grava_folha(im, nome, largo, alto, quadros):
    destino = os.path.join(RAIZ, "Assets", "Teachers", "Projectiles")
    im.save(os.path.join(destino, nome + ".png"))
    with open(os.path.join(destino, nome + ".json"), "w", encoding="utf-8") as f:
        json.dump(folha_json(nome, im.width, im.height, largo, alto, quadros), f, indent=1)
    print(f"  {nome}.png  {im.width}x{im.height}  ({quadros} quadro(s))")


def animacoes():
    """As animacoes de projeteis.json, para copiar de la para ca quando a
    folha mudar."""
    bal = {f"{cor}{n}": [i * 10 + n] for i, cor in enumerate(ORDEM_DAS_CORES) for n in range(10)}
    bal.update({f"Letra{letra}": [40 + i] for i, letra in enumerate("ABCD")})
    conf = {cor: [2 * i, 2 * i + 1] for i, cor in enumerate(ORDEM_DAS_CORES)}
    rot = {nome: [k] for k, (nome, _) in enumerate(ROTULOS)}
    rot.update({nome + "Aceso": [k + len(ROTULOS)] for k, (nome, _) in enumerate(ROTULOS)})
    sufixos = ["", "Aceso", "Pulado", "Erro"]
    ind = {f"V{i}{suf}": [k * 12 + i] for k, suf in enumerate(sufixos) for i in range(12)}
    byt = {b: [k] for k, b in enumerate(BYTES)}
    car = {nome: [k] for k, (nome, _) in enumerate(CARTOES)}
    car.update({nome + "Aceso": [k + len(CARTOES)] for k, (nome, _) in enumerate(CARTOES)})
    val = {f"N{v}": [k] for k, v in enumerate(VALORES)}
    return {"Balao": bal, "Confete": conf, "Rotulo": rot, "Indice": ind, "Byte": byt,
            "Cartao": car, "Valor": val}


if __name__ == "__main__":
    import sys
    if "--animacoes" in sys.argv:
        print(json.dumps(animacoes(), ensure_ascii=False))
        sys.exit(0)
    cacho().save(os.path.join(RAIZ, "Assets", "Teachers", "Projectiles", "DPIBHAndreBaloon.png"))
    im, n = baloes()
    grava_folha(im, "DPIBHAndreBaloes", BW, BH, n)
    im, n = confetes()
    grava_folha(im, "DPIBHAndreConfete", 8, 8, n)
    im, n = rotulos()
    grava_folha(im, "DPIBHAndreRotulos", RW, RH, n)
    im, n = indices()
    grava_folha(im, "DPIBHAndreIndices", IW, IH, n)
    im, n = bytes_()
    grava_folha(im, "DPIBHAndreBytes", 22, 16, n)
    im, n = cartoes()
    grava_folha(im, "DPIBHAndreCartoes", CW, CH, n)
    im, n = valores()
    grava_folha(im, "DPIBHAndreValores", VW, VH, n)
    im, n = ponto()
    grava_folha(im, "DPIBHAndrePonto", 16, 16, n)
