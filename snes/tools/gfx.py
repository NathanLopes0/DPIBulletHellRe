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
    small('CORACAO' + sfx, 4, art(L,
        '........',
        '.DD.DD..',
        'DHHDHHD.',
        'DHWHHHD.',
        '.DHHHD..',
        '..DHD...',
        '...D....',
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


# ---------------------------------------------------------------- folha de sprites
SHEET_W, SHEET_H = 128, 128          # 16x16 tiles, numeros 0-255
sheet = np.zeros((SHEET_H, SHEET_W), np.uint8)
sheet_pal = {}                      # (tx,ty) -> paleta, so para a previa

def put(img_idx, tx, ty, pal):
    h, w = img_idx.shape
    sheet[ty * 8:ty * 8 + h, tx * 8:tx * 8 + w] = img_idx
    for y in range(0, h, 8):
        for x in range(0, w, 8):
            sheet_pal[(tx + x // 8, ty + y // 8)] = pal


cg_obj = {}

# O aluno: 4 quadros de 64x64 (arte em 2x) -> 1/3 -> cabe em 16x32
player_src = Image.open(os.path.join(ORIG, 'Player/DPIBHPlayer.png')).convert('RGBA')
frames = []
for f in range(4):
    fx, fy = (f % 2) * 64, (f // 2) * 64
    frames.append(down(player_src.crop((fx, fy, fx + 64, fy + 64)), 3))
# junta para quantizar com uma paleta so
strip = Image.new('RGBA', (21 * 4, 21))
for i, fr in enumerate(frames):
    strip.paste(fr, (i * 21, 0))
pidx, ppal = quantize_rgba(strip, 15)
bb = Image.fromarray((pidx > 0).astype(np.uint8) * 255).getbbox()
print('aluno: bbox da tira', bb, 'cores', len(ppal))
PLAYER_FRAMES = []
for i in range(4):
    sub = pidx[:, i * 21:(i + 1) * 21]
    ys, xs = np.where(sub > 0)
    cell = np.zeros((32, 16), np.uint8)
    x0 = (xs.min() + xs.max()) // 2 - 8
    y0 = ys.max() - 31
    for y, x in zip(ys, xs):
        cx, cy = x - x0, y - y0
        if 0 <= cx < 16 and 0 <= cy < 32:
            cell[cy, cx] = sub[y, x]
    put(cell, i * 2, 0, 0)
    PLAYER_FRAMES.append(i * 2)
cg_obj[0] = ppal
# o jogador 2: troca o azul da camisa por laranja (o rosa fica)
def recolor(c):
    r, g, b = c
    if b > r + 40 and b > g:            # azuis
        return snap((min(255, b + 30), int(g * 0.75 + 40), int(r * 0.5)))
    return c
cg_obj[1] = [recolor(c) for c in ppal]
print('aluno paleta', ppal)

# O Lucas: 128x128 (arte em 2x) -> 1/3 -> 32x48
lucas = down(Image.open(os.path.join(ORIG, 'Teachers/DPIBHLucas.png')), 3)
lidx, lpal = quantize_rgba(lucas, 15)
ys, xs = np.where(lidx > 0)
cell = np.zeros((48, 32), np.uint8)
x0 = (xs.min() + xs.max() + 1) // 2 - 16
y0 = ys.min() - 2
for y, x in zip(ys, xs):
    cx, cy = x - x0, y - y0
    if 0 <= cx < 32 and 0 <= cy < 48:
        cell[cy, cx] = lidx[y, x]
print('lucas: tamanho', xs.max() - xs.min() + 1, 'x', ys.max() - ys.min() + 1, 'cores', len(lpal))
put(cell, 8, 0, 2)
cg_obj[2] = lpal
cg_obj[7] = [snap(tuple(min(255, int(v * 0.35 + 190)) for v in c)) for c in lpal]   # o lampejo
cg_obj[3] = [hexrgb(c) for c in PAL_BULLET[1:]]
cg_obj[4] = [hexrgb(c) for c in PAL_FX[1:]]

SMALL_TILES = {}
for i, (name, m, pal) in enumerate(SMALL):
    t = 96 + i
    put(m, t % 16, t // 16, pal)
    SMALL_TILES[name] = (t, pal)

obj_tiles = b''.join(tile_4bpp(sheet[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8])
                     for ty in range(SHEET_H // 8) for tx in range(SHEET_W // 8))
write('obj.bin', obj_tiles)


def cgram_obj(cg):
    for p, cols in cg_obj.items():
        cg.set(128 + p * 16 + 1, cols)


# previa da folha
prev = np.zeros((SHEET_H, SHEET_W, 3), np.uint8) + np.array(BACKDROP, np.uint8)
for (tx, ty), p in sheet_pal.items():
    cols = [BACKDROP] + list(cg_obj[p])
    for y in range(8):
        for x in range(8):
            v = sheet[ty * 8 + y, tx * 8 + x]
            if v:
                prev[ty * 8 + y, tx * 8 + x] = cols[v]
save_prev('sprites.png', prev, 4)


# ---------------------------------------------------------------- fonte (BG3, 2bpp)
def glyph_tile(rows, shadow=True, x0=1):
    m = np.zeros((8, 8), np.uint8)
    for y, r in enumerate(rows):
        for x, ch in enumerate(r):
            if ch == '#':
                if shadow and y + 1 < 8 and x0 + x + 1 < 8:
                    if m[y + 1, x0 + x + 1] == 0:
                        m[y + 1, x0 + x + 1] = 2
                m[y, x0 + x] = 1
    # a sombra nao pode ficar por cima de um pixel aceso
    for y, r in enumerate(rows):
        for x, ch in enumerate(r):
            if ch == '#':
                m[y, x0 + x] = 1
    return m

font_bin = b''.join(tile_2bpp(glyph_tile(font.G[ch])) for ch in font.CHARS)
write('font.bin', font_bin)
print('fonte:', len(font.CHARS), 'glifos')


# ---------------------------------------------------------------- logo do titulo (BG2)
logo_full = Image.open(os.path.join(ORIG, 'DPIBHTitleMainMenu.png')).convert('RGBA')
logo = down(logo_full.crop((0, 40, 1144, 576)), 8)
lgi, lgp = quantize_rgba(logo, 15)
LW, LH = (lgi.shape[1] + 7) // 8, (lgi.shape[0] + 7) // 8
print('logo:', lgi.shape[1], 'x', lgi.shape[0], 'cores', len(lgp), 'tiles', LW * LH)


def tiles_and_map(idx, pal_no, tw, th, map_w=32, map_h=32, ox=0, oy=0, first_tile=0, dedupe=True,
                  blank=True):
    """Indices -> (tiles 4bpp, mapa 32x32). O tile 0 e vazio."""
    tiles = [bytes(32)] if blank else []
    seen = {tiles[0]: 0} if blank else {}
    mp = [0] * (map_w * map_h)
    H, W = idx.shape
    for ty in range(th):
        for tx in range(tw):
            px = np.zeros((8, 8), np.uint8)
            blk = idx[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8]
            px[:blk.shape[0], :blk.shape[1]] = blk
            t = tile_4bpp(px)
            if dedupe and t in seen:
                n = seen[t]
            else:
                n = len(tiles)
                tiles.append(t)
                seen[t] = n
            mp[(oy + ty) * map_w + ox + tx] = (first_tile + n) | (pal_no << 10) | (0x2000 if n else 0)
    return b''.join(tiles), mp


def map_bin(mp):
    return b''.join(v.to_bytes(2, 'little') for v in mp)


LOGO_X = (32 - LW) // 2
logo_tiles, logo_map = tiles_and_map(lgi, 2, LW, LH, ox=LOGO_X, oy=2)
write('logo.bin', logo_tiles)
write('logo_map.bin', map_bin(logo_map))


# ---------------------------------------------------------------- foto do corredor (BG1)
def photo_multi(img, pal_slots, dim=1.0):
    """256x224 em tiles 8x8 com varias paletas de 15 cores."""
    a = np.array(img.convert('RGB').resize((256, 224), Image.LANCZOS)).astype(float) * dim
    a = np.array([[snap(tuple(int(v) for v in p)) for p in row] for row in a], float)
    TW, TH = 32, 28
    tiles = a.reshape(TH, 8, TW, 8, 3).transpose(0, 2, 1, 3, 4).reshape(TH * TW, 64, 3)
    k = len(pal_slots)
    means = tiles.mean(1)
    rng = np.random.default_rng(3)
    cent = means[rng.choice(len(means), k, replace=False)]
    for _ in range(20):
        lab = ((means[:, None] - cent[None]) ** 2).sum(-1).argmin(1)
        for j in range(k):
            if (lab == j).any():
                cent[j] = means[lab == j].mean(0)
    pals = []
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
    # mapeia com pontilhado ordenado leve
    bayer = np.array([[0, 2], [3, 1]]) / 4.0 - 0.375
    out_idx = np.zeros((224, 256), np.uint8)
    tpal = lab.reshape(TH, TW)
    for ty in range(TH):
        for tx in range(TW):
            P = pals[tpal[ty, tx]]
            for y in range(8):
                for x in range(8):
                    c = a[ty * 8 + y, tx * 8 + x] + bayer[y % 2, x % 2] * 10
                    out_idx[ty * 8 + y, tx * 8 + x] = 1 + int(((P - c) ** 2).sum(1).argmin())
    return out_idx, tpal, pals


corr = Image.open(os.path.join(ORIG, 'MainMenuBackground.png'))
PHOTO_PALS = [3, 4, 5, 6, 7]
cidx, ctpal, cpals = photo_multi(corr, PHOTO_PALS, dim=0.50)
ctiles = []
cmap = [0] * (32 * 32)
seen = {}
for ty in range(28):
    for tx in range(32):
        t = tile_4bpp(cidx[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8])
        if t not in seen:
            seen[t] = len(ctiles)
            ctiles.append(t)
        cmap[ty * 32 + tx] = seen[t] | (PHOTO_PALS[ctpal[ty, tx]] << 10)
print('corredor:', len(ctiles), 'tiles')
write('corredor.bin', b''.join(ctiles))
write('corredor_map.bin', map_bin(cmap))
# previa
pv = np.zeros((224, 256, 3))
for ty in range(28):
    for tx in range(32):
        P = cpals[ctpal[ty, tx]]
        pv[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8] = P[cidx[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8] - 1]
save_prev('corredor.png', pv, 2)

cg_title = Cgram()
font_into(cg_title)
cg_title.set(2 * 16 + 1, lgp)
for j, P in enumerate(cpals):
    cg_title.set(PHOTO_PALS[j] * 16 + 1, [tuple(int(v) for v in c) for c in P])
cgram_obj(cg_title)
write('cgram_title.bin', cg_title.bin())


# ---------------------------------------------------------------- fundo da batalha: o editor (BG1)
CODE = [
    ('k', 'defmodule'), ('t', ' Prova '), ('k', 'do'), None,
    ('t', '  '), ('k', 'def'), ('t', ' nota(aluno) '), ('k', 'do'), None,
    ('t', '    aluno'), None,
    ('t', '    '), ('b', '|>'), ('t', ' estudar()'), None,
    ('t', '    '), ('b', '|>'), ('t', ' perguntar()'), None,
    ('t', '    '), ('b', '|>'), ('t', ' passar()'), None,
    ('t', '  '), ('k', 'end'), None,
    ('k', 'end'), None,
    None,
    ('g', '<div'), ('t', ' class='), ('s', '"prova"'), ('g', '>'), None,
    ('t', '  '), ('g', '<p>'), ('b', '{{'), ('t', ' nota '), ('b', '}}'), ('g', '</p>'), None,
    ('g', '</div>'), None,
    None,
    ('t', '.prova '), ('b', '{'), ('t', ' display: flex; '), ('b', '}'), None,
    None,
    ('k', 'const'), ('t', ' div = document'), None,
    ('t', '  .querySelector('), ('s', "'div'"), ('t', ');'), None,
    ('t', 'setInterval(atirar, '), ('s', '120'), ('t', ');'), None,
    ('t', 'promessa.then(resolver);'), None,
    None,
    ('t', 'Phoenix.PubSub'), None,
    ('t', '  .broadcast(:prova, '), ('s', '"oi"'), ('t', ')'), None,
    None,
    ('k', 'if'), ('t', ' nota >= '), ('s', '60'), ('t', ', '), ('k', 'do'), ('t', ': :aprovado'), None,
]
lines = [[]]
for item in CODE:
    if item is None:
        lines.append([])
    else:
        lines[-1].append(item)
lines = lines[:28] + [[]] * (32 - min(28, len(lines)))
lines = lines[:32]
BG_COLS = ['000000', '151626', '191a2c', '24263c', '25283f', '3a2b2e', '30284a', '243429', '232f48']
COLOR = {'t': 4, 'g': 5, 'k': 6, 's': 7, 'b': 8}
bg_tiles, bg_seen, bg_map = [], {}, []
def bg_tile(ch, color, gutter=False):
    rows = font.LOWER.get(ch) or font.G.get(ch.upper()) or font.G[' ']
    m = np.full((8, 8), 2 if gutter else 1, np.uint8)
    for y, r in enumerate(rows):
        for x, c in enumerate(r):
            if c == '#':
                m[y, 1 + x] = color
    t = tile_4bpp(m)
    if t not in bg_seen:
        bg_seen[t] = len(bg_tiles)
        bg_tiles.append(t)
    return bg_seen[t]
for row, items in enumerate(lines):
    text = []
    for kind, s in items:
        text += [(ch, COLOR[kind]) for ch in s]
    num = f'{row + 1:2d}'
    cells = [(num[0], 3, True), (num[1], 3, True), (' ', 3, True)]
    cells += [(ch, col, False) for ch, col in text]
    cells = cells[:32] + [(' ', 1, False)] * (32 - len(cells))
    for ch, col, gut in cells:
        bg_map.append(bg_tile(ch, col, gut) | (2 << 10))
print('editor:', len(bg_tiles), 'tiles')
write('editor.bin', b''.join(bg_tiles))
write('editor_map.bin', map_bin(bg_map))

cg_battle = Cgram()
font_into(cg_battle)
cg_battle.set(2 * 16, [hexrgb(c) for c in BG_COLS])
cgram_obj(cg_battle)
write('cgram_battle.bin', cg_battle.bin())


# ---------------------------------------------------------------- gfx.h
with open(os.path.join(OUT, 'gfx.h'), 'w') as f:
    f.write('/* gerado por tools/gfx.py */\n#ifndef GFX_H\n#define GFX_H\n\n')
    for i, t in enumerate(PLAYER_FRAMES):
        f.write(f'#define T_PLAYER{i} {t}\n')
    f.write('#define T_BOSS 8\n')
    for name, (t, pal) in SMALL_TILES.items():
        # atributo OAM: prioridade 3, paleta
        f.write(f'#define T_{name} {t}\n#define A_{name} 0x{0x30 | (pal << 1):02X}\n')
    f.write('\n#endif\n')
print('ok')
