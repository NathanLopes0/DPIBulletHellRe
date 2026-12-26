#!/usr/bin/env python3
"""As imagens do Como Jogar (Assets/Manual), uma por topico de como-jogar.json.

Cada uma e uma cena pequena do jogo, montada com os sprites de verdade: a folha
tem QUADROS quadros de 290 x 190, que tocam em laco. O nome do arquivo e o do
campo "imagem" do topico. Quem mudar QUADROS muda tambem
Manual::kQuadrosDaImagem.

  python3 Ferramentas/gerar_manual.py            as folhas
  python3 Ferramentas/gerar_manual.py previa.png tambem uma previa de todas
"""
from PIL import Image, ImageDraw, ImageFont
import json, math, os, sys

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ASSETS = os.path.join(RAIZ, "Assets")
SAIDA = os.path.join(ASSETS, "Manual")

L, A = 290, 190
QUADROS = 8
PX = 2                      # o pixel do que e desenhado aqui

J1 = (110, 190, 255)        # Hud::CorDoAluno
J2 = (255, 160, 80)
OURO = (255, 214, 90)
VERDE = (92, 214, 120)
AMBAR = (240, 170, 60)
VERMELHO = (235, 70, 70)
BRANCO = (240, 244, 255)
MARINHO = (16, 18, 38)
CINZA = (120, 128, 156)


# ---------------------------------------------------------------- os sprites
def folha(nome):
    """Os quadros de uma folha do jogo, na ordem do JSON dela."""
    base = os.path.join(ASSETS, nome)
    im = Image.open(base + ".png").convert("RGBA")
    with open(base + ".json", encoding="utf-8") as f:
        frames = json.load(f)["frames"]
    if isinstance(frames, dict):
        frames = list(frames.values())
    return [im.crop((q["x"], q["y"], q["x"] + q["w"], q["y"] + q["h"]))
            for q in (f["frame"] for f in frames)]


