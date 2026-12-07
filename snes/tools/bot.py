"""Joga a ROM sozinho (desviando pelo que esta na RAM) para testar a prova do comeco ao fim."""
import re
import struct
import numpy as np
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
        m = (f & 1) == 1
        return (self.arr('_bx', 72)[m] / 16.0, self.arr('_by', 72)[m] / 16.0,
                self.arr('_bvx', 72)[m] / 16.0, self.arr('_bvy', 72)[m] / 16.0)

MOVES = [(dx, dy) for dx in (-1, 0, 1) for dy in (-1, 0, 1)]

def choose(g, p, boss_x, skill=1.0):
    """Melhor movimento para o jogador p: (botoes, perigo)."""
    x, y = g.s16('_px', p) / 16.0, g.s16('_py', p) / 16.0
    bx, by, vx, vy = g.bullets()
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
            # quer ficar embaixo do professor e perto do fundo
            score -= abs(cx[-1, 0] - boss_x) * 0.4 * skill
            score -= abs(cy[-1, 0] - 175) * 0.15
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
