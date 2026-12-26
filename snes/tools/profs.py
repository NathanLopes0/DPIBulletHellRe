"""O professor na luta, em 32x48, com os quadros da animacao.

O desenho do PC tem 128x128 numa grade de 2 px: o desenho de verdade tem 64x64, com o professor em uns
30x60. Reduzir isso por um numero quebrado estraga o rosto (o olho perde a pupila e o oculos, a
armacao). Entao aqui nenhum pixel muda de tamanho: o que sobra na altura sai em linhas inteiras,
escolhidas entre as que mais parecem com a vizinha (testa, tronco, pernas), e nunca nos olhos.
As mesmas linhas saem de todos os quadros, para a animacao nao tremer.

Usado por gfx.py.
"""
import os
from collections import Counter

import numpy as np
from PIL import Image

LARG, ALT = 32, 48
# os quadros, nesta ordem (T_QUADRO_* no C); os numeros sao os da folha <Nome>Animado.png
NOMES = ['PARADO', 'PISCA', 'RESPIRA', 'PASSO1', 'PASSO2', 'ATACA']
QUADROS = [0, 9, 7, 25, 29, 44]
TRONCO = [0, 1, 1, -1, -1, 0]                   # quanto o tronco desce em cada quadro
# As estampas com letras miudas (1 px no desenho de 128) somem na metade do tamanho. No lugar vai uma
# feita na grade daqui: (linhas do tronco que ela limpa, linha em que comeca, cor, desenho)
ESTAMPA = {
    'Luizinho': ((42, 51), 43, (13, 13, 40), ('##.......',
                                              '##.######',
                                              '.........',
                                              '##.######',
                                              '##.......')),
    'Julio': ((36, 50), 38, (230, 230, 240), ('#...#...#...#',
                                              '#...#...##.##',
                                              '#...#...#.#.#',
                                              '#...#...#...#',
                                              '###.###.#...#')),
    'MariaLucia': ((39, 48), 40, (255, 240, 200), ('.#####.',
                                                   '#.....#',
                                                   '#.###.#',
                                                   '#.#.#.#',
                                                   '#.####.',
                                                   '#......',
                                                   '.#####.')),
}
OUTROS = {'Ferreira': [0, 2, 1, 5, 7, 9]}       # a folha dele tem as poses noutra ordem


def _nativo(im):
    """A metade do tamanho, sem misturar cores: a grade do desenho e de 2 px."""
    a = np.array(im.convert('RGBA'))[::2, ::2].copy()
    a[a[:, :, 3] <= 127] = 0
    a[a[:, :, 3] > 127, 3] = 255
    return a


def _estampa(a, foto, dy):
    """Troca a estampa de letras pela daqui, da cor da camisa por baixo."""
    (y0, y1), y, cor, des = ESTAMPA[foto]
    larg = max(len(d) for d in des)
    x0 = 32 - (larg + 1) // 2
    pano = Counter(tuple(int(v) for v in c) for c in a[y0 + dy:y1 + dy + 1, 25:39].reshape(-1, 4)).most_common(1)[0][0]
    a[y0 + dy:y1 + dy + 1, 25:39] = pano
    for i, d in enumerate(des):
        for j, c in enumerate(d):
            if c == '#':
                a[y + dy + i, x0 + j] = cor + (255,)


def _difere(a, b):
    """Quanto se perde trocando a linha a pela b: pesa mais onde um dos dois e vazio."""
    d = np.abs(a[:, :3].astype(int) - b[:, :3].astype(int)).sum(1)
    return float(np.where(a[:, 3] != b[:, 3], 300, d).sum())


def _olhos(a):
    """As linhas dos olhos: onde ha branco puro na metade de cima, e uma folga em volta."""
    ys, xs = np.where(a[:, :, 3] > 0)
    topo, fim = ys.min(), ys.min() + (ys.max() - ys.min()) * 2 // 5
    claro = (a[:, :, :3].min(2) > 240) & (a[:, :, 3] > 0)
    lin = [y for y in range(topo, fim) if 2 <= claro[y].sum()]
    return (min(lin) - 2, max(lin) + 2) if lin else (topo + 8, topo + 14)