def tingir(im, cor):
    """A luminancia da peca vezes a cor escolhida, como o jogo faz."""
    canais = im.split()
    return Image.merge("RGBA", [canais[i].point(lambda v, c=cor[i]: v * c // 255) for i in range(3)] + [canais[3]])


def estudante(pele, cabelo, camisa, calca, sapato=("tenis", (90, 94, 110))):
    """Os quatro quadros de uma personagem, com as pecas na ordem de personagens.json."""
    quadros = None
    for arquivo, cor in (("corpo", pele), ("sapato_" + sapato[0], sapato[1]), ("calca_" + calca[0], calca[1]),
                         ("camisa_" + camisa[0], camisa[1]), ("cabelo_" + cabelo[0], cabelo[1])):
        pecas = [tingir(q, cor) for q in folha("Player/Camadas/" + arquivo)]
        if quadros is None:
            quadros = pecas
        else:
            for base, peca in zip(quadros, pecas):
                base.alpha_composite(peca)
    return quadros


def sem_cor(im):
    cinza = im.convert("L")
    return Image.merge("RGBA", (cinza, cinza, cinza, im.getchannel("A")))


ALUNO_1 = estudante((168, 113, 74), ("curto", (58, 52, 64)), ("camiseta", (70, 130, 220)), ("longa", (62, 84, 130)))
ALUNO_2 = estudante((246, 207, 166), ("rabo", (164, 80, 44)), ("moletom", (232, 132, 60)), ("jogger", (78, 80, 92)))
ALUNO_3 = estudante((230, 180, 133), ("moicano", (92, 200, 130)), ("listrada", (150, 90, 200)), ("bermuda", (150, 120, 84)))
ALUNO_4 = estudante((92, 60, 42), ("black", (44, 36, 40)), ("jaqueta", (190, 58, 74)), ("saia", (58, 54, 64)))
PROFESSOR = folha("Teachers/DPIBHAndreAnimado")
DUVIDA_1 = folha("Player/PlayerProjectile1")
DUVIDA_2 = folha("Player/PlayerProjectile2")
DUVIDA_DA_TURMA = folha("Player/PlayerProjectileTurma")
ESTRELA = folha("Icons/DPIBHPowerIcon")
LOSANGO = folha("Icons/DPIBHLosango")
BALAO = folha("Teachers/Projectiles/DPIBHAndreBaloon")


# ---------------------------------------------------------------- o pincel
def fundo():
    """O campo da batalha: o caderno quadriculado no escuro."""
    im = Image.new("RGBA", (L, A), (18, 22, 44, 255))
    d = ImageDraw.Draw(im)
    for x in range(1, L, 32):
        d.line((x, 0, x, A), fill=(28, 34, 62))
    for y in range(30, A, 32):
        d.line((0, y, L, y), fill=(28, 34, 62))
    return im


def moldura(im):
    d = ImageDraw.Draw(im)
    d.rectangle((0, 0, L - 1, A - 1), outline=(78, 100, 156), width=2)
    return im


def por(im, sprite, x, y, escala=1.0):
    """O sprite centrado em (x, y)."""
    if escala != 1.0:
        sprite = sprite.resize((round(sprite.width * escala), round(sprite.height * escala)), Image.NEAREST)
    camada = Image.new("RGBA", im.size)
    camada.paste(sprite, (round(x - sprite.width / 2), round(y - sprite.height / 2)))
    im.alpha_composite(camada)


def pixels(im, dentro, cor, alfa=255):
    """Pinta os pixels de PX x PX em que dentro(x, y) vale."""
    camada = Image.new("RGBA", (L // PX, A // PX))
    p = camada.load()
    for y in range(camada.height):
        for x in range(camada.width):
            if dentro(x * PX + 1, y * PX + 1):
                p[x, y] = cor + (alfa,)
    im.alpha_composite(camada.resize((camada.width * PX, camada.height * PX), Image.NEAREST))


def anel(im, cx, cy, raio, cor, grossura=4, alfa=255, lado=None):
    """Um anel; com 'lado' -1 ou 1, so a metade da esquerda ou da direita."""
    pixels(im, lambda x, y: abs(math.hypot(x - cx, y - cy) - raio) <= grossura / 2
           and (lado is None or (x - cx) * lado >= 0), cor, alfa)


def disco(im, cx, cy, raio, cor, alfa=255):
    pixels(im, lambda x, y: math.hypot(x - cx, y - cy) <= raio, cor, alfa)


def ret(im, x0, y0, x1, y1, cor):
    ImageDraw.Draw(im).rectangle((x0, y0, x1 - 1, y1 - 1), fill=cor)


def escrever(im, texto, x, y, tamanho, cor):
    fonte = ImageFont.truetype(os.path.join(ASSETS, "Fonts", "SairaSemiCondensed-SemiBold.ttf"), tamanho)
    d = ImageDraw.Draw(im)
    d.text((x, y), texto, font=fonte, fill=cor, anchor="mm", stroke_width=2, stroke_fill=MARINHO)


def desenho(im, linhas, x, y, cores, lado=PX):
    """Um desenho em letras, centrado em (x, y); cada letra e uma cor, e o ponto e vazio."""
    x0, y0 = round(x - len(linhas[0]) * lado / 2), round(y - len(linhas) * lado / 2)
    for j, linha in enumerate(linhas):
        for i, c in enumerate(linha):
            if c != ".":
                ret(im, x0 + i * lado, y0 + j * lado, x0 + (i + 1) * lado, y0 + (j + 1) * lado, cores[c])


CADEADO = ("..####..", ".#....#.", ".#....#.", "########", "###..###", "###..###", "########", "########")
VISTO = (".......#", "......##", "#....##.", "##..##..", ".####...", "..##....")
SETA = ("#...", "##..", "###.", "####", "###.", "##..", "#...")


def onda(k, meio=0.0):
    """Um vaivem de -1 a 1 que fecha o laco."""
    return math.sin(2 * math.pi * (k + meio) / QUADROS)


def passo(k):
    return (k // 2) % 4


# ---------------------------------------------------------------- as cenas
def perguntar(k):
    im = fundo()
    por(im, PROFESSOR[k % 4], 145, 46)
    # Duas Duvidas no ar, uma no lugar da outra ao fim do laco.
    for y in (130 - k * 5, 90 - k * 5):
        if y > 56:
            por(im, DUVIDA_1[k], 145, y)
    por(im, ALUNO_1[passo(k)], 145, 164)
    # A resposta sobe do professor, com a nota.
    escrever(im, "!", 188, 52 - 2 * k, 30, OURO)
    escrever(im, "+ nota", 230, 52 - 2 * k, 20, VERDE)
    return im


def desviar(k):
    im = fundo()
    for n, x in enumerate((30, 82, 208, 260)):
        for volta in range(-1, 3):
            y = (n * 37) % 80 + volta * 80 + k * 10
            por(im, BALAO[6 + 6 * (n % 3) + k % 6], x, y, 1.0)
    x = 145 + 14 * onda(k)
    por(im, ALUNO_1[passo(k)], x, 150)
    for lado in (-1, 1):
        desenho(im, SETA if lado > 0 else [s[::-1] for s in SETA], x + lado * 34, 150, {"#": OURO})
    return im


def nota(k):
    im = fundo()
    valor = (40, 45, 50, 55, 60, 64, 68, 68)[k]
    # As tres provas, marcadas uma a uma.
    feitas = (0, 1, 1, 2, 2, 3, 3, 3)[k]
    for i in range(3):
        x = 75 + 70 * i
        ret(im, x - 23, 18, x + 23, 78, MARINHO)
        ret(im, x - 21, 20, x + 21, 76, (236, 238, 246))
        for linha in range(3):
            ret(im, x - 15, 52 + 8 * linha, x + (15 if linha < 2 else 5), 54 + 8 * linha, (170, 178, 204))
        escrever_no_papel(im, str(i + 1), x, 36)
        if i < feitas:
            desenho(im, VISTO, x + 12, 66, {"#": (40, 170, 80)}, 3)
    # A barra da nota, com as marcas do 40 e do 60.
    x0, x1 = 25, 265
    ret(im, x0 - 4, 122, x1 + 4, 156, (110, 118, 156))
    ret(im, x0 - 2, 124, x1 + 2, 154, MARINHO)
    ate = x0 + (x1 - x0) * valor // 100
    ret(im, x0, 126, ate, 152, VERDE if valor >= 60 else (214, 170, 50))
    ret(im, x0, 126, ate, 132, (170, 244, 180) if valor >= 60 else (250, 220, 120))
    for marca, cor in ((40, AMBAR), (60, VERDE)):
        x = x0 + (x1 - x0) * marca // 100
        ret(im, x - 1, 116, x + 1, 162, cor)
        escrever(im, str(marca), x, 173, 18, cor)
    escrever(im, str(valor), 145, 102, 26, BRANCO)
    return im


def escrever_no_papel(im, texto, x, y):
    fonte = ImageFont.truetype(os.path.join(ASSETS, "Fonts", "SairaSemiCondensed-SemiBold.ttf"), 24)
    ImageDraw.Draw(im).text((x, y), texto, font=fonte, fill=(60, 70, 120), anchor="mm")


def personagem(k):
    im = fundo()
    for i, quem in enumerate((ALUNO_4, ALUNO_1, ALUNO_3)):
        pulo = 6 * max(0.0, onda(k, -i * QUADROS / 3))
        disco(im, 60 + 85 * i, 150, 26, (40, 50, 92))
        por(im, quem[passo(k)], 60 + 85 * i, 104 - pulo, 1.75)
    return im


def caminho(k):
    im = fundo()
    d = ImageDraw.Draw(im)
    pontos = {"a": (50, 95), "b": (145, 48), "c": (145, 142), "d": (240, 95)}
    for de, ate in ("ab", "ac", "bd", "cd"):
        aceso = de == "a"
        d.line((*pontos[de], *pontos[ate]), fill=(92, 214, 120) if aceso else (70, 78, 112), width=4)
    # A luz que corre da aprovada as que ela abriu.
    for ate in "bc":
        t = k / (QUADROS - 1)
        x = pontos["a"][0] + (pontos[ate][0] - pontos["a"][0]) * t
        y = pontos["a"][1] + (pontos[ate][1] - pontos["a"][1]) * t
        disco(im, x, y, 6, (220, 255, 226))
    por(im, LOSANGO[9], *pontos["a"], 1.25)
    for qual in "bc":
        por(im, LOSANGO[12 + k], *pontos[qual], 1.25)
    por(im, LOSANGO[10], *pontos["d"], 1.25)
    escrever(im, "TCC", pontos["d"][0], pontos["d"][1] + 36, 18, BRANCO)
    desenho(im, VISTO, 50, 64, {"#": VERDE}, 3)
    return im


def companhia(k):
    im = fundo()
    for i, (quem, cor) in enumerate(((ALUNO_1, J1), (ALUNO_2, J2))):
        x = 88 + 114 * i
        disco(im, x, 160, 28, tuple(c // 3 for c in cor))
        # Pulam no mesmo tempo: e o toca aqui da dupla aprovada.
        por(im, quem[passo(k)], x, 112 - 10 * max(0.0, onda(k)), 1.75)
        escrever(im, f"J{i + 1}", x, 30, 22, cor)
    # O estouro dourado entre os dois, no alto do pulo, abre e some.
    if 1 <= k <= 5:
        for i in range(8):
            a = i * math.pi / 4
            for r in range(4 + 3 * k, 10 + 4 * k, 4):
                x, y = round(145 + r * math.cos(a)), round(86 + r * math.sin(a))
                ret(im, x - 2, y - 2, x + 2, y + 2, OURO if k < 4 else AMBAR)
    return im


def presente(k):
    im = fundo()
    por(im, ALUNO_1[passo(k)], 60, 140)
    por(im, ALUNO_2[passo(k)], 215, 140)
    # A estrela vai de J1 a J2, e o escudo abre em volta dele.
    t = min(1.0, k / 4)
    if k < 5:
        ImageDraw.Draw(im).line((60, 135, 60 + 155 * t, 135 - 60 * math.sin(math.pi * t)), fill=OURO, width=2)
        por(im, ESTRELA[k], 60 + 155 * t, 135 - 60 * math.sin(math.pi * t), 2)
    if k >= 4:
        disco(im, 215, 140, 42, J2, 50)
        anel(im, 215, 140, 42, OURO if k % 2 else (255, 238, 168))
    # O que vinha em J2 para no escudo.
    y = 10 + 14 * k
    if y < 90:
        por(im, BALAO[6 + k % 6], 215, y)
    return im


def branco(k):
    im = fundo()
    lembrou = k >= 6
    por(im, ALUNO_1[passo(k)] if lembrou else sem_cor(ALUNO_1[1]), 118, 135)
    por(im, ALUNO_2[passo(k)], 178, 135)
    if lembrou:
        escrever(im, "!", 118, 74, 40, OURO)
    else:
        for i, (dx, dy) in enumerate(((-26, 4), (0, -10), (26, 4))):
            escrever(im, "?", 118 + dx, 80 + dy + round(3 * onda(k, 3 * i)), 26, (176, 184, 206))
        # A explicacao enche um anel em volta de quem deu branco.
        cheio = k / 5
        pixels(im, lambda x, y: abs(math.hypot(x - 118, y - 135) - 42) <= 2
               and (math.atan2(x - 118, 135 - y) % (2 * math.pi)) <= 2 * math.pi * cheio, J2)
    # O balao de quem explica.
    ret(im, 190, 62, 250, 94, MARINHO)
    ret(im, 192, 64, 248, 92, (250, 250, 244))
    ret(im, 196, 92, 204, 98, (250, 250, 244))
    for i in range(3):
        if i <= k % 4:
            ret(im, 202 + 14 * i, 76, 208 + 14 * i, 82, J2)
    return im


def medidor(k):
    im = fundo()
    # Cada metade enche do meio para fora, na cor de quem ajudou.
    cheio = min(1.0, (k + 1) / 6)
    pronto = cheio >= 1.0
    ret(im, 28, 26, 262, 50, (110, 118, 156))
    ret(im, 30, 28, 260, 48, MARINHO)
    w = round(112 * cheio)
    ret(im, 145 - w, 30, 145, 46, OURO if pronto else J1)
    ret(im, 145, 30, 145 + w, 46, OURO if pronto else J2)
    ret(im, 144, 26, 146, 50, BRANCO)
    por(im, ALUNO_1[passo(k)], 90, 150)
    por(im, ALUNO_2[passo(k)], 200, 150)
    if pronto:
        anel(im, 145, 120, 30 + 26 * (k - 5), OURO, 4, 200)
        escrever(im, "x2", 145, 96, 40, OURO)
    else:
        for x, cor in ((90, J1), (200, J2)):
            escrever(im, "+", x, 104 - 9 * k, 26, cor)
    return im


def turma(k):
    im = fundo()
    por(im, ALUNO_1[passo(k)], 112, 158)
    por(im, ALUNO_2[passo(k)], 178, 158)
    for volta in range(-1, 3):
        y = 30 + 56 * volta - 7 * k + 56
        if -20 < y < 116:
            por(im, DUVIDA_DA_TURMA[k], 145, y, 2)
    return im


def fio(k):
    im = fundo()
    por(im, ALUNO_1[passo(k)], 55, 140)
    por(im, ALUNO_2[passo(k)], 235, 140)
    # O fio tracejado, que corre.
    for x in range(78, 212, 2):
        if (x + 4 * k) % 16 < 10:
            ret(im, x, 139, x + 2, 142, OURO)
    # O que tem contorno vermelho desce ate ele e se desfaz.
    y = 24 + 23 * k
    if y < 130:
        disco(im, 145, y, 16, VERMELHO)
        disco(im, 145, y, 12, (238, 226, 190))
        escrever(im, "?", 145, y, 16, BRANCO)
    else:
        r = 10 + 10 * (k - 4)
        for i in range(8):
            a = i * math.pi / 4 + 0.3
            x, yy = round(145 + r * math.cos(a)), round(136 + r * math.sin(a))
            ret(im, x - 3, yy - 3, x + 3, yy + 3, VERMELHO if i % 2 else OURO)
    return im


def cadeado(k):
    im = fundo()
    aberto = k >= 6
    por(im, PROFESSOR[k % 4], 145, 92)
    if aberto:
        escrever(im, "x2", 224, 50, 40, OURO)
    else:
        anel(im, 145, 92, 66, J1, 4, 255, -1)
        anel(im, 145, 92, 66, J2, 4, 255, 1)
        desenho(im, CADEADO, 145, 14, {"#": OURO})
        # Cada Duvida do dono acende uma marca da metade dele.
        for lado in (-1, 1):
            for i in range(6):
                a = math.radians(25 + 26 * i)
                x, y = 145 + lado * 78 * math.sin(a), 92 - 78 * math.cos(a)
                ret(im, round(x) - 3, round(y) - 3, round(x) + 3, round(y) + 3, BRANCO if i <= k else (66, 74, 108))
    por(im, DUVIDA_1[k], 58, 150 - 6 * (k % 4))
    por(im, DUVIDA_2[k], 232, 150 - 6 * (k % 4))
    por(im, ALUNO_1[passo(k)].crop((0, 0, 64, 44)), 30, 168)
    por(im, ALUNO_2[passo(k)].crop((0, 0, 64, 44)), 260, 168)
    return im


CENAS = (perguntar, desviar, nota, personagem, caminho, companhia, presente, branco, medidor, turma, fio, cadeado)


def gravar(cena):
    im = Image.new("RGBA", (L * QUADROS, A))
    for k in range(QUADROS):
        im.paste(moldura(cena(k)), (k * L, 0))
    # Uma paleta basta para pixel art, e a folha fica com um quarto do tamanho.
    im.convert("RGB").quantize(255, dither=Image.Dither.NONE).save(os.path.join(SAIDA, cena.__name__ + ".png"))
    dados = {"frames": [{"filename": f"{cena.__name__} {k}", "frame": {"x": k * L, "y": 0, "w": L, "h": A},
                         "rotated": False, "trimmed": False, "spriteSourceSize": {"x": 0, "y": 0, "w": L, "h": A},
                         "sourceSize": {"w": L, "h": A}, "duration": 125} for k in range(QUADROS)],
             "meta": {"image": cena.__name__ + ".png", "format": "RGBA8888", "size": {"w": L * QUADROS, "h": A},
                      "scale": "1"}}
    with open(os.path.join(SAIDA, cena.__name__ + ".json"), "w", encoding="utf-8") as f:
        json.dump(dados, f, indent=1)
        f.write("\n")
    return im


if __name__ == "__main__":
    os.makedirs(SAIDA, exist_ok=True)
    folhas = [gravar(cena) for cena in CENAS]
    if len(sys.argv) > 1:
        previa = Image.new("RGB", (L * 4, A * len(folhas)))
        for i, f in enumerate(folhas):
            for n, k in enumerate((0, 3, 5, 7)):
                previa.paste(f.crop((k * L, 0, (k + 1) * L, A)).convert("RGB"), (n * L, i * A))
        previa.save(sys.argv[1])
