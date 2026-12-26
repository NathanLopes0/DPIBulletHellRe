"""Joga a ROM sozinho (desviando pelo que esta na RAM) para testar a prova do comeco ao fim."""
import re
import struct
import numpy as np
import chefes
import retro
from retro import bit, B, Y, START, UP, DOWN, LEFT, RIGHT, A, L, SELECT

def symbols(labfile):
    out = {}
    for line in open(labfile):
        a, addr, name = line.split()
        out[name.lstrip('.')] = int(addr, 16)
    return out

class Game:
    def __init__(self, rom, mapfile, core=retro.SNES9X):
        self.r = retro.Retro(core, rom)
        self.S = symbols(mapfile)
        self.w = b''

    def refresh(self):
        self.w = self.r.wram()

    def u16(self, name, i=0):
        a = self.S[name] + 2 * i
        return struct.unpack('<H', self.w[a:a + 2])[0]

    def s16(self, name, i=0):
        a = self.S[name] + 2 * i
        return struct.unpack('<h', self.w[a:a + 2])[0]

    def u8(self, name, i=0):
        return self.w[self.S[name] + i]

    def arr(self, name, n, fmt='h'):
        a = self.S[name]
        return np.array(struct.unpack('<%d%s' % (n, fmt), self.w[a:a + 2 * n]))

    def bullets(self):
        f = self.arr('_bf', 72, 'H')
        m = (f & 0x41) == 1             # vivos, menos os inofensivos
        return (self.arr('_bx', 72)[m] / 16.0, self.arr('_by', 72)[m] / 16.0,
                self.arr('_bvx', 72)[m] / 16.0, self.arr('_bvy', 72)[m] / 16.0)

    def faixas(self):
        """As faixas de perigo (prof.h) que ja machucam ou vao machucar em ate 60 quadros, em pixels."""
        out = []
        for i in range(10):
            if self.u8('_fa_on', i) and self.u8('_fa_av', i) < 60:
                x, y = self.u8('_fa_x', i) * 8, self.u8('_fa_y', i) * 8
                out.append((x, y, x + self.u8('_fa_w', i) * 8, y + self.u8('_fa_h', i) * 8))
        return out

MAURO = [c[0] for c in chefes.CHEFES].index('mauro')
MOVES = [(dx, dy) for dx in (-1, 0, 1) for dy in (-1, 0, 1)]

def choose(g, p, boss_x, skill=1.0):
    """Melhor movimento para o jogador p: (botoes, perigo)."""
    x, y = g.s16('_px', p) / 16.0, g.s16('_py', p) / 16.0
    bx, by, vx, vy = g.bullets()
    faixas = g.faixas()
    alvo_y = 175
    for i in range(5 if g.u8('_boss_id') == MAURO else 0):     # as balas de caramelo: so elas dao nota
        if g.u8('_ba_on', i) in (1, 2):
            boss_x, alvo_y = g.s16('_ba_x', i), g.s16('_ba_y', i)
            break
    best, bestscore, danger_now = None, None, 0.0
    T = np.arange(1, 13)[:, None]
    if len(bx):
        fx = bx[None] + vx[None] * T
        fy = by[None] + vy[None] * T
    for focus in (False, True):
        sp = 0.75 if focus else 1.5
        for dx, dy in MOVES:
            k = sp * (0.75 if dx and dy else 1.0)
            cx = np.clip(x + dx * k * T, 8, 248)
            cy = np.clip(y + dy * k * T, 40, 212)
            score = 0.0
            if len(bx):
                ddx = np.abs(fx - cx)
                ddy = np.abs(fy - cy)
                hit = (ddx < 4.5) & (ddy < 4.5)
                near = np.maximum(0, 12 - np.maximum(ddx, ddy))
                w = 1.0 / T
                score -= (hit * 1000 * w).sum() + (near * w).sum() * 2
            for x0, y0, x1, y1 in faixas:
                fx1, fy1 = cx[-1, 0], cy[-1, 0]
                if x0 - 3 < fx1 < x1 + 3 and y0 - 3 < fy1 < y1 + 3:
                    # dentro: vale o caminho mais curto para fora
                    score -= 400 + 20 * min(fx1 - x0 if x0 > 10 else 999, x1 - fx1 if x1 < 246 else 999,
                                            fy1 - y0 if y0 > 42 else 999, y1 - fy1 if y1 < 210 else 999)
            # quer ficar embaixo do professor e perto do fundo
            score -= abs(cx[-1, 0] - boss_x) * 0.4 * skill
            score -= abs(cy[-1, 0] - alvo_y) * (0.15 if alvo_y == 175 else 0.4)
            if best is None or score > bestscore:
                best, bestscore = (dx, dy, focus), score
    dx, dy, focus = best
    btn = bit(B)
    if dx < 0: btn |= bit(LEFT)
    if dx > 0: btn |= bit(RIGHT)
    if dy < 0: btn |= bit(UP)
    if dy > 0: btn |= bit(DOWN)
    if focus: btn |= bit(L)
    return btn, bestscore

def play_battle(g, players=1, max_frames=6500, shots=None, use_extra=True, skill=1.0, log=print):
    """Joga ate o resultado aparecer. Devolve (nota, resultado)."""
    f0 = g.r.frames
    snap_at = dict(shots or {})
    while g.r.frames - f0 < max_frames:
        g.refresh()
        res = g.u8('_result')
        boss_x = g.s16('_bossx') / 16.0
        btns = [0, 0]
        for p in range(players):
            b, score = choose(g, p, boss_x + (p * 2 - 1) * 10 * (players - 1), skill)
            if use_extra and score < -300 and g.u8('_extra', p) and (g.r.frames & 7) == 0:
                b |= bit(A)
            btns[p] = b
        g.r.run(1, btns[0], btns[1])
        t = g.r.frames - f0
        if t in snap_at:
            g.r.screenshot(snap_at[t])
        if res and res != 0:
            break
    g.refresh()
    return g.u16('_nota'), g.u8('_result')
