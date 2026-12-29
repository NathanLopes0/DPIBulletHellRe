"""Joga o Modo Semestre inteiro com o bot, da tela de abertura ao recorde na SRAM.

    cd snes && python3 tools/semestre.py [--dupla] [--fotos] [--cartas todas] [--inteiras]

Confere que ele so abre com o TCC aprovado, que as oito provas saem dos grupos de Assets/semestre.json, que
cada aprovacao rende um aprendizado, que o curso nao muda, e que a reprovacao encerra o semestre. Sem
--inteiras, cada fase dura 5 s (o resto do tempo e pulado). Com --cartas todas, as provas comecam ja com os
doze aprendizados, para medir os quadros atrasados no pior caso. Com --final, depois da oitava ele aceita a
prova final; sem, ele a recusa.
"""
import argparse
import json
import os
import re
import sys

AQUI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, AQUI)
import bot
import curso
import provas
from retro import bit, B, DOWN, RIGHT, Y

COD = [m[0] for m in curso.MATERIAS]
REGRAS = json.loads(re.sub(r'^\s*//.*$', '', open(os.path.join(provas.RAIZ, '..', 'Assets', 'semestre.json'),
                                                  encoding='utf-8').read(), flags=re.M))


def menu(g, desce):
    g.r.run(130)
    for _ in range(desce):
        g.r.run(2, bit(DOWN)); g.r.run(8)
    g.r.run(2, bit(B)); g.r.run(100)


def foto(g, op, nome):
    if op.fotos:
        g.r.screenshot(f'{provas.OUT}/sem_{nome}.png')


def prova(g, op, reprova=False):
    """Joga a prova da vez; devolve (materia, nota, quadros, atrasados)."""
    n = 2 if op.dupla else 1
    g.refresh()
    mat, lag, quadros = g.u8('_materia'), g.u16('_lag_frames'), 0
    while not g.u8('_result'):
        t, fim = g.u16('_phase_t'), g.u16('_fase_quadros')
        if not op.inteiras and 300 < t < fim - 20:
            g.r.poke16(g.S['_phase_t'], fim - 20)
        if t > fim - 10:
            g.r.poke16(g.S['_nota'], 2000 if reprova else 7000 + 100 * (mat % 7))
        bx = g.s16('_bossx') / 16
        b = [bot.choose(g, p, bx + (p * 2 - 1) * 10 * (n - 1))[0] for p in range(n)]
        if quadros == 420:
            foto(g, op, COD[mat])
        g.r.run(1, b[0], b[1] if n == 2 else 0)
        quadros += 1
        g.refresh()
        assert quadros < 12000, 'a prova nao acaba'
    nota = g.u16('_nota')
    return COD[mat], nota, quadros, (g.u16('_lag_frames') - lag) & 0xFFFF


