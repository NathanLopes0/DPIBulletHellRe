"""Gera todos os graficos do port: tiles, mapas e paletas no formato do SNES.

Fontes: os PNGs do jogo original (aluno, Lucas, logo, corredor do DPI) e desenhos 8x8 feitos aqui.
Saida em build/gen: .bin para o assembler incluir, gfx.h com os numeros de tile para o C, e
previas em build/prev.
"""
import os
import sys
from collections import Counter

import numpy as np
from PIL import Image

sys.path.insert(0, os.path.dirname(__file__))
import font
import chefes
import profs

ORIG = sys.argv[1]            # Assets/ do jogo original
OUT = sys.argv[2]             # build/gen
PREV = os.path.join(os.path.dirname(OUT), 'prev')
os.makedirs(OUT, exist_ok=True)
os.makedirs(PREV, exist_ok=True)


# ---------------------------------------------------------------- utilidades
def hexrgb(h):
    h = h.lstrip('#')
    return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))


def bgr555(rgb):
    r, g, b = [min(31, (int(c) + 4) >> 3) for c in rgb[:3]]
    return int(r | (g << 5) | (b << 10))


def snap(rgb):
    """A cor como o SNES a mostra (5 bits por canal)."""
    return tuple((min(31, (int(c) + 4) >> 3) * 255) // 31 for c in rgb[:3])


def tile_4bpp(px):
    """px: 8x8 de indices 0-15 -> 32 bytes."""
    out = bytearray(32)
    for y in range(8):
        for x in range(8):
            v = int(px[y][x])
            bit = 7 - x
            out[y * 2] |= ((v >> 0) & 1) << bit
            out[y * 2 + 1] |= ((v >> 1) & 1) << bit
            out[16 + y * 2] |= ((v >> 2) & 1) << bit
            out[16 + y * 2 + 1] |= ((v >> 3) & 1) << bit
    return bytes(out)


def tile_2bpp(px):
    out = bytearray(16)
    for y in range(8):
        for x in range(8):
            v = int(px[y][x])
            bit = 7 - x
            out[y * 2] |= (v & 1) << bit
            out[y * 2 + 1] |= ((v >> 1) & 1) << bit
    return bytes(out)


def down(img, f):
    """Reduz arte de pixel por f, ficando com a cor mais comum de cada bloco."""
    a = np.array(img.convert('RGBA'))
    h, w = a.shape[:2]
    H, W = h // f, w // f
    out = np.zeros((H, W, 4), np.uint8)
    for y in range(H):
        for x in range(W):
            blk = a[y * f:(y + 1) * f, x * f:(x + 1) * f].reshape(-1, 4)
            op = blk[blk[:, 3] > 127]
            if len(op) * 2 < len(blk):
                continue
            out[y, x] = Counter(map(tuple, op)).most_common(1)[0][0]
    return Image.fromarray(out)


def reduz(img, W, H):
    """Como down, mas para um tamanho qualquer: a cor mais comum de cada pedaco da celula."""
    a = np.array(img.convert('RGBA'))
    h, w = a.shape[:2]
    out = np.zeros((H, W, 4), np.uint8)
    for y in range(H):
        y0 = y * h // H
        y1 = max(y0 + 1, (y + 1) * h // H)
        for x in range(W):
            x0 = x * w // W
            x1 = max(x0 + 1, (x + 1) * w // W)
            blk = a[y0:y1, x0:x1].reshape(-1, 4)
            op = blk[blk[:, 3] > 127]
            if len(op) * 2 < len(blk):
                continue
            out[y, x] = Counter(map(tuple, op)).most_common(1)[0][0]
    return Image.fromarray(out)


def quantize_rgba(img, n):
    """Imagem RGBA -> (indices com 0 = transparente, paleta de ate n cores)."""
    a = np.array(img.convert('RGBA'))
    op = a[:, :, 3] > 127
    cols = Counter(snap(tuple(c)) for c in a[op])
    if len(cols) <= n:
        pal = [c for c, _ in cols.most_common()]
    else:
        flat = Image.new('RGB', (len(a[op]), 1))
        flat.putdata([snap(tuple(c)) for c in a[op]])
        q = flat.quantize(n, method=Image.Quantize.MEDIANCUT)
        p = q.getpalette()[:n * 3]
        pal = [snap(tuple(p[i * 3:i * 3 + 3])) for i in range(n)]
    pa = np.array(pal, float)
    idx = np.zeros(a.shape[:2], np.uint8)
    for y, x in zip(*np.where(op)):
        c = np.array(snap(tuple(a[y, x])), float)
        idx[y, x] = 1 + int(((pa - c) ** 2).sum(1).argmin())
    return idx, pal


def write(name, data):
    with open(os.path.join(OUT, name), 'wb') as f:
        f.write(data)


def save_prev(name, rgb_array, scale=3):
    im = Image.fromarray(rgb_array.astype(np.uint8))
    im.resize((im.width * scale, im.height * scale), Image.NEAREST).save(os.path.join(PREV, name))


# A CGRAM de cada tela: 256 cores
class Cgram:
    def __init__(self):
        self.c = [(0, 0, 0)] * 256

    def set(self, start, cols):
        for i, c in enumerate(cols):
            self.c[start + i] = snap(c)

    def bin(self):
        return b''.join(bgr555(c).to_bytes(2, 'little') for c in self.c)


# ---------------------------------------------------------------- paletas fixas
BACKDROP = hexrgb('12121f')
DARK = hexrgb('0d0d18')
FONT_PALS = [
    ['ffffff', 'f4f4ff', '0d0d18', 'ffd84a'],   # 0 branco
    ['ffffff', 'ffd84a', '0d0d18', 'f4f4ff'],   # 1 dourado
    ['ffffff', '7ab2ff', '0d0d18', 'f4f4ff'],   # 2 azul (jogador 1)
    ['ffffff', 'ffa048', '0d0d18', 'f4f4ff'],   # 3 laranja (jogador 2)
    ['ffffff', 'ff6060', '0d0d18', 'f4f4ff'],   # 4 vermelho
    ['ffffff', '74e884', '0d0d18', 'f4f4ff'],   # 5 verde
    ['ffffff', '9a9ab8', '0d0d18', 'f4f4ff'],   # 6 cinza
    ['ffffff', 'cfb0f6', '0d0d18', 'f4f4ff'],   # 7 lilas
]


def font_into(cg):
    for p, cols in enumerate(FONT_PALS):
        cg.set(p * 4, [hexrgb(c) for c in cols])
    cg.c[0] = snap(BACKDROP)


# Paleta dos projeteis (OBJ 3) e dos tiros/efeitos (OBJ 4)
PAL_BULLET = ['000000', '161626', 'f6f6ff', 'ec7a3e', 'a84a22', '5794ee', '2c5bb0', 'f4cc52',
              '98701a', 'cdaaf2', 'ece0ff', '9050d8', 'ec3e3e', 'ff9e3e', 'ffdc50', '9ddcff']
PAL_FX = ['000000', '161626', 'f6f6ff', '3d82ee', '1f4aa8', 'f28c2c', 'a8500e', 'ffd84a',
          'b08a1a', 'ff4040', 'ff7aa8', 'fff2a8', '8ae8ff', '5ad06a', '30306a', 'c0c0d8']


# ---------------------------------------------------------------- desenhos 8x8
def art(legend, *rows):
    assert len(rows) == 8, rows
    m = np.zeros((8, 8), np.uint8)
    for y, r in enumerate(rows):
        assert len(r) == 8, r
        for x, ch in enumerate(r):
            m[y, x] = 0 if ch == '.' else legend[ch]
    return m


BL = dict(D=1, W=2, O=3, o=4, B=5, b=6, Y=7, y=8, L=9, l=10, P=11, R=12, F=13, G=14, C=15)
FX1 = dict(D=4, B=3, W=2, G=7, g=8, L=11, R=9, H=3, C=12, K=1)    # jogador 1 (azul)
FX2 = dict(D=6, B=5, W=2, G=7, g=8, L=11, R=9, H=5, C=12, K=1)    # jogador 2 (laranja)

SMALL = []   # (nome, matriz, paleta OBJ)

def small(name, pal, m):
    SMALL.append((name, m, pal))

small('TAG', 3, art(BL,
    '.DDDDDD.',
    'DOOOOOOD',
    'DOWOOWOD',
    'DWOOOOWD',
    'DOWOOWOD',
    'DOOOOOOD',
    '.DDDDDD.',
    '........'))
small('REGRA', 3, art(BL,
    '.DDDDDD.',
    'DBWBBWBD',
    'DBWBBWBD',
    'DWBBBBWD',
    'DBWBBWBD',
    'DBWBBWBD',
    '.DDDDDD.',
    '........'))
small('REGRA_D', 3, art(BL,      # destrutivel: contorno vermelho
    '.RRRRRR.',
    'RBWBBWBR',
    'RBWBBWBR',
    'RWBBBBWR',
    'RBWBBWBR',
    'RBWBBWBR',
    '.RRRRRR.',
    '........'))
small('PROMESSA', 3, art(BL,
    '..DDDD..',
    '.DYYYYD.',
    'DYYYYYYD',
    'DYyYyYyD',
    'DYYYYYYD',
    '.DYYYYD.',
    '..DDDD..',
    '........'))
small('MENSAGEM', 3, art(BL,
    '........',
    'DDDDDDDD',
    'DlLLLLlD',
    'DLlLLlLD',
    'DLLllLLD',
    'DLLLLLLD',
    'DDDDDDDD',
    '........'))
small('PIPE', 3, art(BL,
    '..DDDD..',
    '.DPPPPD.',
    'DPWPWPPD',
    'DPWPPWPD',
    'DPWPWPPD',
    '.DPPPPD.',
    '..DDDD..',
    '........'))
small('PENA', 3, art(BL,
    '...RR...',
    '..RFFR..',
    '..RFFR..',
    '.RFGGFR.',
    '.RFGGFR.',
    '.RFGGFR.',
    '..RFFR..',
    '...RR...'))
small('GOTA', 3, art(BL,
    '...DD...',
    '..DCCD..',
    '.DCBBCD.',
    '.DBBBBD.',
    'DBWBBBBD',
    'DBBWBBBD',
    '.DBBBBD.',
    '..DDDD..'))
for sfx, L in (('1', FX1), ('2', FX2)):
    small('DUVIDA' + sfx, 4, art(L,
        '.DDDDDD.',
        'DBBWWBBD',
        'DBBBBWBD',
        'DBBBWBBD',
        'DBBBBBBD',
        'DBBBWBBD',
        '.DDDDDD.',
        '.D......'))
    small('RESP' + sfx, 4, art(L,
        '.DDDDDD.',
        'DBBBWBBD',
        'DBBBWBBD',
        'DBBBWBBD',
        'DBBBBBBD',
        'DBBBWBBD',
        '.DDDDDD.',
        '.D......'))
    small('RESP2' + sfx, 4, art(L,
        '.DDDDDD.',
        'DBWBBWBD',
        'DBWBBWBD',
        'DBWBBWBD',
        'DBBBBBBD',
        'DBWBBWBD',
        '.DDDDDD.',
        '.D......'))
    small('JOINHA' + sfx, 4, art(L,
        '...DD...',
        '..DHD...',
        '..DHDDD.',
        'DDHHHHHD',
        'DHHHWWHD',
        'DHHHHHD.',
        '.DDDDD..',
        '........'))
small('ESTRELA', 4, art(FX1,
    '...GG...',
    '...GG...',
    'GGGLLGGG',
    '.GGLLGG.',
    '..GGGG..',
    '.GGggGG.',
    '.GG..GG.',
    'gg....gg'))
small('BRILHO', 4, art(FX1,
    '........',
    '...L....',
    '..LGL...',
    '.LGWGL..',
    '..LGL...',
    '...L....',
    '........',
    '........'))
small('ESCUDO', 4, art(FX1,
    '........',
    '...C....',
    '..CWC...',
    '.CWWWC..',
    '..CWC...',
    '...C....',
    '........',
    '........'))
small('MIRA', 4, art(FX1,
    'R.....R.',
    'RR...RR.',
    '.RR.RR..',
    '..RRR...',
    '...R....',
    '........',
    '........',
    '........'))
small('HITBOX', 4, art(FX1,
    '........',
    '........',
    '..RRRR..',
    '..RWWR..',
    '..RWWR..',
    '..RRRR..',
    '........',
    '........'))
small('ANEL', 4, art(FX1,          # o sinal da dupla
    '..LLLL..',
    '.L....L.',
    'L......L',
    'L......L',
    'L......L',
    'L......L',
    '.L....L.',
    '..LLLL..'))


# ---------------------------------------------------------------- desenhos 8x8 de cada chefe
EXTRA_SMALL = {'lucas': [], 'andre': []}

def small_of(boss, name, pal, m):
    EXTRA_SMALL[boss].append((name, m, pal))

# Lucas: a fadinha, as setas da mira, o socket do PubSub
small_of('lucas', 'FADA', 4, art(FX1,
    '........',
    '.L....L.',
    'LWL..LWL',
    '.LGWWGL.',
    '..GWWG..',
    '.LGWWGL.',
    'LWL..LWL',
    '.L....L.'))
small_of('lucas', 'SETA_V', 4, art(FX1,          # aponta para baixo (vflip: para cima)
    '.gGGGGg.',
    '..gGGg..',
    '..gGGg..',
    '...GG...',
    '...gg...',
    '........',
    '........',
    '........'))
small_of('lucas', 'SETA_H', 4, art(FX1,          # aponta para a direita (hflip: esquerda)
    '........',
    'gg......',
    'GGgg....',
    'GGGGgg..',
    'GGGGgg..',
    'GGgg....',
    'gg......',
    '........'))
small_of('lucas', 'SOCKET', 3, art(BL,
    '..DDDD..',
    '.DLLLLD.',
    'DLlLLlLD',
    'DLLDDLLD',
    'DLLDDLLD',
    'DLlLLlLD',
    '.DLLLLD.',
    '..DDDD..'))
small_of('lucas', 'LINHA', 3, art(BL,            # o pontilhado do broadcast
    '........',
    '........',
    '........',
    '...FF...',
    '...FF...',
    '........',
    '........',
    '........'))

# Andre: os digitos dos baloes, as letras dos problemas, os confetes, os bytes, o ponto e virgula
DIG = {
    '0': ['.###.', '#..##', '#.#.#', '##..#', '.###.'],
    '1': ['..#..', '.##..', '..#..', '..#..', '.###.'],
    '2': ['####.', '....#', '.###.', '#....', '#####'],
    '3': ['####.', '....#', '.###.', '....#', '####.'],
    '4': ['#..#.', '#..#.', '#####', '...#.', '...#.'],
    '5': ['#####', '#....', '####.', '....#', '####.'],
    '6': ['.###.', '#....', '####.', '#...#', '.###.'],
    '7': ['#####', '...#.', '..#..', '.#...', '.#...'],
    '8': ['.###.', '#...#', '.###.', '#...#', '.###.'],
    '9': ['.###.', '#...#', '.####', '....#', '.###.'],
    'A': ['.###.', '#...#', '#####', '#...#', '#...#'],
    'B': ['####.', '#...#', '####.', '#...#', '####.'],
    'C': ['.####', '#....', '#....', '#....', '.####'],
    'D': ['####.', '#...#', '#...#', '#...#', '####.'],
    'E': ['#####', '#....', '####.', '#....', '#####'],
}
for ch, rows in DIG.items():
    m = np.zeros((8, 8), np.uint8)
    for y, r in enumerate(rows):
        for x, c in enumerate(r):
            if c == '#':
                m[1 + y + 1, 1 + x + 1] = 1          # sombra clara embaixo e a direita
    for y, r in enumerate(rows):
        for x, c in enumerate(r):
            if c == '#':
                m[1 + y, 1 + x] = 1
    # o digito em escuro, com um halo branco para ler sobre qualquer balao
    halo = np.zeros((8, 8), np.uint8)
    for y in range(8):
        for x in range(8):
            if m[y, x]:
                continue
            for dy in (-1, 0, 1):
                for dx in (-1, 0, 1):
                    yy, xx = y + dy, x + dx
                    if 0 <= yy < 8 and 0 <= xx < 8 and m[yy, xx]:
                        halo[y, x] = 2
    small_of('andre', 'DIG_' + ch, 3, np.where(m > 0, 1, halo).astype(np.uint8))

AC = dict(D=1, W=2, R=12, r=4, B=5, b=6, Y=7, y=8, G=14, g=8, L=9, P=11, O=3, C=15)
for cor, (c1, c2) in (('BRANCO', ('W', 'C')), ('VERMELHO', ('R', 'r')), ('AZUL', ('B', 'b')),
                       ('AMARELO', ('Y', 'y'))):
    small_of('andre', 'BOLA_' + cor, 3, art(dict(AC, X=AC[c1], Z=AC[c2]),
        '..DDDD..',
        '.DXXXXD.',
        'DXWXXXZD',
        'DXXXXXZD',
        'DXXXXZZD',
        '.DZZZZD.',
        '..DDDD..',
        '...DD...'))
    small_of('andre', 'CONF_' + cor, 3, art(dict(AC, X=AC[c1], Z=AC[c2]),
        '........',
        '........',
        '.DDDDDD.',
        'DXXXXXXD',
        'DZZZZZZD',
        '.DDDDDD.',
        '........',
        '........'))
small_of('andre', 'BYTE', 3, art(AC,
    '........',
    '.DDDDDD.',
    'DRRRRRRD',
    'DRWRRWRD',
    'DRWRRWRD',
    'DRRRRRRD',
    '.DDDDDD.',
    '........'))
small_of('andre', 'PONTO', 3, art(AC,
    '..DDDD..',
    '.DPPPPD.',
    'DPPWWPPD',
    'DPPPPPPD',
    'DPPWWPPD',
    'DPPPWPPD',
    '.DPPPPD.',
    '..DDDD..'))
small_of('andre', 'ACESO', 4, art(FX1,           # a casa do vetor em que o i esta
    'G......G',
    'GG....GG',
    '.G....G.',
    '........',
    '........',
    '.G....G.',
    'GG....GG',
    'G......G'))
small_of('andre', 'ERRO', 4, art(FX1,            # a casa do segfault
    'R......R',
    '.R....R.',
    '..R..R..',
    '...RR...',
    '...RR...',
    '..R..R..',
    '.R....R.',
    'R......R'))


# ---------------------------------------------------------------- folhas de sprites
class Sheet:
    """Uma folha de 128x128 (256 tiles): o aluno, o professor e os desenhos de cada tela."""

    def __init__(self):
        self.px = np.zeros((128, 128), np.uint8)
        self.pal = {}
        self.used = np.zeros((16, 16), bool)
        self.names = {}

    def put(self, idx, tx, ty, pal):
        h, w = idx.shape
        self.px[ty * 8:ty * 8 + h, tx * 8:tx * 8 + w] = idx
        for y in range((h + 7) // 8):
            for x in range((w + 7) // 8):
                self.pal[(tx + x, ty + y)] = pal
                self.used[ty + y, tx + x] = True

    def alloc(self, wt, ht):
        for ty in range(16 - ht + 1):
            for tx in range(16 - wt + 1):
                if not self.used[ty:ty + ht, tx:tx + wt].any():
                    return tx, ty
        raise RuntimeError('folha cheia')

    def add(self, name, idx, pal):
        ht, wt = (idx.shape[0] + 7) // 8, (idx.shape[1] + 7) // 8
        tx, ty = self.alloc(wt, ht)
        self.put(idx, tx, ty, pal)
        self.names[name] = (ty * 16 + tx, pal)
        return ty * 16 + tx

    def tiles(self):
        return b''.join(tile_4bpp(self.px[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8])
                        for ty in range(16) for tx in range(16))

    def preview(self, name, pals):
        prev = np.zeros((128, 128, 3), np.uint8) + np.array(BACKDROP, np.uint8)
        for (tx, ty), p in self.pal.items():
            cols = [BACKDROP] + list(pals.get(p, []))
            for y in range(8):
                for x in range(8):
                    v = self.px[ty * 8 + y, tx * 8 + x]
                    if v and v < len(cols):
                        prev[ty * 8 + y, tx * 8 + x] = cols[v]
        save_prev(name, prev, 4)


# ---- o kit: os desenhos que toda folha de chefe novo tem, nas linhas 8 e 9 (tiles 128 a 159)
def glifo_halo(ch):
    """Uma letra da fonte em escuro, com um halo branco: le-se sobre qualquer fundo."""
    m = np.zeros((10, 10), np.uint8)
    for y, r in enumerate(font.G[ch]):
        for x, c in enumerate(r):
            if c == '#':
                m[1 + y, 2 + x] = 1
    halo = np.zeros((10, 10), np.uint8)
    for y in range(1, 9):
        for x in range(1, 9):
            if not m[y, x] and m[y - 1:y + 2, x - 1:x + 2].any():
                halo[y, x] = 2
    return np.where(m > 0, 1, halo)[1:9, 1:9].astype(np.uint8)


BOLA = ('..DDDD..', '.DXXXXD.', 'DXWWXXXD', 'DXWXXXZD', 'DXXXXXZD', 'DXXXXZZD', '.DZZZZD.', '..DDDD..')
K3 = dict(D=1, W=2)
KIT = [(f'NUM{d}' if d < 10 else 'NUM' + 'ABCDEF'[d - 10], 3, glifo_halo('0123456789ABCDEF'[d])) for d in range(16)]
KIT += [('BOLA_' + n, p, art(dict(K3, X=x, Z=z), *BOLA)) for n, p, x, z in (
    ('VERMELHA', 3, 12, 4), ('AZUL', 3, 5, 6), ('AMARELA', 3, 7, 8), ('ROXA', 3, 11, 9),
    ('LARANJA', 3, 13, 3), ('BRANCA', 3, 2, 10), ('CIANO', 3, 15, 5), ('VERDE', 4, 13, 14))]
KIT += [
    ('LOSANGO', 3, art(BL, '...DD...', '..DRRD..', '.DRFFRD.', 'DRFWWFRD', 'DRFWWFRD', '.DRFFRD.', '..DRRD..', '...DD...')),
    ('SETA', 3, art(BL, '..DDDD..', '..DYYD..', '..DYYD..', 'DDDYYDDD', 'DYYYYYYD', '.DYYYYD.', '..DYYD..', '...DD...')),
    ('BLOCO', 3, art(BL, 'DDDDDDDD', 'DBBBBBBD', 'DBCCCCbD', 'DBCCCCbD', 'DBCCCCbD', 'DBCCCCbD', 'DbbbbbbD', 'DDDDDDDD')),
    ('XIS', 3, art(BL, 'DD....DD', 'DRD..DRD', '.DRDDRD.', '..DRRD..', '..DRRD..', '.DRDDRD.', 'DRD..DRD', 'DD....DD')),
    ('LINHA', 3, art(BL, '........', '........', 'DDDDDDDD', 'FFFFFFFF', 'GGGGGGGG', 'DDDDDDDD', '........', '........')),
    ('PONTO', 4, art(FX1, '........', '........', '...LL...', '..LGGL..', '..LGGL..', '...LL...', '........', '........')),
    ('CADEADO', 4, art(FX1, '..WWWW..', '.WW..WW.', '.WW..WW.', 'KKKKKKKK', 'KGGGGGGK', 'KGGKKGGK', 'KGGGGGGK', 'KKKKKKKK')),
    ('CAPSULA', 4, art(FX1, '..KKKK..', '.KGGGGK.', 'KGWGGGGK', 'KGGGGGGK', 'KBBBBBBK', 'KBBBBBBK', '.KBBBBK.', '..KKKK..')),
]


def cell_of(img, fx, fy, w, h):
    return img.crop((fx, fy, fx + w, fy + h))


def fit(idx, w, h, bottom=False, top=0):
    """Centraliza os pixels acesos de idx numa celula w x h."""
    ys, xs = np.where(idx > 0)
    cell = np.zeros((h, w), np.uint8)
    if not len(xs):
        return cell
    x0 = (xs.min() + xs.max() + 1) // 2 - w // 2
    y0 = ys.max() - (h - 1) if bottom else ((ys.min() - top) if top else (ys.min() + ys.max() + 1) // 2 - h // 2)
    for y, x in zip(ys, xs):
        cx, cy = x - x0, y - y0
        if 0 <= cx < w and 0 <= cy < h:
            cell[cy, cx] = idx[y, x]
    return cell


# O aluno: 4 quadros de 64x64 (arte em 2x) -> 1/3 -> cabe em 16x32
player_src = Image.open(os.path.join(ORIG, 'Player/DPIBHPlayer.png')).convert('RGBA')
frames = [down(player_src.crop(((f % 2) * 64, (f // 2) * 64, (f % 2) * 64 + 64, (f // 2) * 64 + 64)), 3)
          for f in range(4)]
strip = Image.new('RGBA', (21 * 4, 21))
for i, fr in enumerate(frames):
    strip.paste(fr, (i * 21, 0))
pidx, ppal = quantize_rgba(strip, 15)
PLAYER_CELLS = [fit(pidx[:, i * 21:(i + 1) * 21], 16, 32, bottom=True) for i in range(4)]

# A personagem montavel: o corpo, a calca, a camiseta, o sapato e cada corte de cabelo de
# personagens.json, em 1/3. Cada camada tem tres tons de cinza no original; aqui cada uma ganha tres
# cores da paleta (pele 1-3, cabelo 4-6, camisa 7-9, calca 10-12, sapato 13-15), e as telas
# trocam a cor na CGRAM (data.py, pc_cor). O capelo de quem se formou usa as cores do sapato.
import json
import re
_pers = json.loads(re.sub(r'^\s*//.*$', '', open(os.path.join(ORIG, 'personagens.json'), encoding='utf-8').read(), flags=re.M))
CORTES = [p['arte'] for c in _pers['categorias'] if c['id'] == 'cabelo' for p in c['pecas']]


def camada(arte, base):
    a = np.array(Image.open(os.path.join(ORIG, arte + '.png')).convert('RGBA'))
    v = a[:, :, :3].max(2)
    idx = np.where(v > 220, base, np.where(v > 145, base + 1, base + 2)).astype(np.uint8)
    return np.where(a[:, :, 3] > 127, idx, 0)


def monta_aluno(corte, capelo):
    m = np.zeros((128, 128), np.uint8)
    pecas = [('Player/Camadas/corpo', 1), ('Player/Camadas/sapato_tenis', 13), ('Player/Camadas/calca_longa', 10),
             ('Player/Camadas/camisa_camiseta', 7), (corte, 4)]
    for arte, base in pecas:
        c = camada(arte, base)
        m = np.where(c > 0, c, m)
    if capelo:
        c = camada('Player/Camadas/capelo', 13)
        m = np.where(c > 0, np.where(c == 15, 15, 14), m)
    folha = np.zeros((32, 64), np.uint8)
    for f in range(4):
        cel = m[(f // 2) * 64:(f // 2) * 64 + 64, (f % 2) * 64:(f % 2) * 64 + 64]
        peq = np.zeros((21, 21), np.uint8)
        for y in range(21):
            for x in range(21):
                blk = cel[y * 3:y * 3 + 3, x * 3:x * 3 + 3].ravel()
                op = blk[blk > 0]
                if len(op) * 2 >= len(blk):
                    peq[y, x] = Counter(op.tolist()).most_common(1)[0][0]
        folha[:, f * 16:f * 16 + 16] = fit(peq, 16, 32, bottom=True)
    return folha


for cap in (0, 1):
    write(f'alunos{cap}.bin', b''.join(
        tile_4bpp(fo[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8])
        for fo in (monta_aluno(c, cap) for c in CORTES) for ty in range(4) for tx in range(8)))


def recolor(c):
    r, g, b = c
    if b > r + 40 and b > g:            # azuis -> laranja
        return snap((min(255, b + 30), int(g * 0.75 + 40), int(r * 0.5)))
    return c

def professor(key, foto):
    """Os quadros do professor, em prof_<key>.bin, e a paleta. Cada quadro tem seis pecas de 16x16 em
    duas linhas de 12 tiles: o vblank copia so o quadro da vez para a VRAM (crt0.s, prof_n)."""
    qs, pal = profs.quadros(ORIG, foto, snap)
    dados = b''
    for q in qs:
        for meia in (0, 8):
            for p in range(6):
                for t in (0, 8):
                    y, x = p // 2 * 16 + meia, p % 2 * 16 + t
                    dados += tile_4bpp(q[y:y + 8, x:x + 8])
    write(f'prof_{key}.bin', dados)
    cores = np.array([BACKDROP] + pal, np.uint8)
    save_prev(f'prof_{key}.png', np.concatenate([cores[q] for q in qs], 1), 4)
    return pal

FLASH = lambda pal: [snap(tuple(min(255, int(v * 0.35 + 190)) for v in c)) for c in pal]
COMMON_PALS = {0: ppal, 1: [recolor(c) for c in ppal],
               3: [hexrgb(c) for c in PAL_BULLET[1:]], 4: [hexrgb(c) for c in PAL_FX[1:]]}


def base_sheet(prof=None, kit=False):
    sh = Sheet()
    for i, c in enumerate(PLAYER_CELLS):
        sh.put(c, i * 2, 0, 0)
    pals = dict(COMMON_PALS)
    if prof:
        bpal = professor(*prof)
        pals[2] = bpal
        pals[7] = FLASH(bpal)
    for i, (name, m, pal) in enumerate(SMALL):
        t = 96 + i
        sh.put(m, t % 16, t // 16, pal)
        sh.names[name] = (t, pal)
    if kit:
        for i, (name, pal, m) in enumerate(KIT):
            sh.put(m, i % 16, 8 + i // 16, pal)
    return sh, pals


def web_items(names, png, cw, ch, scale):
    """Celulas de uma folha do original, reduzidas, com uma paleta so."""
    src = Image.open(os.path.join(ORIG, png)).convert('RGBA')
    cells = []
    for i in names:
        fx = (i % (src.width // cw)) * cw
        fy = (i // (src.width // cw)) * ch
        cells.append(down(cell_of(src, fx, fy, cw, ch), scale))
    w, h = cells[0].size
    strip = Image.new('RGBA', (w * len(cells), h))
    for i, c in enumerate(cells):
        strip.paste(c, (i * w, 0))
    idx, pal = quantize_rgba(strip, 15)
    return [idx[:, i * w:(i + 1) * w] for i in range(len(cells))], pal


SHEETS = {}

# ---- Lucas
sh, pals = base_sheet(('lucas', 'Lucas'))
fen_cells, fen_pal = web_items(range(4), 'Teachers/Projectiles/DPIBHLucasFenix.png', 64, 64, 2)
for i, c in enumerate(fen_cells):
    sh.add(f'FENIX{i}', fit(c, 32, 32), 6)
pals[6] = fen_pal
WEB = {'REGRA_CSS': 1, 'REGRA_JS': 2, 'GOSMA0': 3, 'GOSMA1': 4, 'CHAVE': 5, 'BAU': 6, 'BAU_ABERTO': 7,
       'ELIXIR': 8, 'CINZAS': 11, 'GOTA_TXT': 12, 'TOCHA': 13, 'TOCHA0': 14, 'TOCHA1': 15}
web_cells, web_pal = web_items(list(WEB.values()), 'Teachers/Projectiles/DPIBHLucasWeb.png', 32, 32, 2)
for (name, _), c in zip(WEB.items(), web_cells):
    sh.add(name, fit(c, 16, 16), 5)
pals[5] = web_pal
for name, m, pal in EXTRA_SMALL['lucas']:
    sh.add(name, m, pal)
SHEETS['lucas'] = (sh, pals)

# ---- Andre
sh, pals = base_sheet(('andre', 'Andre'))
bal_cells, bal_pal = web_items([0, 6, 12, 18], 'Teachers/Projectiles/DPIBHAndreBaloon.png', 32, 32, 2)
for name, c in zip(['BALAO_BRANCO', 'BALAO_VERMELHO', 'BALAO_AZUL', 'BALAO_AMARELO'], bal_cells):
    sh.add(name, fit(c, 16, 16, top=1), 5)
pals[5] = bal_pal
los = Image.open(os.path.join(ORIG, 'Icons/DPIBHLosango.png')).convert('RGBA')
dec_idx, dec_pal = quantize_rgba(down(cell_of(los, 0, 0, 64, 32), 2), 15)
sh.add('DECISAO', dec_idx, 6)
pals[6] = dec_pal
for name, m, pal in EXTRA_SMALL['andre']:
    sh.add(name, m, pal)
SHEETS['andre'] = (sh, pals)

# ---- Os outros professores: a foto, o kit e os desenhos de chefes.ARTE
for key, _, prefixo, foto, _ in chefes.NOVOS:
    sh, pals = base_sheet((key, foto), kit=True)
    for pal_no in (5, 6):
        itens = [a for a in chefes.ARTE[key] if a[7] == pal_no]
        if not itens:
            continue
        celulas = []
        for name, arq, cw, ch, i, w, h, _ in itens:
            src = Image.open(os.path.join(ORIG, f'Teachers/Projectiles/DPIBH{arq}.png')).convert('RGBA')
            cols = src.width // cw
            cel = cell_of(src, (i % cols) * cw, (i // cols) * ch, cw, ch)
            # as celulas deitadas (as paginas, os processos) guardam a proporcao
            if (w, h) == (16, 16) and cw != ch:
                k = 16 / max(cw, ch)
                r = reduz(cel, max(1, round(cw * k)), max(1, round(ch * k)))
                cel = Image.new('RGBA', (16, 16))
                cel.paste(r, ((16 - r.width) // 2, (16 - r.height) // 2))
            elif cel.size != (w, h):
                cel = reduz(cel, w, h)
            celulas.append(cel)
        larg = sum(c.width for c in celulas)
        strip = Image.new('RGBA', (larg, max(c.height for c in celulas)))
        x = 0
        for c in celulas:
            strip.paste(c, (x, 0))
            x += c.width
        idx, pals[pal_no] = quantize_rgba(strip, 15)
        x = 0
        for (name, *_), c in zip(itens, celulas):
            sh.add(name, idx[:c.height, x:x + c.width], pal_no)
            x += c.width
    SHEETS[key] = (sh, pals)

# ---- O motor do jogo, da prova final do semestre: mora nas linhas livres da folha do Ferreira, em dois
# quadros de 64x48 (meio gente, meio arame; e so arame), mais o cursor e as pontas das chaves
sh = SHEETS['ferreira'][0]
assert not sh.used[10:16].any() and not sh.used[5].any()
motor = Image.open(os.path.join(ORIG, 'Teachers/DPIBHFerreiraMotor.png')).convert('RGBA')
quadros = Image.new('RGBA', (128, 48))
for i, (cx, cy) in enumerate(((0, 0), (3, 1))):
    c = down(cell_of(motor, cx * 288, cy * 256, 288, 256), 4).crop((8, 9, 64, 57))
    quadros.paste(c, (i * 64 + 4, 0))
a = np.array(quadros)
cores = Counter(snap(tuple(c)) for c in a[a[:, :, 3] > 127])
# as mais comuns que nao se parecem, para o rosto nao sumir na engrenagem; o castanho do cabelo e o contorno primeiro
PAL_MOTOR = [c for c, _ in cores.most_common() if 40 < c[0] < 120 and c[0] - c[2] > 20][:1]
PAL_MOTOR.append(min((c for c, n in cores.items() if n > 20), key=sum))
for perto in (3200, 1200, 300, -1):
    for c, _ in cores.most_common():
        if len(PAL_MOTOR) < 13 and all(sum((x - y) ** 2 for x, y in zip(c, d)) > perto for d in PAL_MOTOR):
            PAL_MOTOR.append(c)
PAL_MOTOR += [snap((255, 90, 210)), snap((255, 255, 255))]
idx = np.zeros((48, 128), np.uint8)
for y, x in zip(*np.where(a[:, :, 3] > 127)):
    idx[y, x] = 1 + min(range(15), key=lambda i: sum((int(p) - q) ** 2 for p, q in zip(a[y, x], PAL_MOTOR[i])))
sh.put(idx, 0, 10, 7)
sh.names['MOTOR'] = (160, 7)
sh.names['MOTORB'] = (168, 7)
PECAS_MOTOR = {'CURSOR': ('f.......', 'ff......', 'fff.....', 'ffff....', 'fffff...', 'ffffff..', 'ff.f....', '...ff...'),
               'CHAVE_P': ('...eeee.', '..ee....', '..ee....', '..ee....', '..ee....', '..ee....', '..ee....', '..ee....'),
               'CHAVE_R': ('..ee....',) * 8,
               'CHAVE_M': ('..ee....', '..ee....', '.ee.....', 'ee......', 'ee......', '.ee.....', '..ee....', '..ee....')}
for i, (n, m) in enumerate(PECAS_MOTOR.items()):
    sh.put(np.array([[0 if ch == '.' else int(ch, 16) for ch in r] for r in m], np.uint8), i, 5, 7)
    sh.names[n] = (80 + i, 7)

# ---- A grade: o aluno e os losangos (32x16)
sh, pals = base_sheet(None)
los_frames = [down(cell_of(los, i * 64, 0, 64, 32), 2) for i in range(12)]
grp_a = [0, 1, 2, 3, 4, 5, 6, 7]          # aberta (azul) e o foco (vermelho)
grp_b = [9, 10, 11]                        # aprovada, fechada, fechada em foco
for grp, pal_no in ((grp_a, 5), (grp_b, 6)):
    strip = Image.new('RGBA', (32 * len(grp), 16))
    for j, f in enumerate(grp):
        strip.paste(los_frames[f], (j * 32, 0))
    idx, pal = quantize_rgba(strip, 15)
    pals[pal_no] = pal
    for j, f in enumerate(grp):
        sh.add(f'LOS{f}', idx[:, j * 32:(j + 1) * 32], pal_no)
SHEETS['grade'] = (sh, pals)

for key, (sh, pals) in SHEETS.items():
    write(f'obj_{key}.bin', sh.tiles())
    sh.preview(f'sprites_{key}.png', pals)


def cgram_obj(cg, pals):
    for p, cols in pals.items():
        cg.set(128 + p * 16 + 1, cols)


# ---------------------------------------------------------------- fonte (BG3, 2bpp)
def glyph_tile(rows, x0=1):
    m = np.zeros((8, 8), np.uint8)
    for y, r in enumerate(rows):
        for x, ch in enumerate(r):
            if ch == '#' and y + 1 < 8 and x0 + x + 1 < 8 and m[y + 1, x0 + x + 1] == 0:
                m[y + 1, x0 + x + 1] = 2
    for y, r in enumerate(rows):
        for x, ch in enumerate(r):
            if ch == '#':
                m[y, x0 + x] = 1
    return m

write('font.bin', b''.join(tile_2bpp(glyph_tile(font.G[ch])) for ch in font.CHARS))
print('fonte:', len(font.CHARS), 'glifos')


# ---------------------------------------------------------------- mapas e tiles de BG
def map_bin(mp):
    return b''.join(int(v).to_bytes(2, 'little') for v in mp)


class TileSet:
    """Tiles 4bpp sem repeticao, com o tile 0 vazio."""

    def __init__(self):
        self.tiles = [bytes(32)]
        self.seen = {self.tiles[0]: 0}

    def get(self, px):
        t = tile_4bpp(px)
        if t not in self.seen:
            self.seen[t] = len(self.tiles)
            self.tiles.append(t)
        return self.seen[t]

    def bin(self):
        return b''.join(self.tiles)


# ---- logo do titulo (BG2)
logo_full = Image.open(os.path.join(ORIG, 'DPIBHTitleMainMenu.png')).convert('RGBA')
lgi, lgp = quantize_rgba(down(logo_full.crop((0, 40, 1144, 576)), 8), 15)
LW, LH = (lgi.shape[1] + 7) // 8, (lgi.shape[0] + 7) // 8
ts = TileSet()
logo_map = [0] * 1024
LOGO_X = (32 - LW) // 2
for ty in range(LH):
    for tx in range(LW):
        px = np.zeros((8, 8), np.uint8)
        blk = lgi[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8]
        px[:blk.shape[0], :blk.shape[1]] = blk
        n = ts.get(px)
        logo_map[(2 + ty) * 32 + LOGO_X + tx] = n | (2 << 10) | (0x2000 if n else 0)
write('logo.bin', ts.bin())
write('logo_map.bin', map_bin(logo_map))


# ---- foto do corredor (BG1)
def photo_multi(img, k, dim=1.0):
    a = np.array(img.convert('RGB').resize((256, 224), Image.LANCZOS)).astype(float) * dim
    a = np.array([[snap(tuple(int(v) for v in p)) for p in row] for row in a], float)
    TW, TH = 32, 28
    tiles = a.reshape(TH, 8, TW, 8, 3).transpose(0, 2, 1, 3, 4).reshape(TH * TW, 64, 3)
    means = tiles.mean(1)
    rng = np.random.default_rng(3)
    cent = means[rng.choice(len(means), k, replace=False)]
    for _ in range(20):
        lab = ((means[:, None] - cent[None]) ** 2).sum(-1).argmin(1)
        for j in range(k):
            if (lab == j).any():
                cent[j] = means[lab == j].mean(0)
    for it in range(3):
        pals = []
        for j in range(k):
            px = tiles[lab == j].reshape(-1, 3) if (lab == j).any() else means[:1]
            flat = Image.new('RGB', (len(px), 1))
            flat.putdata([tuple(int(v) for v in p) for p in px])
            q = flat.quantize(15, method=Image.Quantize.MAXCOVERAGE)
            p = q.getpalette()[:45]
            pals.append(np.array([snap(tuple(p[i * 3:i * 3 + 3])) for i in range(15)], float))
        err = np.stack([((tiles[:, :, None] - P[None, None]) ** 2).sum(-1).min(-1).sum(-1) for P in pals], 1)
        lab = err.argmin(1)
    bayer = np.array([[0, 2], [3, 1]]) / 4.0 - 0.375
    out_idx = np.zeros((224, 256), np.uint8)
    tpal = lab.reshape(TH, TW)
    for ty in range(TH):
        for tx in range(TW):
            P = pals[tpal[ty, tx]]
            blk = a[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8] + np.kron(np.ones((4, 4)), bayer)[:, :, None] * 10
            d = ((blk[:, :, None, :] - P[None, None]) ** 2).sum(-1)
            out_idx[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8] = 1 + d.argmin(-1)
    return out_idx, tpal, pals


corr = Image.open(os.path.join(ORIG, 'MainMenuBackground.png'))
PHOTO_PALS = [3, 4, 5, 6, 7]
cidx, ctpal, cpals = photo_multi(corr, len(PHOTO_PALS), dim=0.50)
ts = TileSet()
ts.tiles, ts.seen = [], {}
cmap = [0] * 1024
for ty in range(28):
    for tx in range(32):
        cmap[ty * 32 + tx] = ts.get(cidx[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8]) | (PHOTO_PALS[ctpal[ty, tx]] << 10)
print('corredor:', len(ts.tiles), 'tiles')
write('corredor.bin', ts.bin())
write('corredor_map.bin', map_bin(cmap))
# a mesma foto, mais escura, para a grade
PHOTO_DARK = [[tuple(int(v * 0.55) for v in c) for c in P] for P in cpals]


def cgram_photo(cg, pals):
    for j, P in enumerate(pals):
        cg.set(PHOTO_PALS[j] * 16 + 1, [tuple(int(v) for v in c) for c in P])


cg = Cgram()
font_into(cg)
cg.set(2 * 16 + 1, lgp)
cgram_photo(cg, cpals)
cgram_obj(cg, SHEETS['lucas'][1])
write('cgram_title.bin', cg.bin())


# ---- fundo da batalha: o editor (BG1), um texto por chefe
EDITOR_COLS = ['000000', '151626', '191a2c', '24263c', '25283f', '3a2b2e', '30284a', '243429', '232f48']
COLOR = {'t': 4, 'g': 5, 'k': 6, 's': 7, 'b': 8}
CODE_LUCAS = '''
k:defmodule| t: Prova |k:do
t:  |k:def| t: nota(aluno) |k:do
t:    aluno
t:    |b:|>| t: estudar()
t:    |b:|>| t: perguntar()
t:    |b:|>| t: passar()
t:  |k:end
k:end

g:<div| t: class=|s:"prova"|g:>
t:  |g:<p>|b:{{| t: nota |b:}}|g:</p>
g:</div>

t:.prova |b:{| t: display: flex; |b:}

k:const| t: div = document
t:  .querySelector(|s:'div'|t:);
t:setInterval(atirar, |s:120|t:);
t:promessa.then(resolver);

t:Phoenix.PubSub
t:  .broadcast(:prova, |s:"oi"|t:)

k:if| t: nota >= |s:60|t:, |k:do|t:: :aprovado
'''
CODE_ANDRE = '''
g:#include| s:<stdio.h>

k:int| t: main() |b:{
t:  |k:int| t: n, v[|s:12|t:];
t:  scanf(|s:"%d"|t:, &n);

t:  |k:if| t: (n > |s:5|t:) |b:{
t:    printf(|s:"maior"|t:);
t:  |b:}| k:else| b:{
t:    printf(|s:"menor"|t:);
t:  |b:}

t:  |k:for| t: (|k:int| t: i = |s:0|t:; i < |s:12|t:; i++)
t:    v[i] = dobro(i);

t:  |k:while| t: (|s:1|t:) |b:{
t:    |g:/* time limit */
t:  |b:}
t:  |k:return| s: 0|t:;
b:}

k:int| t: dobro(|k:int| t: x) |b:{
t:  |k:return| t: |s:2| t:* x;
b:}
'''
EDITORS = {}

def editor(name, text):
    lines = []
    for raw in text.strip('\n').split('\n'):
        cells = []
        if raw.strip():
            for part in raw.split('|'):
                if ':' not in part:
                    continue
                kind, s = part.split(':', 1)
                cells += [(ch, COLOR[kind.strip()]) for ch in s]
        lines.append(cells)
    lines = (lines + [[]] * 32)[:32]
    ts = TileSet()
    ts.tiles, ts.seen = [], {}
    mp = []
    def tile(ch, color, gutter=False):
        rows = font.G.get(ch) or font.G[' ']
        m = np.full((8, 8), 2 if gutter else 1, np.uint8)
        for y, r in enumerate(rows):
            for x, c in enumerate(r):
                if c == '#':
                    m[y, 1 + x] = color
        return ts.get(m)
    for row, cells in enumerate(lines):
        num = f'{row + 1:2d}'
        row_cells = [(num[0], 3, True), (num[1], 3, True), (' ', 3, True)] + [(c, k, False) for c, k in cells]
        row_cells = (row_cells + [(' ', 1, False)] * 32)[:32]
        for ch, col, gut in row_cells:
            mp.append(tile(ch, col, gut) | (2 << 10))
    print(f'editor {name}:', len(ts.tiles), 'tiles')
    write(f'editor_{name}.bin', ts.bin())
    write(f'editor_{name}_map.bin', map_bin(mp))

editor('lucas', CODE_LUCAS)
editor('andre', CODE_ANDRE)

for _c in chefes.NOVOS:
    editor(_c[0], chefes.CODIGO[_c[0]])

# As cores do editor nas fases do Lucas: a masmorra do Elixir (ambar) e o fogo do Phoenix
def shade(cols, tint):
    out = []
    for c in cols:
        r, g, b = hexrgb(c)
        out.append(snap((min(255, int(r * tint[0])), min(255, int(g * tint[1])), min(255, int(b * tint[2])))))
    return out
EDITOR_PALS = {
    'normal': [hexrgb(c) for c in EDITOR_COLS],
    'masmorra': shade(['000000', '1d150e', '22190f', '3b2a16', '3d2c18', '4a2e1a', '3b2a3a', '2e331d', '33301e'], (1, 1, 1)),
    'fenix': shade(['000000', '220e10', '28100f', '45201c', '48231d', '5a2618', '4a1e30', '3b2a14', '402018'], (1, 1, 1)),
}


# ---- a <div> do Lucas (BG2): bordas, o pontilhado de dentro, os cantos redondos
# indices: 1 contorno, 2 brilho do contorno, 3 pontilhado
def div_tile(kind):
    m = np.zeros((8, 8), np.uint8)
    fill = lambda: [m.__setitem__((y, x), 3) for y in range(8) for x in range(8) if (x + y) % 4 == 0]
    if kind != 'blank':
        fill()
    if kind in ('t', 'tl', 'tr'):
        m[0, :] = 1; m[1, :] = 2
    if kind in ('b', 'bl', 'br'):
        m[7, :] = 1; m[6, :] = 2
    if kind in ('l', 'tl', 'bl'):
        m[:, 0] = 1; m[:, 1] = 2
    if kind in ('r', 'tr', 'br'):
        m[:, 7] = 1; m[:, 6] = 2
    if kind.startswith('o'):                  # canto redondo: um quarto de circulo
        q = kind[1:]
        m[:] = 0
        for y in range(8):
            for x in range(8):
                dx = 7.5 - x if 'l' in q else x - 0.5
                dy = 7.5 - y if 't' in q else y - 0.5
                d = (dx * dx + dy * dy) ** 0.5
                if d < 6.0 and (x + y) % 4 == 0:
                    m[y, x] = 3
                if 6.0 <= d < 7.0:
                    m[y, x] = 2
                if 7.0 <= d < 8.0:
                    m[y, x] = 1
    return m

DIV_KINDS = ['blank', 'fill', 't', 'b', 'l', 'r', 'tl', 'tr', 'bl', 'br', 'otl', 'otr', 'obl', 'obr']
div_bin = b''.join(tile_4bpp(div_tile(k)) for k in DIV_KINDS)
write('div.bin', div_bin)
DIV_PALS = {   # BG 3: CSS (azul), 4: JavaScript (amarelo), 5: mudou (branco)
    3: [hexrgb('78b4ff'), hexrgb('c8e0ff'), hexrgb('3c64a8')],
    4: [hexrgb('fad65a'), hexrgb('fff0b0'), hexrgb('8a7020')],
    5: [hexrgb('ffffff'), hexrgb('ffffff'), hexrgb('a0a0c0')],
}

cg = Cgram()
font_into(cg)
cg.set(2 * 16, EDITOR_PALS['normal'])
for p, cols in DIV_PALS.items():
    cg.set(p * 16 + 1, cols)
cgram_obj(cg, SHEETS['lucas'][1])
write('cgram_lucas.bin', cg.bin())


# ---- o vetor do chao do Andre (BG2): 12 casas de 256/12 px, com o indice embaixo
VW = 256
vec = np.zeros((24, VW), np.uint8)
for i in range(12):
    x0 = round(i * VW / 12)
    x1 = round((i + 1) * VW / 12) - 1
    vec[2, x0:x1 + 1] = 1
    vec[2:14, x0] = 1
    vec[2:14, x1] = 1
    vec[13, x0:x1 + 1] = 1
    for y in range(3, 13):
        for x in range(x0 + 1, x1):
            if (x + y) % 3 == 0:
                vec[y, x] = 3
    label = str(i)
    lw_ = len(label) * 6 - 1
    lx = (x0 + x1) // 2 - lw_ // 2
    for j, ch in enumerate(label):
        for yy, r in enumerate(font.G[ch]):
            for xx, c in enumerate(r):
                if c == '#':
                    vec[15 + yy, lx + j * 6 + xx] = 2
ts = TileSet()
vec_map = [0] * 1024
for ty in range(3):
    for tx in range(32):
        n = ts.get(vec[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8])
        vec_map[(25 + ty) * 32 + tx] = n | (3 << 10) | 0x2000
write('vetor.bin', ts.bin())
write('vetor_map.bin', map_bin(vec_map))

cg = Cgram()
font_into(cg)
cg.set(2 * 16, [hexrgb(c) for c in ['000000', '14181f', '181d26', '232a38', '262e3d', '3b2a28', '2c3346', '24372d', '27364a']])
cg.set(3 * 16 + 1, [hexrgb('5a6a8c'), hexrgb('a8b8d8'), hexrgb('2a3248')])
cgram_obj(cg, SHEETS['andre'][1])
write('cgram_andre.bin', cg.bin())


# ---- o kit do BG2: caixas, linhas e faixas que os chefes montam no mapa (core.c, bg2n)
# indices: 1 contorno, 2 brilho, 3 pontilhado fraco, 4 cheio
def kit_tile(k):
    m = np.zeros((8, 8), np.uint8)
    pontos = lambda passo: [m.__setitem__((y, x), 3) for y in range(8) for x in range(8) if (x + y) % passo == 0]
    if k in ('PONTOS', 'T', 'B', 'L', 'R', 'TL', 'TR', 'BL', 'BR'):
        pontos(4)
    if k == 'DENSO':
        pontos(2)
    if k == 'CHEIO':
        m[:] = 4
    if k in ('T', 'TL', 'TR'):
        m[0, :] = 1
    if k in ('B', 'BL', 'BR'):
        m[7, :] = 1
    if k in ('L', 'TL', 'BL'):
        m[:, 0] = 1
    if k in ('R', 'TR', 'BR'):
        m[:, 7] = 1
    if k in ('H', 'CRUZ'):
        m[3:5, :] = 1
    if k in ('V', 'CRUZ'):
        m[:, 3:5] = 1
    if k == 'HT':
        m[3:5, 1:5] = 1
    if k == 'VT':
        m[1:5, 3:5] = 1
    if k == 'SOBE':
        for i in range(8):
            m[7 - i, i] = 1
            m[7 - i, min(7, i + 1)] = 1
    if k == 'DESCE':
        for i in range(8):
            m[i, i] = 1
            m[i, min(7, i + 1)] = 1
    if k == 'XIS':
        for i in range(8):
            m[i, i] = m[i, 7 - i] = 1
            m[i, min(7, i + 1)] = m[i, max(0, 6 - i)] = 1
    if k == 'PONTO':
        m[2:6, 2:6] = 1
        m[3:5, 3:5] = 2
    if k == 'SETAV':
        for y, r in enumerate(('........', '#######.', '.#####..', '..###...', '...#....', '........')):
            for x, c in enumerate(r):
                if c == '#':
                    m[y + 1, x] = 1
    if k == 'SETAH':
        for y, r in enumerate(('.#......', '.##.....', '.###....', '.####...', '.###....', '.##.....', '.#......')):
            for x, c in enumerate(r):
                if c == '#':
                    m[y, x + 2] = 1
    if k[0] == 'O' and len(k) == 3:           # um quarto do circulo de 16x16
        for y in range(8):
            for x in range(8):
                dx = 7.5 - x if k[2] == 'L' else x + 0.5
                dy = 7.5 - y if k[1] == 'T' else y + 0.5
                d = (dx * dx + dy * dy) ** 0.5
                if d < 6.2:
                    m[y, x] = 3 if (x + y) % 4 == 0 else 0
                elif d < 8.0:
                    m[y, x] = 1
    return m


KIT_BG = ['VAZIO', 'PONTOS', 'DENSO', 'CHEIO', 'T', 'B', 'L', 'R', 'TL', 'TR', 'BL', 'BR', 'H', 'V', 'CRUZ',
          'HT', 'VT', 'SOBE', 'DESCE', 'XIS', 'PONTO', 'SETAV', 'SETAH', 'OTL', 'OTR', 'OBL', 'OBR']
write('kit.bin', b''.join(tile_4bpp(kit_tile(k)) for k in KIT_BG))
KIT_PALS = {   # 3 azul, 4 amarelo (aviso), 5 vermelho (perigo), 6 verde, 7 cinza
    3: ('6fa8ff', 'd8e8ff', '3c5c9c', '24406c'), 4: ('ffd84a', 'fff4c0', '94802c', '6c5a18'),
    5: ('ff6060', 'ffd0d0', 'a83c3c', '8c2830'), 6: ('74e884', 'd8ffe0', '3c8448', '205c30'),
    7: ('9a9ab8', 'e0e0f0', '4c4c68', '34344c'),
}
for _k, *_ in chefes.NOVOS:
    cg = Cgram()
    font_into(cg)
    cg.set(2 * 16, shade(EDITOR_COLS, chefes.TOM[_k]))
    for p, cols in KIT_PALS.items():
        cg.set(p * 16 + 1, [hexrgb(c) for c in cols])
    cgram_obj(cg, SHEETS[_k][1])
    write(f'cgram_{_k}.bin', cg.bin())


# ---- a grade: as ligacoes entre as colunas (BG2), com a foto escura atras
import curso
lay = curso.layout()
lines = np.zeros((224, 256), np.uint8)
por_col = {}
for (i, page, k, r) in lay:
    if page == 0:
        por_col.setdefault(curso.MATERIAS[i][4], []).append(curso.centro(k, r))
for c in range(4):
    a, b = por_col[c], por_col[c + 1]
    xr = a[0][0] + 16
    xl = b[0][0] - 16
    xt = (xr + xl) // 2
    ys = [y for _, y in a + b]
    lines[min(ys):max(ys) + 1, xt] = 1
    for (x, y) in a:
        lines[y, x + 16:xt + 1] = 1
    for (x, y) in b:
        lines[y, xt:x - 15] = 1
ts = TileSet()
gmap = [0] * 1024
for ty in range(28):
    for tx in range(32):
        n = ts.get(lines[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8])
        if n:
            gmap[ty * 32 + tx] = n | (2 << 10) | 0x2000
write('grade_linhas.bin', ts.bin())
write('grade_linhas_map.bin', map_bin(gmap))

cg = Cgram()
font_into(cg)
cg.set(2 * 16 + 1, [hexrgb('3a5a8a')])
cgram_photo(cg, PHOTO_DARK)
cgram_obj(cg, SHEETS['grade'][1])
write('cgram_grade.bin', cg.bin())


# ---------------------------------------------------------------- tabelas de cores para o C
with open(os.path.join(OUT, 'pal_fases.s'), 'w') as f:
    f.write('; gerado por tools/gfx.py\n.export _pal_editor\n.segment "LUCASRO"\n_pal_editor:\n')
    for key in ('normal', 'masmorra', 'fenix'):
        f.write(f'; {key}\n  .word ' + ', '.join(f'${bgr555(c):04X}' for c in EDITOR_PALS[key][:9]) + '\n')
    # a prova final: as cores do motor e, por boss_id, as de cada professor que ele chama
    f.write('.export _pal_motor, _pal_prof\n.segment "FASEFINALRO"\n_pal_motor:\n')
    f.write('  .word ' + ', '.join(f'${bgr555(c):04X}' for c in PAL_MOTOR) + '\n_pal_prof:\n')
    for c in chefes.CHEFES:
        cores = list(SHEETS[c[0]][1].get(2, []))[:15]
        f.write('  .word ' + ', '.join(f'${bgr555(x):04X}' for x in cores + [(0, 0, 0)] * (15 - len(cores))) + '\n')


# ---------------------------------------------------------------- gfx.h
with open(os.path.join(OUT, 'gfx.h'), 'w') as f:
    f.write('/* gerado por tools/gfx.py */\n#ifndef GFX_H\n#define GFX_H\n\n')
    for i in range(4):
        f.write(f'#define T_PLAYER{i} {i * 2}\n')
    for i, n in enumerate(profs.NOMES):
        f.write(f'#define Q_{n} {i}\n')
    for name, m, pal in SMALL:
        t, _ = SHEETS['lucas'][0].names[name]
        f.write(f'#define T_{name} {t}\n#define A_{name} 0x{0x30 | (pal << 1):02X}\n')
    for i, (name, pal, _) in enumerate(KIT):
        f.write(f'#define T_{name} {128 + i}\n#define A_{name} 0x{0x30 | (pal << 1):02X}\n#define K_{name} 0x{0x30 | (pal << 1):02X}{128 + i:02X}\n')
    for i, k in enumerate(KIT_BG):
        f.write(f'#define BG_{k} {i}\n')
    for key, prefix in [(c[0], c[2]) for c in chefes.CHEFES] + [('grade', 'G')]:
        sh = SHEETS[key][0]
        f.write(f'\n/* folha {key} */\n')
        common = {n for n, _, _ in SMALL}
        for name, (t, pal) in sh.names.items():
            if name in common:
                continue
            f.write(f'#define {prefix}T_{name} {t}\n#define {prefix}A_{name} 0x{0x30 | (pal << 1):02X}\n'
                    f'#define {prefix}K_{name} 0x{0x30 | (pal << 1):02X}{t:02X}\n')
    f.write('\n/* a <div>: os tiles do BG2 */\n')
    for i, k in enumerate(DIV_KINDS):
        f.write(f'#define DIV_{k.upper()} {i}\n')
    f.write('\n#endif\n')
print('ok')
