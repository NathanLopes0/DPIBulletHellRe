#!/usr/bin/env python3
"""O Mauro (INF 281 - Pesquisa Operacional 2, optativa): o retrato e os projeteis.

O RETRATO e arte final, feito de uma foto (sorrindo, a pedido), e quem o
desenha e desenhar_retratos.py; este script so o grava junto com o resto. Os
projeteis sao PROVISORIOS, no estilo de placeholder dos outros gerar_*.py:
trocar os PNG basta - os json de quadro continuam valendo.

OS PROJETEIS (Assets/Teachers/Projectiles/DPIBHMauro*), uma folha por assunto:

    Balas       Bala                 a bala de caramelo de quem pergunta na aula
                                     (a unica que se quer pegar)
    PontoExtra  Idle (9 quadros)     a mesma bala no lugar da estrela do Ponto
                                     Extra, balancando e com o brilho que passa
    Restricoes  Menor Maior          as restricoes (<= e >=) que chovem fora da
                                     regiao viavel, e as do plano de corte
    Pivo        Pivo                 o pivo do Simplex, que anda pelos vertices
    Pacotes     Pacote               o que anda pela rede, da fonte ao destino
    Podas       Poda                 o ladrilho do ramo podado
    Quebrados   Quebrado             o 2,5 que nao e inteiro
    Bolinhas    Bolinha              a que desce o terreno da nao linear
    Tiros       Leque Anel           os tiros do professor e os dos aneis

    python3 Ferramentas/gerar_mauro.py               # grava as folhas
    python3 Ferramentas/gerar_mauro.py --animacoes   # o mapa de animacoes
"""

import json
import os
import sys

from PIL import Image, ImageDraw, ImageFont, ImageOps

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.dont_write_bytecode = True
import desenhar_retratos  # noqa: E402  (o retrato em arte final)

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SAIRA = os.path.join(RAIZ, "Assets", "Fonts", "SairaSemiCondensed-SemiBold.ttf")

TRACO = (58, 30, 12, 255)
CARAMELO = (214, 132, 40, 255)
CLARO = (246, 186, 88, 255)
PAPEL = (255, 226, 150, 255)
BRILHO = (255, 250, 226, 255)
VERMELHO = (214, 66, 58, 255)


def folha(w, h=None):
    im = Image.new("RGBA", (w, h or w), (0, 0, 0, 0))
    return im, ImageDraw.Draw(im)


# A bala, ponto a ponto: o traco, o papel, o claro, o caramelo e a sombra.
BALA = [
    "oo..oooooooo..oo",
    "opoollllllccoopo",
    "oppollpccpcdoppo",
    "oppplcpccpcdpppo",
    ".opplcpccpcdppo.",
    "oppplcpccpcdpppo",
    "oppolcpccpcdoppo",
    "opooccpddpddoopo",
    "oo..oooooooo..oo",
]
TINTAS = {"o": TRACO, "p": PAPEL, "l": CLARO, "c": CARAMELO, "d": (168, 94, 28, 255)}


def bala(brilho=None):
    """A bala embrulhada: o caramelo no meio e o papel torcido nas duas pontas. 'brilho': a coluna dele."""
    im, _ = folha(16)
    for y, linha in enumerate(BALA):
        for x, c in enumerate(linha):
            if c in TINTAS:
                im.putpixel((x, y + 3), TINTAS[c])
    if brilho is not None:
        for y in range(4, 11):
            x = brilho + (7 - y) // 2
            for dx in (0, 1):
                if 4 <= x + dx <= 11:
                    im.putpixel((x + dx, y), BRILHO)
    return im


def ponto_extra():
    """Os nove quadros do Ponto Extra dele: balanca, e o brilho atravessa a bala."""
    quadros = []
    giros = [0, 8, 14, 8, 0, -8, -14, -8, 0]
    for i, giro in enumerate(giros):
        im = bala(3 + 2 * i if i < 5 else None)
        grande = im.resize((128, 128), Image.NEAREST).rotate(giro, Image.BICUBIC, center=(64, 60))
        quadros.append(grande.resize((16, 16), Image.BOX))
    return quadros


def restricao(maior):
    im, d = folha(16)
    d.rounded_rectangle([0, 0, 15, 15], radius=4, fill=(120, 26, 44, 255), outline=(255, 128, 118, 255))
    d.line([(11, 3), (4, 6), (11, 9)], fill=BRILHO, width=2)
    d.line([(4, 12), (11, 12)], fill=BRILHO, width=2)
    return ImageOps.mirror(im) if maior else im


def pivo():
    im, d = folha(22)
    d.rounded_rectangle([1, 1, 20, 20], radius=5, fill=(150, 34, 58, 255), outline=(255, 206, 110, 255), width=2)
    d.polygon([(11, 5), (17, 11), (11, 17), (5, 11)], fill=(255, 206, 110, 255), outline=(90, 20, 30, 255))
    d.point([(10, 9), (9, 10)], fill=BRILHO)
    return im