def confirma(g, espera):
    g.r.run(espera); g.r.run(2, bit(B)); g.r.run(110)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--dupla', action='store_true')
    ap.add_argument('--fotos', action='store_true')
    ap.add_argument('--cartas', default='')
    ap.add_argument('--inteiras', action='store_true')
    ap.add_argument('--final', action='store_true')
    ap.add_argument('--reprova', type=int, default=0, help='reprova nesta prova (1 a 8)')
    ap.add_argument('--espera', type=int, default=0, help='quadros a mais no titulo: muda o sorteio')
    op = ap.parse_args()
    os.makedirs(provas.OUT, exist_ok=True)

    # sem o TCC, a opcao nao entra
    g = bot.Game(provas.ROM, provas.LAB)
    s = bytearray(provas.save_cheio())
    tcc = COD.index('TCC')
    s[160 + 2 * tcc] = s[161 + 2 * tcc] = 0
    s[255] = (0x5A + sum(s[:255])) & 255
    g.r.sram(bytes(s))
    menu(g, 3)
    foto(g, op, 'fechado')
    confirma(g, 10)                         # se tivesse aberto, este B comecaria a primeira prova
    g.refresh()
    assert not g.u8('_sem_on'), 'o semestre abriu sem o TCC'

    g = bot.Game(provas.ROM, provas.LAB)
    save = provas.save_cheio()
    g.r.sram(save)
    g.r.run(op.espera)
    menu(g, 3)
    if op.dupla:
        g.r.run(2, bit(RIGHT)); g.r.run(8)
    foto(g, op, 'abre')
    confirma(g, 10)
    g.r.run(60)
    feitas = []
    grupos = [REGRAS['grupos'][e['grupo']] for e in REGRAS['etapas']]
    for i in range(len(grupos)):
        g.refresh()
        assert g.u8('_sem_etapa') == i and g.u8('_nplayers') == (2 if op.dupla else 1)
        if op.cartas == 'todas':
            g.r.poke16(g.S['_sem_cartas'], 0xFFF)
        else:
            assert bin(g.u16('_sem_cartas')).count('1') == i, 'um aprendizado por aprovacao'
        cod, nota, quadros, atraso = prova(g, op, op.reprova == i + 1)
        assert cod in grupos[i] and cod not in [f[0] for f in feitas], (cod, grupos[i])
        feitas.append((cod, nota))
        print(f'{i + 1} {cod}  nota {nota / 100:6.2f}  atrasados {100 * atraso / quadros:.1f}%', flush=True)
        g.r.run(330)
        if i == 0:
            foto(g, op, 'resultado')
        confirma(g, 40)
        if op.reprova == i + 1:
            break
        if i < len(grupos) - 1:
            if op.cartas == 'todas':            # a escolha precisa de tres que faltem
                g.r.poke16(g.S['_sem_cartas'], 0)
            g.r.run(30)
            foto(g, op, f'carta{i + 1}')
            g.r.run(2, bit(DOWN)); g.r.run(8)
            confirma(g, 10)
            g.r.run(60)
    g.r.run(40)
    foto(g, op, 'fim')
    g.refresh()
    novo = g.w[g.S['_save_buf']:][:256]
    r = 220 if op.dupla else 217
    bit_final = 2 if op.dupla else 1
    assert not novo[223] & bit_final
    aprovadas = sum(1 for _, n in feitas if n >= 6000)
    media = sum(n for _, n in feitas) / len(feitas)
    cr = novo[r + 1] | novo[r + 2] << 8
    assert novo[r] == aprovadas and abs(cr - media) < 10, (novo[r], cr, media)
    assert novo[16:217] == save[16:217], 'o semestre mexeu no curso'
    if op.cartas == 'todas':                    # a prova final oferece as que faltam
        g.r.poke16(g.S['_sem_cartas'], 0x7F)
    confirma(g, 10)
    g.r.run(60)
    if len(feitas) == len(grupos) and aprovadas == len(grupos):
        g.refresh()
        assert g.u8('_sem_tela') == 3, 'a prova final nao foi oferecida'
        tinha = bin(g.u16('_sem_cartas')).count('1')
        for _ in range(3):
            g.r.run(2, bit(DOWN)); g.r.run(8)
        foto(g, op, 'convite')
        if op.final:
            confirma(g, 10)
            g.r.run(60)
            g.refresh()
            assert g.u8('_sem_final') and bin(g.u16('_sem_cartas')).count('1') == tinha + 1
            if op.cartas == 'todas':
                g.r.poke16(g.S['_sem_cartas'], 0xFFF)
            cod, nota, quadros, atraso = prova(g, op)
            assert cod == 'INF216' and g.u8('_phase') == 11, (cod, g.u8('_phase'))
            print(f'final {cod}  nota {nota / 100:6.2f}  atrasados {100 * atraso / quadros:.1f}%')
            g.r.run(330)
            foto(g, op, 'final')
            confirma(g, 40)
            g.r.run(60)
            g.refresh()
            novo = g.w[g.S['_save_buf']:][:256]
            assert novo[223] & bit_final and novo[16:217] == save[16:217]
        else:
            g.r.run(2, bit(Y)); g.r.run(110)
        g.r.run(60)
    g.refresh()
    assert not g.u8('_sem_final')
    assert not g.u8('_sem_on') and not g.u16('_sem_cartas')
    print(f'semestre: {aprovadas} aprovadas, CR {cr / 100:.2f}; o recorde ficou no save e o curso nao mudou')


if __name__ == '__main__':
    main()
