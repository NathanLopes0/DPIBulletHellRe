"""Confere o desbloqueio da grade na ROM, de um cartucho vazio ate o TCC.

    cd snes && python3 tools/desbloqueio.py

Comeca sem save: so a INF 110 pode estar aberta. Dai em diante entra na primeira materia aberta que
falta, encerra a prova com a nota 60 (o minimo) e volta a grade; a cada volta, o que a ROM diz que
esta aberto tem de bater com as regras de Assets/materias.json. Tem de dar para chegar ao TCC assim,
so passando. No fim religa o cartucho, para conferir que a SRAM guardou tudo, e testa a troca do save
antigo (DPI3) pelo novo.
"""
import os
import struct
import sys

AQUI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, AQUI)
import bot
import curso
import provas
import retro
from retro import bit, B

NOMES = [m[0] for m in curso.MATERIAS]
REGRAS = curso.regras(os.path.join(provas.RAIZ, '..', 'Assets'))[:18]
COLUNA = [m[4] for m in curso.MATERIAS]
N = 18                                  # a INF 191 fica fora da grade: e o tutorial do menu
BRONZE = 1


def mencoes(g):
    a = g.S['_save_buf']
    w = g.r.wram()
    return [w[a + 160 + 2 * i] | w[a + 161 + 2 * i] << 8 for i in range(18)]


def abertas_pelas_regras(m):
    m = m + [0] * (N - len(m))
    out = set()
    for i, (tipo, a, b, req) in enumerate(REGRAS):
        if tipo == 1 and not m[a] & BRONZE:
            continue
        if tipo == 2 and sum(1 for k in range(18) if COLUNA[k] == a and m[k] & BRONZE) < b:
            continue
        if any(q != 255 and sum(1 for x in m[:18] if x >> q & 1) < n for q, n in req):
            continue
        out.add(i)
    return out


def abertas_na_rom(g):
    a = g.S['_aberta_ja']
    w = g.r.wram()
    return {i for i in range(N) if w[a + i]}


def grade(sram=None):
    g = bot.Game(provas.ROM, provas.LAB)
    if sram:
        g.r.sram(sram)
    g.r.run(130)
    g.r.run(2, bit(B))
    g.r.run(140)
    return g


def passa(g, i, nota=6000):
    """Entra na materia i, acaba a prova com esta nota e volta a grade."""
    g.r.poke8(g.S['_grade_sel'], i)
    g.r.run(2, bit(B))
    g.r.run(100)
    if NOMES[i] == 'TCC':
        g.r.run(60); g.r.run(2, bit(B)); g.r.run(60)
    for _ in range(12):
        g.refresh()
        if g.u8('_result'):
            break
        g.r.poke8(g.S['_phase'], g.u8('_fases_n') - 1)
        g.r.poke8(g.S['_phase_hit'], 1)
        g.r.poke16(g.S['_nota'], nota)
        g.r.poke16(g.S['_phase_t'], g.u16('_fase_quadros'))
        g.r.run(1)
    assert g.u8('_result') == 1, f'{NOMES[i]}: a prova nao aprovou ({g.u8("_result")})'
    g.r.poke8(g.S['_aberta_ja'], 0x55)       # a grade refaz a lista quando abre
    g.r.run(200)
    for _ in range(20):                      # sai do resultado ate a grade
        g.r.run(2, bit(B)); g.r.run(40)
        g.refresh()
        if g.u8('_aberta_ja') != 0x55:
            break
    g.r.run(120)


def main():
    g = grade()
    ab = abertas_na_rom(g)
    assert ab == {NOMES.index('INF110')}, f'cartucho vazio abriu {[NOMES[i] for i in ab]}'
    print('cartucho vazio: so a INF110 aberta')
    feitas = []
    while True:
        m = mencoes(g)
        ab, regra = abertas_na_rom(g), abertas_pelas_regras(m)
        assert ab == regra, (f'depois de {[NOMES[i] for i in feitas]}: a ROM abriu {sorted(NOMES[i] for i in ab)}, '
                             f'as regras {sorted(NOMES[i] for i in regra)}')
        falta = [i for i in sorted(ab) if i < 18 and not m[i] & BRONZE]
        if not falta:
            break
        passa(g, falta[0])
        assert mencoes(g)[falta[0]] & BRONZE, f'{NOMES[falta[0]]}: a aprovacao nao foi gravada'
        feitas.append(falta[0])
        print(f'  aprovado em {NOMES[falta[0]]}: {len(abertas_pelas_regras(mencoes(g)))} abertas')
    assert NOMES.index('TCC') in feitas, 'so passando, o TCC nao abriu'
    print('so passando, da para chegar ao TCC; pedem mencoes:',
          ', '.join(NOMES[i] for i in range(N) if i not in ab))
    antes = mencoes(g)
    dump = bytes(g.r.sram())
    g = grade(dump)
    assert mencoes(g) == antes and abertas_na_rom(g) == ab, 'a SRAM nao guardou o andamento'
    print('religado: a SRAM guardou o andamento')
    # o save de 17 materias (DPI4), com a soma dele
    velho = bytearray(256)
    velho[0:4] = b'DPI4'
    velho[16:18] = struct.pack('<H', 8300)
    velho[16 + 8 * 16:18 + 8 * 16] = struct.pack('<H', 6200)
    velho[152:154], velho[152 + 32:154 + 32] = struct.pack('<H', 3), struct.pack('<H', 1)
    velho[186], velho[202], velho[203:206] = 4, 7, b'\x01\x02\x01'
    velho[255] = (0x5A + sum(velho[:255])) & 255
    g = grade(bytes(velho))
    w = g.r.wram()[g.S['_save_buf']:][:256]
    m = mencoes(g)
    assert m[0] == 3 and m[16] == 1 and m[17] == 0 and w[196] == 4 and w[212] == 7 and w[213] == 0, (m, w[196:217])
    assert struct.unpack('<H', w[144:146])[0] == 6200 and w[152:160] == bytes(8)
    print('save de 17 materias (DPI4): convertido')
    velho = bytearray(b'DPI3' + bytes(252))
    velho[4:12] = struct.pack('<4H', 8300, 0, 6100, 9200)
    g = grade(bytes(velho))
    m = mencoes(g)
    assert m[0] == 0b11 and m[1] & 0b100111 == 0b100111, f'save DPI3 mal convertido: {m[:3]}'
    assert abertas_na_rom(g) == abertas_pelas_regras(m)
    print('save antigo (DPI3): notas e aprovacoes convertidas')


if __name__ == '__main__':
    main()
