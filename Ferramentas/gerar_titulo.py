#!/usr/bin/env python3
"""O TITULO DO MENU: desenha o "DPI Bullet Hell" e diz onde esta cada peca dele.

Escreve duas coisas:

  - Assets/DPIBHTitleMainMenu.png, a arte, em pixel art de blocos de 8 (150 x 100 blocos, 1200 x 800
    pixels, o tamanho de sempre);
  - Assets/DPIBHTitleMainMenu.json, os quadros dela, no formato que Game::QuadrosDaFolha le - uma
    lista, na ordem D, P, I, Bullet Hell e Bala. Cada quadro vira um ator (Scenes/TituloDeCena), e
    as pecas andam sozinhas (Interface/Titulo.h): as letras do DPI balancam, as balas cruzam a tela
    e, em dezembro, o DPI desce para o gorro do D caber.

O desenho:

  - o DPI sao as letras de sempre (Ferramentas/titulo/letras-dpi.png, um pixel por bloco), com o
    miolo num degrade em faixas do azul-claro ao azul, a passagem em xadrez, uma espessura azul
    embaixo, um contorno escuro e estrelinhas em volta;
  - o "Bullet Hell" e a Silkscreen Bold (Ferramentas/titulo, licenca OFL) inclinada, cheia como as
    letras do DPI - corpo ciano, brilho em cima, azul embaixo, borda branca -, com rastros a esquerda
    e balas passando por cima - uma bala so na folha, que o menu repete e faz andar.

As cores sao so as da arte antiga (branco, ciano, azul e azul-claro) e duas mais escuras para a
espessura e o contorno.

Cuidados com as pecas: uma estrelinha vai no quadro de uma letra, e nunca a esquerda do D (o gorro
iria nela, Natal::NaPrimeiraLetra); a bala fica no vao entre o DPI e o "Bullet Hell", sem encostar
em nenhum dos dois, para o DPI de dezembro, mais baixo e balancando, nao chegar nela. O script confere que os quadros nao se cruzam.

Rodar de novo depois de mudar o desenho:

    python3 Ferramentas/gerar_titulo.py
"""
import json
import os

import numpy as np
from PIL import Image, ImageDraw, ImageFont

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PASTA = os.path.join(RAIZ, "Ferramentas", "titulo")
LETRAS = os.path.join(PASTA, "letras-dpi.png")
FONTE = os.path.join(PASTA, "Silkscreen-Bold.ttf")
IMAGEM = os.path.join(RAIZ, "Assets", "DPIBHTitleMainMenu.png")
SAIDA = os.path.join(RAIZ, "Assets", "DPIBHTitleMainMenu.json")

BLOCO = 8
LARGURA, ALTURA = 150, 100

BRANCO = (255, 255, 255)
CIANO = (95, 205, 228)
AZUL = (65, 155, 207)
CLARO = (203, 219, 252)
FUNDO = (38, 92, 156)       # a espessura
ESCURO = (16, 24, 48)       # o contorno

# O "Bullet Hell": onde o texto comeca, em blocos, e a inclinacao - um bloco para o lado a cada
# INCLINACAO linhas (de 2 em 2, a Silkscreen de 16 tem pixels de 2 blocos e eles ficam inteiros).
TEXTO = "BULLET HELL"
TEXTO_X, TEXTO_Y = 9, 59
INCLINACAO = 2
# Os furos do B: None deixa brancos, como os vaos das outras letras.
COR_DOS_FUROS = None

# As estrelinhas, com a letra em cujo quadro cada uma vai.
ESTRELAS = [((19, 42), "D"), ((128, 7), "I"), ((141, 34), "I")]
# A bala: o meio e o comprimento do rastro. Onde ela fica na folha so importa para a altura: o
# menu a faz andar pela tela toda (Titulo::XDaBala).
BALA = ((36, 54), 3)
# Os rastros a esquerda do texto: a linha, de onde ate onde (pontilhado) e a cor.
RASTROS = [(61, 0, 7, CLARO), (65, 1, 8, CIANO), (69, 0, 6, AZUL)]


def vazio():
    return np.zeros((ALTURA, LARGURA, 4), np.uint8)


def pinta(camada, mascara, cor):
    camada[mascara] = cor + (255,)