def _encolhe(a, n, proibidas):
    """As linhas que ficam: tira uma de cada vez, sempre a mais parecida com a vizinha de cima, e
    cobra de quem ja perdeu uma por perto, para o corte se espalhar."""
    ficam = [y for y in range(a.shape[0]) if a[y, :, 3].any()]
    fora = []
    while len(ficam) > n:
        custo = []
        for i in range(1, len(ficam) - 1):
            y = ficam[i]
            if y in proibidas:
                continue
            perto = sum(1 for f in fora if abs(f - y) <= 3)
            custo.append((_difere(a[y], a[ficam[i - 1]]) + 220 * perto, y))
        y = min(custo)[1]
        ficam.remove(y)
        fora.append(y)
    return ficam


def _paleta(qs, n):
    """Ate n cores, sem inventar nenhuma: a que menos faz falta vira a mais parecida das que ficam."""
    cont = Counter()
    for q in qs:
        for c in q[q[:, :, 3] > 0][:, :3]:
            cont[tuple(int(v) for v in c)] += 1
    vira = {}
    while len(cont) > n:
        cs = list(cont)
        melhor = None
        for a in cs:
            for b in cs:
                if a != b and cont[a] <= cont[b]:
                    d = sum((x - y) ** 2 * p for x, y, p in zip(a, b, (3, 4, 2))) * cont[a]
                    if melhor is None or d < melhor[0]:
                        melhor = (d, a, b)
        _, a, b = melhor
        cont[b] += cont.pop(a)
        vira[a] = b
    pal = [c for c, _ in cont.most_common()]

    def indice(c):
        while c in vira:
            c = vira[c]
        return pal.index(c) + 1
    return pal, indice


def quadros(orig, foto, snap):
    """[matriz 48x32 de indices] na ordem de NOMES, e a paleta."""
    anim = os.path.join(orig, f'Teachers/DPIBH{foto}Animado.png')
    if os.path.exists(anim):
        folha = Image.open(anim)
        qs = [_nativo(folha.crop((q % 8 * 128, q // 8 * 128, q % 8 * 128 + 128, q // 8 * 128 + 128)))
              for q in OUTROS.get(foto, QUADROS)]
    else:
        qs = [_nativo(Image.open(os.path.join(orig, f'Teachers/DPIBH{foto}.png'))) for _ in NOMES]
    if foto in ESTAMPA:
        for q, dy in zip(qs, TRONCO):
            _estampa(q, foto, dy)
    for q in qs:
        op = q[:, :, 3] > 0
        q[op, :3] = [snap(tuple(c)) for c in q[op, :3]]
    base = qs[0]
    o0, o1 = _olhos(base)
    fixas = set(range(o0, o1 + 1))
    if foto in ESTAMPA:
        fixas |= set(range(ESTAMPA[foto][1], ESTAMPA[foto][1] + len(ESTAMPA[foto][3])))
    lin = _encolhe(base, ALT - 1, fixas)
    topo = lin[0] - 1                               # a cabeca sobe 1 px no passo
    lin = [topo] + lin if topo >= 0 else [lin[0]] + lin
    xs = np.where(base[:, :, 3].any(0))[0]
    if xs[-1] - xs[0] + 1 > LARG:                   # largo demais: a mesma conta, nas colunas
        col = _encolhe(base.transpose(1, 0, 2), LARG, set(range(24, 40)))
    else:
        x0 = min(max((xs[0] + xs[-1] + 1) // 2 - LARG // 2, 0), 64 - LARG)
        col = list(range(x0, x0 + LARG))
    cel = []
    for q in qs:
        c = q[lin][:, col].copy()
        if topo < 0:
            c[0] = 0
        cel.append(c)
    pal, indice = _paleta(cel, 15)
    out = []
    for c in cel:
        m = np.zeros((ALT, LARG), np.uint8)
        for y, x in zip(*np.where(c[:, :, 3] > 0)):
            m[y, x] = indice(tuple(int(v) for v in c[y, x, :3]))
        out.append(m)
    return out, pal
