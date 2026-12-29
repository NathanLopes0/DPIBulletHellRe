"""Joga provas inteiras na ROM com o bot, para conferir que cada uma vai do comeco ao resultado.

    cd snes && python3 tools/provas.py                    # todas, solo, no Normal
    python3 tools/provas.py salles thiago --dupla --dificil --exame --nucleo bsnes
    python3 tools/provas.py salles --fotos 60             # uma captura a cada 60 quadros

Para cada prova: a nota, o resultado, quantos acertos sofreu e quantos quadros atrasaram. --exame
leva a nota a 43 no fim da terceira fase, para o exame final entrar. Entre parenteses, por fase, vai
quanto do quadro o jogo costuma gastar (a mediana). As capturas vao para
build/provas/. As provas rodam em paralelo, uma por processo.
"""
import argparse
import os
import struct
import sys
from concurrent.futures import ProcessPoolExecutor

AQUI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, AQUI)
import bot
import chefes
import curso
import retro
from retro import bit, A, B, DOWN, START, X

RAIZ = os.path.dirname(AQUI)
ROM = os.path.join(RAIZ, 'build/dpibh.sfc')
LAB = os.path.join(RAIZ, 'build/labels.txt')
OUT = os.path.join(RAIZ, 'build/provas')
MAT = {m[5]: i for i, m in enumerate(curso.MATERIAS)}


def save_cheio(dificil=False):
    """Um save com tudo aprovado e todas as mencoes: a grade inteira aberta."""
    s = bytearray(256)
    s[0:4] = b'DPI5'
    s[4] = 1 if dificil else 0
    s[6:16] = bytes([3, 2, 2, 11, 9, 18, 5, 0, 7, 9])
    for i in range(18):
        s[16 + 8 * i:24 + 8 * i] = struct.pack('<4H', 7000 + 100 * i, 0, 0, 0)
        s[160 + 2 * i:162 + 2 * i] = struct.pack('<H', 0x7BF if curso.MATERIAS[i][0] == 'TCC' else 0x7FF)
    s[214:217] = b'\xff\xff\xff'
    s[255] = (0x5A + sum(s[:255])) & 255
    return bytes(s)


def abre(chave, dupla=False, dificil=False, nucleo='snes9x', antes=None):
    """Liga a ROM e entra na prova do chefe; 'antes(g)' roda na grade, com ela ja escolhida."""
    g = bot.Game(ROM, LAB, retro.BSNES if nucleo == 'bsnes' else retro.SNES9X)
    g.r.sram(save_cheio(dificil))
    g.r.run(130)
    desce = 2 if chave == 'generico' else 1 if dupla else 0
    for _ in range(desce):
        g.r.run(2, bit(DOWN)); g.r.run(8)
    g.r.run(2, bit(B)); g.r.run(100)
    if chave != 'generico':
        g.r.poke8(g.S['_grade_sel'], MAT[chave])
        if antes:
            antes(g)
        g.r.run(2, bit(B)); g.r.run(100)
        if chave == 'hugo':
            g.r.run(60); g.r.run(2, bit(B)); g.r.run(60)
    return g


def poe_final(g):
    """Faz da prova que vai abrir a prova final do semestre, com oito aprendizados e oito professores."""
    for v, x in (('_sem_on', 1), ('_sem_final', 1), ('_sem_etapa', 8)):
        g.r.poke8(g.S[v], x)
    g.r.poke16(g.S['_sem_cartas'], 0xFF)
    for i in range(8):
        g.r.poke8(g.S['_sem_prof'] + i, i * 2)


def joga(args):
    chave, op = args
    g = abre(chave, op.dupla, op.dificil, op.nucleo, poe_final if op.final else None)
    n = 2 if op.dupla else 1
    lag0 = None
    quadros = 0
    fotos = []
    forcou = False
    lag_fase = {}
    uso = {}
    while quadros < 13000:
        g.refresh()
        res = g.u8('_result')
        if res:
            break
        fase, t = g.u8('_phase'), g.u16('_phase_t')
        if lag0 is None:
            lag0 = g.u16('_lag_frames')
        lag_fase[fase] = g.u16('_lag_frames')
        if op.exame and g.u8('_tem_exame') and fase == g.u8('_fases_n') - 1 and t > g.u16('_fase_quadros') - 10:
            g.r.poke16(g.S['_nota'], 4300)
        if op.so is not None and fase < op.so:
            g.r.poke16(g.S['_phase_t'], 1200)       # pula as fases de antes
            g.r.poke16(g.S['_nota'], 4300)
        bx = g.s16('_bossx') / 16
        b = [bot.choose(g, p, bx + (p * 2 - 1) * 10 * (n - 1))[0] for p in range(n)]
        if chave == 'hugo' and t % 60 == 0:
            b[0] |= bit(X)
        if op.fotos and t % op.fotos == op.fotos // 2 and (op.so is None or fase == op.so):
            nome = f'{OUT}/{chave}_f{fase}_{t:04d}.png'
            g.r.screenshot(nome, 1)
            fotos.append(nome)
        g.r.run(1, b[0], b[1] if n == 2 else 0)
        quadros += 1
        uso.setdefault(fase, []).append((g.u16('_linha') - 240) % 262)
        if op.so is not None and fase > op.so:
            break
    if op.fotos and fotos:
        from PIL import Image
        ims = [Image.open(f) for f in fotos]
        col = 5
        folha = Image.new('RGB', (260 * col, 228 * ((len(ims) + col - 1) // col)))
        for i, im in enumerate(ims):
            folha.paste(im, (260 * (i % col), 228 * (i // col)))
        folha.save(f'{OUT}/{chave}.png')
    g.refresh()
    lag = (g.u16('_lag_frames') - (lag0 or 0)) & 0xFFFF
    ant = lag0 or 0
    por_fase = []
    for f, v in sorted(lag_fase.items()):
        u = sorted(uso.get(f, [0]))
        por_fase.append(f'{f + 1}:{v - ant} ({100 * u[len(u) // 2] // 262}%)')
        ant = v
    r = g.u8('_result')
    g.r.run(300)
    nome = {0: 'NAO ACABOU', 1: 'aprovado', 2: 'reprovado', 3: 'saiu'}.get(r, 'TRAVOU')
    return (f'{chave:11s} {nome:10s} nota {g.u16("_nota") / 100:6.2f}  acertos {g.u16("_answered"):3d}  '
            f'sofridos {g.u8("_hits_taken"):3d}  quadros {quadros}  atrasados {lag} '
            f'({100 * lag / max(1, quadros):.1f}%; por fase {" ".join(por_fase)})'), r in (1, 2) or op.so is not None


if __name__ == '__main__':
    ap = argparse.ArgumentParser()
    ap.add_argument('chefes', nargs='*')
    ap.add_argument('--dupla', action='store_true')
    ap.add_argument('--dificil', action='store_true')
    ap.add_argument('--exame', action='store_true')
    ap.add_argument('--nucleo', default='snes9x')
    ap.add_argument('--fotos', type=int, default=0)
    ap.add_argument('--so', type=int, help='joga so esta fase (0 a 7), pulando as de antes')
    ap.add_argument('--final', action='store_true', help='a prova final do semestre: a do ferreira, com 12 fases')
    op = ap.parse_args()
    os.makedirs(OUT, exist_ok=True)
    quais = ['ferreira'] if op.final else op.chefes or [c[0] for c in chefes.CHEFES]
    ok = True
    with ProcessPoolExecutor(4) as ex:
        for linha, bom in ex.map(joga, [(c, op) for c in quais]):
            print(linha, flush=True)
            ok = ok and bom
    sys.exit(0 if ok else 1)
