#!/usr/bin/env python3
"""Arte do Lucas Ferreira (INF 216 - Projeto e Implementacao de Jogos Digitais, a optativa
secreta): o retrato e a folha animada do professor (os de Ferramentas/desenhar_ferreira.py, com uma
animacao por comando) e as folhas dos projeteis das provas.

    python3 Ferramentas/gerar_ferreira.py              # grava os PNG e os JSON em Assets/
    python3 Ferramentas/gerar_ferreira.py --so Tiros   # so as folhas nomeadas (virgula entre elas)
    python3 Ferramentas/gerar_ferreira.py --animacoes  # so imprime o mapa nome -> quadros

As provas dele mexem nos sistemas do proprio jogo, e a arte e a da interface e a do motor: a
moeda, o disquete do save, as caixas de colisao do jogo de plataforma, o power-up e as letras dos
creditos. A barra da nota nao tem folha: no campo, ela e a da HUD, de verdade.

  DPIBHFerreira          128x128   o retrato (desenhar_ferreira.py)
  DPIBHFerreiraAnimado   128x128   a folha animada: as quatro poses de todo professor e um comando
                                   por etapa das provas (PoseDoFerreira.h)
  DPIBHFerreiraTiros      20x20    Tiro Moeda Seu SemDt ComDt (o vermelho feito sem deltaTime e o
                                   azul com ele, os dois do FPS)
  DPIBHFerreiraFisica     28x28    Caixa Espinho Lanca Bloco Fagulha Vazia (a plataforma; a Vazia
                                   e o segmento sem cara embaixo da barra da nota)
  DPIBHFerreiraPoder      20x20    Poder (dois quadros): a estrela do power-up, que pulsa
  DPIBHFerreiraSave       34x34    Save Foge Persegue: o disquete do save, vivo
  DPIBHFerreiraLetras     32x32    uma letra dos creditos por quadro, branca ("L65", pelo codigo do
                                   caractere) e dourada ("O65", a do obrigado): os glifos de
                                   Lancamento::kGlifos, na mesma ordem

Os nomes das animacoes sao os que Ferreira.cpp e JogosDigitais.h usam; um teste confere cada um.
"""

import json
import os
import sys

from PIL import Image, ImageDraw, ImageFont

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import desenhar_ferreira  # noqa: E402

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CARLITO = os.path.join(RAIZ, "Assets", "Fonts", "Carlito-Regular.ttf")
SAIRA = os.path.join(RAIZ, "Assets", "Fonts", "SairaSemiCondensed-SemiBold.ttf")

TINTA = (236, 240, 250, 255)
TRACO = (12, 12, 22, 255)
AMBAR = (255, 205, 90, 255)
ROXO = (170, 110, 255)
VERMELHO = (235, 70, 70)
AMARELO = (240, 200, 60)


def fonte(tamanho, negrito=False):
    caminho = SAIRA if negrito else CARLITO
    try:
        return ImageFont.truetype(caminho if os.path.exists(caminho) else CARLITO, tamanho)
    except OSError:
        return ImageFont.load_default()


def centrado(d, texto, cx, cy, f, cor):
    caixa = d.textbbox((0, 0), texto, font=f)
    w, h = caixa[2] - caixa[0], caixa[3] - caixa[1]
    d.text((cx - w / 2 - caixa[0], cy - h / 2 - caixa[1]), texto, font=f, fill=cor)


def escuro(c, f=0.45):
    return tuple(int(x * f) for x in c[:3]) + (255,)


def claro(c, f=0.45):
    return tuple(int(x + (255 - x) * f) for x in c[:3]) + (255,)


def cheia(c):
    return tuple(c[:3]) + (255,)


def pixels(d, mapa, x0, y0, lado, cores):
    """Desenha um mapa de pixels: cada letra de 'mapa' e uma cor de 'cores' ('.' e vazio)."""
    for j, linha in enumerate(mapa):
        for i, ch in enumerate(linha):
            if ch in cores:
                d.rectangle([x0 + i * lado, y0 + j * lado, x0 + (i + 1) * lado - 1, y0 + (j + 1) * lado - 1], fill=cores[ch])


def ferreira():
    """O retrato do professor, o boneco de Ferramentas/desenhar_ferreira.py."""
    return desenhar_ferreira.retrato()


# ---- Os tiros (20 x 20) -------------------------------------------------------------

TW = 20
TIROS = ["Tiro", "Moeda", "Seu", "SemDt", "ComDt"]
AZUL = (90, 160, 255)