def desloca(m, dy=0, dx=0):
    """A mascara andada dy linhas e dx colunas, sem dar a volta pela outra borda."""
    s = np.zeros_like(m)
    ys = slice(max(dy, 0), m.shape[0] + min(dy, 0))
    yo = slice(max(-dy, 0), m.shape[0] + min(-dy, 0))
    xs = slice(max(dx, 0), m.shape[1] + min(dx, 0))
    xo = slice(max(-dx, 0), m.shape[1] + min(-dx, 0))
    s[ys, xs] = m[yo, xo]
    return s


def cresce(m):
    """Um bloco a mais em volta, nas oito direcoes."""
    r = m.copy()
    for dy in (-1, 0, 1):
        for dx in (-1, 0, 1):
            r |= desloca(m, dy, dx)
    return r


def por_cima(baixo, cima):
    r = baixo.copy()
    m = cima[..., 3] > 0
    r[m] = cima[m]
    return r


def contorno(camada, espessura):
    """A espessura azul embaixo e o contorno escuro em volta de tudo."""
    silhueta = camada[..., 3] > 0
    embaixo = vazio()
    for k in range(1, espessura + 1):
        pinta(embaixo, desloca(silhueta, k) & ~silhueta, FUNDO)
    r = por_cima(embaixo, camada)
    silhueta = r[..., 3] > 0
    pinta(r, cresce(silhueta) & ~silhueta, ESCURO)
    return r


def letras_do_dpi():
    """As tres letras, cada uma numa camada, com o degrade no miolo."""
    arte = np.array(Image.open(LETRAS).convert("RGBA"))
    base = np.zeros((ALTURA, LARGURA, 4), np.uint8)
    base[: arte.shape[0]] = arte
    cheio = base[..., 3] > 0
    branco = cheio & (base[..., :3] == 255).all(axis=2)
    miolo = cheio & ~branco
    for y, x in zip(*np.nonzero(miolo)):
        t = (y - 8) / 36.0
        xadrez = (x + y) % 2
        if t < 0.18 or (t < 0.24 and xadrez):
            cor = CLARO
        elif t < 0.62 or (t < 0.70 and xadrez):
            cor = CIANO
        else:
            cor = AZUL
        base[y, x] = cor + (255,)

    colunas = cheio.any(axis=0)
    faixas, comeco = [], None
    for x, c in enumerate(list(colunas) + [False]):
        if c and comeco is None:
            comeco = x
        elif not c and comeco is not None:
            faixas.append((comeco, x))
            comeco = None
    if len(faixas) != 3:
        raise SystemExit(f"esperava tres letras em {LETRAS}, achei {len(faixas)}")

    camadas = {}
    for nome, (x0, x1) in zip("DPI", faixas):
        c = vazio()
        c[:, x0:x1] = base[:, x0:x1]
        camadas[nome] = contorno(c, 2)
    return camadas


def estrela(camada, x, y):
    for dx, dy in ((0, 0), (1, 0), (-1, 0), (0, 1), (0, -1)):
        camada[y + dy, x + dx] = BRANCO + (255,)


