"""Tira as capturas do README na ROM rodando (o bot joga), em 2x (512x448).

    cd snes && python3 tools/prints.py            # todas, para docs/prints/
    cd snes && python3 tools/prints.py andre hugo # so estas

Cada cena de CENAS e um quadro de uma fase de uma prova; as telas de fora das provas estao em telas().
"""
import os
import sys
from concurrent.futures import ProcessPoolExecutor

AQUI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, AQUI)
import bot
import provas
from retro import bit, A, B, DOWN, RIGHT, UP, X, Y

OUT = os.environ.get("SAIDA") or os.path.join(provas.RAIZ, "docs/prints")

# (arquivo, chefe, fase, quadro da fase, em dupla)
CENAS = [
    ('andre', 'andre', 2, 330, False), ('andre-maratona', 'andre', 3, 460, False),
    ('salles', 'salles', 1, 880, False), ('ricardo', 'ricardo', 2, 700, False),
    ('thiago', 'thiago', 0, 880, False), ('luizinho', 'luizinho', 1, 880, False),
    ('vladimir', 'vladimir', 1, 700, False), ('arroyo', 'arroyo', 0, 880, False),
    ('julio', 'julio', 1, 700, False), ('marialucia', 'marialucia', 0, 880, False),
    ('lucas', 'lucas', 1, 700, False), ('lucas-phoenix', 'lucas', 3, 700, False),
    ('vitor', 'vitor', 3, 520, False), ('goulart', 'goulart', 1, 700, False),
    ('hugo', 'hugo', 2, 700, False), ('daniel', 'daniel', 3, 520, False),
    ('michel', 'michel', 2, 880, False), ('sabrina', 'sabrina', 0, 520, False),
    ('ferreira', 'ferreira', 2, 700, False), ('mauro', 'mauro', 0, 520, False), ('tutorial', 'generico', 1, 500, False),
    ('dupla', 'lucas', 0, 616, True), ('final-entrada', 'final', 8, 455, False), ('final-laco', 'final', 11, 250, False),
]


def cena(c):
    nome, chave, fase, quadro, dupla = c
    g = provas.abre('ferreira', antes=provas.poe_final) if chave == 'final' else provas.abre(chave, dupla)
    while True:
        g.refresh()
        f, t = g.u8('_phase'), g.u16('_phase_t')
        assert not g.u8('_result'), f'{nome}: a prova acabou antes da cena'
        if f < fase:                                    # pula as fases de antes
            g.r.poke16(g.S['_phase_t'], g.u16('_fase_quadros'))
            g.r.poke16(g.S['_nota'], 4300)
        elif t == quadro:
            break
        bx = g.s16('_bossx') / 16
        b0 = bot.choose(g, 0, bx - (10 if dupla else 0))[0]
        b1 = bot.choose(g, 1, bx + 10)[0] if dupla else 0
        if dupla and quadro - 16 <= t < quadro - 14:    # os dois gastam o Ponto Extra juntos
            for p in range(2):
                g.r.poke8(g.S['_extra'] + p, 1)
            b0 |= bit(A)
            b1 |= bit(A)
        g.r.run(1, b0, b1)
    while g.u8('_boss_flash'):                          # o professor pisca de branco ao ser acertado
        g.r.run(1)
        g.refresh()
    g.r.run(1)
    g.r.screenshot(f'{OUT}/{nome}.png')
    return nome


def telas(_):
    g = bot.Game(provas.ROM, provas.LAB)
    g.r.sram(provas.save_cheio())
    g.r.run(200)
    g.r.screenshot(f'{OUT}/titulo.png')
    for _ in range(4):
        g.r.run(2, bit(DOWN)); g.r.run(8)
    g.r.run(2, bit(B)); g.r.run(20)
    for _ in range(4):
        g.r.run(2, bit(RIGHT)); g.r.run(12)
    g.r.screenshot(f'{OUT}/personagem.png')
    g.r.run(2, bit(B)); g.r.run(20)
    for _ in range(4):
        g.r.run(2, bit(UP)); g.r.run(8)
    g.r.run(2, bit(B)); g.r.run(100)
    g.r.run(2, bit(X)); g.r.run(30)
    g.r.screenshot(f'{OUT}/boletim.png')
    # a grade no meio do curso: as quatro primeiras aprovadas
    s = bytearray(provas.save_cheio())
    s[16:214] = bytes(198)
    for i, n in ((0, 7850), (1, 9120), (3, 6400), (2, 8230)):
        s[16 + 8 * i:18 + 8 * i] = n.to_bytes(2, 'little')
        s[160 + 2 * i] = 1 | (2 if n >= 8000 else 0) | (4 if n >= 9000 else 0)
    s[255] = (0x5A + sum(s[:255])) & 255
    g = bot.Game(provas.ROM, provas.LAB)
    g.r.sram(bytes(s))
    g.r.run(130); g.r.run(2, bit(B)); g.r.run(140)
    for _ in range(2):
        g.r.run(2, bit(RIGHT)); g.r.run(12)
    g.r.run(40)
    g.r.screenshot(f'{OUT}/grade.png')
    return 'telas'


def resultado(_):
    """A tela do resultado de uma prova que o bot jogou inteira."""
    g = provas.abre('andre')
    while True:
        g.refresh()
        if g.u8('_result'):
            break
        g.r.run(1, bot.choose(g, 0, g.s16('_bossx') / 16)[0])
    g.r.run(330)
    g.r.screenshot(f'{OUT}/resultado.png')
    return 'resultado'


if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    quais = sys.argv[1:]
    with ProcessPoolExecutor(4) as ex:
        fs = [ex.submit(cena, c) for c in CENAS if not quais or c[0] in quais]
        if not quais or 'telas' in quais:
            fs += [ex.submit(telas, None), ex.submit(resultado, None)]
        for f in fs:
            print(f.result())