def pacote():
    im, d = folha(16)
    d.rectangle([1, 3, 14, 14], fill=(198, 92, 60, 255), outline=(82, 26, 20, 255))
    d.polygon([(1, 3), (3, 1), (12, 1), (14, 3)], fill=(232, 138, 96, 255), outline=(82, 26, 20, 255))
    d.rectangle([7, 2, 8, 14], fill=(255, 226, 170, 255))
    d.line([(3, 11), (5, 11)], fill=BRILHO)
    return im


def poda():
    im, d = folha(28)
    d.rounded_rectangle([1, 1, 26, 26], radius=4, fill=(74, 18, 28, 215), outline=(214, 66, 58, 255))
    d.line([(8, 8), (19, 19)], fill=(255, 128, 110, 255), width=3)
    d.line([(19, 8), (8, 19)], fill=(255, 128, 110, 255), width=3)
    return im


def quebrado():
    im, d = folha(22, 16)
    f = ImageFont.truetype(SAIRA, 13)
    for dx, dy in ((-1, 0), (1, 0), (0, -1), (0, 1)):
        d.text((11 + dx, 8 + dy), "2,5", font=f, fill=(96, 16, 30, 255), anchor="mm")
    d.text((11, 8), "2,5", font=f, fill=(255, 150, 130, 255), anchor="mm")
    return im


def bolinha():
    im, d = folha(12)
    d.ellipse([0, 0, 11, 11], fill=VERMELHO, outline=(92, 20, 24, 255))
    d.ellipse([3, 2, 5, 4], fill=BRILHO)
    d.arc([2, 2, 9, 9], 20, 100, fill=(150, 36, 40, 255))
    return im


def tiro(tipo):
    im, d = folha(12)
    if tipo == "Leque":
        d.polygon([(6, 0), (11, 6), (6, 11), (0, 6)], fill=(232, 84, 128, 255), outline=(100, 20, 52, 255))
        d.polygon([(6, 3), (8, 6), (6, 8), (3, 6)], fill=(255, 206, 220, 255))
    else:
        d.ellipse([0, 0, 11, 11], fill=(240, 120, 70, 255), outline=(110, 36, 18, 255))
        d.ellipse([3, 3, 8, 8], fill=(255, 226, 190, 255))
    return im


FOLHAS = {
    "Balas": lambda: {"Bala": [bala()]},
    "PontoExtra": lambda: {"Idle": ponto_extra()},
    "Restricoes": lambda: {"Menor": [restricao(False)], "Maior": [restricao(True)]},
    "Pivo": lambda: {"Pivo": [pivo()]},
    "Pacotes": lambda: {"Pacote": [pacote()]},
    "Podas": lambda: {"Poda": [poda()]},
    "Quebrados": lambda: {"Quebrado": [quebrado()]},
    "Bolinhas": lambda: {"Bolinha": [bolinha()]},
    "Tiros": lambda: {"Leque": [tiro("Leque")], "Anel": [tiro("Anel")]},
}


def grava_tira(assunto, quadros):
    nome = "DPIBHMauro" + assunto
    w, h = quadros[0].size
    f = Image.new("RGBA", (w * len(quadros), h), (0, 0, 0, 0))
    frames = []
    for i, im in enumerate(quadros):
        f.alpha_composite(im, (i * w, 0))
        frames.append({
            "filename": f"{nome} {i}.placeholder",
            "frame": {"x": i * w, "y": 0, "w": w, "h": h},
            "rotated": False, "trimmed": False,
            "spriteSourceSize": {"x": 0, "y": 0, "w": w, "h": h},
            "sourceSize": {"w": w, "h": h},
            "duration": 120,
        })
    destino = os.path.join(RAIZ, "Assets/Teachers/Projectiles")
    f.save(os.path.join(destino, nome + ".png"))
    with open(os.path.join(destino, nome + ".json"), "w", encoding="utf-8") as arq:
        json.dump({"frames": frames,
                   "meta": {"app": "gerar_mauro.py", "version": "1.0", "image": f"{nome}.png",
                            "format": "RGBA8888", "size": {"w": f.width, "h": f.height}, "scale": "1"}},
                  arq, indent=1)
    print(f"  Assets/Teachers/Projectiles/{nome}.png  {f.width}x{f.height}  ({len(quadros)} quadro(s))")


def animacoes():
    mapa = {}
    for assunto, desenha in FOLHAS.items():
        n = 0
        mapa[assunto] = {}
        for nome, quadros in desenha().items():
            mapa[assunto][nome] = list(range(n, n + len(quadros)))
            n += len(quadros)
    return mapa


if __name__ == "__main__":
    if "--animacoes" in sys.argv:
        print(json.dumps(animacoes(), ensure_ascii=False))
        sys.exit(0)
    desenhar_retratos.grava("Mauro")
    for assunto, desenha in FOLHAS.items():
        grava_tira(assunto, [im for quadros in desenha().values() for im in quadros])
