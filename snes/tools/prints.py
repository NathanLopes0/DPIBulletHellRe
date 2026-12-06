"""Tira capturas da ROM rodando (o bot joga), para o README.

    cd snes/tools && python3 prints.py [quadros...]

Grava em build/prints/ uma captura por momento listado em CENAS, em 2x (512x448).
"""
import os
import sys

import bot
import retro
from retro import bit, START, B, DOWN, RIGHT, A

ROM = '../build/dpibh.sfc'
LAB = '../build/labels.txt'
OUT = '../build/prints'
os.makedirs(OUT, exist_ok=True)


def novo(dupla=False):
    g = bot.Game(ROM, LAB, retro.SNES9X)
    g.r.run(150)
    if dupla:
        g.r.run(2, bit(DOWN)); g.r.run(8)
    g.r.run(2, bit(B)); g.r.run(80)
    return g


def escolher(g, direitas):
    for _ in range(direitas):
        g.r.run(2, bit(RIGHT)); g.r.run(8)
    g.r.run(2, bit(B)); g.r.run(80)


def jogar(g, momentos, nome, dupla=False, exame=False, extra_em=()):
    """Joga a prova e grava capturas nos (fase, quadro da fase) pedidos."""
    feitos = set()
    while len(feitos) < len(momentos):
        g.refresh()
        if g.u8('_result'):
            break
        fase, t = g.u8('_phase'), g.u16('_phase_t')
        if exame and fase == 2 and t > 1190:
            g.r.poke16(g.S['_nota'], 4000)      # leva ao exame final
        bx = g.s16('_bossx') / 16
        b0 = bot.choose(g, 0, bx - (10 if dupla else 0))[0]
        b1 = bot.choose(g, 1, bx + 10)[0] if dupla else 0
        if (fase, t) in extra_em:
            b0 |= bit(A); b1 |= bit(A)
        g.r.run(1, b0, b1)
        if (fase, t) in momentos and (fase, t) not in feitos:
            feitos.add((fase, t))
            g.r.screenshot(f'{OUT}/{nome}_f{fase}_{t:04d}.png')
    return g


if __name__ == '__main__':
    # titulo e grade
    g = bot.Game(ROM, LAB, retro.SNES9X)
    g.r.run(200); g.r.screenshot(f'{OUT}/titulo.png')
    g.r.run(2, bit(B)); g.r.run(80)
    for _ in range(3):
        g.r.run(2, bit(RIGHT)); g.r.run(8)
    g.r.run(40); g.r.screenshot(f'{OUT}/grade.png')

    ts = [(f, t) for f in range(4) for t in range(150, 1200, 75)]
    # Andre, solo
    g = novo(); escolher(g, 0)
    jogar(g, ts, 'andre', exame=True)
    # Lucas, solo
    g = novo(); escolher(g, 3)
    jogar(g, ts, 'lucas', exame=True)
    # Lucas, dupla, com os Pontos Extras gastos juntos
    g = novo(dupla=True); escolher(g, 3)
    jogar(g, [(0, 600), (0, 615), (1, 700), (2, 700)], 'dupla', dupla=True, extra_em=[(0, 600), (0, 601)])
    # o resultado
    g.r.run(1)
    print('ok')
