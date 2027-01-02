"""
O VISUAL DOS PROFESSORES NA VERSAO DO ITCH.IO: o mesmo desenho, com a cor da roupa e do cabelo trocada, bem
de leve. Quem chama e o trocar-nomes.py, antes de renomear os arquivos. Precisa do Pillow (python3-pil).

Troca cor por cor, e nao ponto por ponto: uma pose nova na folha de um professor ja sai com as cores novas.
Cada regra pega as cores de uma parte do corpo que caem numa faixa de matiz, saturacao e brilho:

    (partes, matiz de, ate, saturacao de, ate, brilho de, ate, matiz nova, x saturacao, x brilho)

A parte sai do cartao (DPIBH<Nome>.png): c e a cabeca, r a roupa de cima, p as pernas e m a cor que aparece
em mais de uma. Matiz de > ate da a volta no vermelho. A saturacao negativa e o valor, e nao o fator.
"""

import colorsys
import re
from array import array
from pathlib import Path

from PIL import Image

REGRAS = {
    'Andre':      [('r', 340, 8, 45, 100, 30, 100, 24, .95, 1), ('c', 355, 25, 55, 70, 20, 70, 24, .9, .7)],
    'Salles':     [('r', 212, 232, 60, 100, 0, 45, 165, .8, 1.35), ('c', 0, 25, 50, 90, 0, 60, 24, .85, 1.6)],
    'Ricardo':    [('r', 238, 265, 40, 80, 0, 48, 205, 1, 1.25), ('c', 205, 230, 2, 15, 55, 96, 38, -.22, .95)],
    'Thiago':     [('r', 205, 212, 20, 35, 75, 92, 150, .95, .97), ('c', 10, 30, 40, 50, 0, 40, 14, 1.15, 1.6)],
    'Luizinho':   [('r', 115, 156, 15, 60, 35, 96, 205, 1, 1), ('cm', 200, 230, 45, 95, 0, 45, 22, .7, 1.5)],
    'Vladimir':   [('r', 188, 195, 75, 90, 40, 62, 262, .6, 1.05), ('c', 20, 45, 2, 12, 35, 68, 28, -.16, .72)],
    'Arroyo':     [('r', 218, 242, 20, 45, 25, 68, 165, 1, 1), ('c', 5, 25, 65, 95, 0, 42, 24, .85, 1.5)],
    'Julio':      [('r', 245, 264, 40, 95, 0, 36, 345, .75, 1.7), ('c', 5, 30, 55, 100, 0, 42, 18, .75, 1.6)],
    'MariaLucia': [('r', 260, 272, 35, 70, 40, 92, 330, .9, 1.05), ('cm', 250, 266, 48, 90, 0, 45, 16, .75, 1.35)],
    'Lucas':      [('rm', 272, 293, 8, 80, 45, 92, 200, 1, 1), ('c', 25, 42, 65, 90, 20, 60, 16, .85, .9)],
    'Vitor':      [('r', 205, 226, 0, 5, 70, 86, 205, -.2, 1), ('cm', 0, 45, 0, 14, 25, 85, 26, -.2, .75),
                   ('c', 290, 310, 0, 5, 20, 45, 22, -.22, .8)],
    'Goulart':    [('r', 118, 142, 35, 65, 35, 82, 185, 1, 1), ('c', 235, 245, 4, 20, 14, 60, 24, -.35, 1.05)],
    'Daniel':     [('r', 14, 26, 72, 85, 70, 95, 42, .9, .98), ('c', 26, 33, 20, 45, 50, 77, 24, 1.15, .68)],
    'Michel':     [('r', 328, 338, 12, 26, 80, 96, 48, 1.7, 1), ('c', 15, 26, 30, 42, 15, 62, 16, 1.35, 1.25)],
    'Sabrina':    [('r', 34, 42, 5, 15, 78, 96, 205, 1.9, 1), ('cm', 0, 15, 25, 35, 0, 35, 20, 1.5, 2)],
    'Mauro':      [('r', 195, 203, 55, 70, 40, 62, 150, .85, 1), ('c', 14, 24, 38, 45, 15, 35, 24, 1.15, 1.5)],
    'Ferreira':   [('r', 220, 232, 38, 48, 8, 58, 160, .9, 1.05), ('c', 12, 26, 38, 48, 10, 36, 18, 1.2, 1.55)],
    'Hugo':       [('r', 226, 232, 50, 60, 20, 40, 350, .95, 1.1), ('cm', 8, 24, 30, 42, 8, 38, 16, 1.3, 1.5)],
}
# As figuras do Como Jogar em que um professor aparece pequeno.
FIGURAS = {'Andre': ['Assets/Manual/cadeado.png', 'Assets/Manual/perguntar.png',
                     'Assets/Idiomas/ingles/Manual/perguntar.png']}