def tiro(nome):
    im = Image.new("RGBA", (TW, TW), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    if nome == "Tiro":
        # Uma bolinha de pixel, em degraus.
        mapa = ["..####..", ".#oooo#.", "#ooOOoo#", "#oOOOOo#", "#oOOOOo#", "#ooOOoo#", ".#oooo#.", "..####.."]
        pixels(d, mapa, 2, 2, 2, {"#": escuro(ROXO, 0.5), "o": cheia(ROXO), "O": claro(ROXO, 0.6)})
    elif nome == "Moeda":
        d.ellipse([2, 2, 17, 17], fill=cheia(AMARELO), outline=escuro(AMARELO, 0.5))
        d.ellipse([5, 5, 14, 14], outline=claro(AMARELO, 0.6))
        d.rectangle([9, 6, 10, 13], fill=escuro(AMARELO, 0.45))
        d.rectangle([6, 9, 13, 10], fill=escuro(AMARELO, 0.45))
    elif nome == "Seu":
        # A duvida do aluno, de volta e contra ele: o balao vermelho.
        d.rounded_rectangle([2, 2, 17, 14], radius=4, fill=cheia(VERMELHO), outline=TRACO)
        d.polygon([(6, 14), (10, 14), (5, 18)], fill=cheia(VERMELHO))
        centrado(d, "?", 10, 8, fonte(11, True), TINTA)
    elif nome == "SemDt":
        # O vermelho, feito sem deltaTime: a bolinha quente, com o miolo branco - corre com o FPS.
        mapa = ["..####..", ".#rrrr#.", "#rrRRrr#", "#rRWWRr#", "#rRWWRr#", "#rrRRrr#", ".#rrrr#.", "..####.."]
        pixels(d, mapa, 2, 2, 2, {"#": escuro(VERMELHO, 0.5), "r": cheia(VERMELHO), "R": claro(VERMELHO, 0.35), "W": TINTA})
    elif nome == "ComDt":
        # O azul, com deltaTime: um relogio - anda tantos px por segundo, em qualquer FPS.
        d.ellipse([2, 2, 17, 17], fill=cheia(AZUL), outline=escuro(AZUL, 0.45))
        d.ellipse([5, 5, 14, 14], fill=claro(AZUL, 0.75), outline=escuro(AZUL, 0.5))
        d.line([(10, 10), (10, 6)], fill=escuro(AZUL, 0.3), width=1)
        d.line([(10, 10), (13, 10)], fill=escuro(AZUL, 0.3), width=1)
    return im


# ---- As pecas da plataforma (28 x 28) -------------------------------------------------

FW = 28
FISICA = ["Caixa", "Espinho", "Lanca", "Bloco", "Fagulha", "Vazia"]


def fisica(nome):
    """As pecas do jogo de plataforma, de pe: o chao e o lado de baixo do quadro (o C++ gira cada
    uma para o chao da vez), e a lanca aponta para a direita."""
    im = Image.new("RGBA", (FW, FW), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    if nome == "Caixa":
        # A caixa de colisao do modo debug: o fundo translucido, a borda e o X de canto a canto.
        d.rectangle([1, 1, FW - 2, FW - 2], fill=(235, 70, 90, 95), outline=(255, 90, 110, 255), width=2)
        d.line([(4, 4), (FW - 5, FW - 5)], fill=(255, 150, 160, 220), width=1)
        d.line([(4, FW - 5), (FW - 5, 4)], fill=(255, 150, 160, 220), width=1)
        for (x, y) in [(1, 1), (FW - 2, 1), (1, FW - 2), (FW - 2, FW - 2)]:
            d.rectangle([x - 1, y - 1, x + 1, y + 1], fill=TINTA)
    elif nome == "Espinho":
        # O espinho do buraco: a base rente ao chao, a ponta vermelha.
        d.polygon([(14, 2), (25, FW - 2), (3, FW - 2)], fill=(196, 200, 214, 255), outline=TRACO)
        d.polygon([(14, 2), (18, 11), (10, 11)], fill=cheia(VERMELHO))
        d.line([(14, 6), (8, FW - 3)], fill=(240, 242, 250, 255))
    elif nome == "Lanca":
        # A lanca: a haste de codigo e a ponta, deitadas, apontando para a direita.
        d.rectangle([1, 12, 18, 15], fill=cheia(AMBAR), outline=escuro(AMBAR, 0.5))
        d.polygon([(17, 6), (27, 14), (17, 21)], fill=claro(AMBAR, 0.4), outline=escuro(AMBAR, 0.5))
        d.rectangle([1, 10, 3, 17], fill=escuro(AMBAR, 0.35))
    elif nome == "Bloco":
        # Um ladrilho do cenario que caiu: a borda em degrau e os rebites.
        d.rectangle([1, 1, FW - 2, FW - 2], fill=(92, 78, 150, 255), outline=TRACO)
        d.rectangle([3, 3, FW - 4, 7], fill=(150, 132, 220, 255))
        d.rectangle([3, FW - 7, FW - 4, FW - 4], fill=(58, 48, 100, 255))
        for (x, y) in [(6, 12), (FW - 7, 12), (6, FW - 11), (FW - 7, FW - 11)]:
            d.rectangle([x - 1, y - 1, x + 1, y + 1], fill=(200, 190, 245, 255))
    elif nome == "Fagulha":
        # O estilhaco do bloco no chao: uma faisca de oito pontas.
        c = FW // 2
        pontas = []
        import math
        for k in range(16):
            r = 12 if k % 2 == 0 else 5
            a = math.pi * k / 8
            pontas.append((c + r * math.cos(a), c + r * math.sin(a)))
        d.polygon(pontas, fill=(255, 196, 70, 255), outline=(150, 70, 20, 255))
        d.ellipse([c - 4, c - 4, c + 4, c + 4], fill=(255, 246, 200, 255))
    return im


# ---- O power-up (20 x 20) ------------------------------------------------------------

PW = 20


def estrela(d, cx, cy, r_fora, r_dentro, cor, contorno):
    import math
    pontas = []
    for k in range(10):
        r = r_fora if k % 2 == 0 else r_dentro
        a = -math.pi / 2 + math.pi * k / 5
        pontas.append((cx + r * math.cos(a), cy + r * math.sin(a)))
    d.polygon(pontas, fill=cor, outline=contorno)


def poder(quadro):
    """O power-up: uma estrela de pixel, que pulsa entre os dois quadros (o 1 e o grande)."""
    im = Image.new("RGBA", (PW, PW), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    m = PW // 2
    grande = quadro == 1
    if grande:
        d.ellipse([0, 0, PW - 1, PW - 1], fill=(255, 230, 120, 90))
    estrela(d, m, m, m if grande else m - 1, 4.0, cheia(AMARELO), escuro(AMARELO, 0.4))
    estrela(d, m, m, 4.5, 2.0, claro(AMARELO, 0.7), None)
    return im


# ---- O disquete do save (34 x 34) ---------------------------------------------------------

SW = 34
SAVE = ["Save", "Foge", "Persegue"]


def save(nome):
    """O disquete do save, vivo: o de sempre; o que foge (vale mais que a nota de agora: verde, com
    olhos assustados); e o que persegue (vale menos: vermelho, com olhos bravos)."""
    im = Image.new("RGBA", (SW, SW), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    corpo = {"Save": (60, 110, 220), "Foge": (60, 170, 110), "Persegue": (200, 60, 70)}[nome]
    d.rectangle([2, 2, SW - 3, SW - 3], fill=cheia(corpo), outline=TRACO, width=2)
    d.polygon([(SW - 3, 2), (SW - 3, 8), (SW - 9, 2)], fill=(0, 0, 0, 0))
    # A tampa de metal e a etiqueta.
    d.rectangle([9, 2, 24, 12], fill=(205, 210, 226, 255), outline=TRACO)
    d.rectangle([18, 4, 21, 10], fill=cheia(corpo))
    d.rectangle([7, 17, SW - 8, SW - 4], fill=TINTA, outline=TRACO)
    if nome == "Foge":
        for x in (12, 21):
            d.ellipse([x - 3, 20, x + 3, 26], fill=TINTA, outline=TRACO)
            d.rectangle([x - 1, 22, x, 23], fill=TRACO)
        d.arc([13, 26, 21, 31], 200, 340, fill=TRACO, width=1)
    elif nome == "Persegue":
        for x, inclina in ((12, 1), (21, -1)):
            d.rectangle([x - 2, 22, x + 1, 25], fill=TRACO)
            d.line([(x - 4, 20 - inclina), (x + 3, 20 + inclina)], fill=TRACO, width=2)
        d.line([(13, 29), (21, 29)], fill=TRACO, width=2)
    else:
        for y in (21, 25, 29):
            d.line([(10, y), (SW - 11, y)], fill=(150, 156, 180, 255))
    return im


# ---- As letras dos creditos (32 x 32) ---------------------------------------------------

LW = 32
# Os mesmos de Lancamento::kGlifos (JogosDigitais.h), na mesma ordem.
GLIFOS = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789ÁÉÍÓÚÂÊÔÃÕÇ+,.-·"
DOURADO = (255, 214, 90, 255)


def letra(ch, cor):
    """A letra na fonte da HUD (Saira), sem meio-tom - pixel cheio ou nada -, com o contorno escuro."""
    f = fonte(26, negrito=True)
    masc = Image.new("L", (LW, LW), 0)
    d = ImageDraw.Draw(masc)
    caixa = d.textbbox((0, 0), ch, font=f)
    x = (LW - (caixa[2] - caixa[0])) // 2 - caixa[0]
    # Todas na mesma linha de base, a da maiuscula sem acento: a virgula e o ponto ficam embaixo,
    # o acento sobe e a cedilha desce, como na linha de texto.
    h = d.textbbox((0, 0), "H", font=f)
    y = (LW - (h[3] - h[1])) // 2 - h[1]
    y = max(y, 2 - caixa[1])
    y = min(y, LW - 3 - caixa[3])
    d.text((x, y), ch, font=f, fill=255)
    cheio = [[masc.getpixel((i, j)) >= 120 for i in range(LW)] for j in range(LW)]
    im = Image.new("RGBA", (LW, LW), (0, 0, 0, 0))
    px = im.load()
    for j in range(LW):
        for i in range(LW):
            if cheio[j][i]:
                continue
            perto = any(0 <= j + b < LW and 0 <= i + a < LW and cheio[j + b][i + a]
                        for a in (-2, -1, 0, 1, 2) for b in (-2, -1, 0, 1, 2) if abs(a) + abs(b) <= 2)
            if perto:
                px[i, j] = (14, 12, 30, 255)
    for j in range(LW):
        for i in range(LW):
            if cheio[j][i]:
                # Um degrau de luz em cima, como as letras de fliperama.
                px[i, j] = cor if j >= LW // 2 else tuple(min(255, c + 20) for c in cor[:3]) + (255,)
    return im


def letras():
    return [letra(ch, TINTA) for ch in GLIFOS] + [letra(ch, DOURADO) for ch in GLIFOS]


# ---- Gravar ----------------------------------------------------------------------------

def quadro_json(nome, w, h):
    return {"frames": [{
                "filename": f"{nome} 0.placeholder",
                "frame": {"x": 0, "y": 0, "w": w, "h": h},
                "rotated": False, "trimmed": False,
                "spriteSourceSize": {"x": 0, "y": 0, "w": w, "h": h},
                "sourceSize": {"w": w, "h": h},
                "duration": 120}],
            "meta": {"app": "gerar_ferreira.py", "version": "1.0", "image": f"{nome}.png",
                     "format": "RGBA8888", "size": {"w": w, "h": h}, "scale": "1"}}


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
            "meta": {"app": "gerar_ferreira.py", "version": "1.0", "image": f"{nome}.png",
                     "format": "RGBA8888", "size": {"w": f.width, "h": f.height}, "scale": "1"}}


def grava_tira(quadros, nome, w, h, colunas):
    f = tira(quadros, w, h, colunas)
    destino = os.path.join(RAIZ, "Assets/Teachers/Projectiles")
    f.save(os.path.join(destino, nome + ".png"))
    with open(os.path.join(destino, nome + ".json"), "w", encoding="utf-8") as arq:
        json.dump(tira_json(nome, f, w, h, len(quadros)), arq, indent=1)
    print(f"  Assets/Teachers/Projectiles/{nome}.png  {f.width}x{f.height}  ({len(quadros)} quadro(s))")


def animacoes():
    return {
        "Tiros": {nome: [i] for i, nome in enumerate(TIROS)},
        "Fisica": {nome: [i] for i, nome in enumerate(FISICA)},
        "Poder": {"Poder": [0, 1]},
        "Save": {nome: [i] for i, nome in enumerate(SAVE)},
        "Letras": dict([("L%d" % ord(ch), [i]) for i, ch in enumerate(GLIFOS)] +
                       [("O%d" % ord(ch), [len(GLIFOS) + i]) for i, ch in enumerate(GLIFOS)]),
    }


FOLHAS = {
    "Cartao": lambda: desenhar_ferreira.grava(),
    "Tiros": lambda: grava_tira([tiro(n) for n in TIROS], "DPIBHFerreiraTiros", TW, TW, len(TIROS)),
    "Fisica": lambda: grava_tira([fisica(n) for n in FISICA], "DPIBHFerreiraFisica", FW, FW, len(FISICA)),
    "Poder": lambda: grava_tira([poder(0), poder(1)], "DPIBHFerreiraPoder", PW, PW, 2),
    "Save": lambda: grava_tira([save(n) for n in SAVE], "DPIBHFerreiraSave", SW, SW, len(SAVE)),
    "Letras": lambda: grava_tira(letras(), "DPIBHFerreiraLetras", LW, LW, len(GLIFOS)),
}


if __name__ == "__main__":
    if "--animacoes" in sys.argv:
        print(json.dumps(animacoes(), ensure_ascii=False))
        sys.exit(0)
    if "--so" in sys.argv:
        i = sys.argv.index("--so")
        pedidas = sys.argv[i + 1].split(",") if i + 1 < len(sys.argv) else []
        if not pedidas or any(nome not in FOLHAS for nome in pedidas):
            sys.exit("--so pede nomes de folha, separados por virgula: " + ",".join(FOLHAS))
        for nome in pedidas:
            FOLHAS[nome]()
        sys.exit(0)
    for gravar in FOLHAS.values():
        gravar()