def texto():
    """A mascara do texto, inclinada, no lugar dele."""
    fonte = ImageFont.truetype(FONTE, 16)
    im = Image.new("L", (LARGURA * 2, 40), 0)
    d = ImageDraw.Draw(im)
    d.fontmode = "1"
    d.text((4, 4), TEXTO, font=fonte, fill=255)
    m = np.array(im) > 127
    ys, xs = np.nonzero(m)
    m = m[ys.min(): ys.max() + 1, xs.min(): xs.max() + 1]
    h, w = m.shape
    inclinado = np.zeros((h, w + (h - 1) // INCLINACAO + 1), bool)
    for linha in range(h):
        s = (h - 1 - linha) // INCLINACAO
        inclinado[linha, s: s + w] = m[linha]
    saida = np.zeros((ALTURA, LARGURA), bool)
    h, w = inclinado.shape
    saida[TEXTO_Y: TEXTO_Y + h, TEXTO_X: TEXTO_X + w] = inclinado
    return saida


def furos(m):
    """O que nao e desenho e nao chega na borda da imagem andando por fora dele."""
    fora = np.zeros_like(m)
    fora[0, :] = fora[-1, :] = True
    fora[:, 0] = fora[:, -1] = True
    fora &= ~m
    while True:
        r = fora.copy()
        for dy, dx in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            r |= desloca(fora, dy, dx)
        r &= ~m
        if (r == fora).all():
            return ~m & ~fora
        fora = r


def cintura_do_b(m):
    """A cintura do B, do lado direito: as duas linhas do meio da letra, os dois ultimos pixels
    dela e a coluna de fora. Sem ela, com a borda branca em volta, o B vira um D."""
    ys, xs = np.nonzero(m)
    y = ys.min() + 4
    x = xs[ys == y].min()
    while m[y, x + 1]:
        x += 1
    cintura = np.zeros_like(m)
    cintura[y: y + 2, x - 1: x + 2] = True
    return cintura


def bullet_hell():
    m = texto()
    cintura = cintura_do_b(m)
    m &= ~cintura
    c = vazio()
    linhas = np.nonzero(m.any(axis=1))[0]
    y0, y1 = linhas.min(), linhas.max()
    pinta(c, m, CIANO)
    pinta(c, m & ~desloca(m, 1), CLARO)                 # o brilho em cima de cada traco
    embaixo = np.zeros_like(m)
    embaixo[y1 - (y1 - y0 + 1) // 3 + 1: y1 + 1] = True
    pinta(c, m & embaixo, AZUL)
    pinta(c, cresce(m) & ~m, BRANCO)
    c[cintura] = 0                    # o contorno escuro entra ali
    if COR_DOS_FUROS:
        pinta(c, furos(m), COR_DOS_FUROS)
    c = contorno(c, 1)

    for y, de, ate, cor in RASTROS:
        for x in range(de, ate, 2):
            c[y, x] = cor + (255,)

    return c


def bala():
    c = vazio()
    (x, y), rastro = BALA
    for dy in (-1, 0, 1):
        for dx in (-1, 0, 1):
            c[y + dy, x + dx] = (CIANO if (dx or dy) else BRANCO) + (255,)
    for k in range(rastro):
        c[y, x - 3 - 2 * k] = (CIANO if k == 0 else AZUL) + (255,)
    silhueta = c[..., 3] > 0
    pinta(c, cresce(silhueta) & ~silhueta, ESCURO)
    return c


def caixa(camada):
    ys, xs = np.nonzero(camada[..., 3])
    return int(xs.min()), int(ys.min()), int(xs.max() - xs.min() + 1), int(ys.max() - ys.min() + 1)


def main():
    camadas = letras_do_dpi()
    for (x, y), letra in ESTRELAS:
        estrela(camadas[letra], x, y)
    camadas["BulletHell"] = bullet_hell()
    camadas["Bala"] = bala()

    # Cada pixel e de uma camada so, e o quadro de uma nao pega pixel de outra.
    arte = vazio()
    dono = np.full((ALTURA, LARGURA), "", object)
    for nome, c in camadas.items():
        m = c[..., 3] > 0
        if (dono[m] != "").any():
            raise SystemExit(f"{nome} desenha em cima de outra peca")
        dono[m] = nome
        arte = por_cima(arte, c)
    quadros = []
    for nome, c in camadas.items():
        x, y, w, h = caixa(c)
        outros = set(dono[y: y + h, x: x + w].ravel()) - {"", nome}
        if outros:
            raise SystemExit(f"o quadro de {nome} pega pixels de {sorted(outros)}")
        quadros.append((nome, (x * BLOCO, y * BLOCO, w * BLOCO, h * BLOCO)))

    imagem = Image.fromarray(arte).resize((LARGURA * BLOCO, ALTURA * BLOCO), Image.NEAREST)
    imagem.save(IMAGEM, optimize=True)

    folha = {
        "frames": [{"filename": nome, "frame": {"x": x, "y": y, "w": w, "h": h}} for nome, (x, y, w, h) in quadros],
        "meta": {"image": os.path.basename(IMAGEM), "size": {"w": imagem.width, "h": imagem.height},
                 "gerado_por": "Ferramentas/gerar_titulo.py"},
    }
    with open(SAIDA, "w", encoding="utf-8") as f:
        json.dump(folha, f, indent=2)
        f.write("\n")
    for nome, q in quadros:
        print(nome, q)


if __name__ == "__main__":
    main()