PERTO = 30   # uma cor que so aparece na folha das poses segue a mais parecida do cartao, ate esta distancia


def _partes(cartao):
    """{cor: c, r, p ou m} do cartao de um professor."""
    _, cima, _, baixo = cartao.getbbox()
    linhas = {}
    pontos = cartao.load()
    for y in range(cima, baixo):
        for x in range(cartao.width):
            p = pontos[x, y]
            if p[3] > 128:
                linhas.setdefault(p[:3], []).append((y - cima) / (baixo - cima))
    saida = {}
    for cor, ys in linhas.items():
        cabeca = sum(y < .44 for y in ys) / len(ys)
        roupa = sum(.44 <= y < .84 for y in ys) / len(ys)
        saida[cor] = 'c' if cabeca > .9 else 'r' if roupa > .9 else 'p' if cabeca + roupa < .1 else 'm'
    return saida


def _nova(cor, parte, regras):
    """A cor nova, ou None se nenhuma regra a pega."""
    h, s, v = colorsys.rgb_to_hsv(*(c / 255 for c in cor))
    for partes, h0, h1, s0, s1, v0, v1, nh, fs, fv in regras:
        g = h * 360
        na_matiz = h0 <= g <= h1 if h0 <= h1 else g >= h0 or g <= h1
        if parte in partes and na_matiz and s0 <= s * 100 <= s1 and v0 <= v * 100 <= v1:
            ns = -fs if fs < 0 else min(1, s * fs)
            return tuple(round(c * 255) for c in colorsys.hsv_to_rgb(nh / 360, ns, min(1, v * fv)))
    return None


def _trocar(caminho, trocas, partes):
    """Troca as cores de uma folha; devolve quantos pontos mudaram."""
    imagem = Image.open(caminho).convert('RGBA')
    pontos = array('I', imagem.tobytes())
    mapa = {}
    for p in set(pontos):
        r, g, b, a = array('I', [p]).tobytes()
        cor = (r, g, b)
        if a == 0:
            continue
        if cor not in partes:
            perto = min(partes, key=lambda c: sum((i - j) ** 2 for i, j in zip(c, cor)))
            if perto not in trocas or sum((i - j) ** 2 for i, j in zip(perto, cor)) > PERTO ** 2:
                continue
            nova = tuple(max(0, min(255, n + i - j)) for n, i, j in zip(trocas[perto], cor, perto))
        elif cor in trocas:
            nova = trocas[cor]
        else:
            continue
        mapa[p] = array('I', bytes((*nova, a)))[0]
    mudou = sum(1 for p in pontos if p in mapa)
    Image.frombytes('RGBA', imagem.size, array('I', [mapa.get(p, p) for p in pontos]).tobytes()).save(caminho)
    return mudou


def trocar_visual(pasta):
    """Troca as cores dos professores em 'pasta'. Para se um deles nao mudar na roupa e no cabelo."""
    pasta = Path(pasta)
    professores = pasta / 'Assets/Teachers'
    todos = {m.group(1) for m in (re.match(r'DPIBH(\w+?)Animado\.png$', p.name) for p in professores.iterdir()) if m}
    if todos != set(REGRAS):
        raise SystemExit(f'visual.py: sem cores novas ou sem folha: {sorted(todos ^ set(REGRAS))}')
    for nome, regras in REGRAS.items():
        cartao = professores / f'DPIBH{nome}.png'
        partes = _partes(Image.open(cartao).convert('RGBA'))
        for regra in regras:
            if not any(_nova(c, p, [regra]) for c, p in partes.items()):
                raise SystemExit(f'visual.py: {nome}: nenhuma cor cai na regra {regra}')
        trocas = {c: n for c, p in partes.items() if (n := _nova(c, p, regras))}
        figuras = [cartao, professores / f'DPIBH{nome}Animado.png'] + [pasta / f for f in FIGURAS.get(nome, [])]
        for f in figuras:
            if not _trocar(f, trocas, partes):
                raise SystemExit(f'visual.py: nada mudou em {f}')
    print(f'{len(REGRAS)} professores com as cores novas')
