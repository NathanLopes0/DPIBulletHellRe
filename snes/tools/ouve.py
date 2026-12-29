"""Ouve as musicas na ROM e confere se as notas da partitura estao no som.

    cd snes && python3 tools/ouve.py [--segundos 40] [--nucleo bsnes] [selecao batalha secreta tcc prova_dificil prova_final]

Abre a tela ou a prova de cada uma, grava o som em build/musicas/<nome>.wav e procura, em cada nota de uma
colcheia ou mais do solo e do baixo, a altura dela no espectro. O solo tem de aparecer; o baixo so
e contado, porque o bumbo o cobre nas provas. Diz tambem a forca do som.
"""
import argparse
import os
import sys
import wave
from concurrent.futures import ProcessPoolExecutor

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import musica
import provas

OUT = os.path.join(provas.RAIZ, 'build/musicas')
TAXA = 32040
ONDE = {'batalha': 'lucas', 'secreta': 'ferreira', 'tcc': 'hugo', 'prova_dificil': 'lucas', 'prova_final': 'lucas'}
DA_FINAL = next(m[1] for m in musica.MUSICAS if m[0] == 'MUS_FASEFINAL')
ONDE[DA_FINAL] = 'ferreira'
MINIMO = 0.75            # das notas tem de aparecer


def do_semestre(etapa):
    """Faz da prova que vai abrir a de uma etapa (0 a 7) do Modo Semestre, que tem outra musica nas ultimas."""
    def antes(g):
        g.r.poke8(g.S['_sem_on'], 1)
        g.r.poke8(g.S['_sem_etapa'], etapa)
    return antes


ANTES = {'prova_dificil': do_semestre(6), 'prova_final': do_semestre(7), DA_FINAL: provas.poe_final}


def grava(nome, segundos, nucleo):
    chefe = ONDE.get(nome)
    if chefe is None:
        g = provas.bot.Game(provas.ROM, provas.LAB, provas.retro.BSNES if nucleo == 'bsnes' else provas.retro.SNES9X)
        g.r.sram(provas.save_cheio())
        g.r.keep_audio = True
    else:
        g = provas.abre(chefe, nucleo=nucleo, antes=ANTES.get(nome))
        g.r.keep_audio = True
    for q in range(int(segundos * 60)):
        if chefe:
            g.r.poke16(g.S['_nota'], 6000)
        g.r.run(1)
    os.makedirs(OUT, exist_ok=True)
    dados = b''.join(g.r.audio)
    with wave.open(f'{OUT}/{nome.partition(":")[0]}.wav', 'wb') as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(TAXA)
        w.writeframes(dados)
    return np.frombuffer(dados, np.int16).reshape(-1, 2).astype(float)


def ouve(args):
    nome, op = args
    som = grava(nome, op.segundos, op.nucleo)
    x = som.mean(1)
    m = musica.compor(nome)
    passo = np.concatenate([[0]] + [np.full(16, 0.01 * round(8000 * 15 / b / musica.TICKS) * musica.TICKS / 80)
                                    for b in m.bpm]).cumsum() * TAXA
    vozes = {'solo': musica.uma_voz(m, musica.SOLO), 'baixo': musica.uma_voz(m, musica.BAIXO)}

    def presente(f, nota, harmonico):
        casa = 440 * 2 ** ((nota + musica.NOTA_1 - 69) / 12) * harmonico * 32768 / TAXA
        volta = np.median(f[int(casa / 1.3):int(casa * 1.3) + 2])
        return f[int(casa / 1.028):int(casa * 1.028) + 2].max() > 4 * volta

    def acha(voz, de, limite, harmonicos=(1,)):
        """Quantas das notas da voz aparecem, se a musica comeca na amostra 'de'. O baixo se
        procura nos harmonicos 3 e 4: a nota mesma e grave demais para uma colcheia."""
        certas = todas = 0
        i = 0
        while i < len(voz) and todas < limite:
            nota = voz[i]
            j = i + 1
            while j < len(voz) and voz[j] == 'segura':
                j += 1
            if isinstance(nota, int) and j - i >= 2:
                a, b = int(de + passo[i]), int(de + passo[j])
                if b >= len(x):
                    break
                if a >= 0:
                    s = x[a:b] * np.hanning(b - a)
                    f = np.abs(np.fft.rfft(s, 32768))
                    certas += any(presente(f, nota, h) for h in harmonicos)
                    todas += 1
            i = j
        return certas, todas

    # o comeco: a tela abre calada, e na prova a musica ja vinha tocando
    inicio = int(np.argmax(np.abs(x) > 60)) if nome == 'selecao' else None
    if inicio is None:
        inicio = max(range(-3 * TAXA, TAXA, TAXA // 40), key=lambda d: acha(vozes['solo'], d, 40)[0])
    res = {v: acha(voz, inicio, 400, (3, 4) if v == 'baixo' else (1,)) for v, voz in vozes.items()}
    ok = res['solo'][0] >= MINIMO * res['solo'][1] > 0
    return ok, (f'{nome.partition(":")[0]:14s} {"ok" if ok else "DIFERENTE":10s} comeco {inicio / TAXA:5.2f} s   '
                + '  '.join(f'{v} {c}/{t}' for v, (c, t) in res.items())
                + f'   forca {np.sqrt((x ** 2).mean()):.0f}, pico {np.abs(som).max():.0f}')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('musicas', nargs='*', default=[])
    ap.add_argument('--segundos', type=float, default=30)
    ap.add_argument('--nucleo', default='snes9x', choices=['snes9x', 'bsnes'])
    op = ap.parse_args()
    nomes = op.musicas or [m[1] for m in musica.MUSICAS]
    tudo = True
    with ProcessPoolExecutor(min(4, os.cpu_count() or 1)) as ex:
        for ok, linha in ex.map(ouve, [(n, op) for n in nomes]):
            tudo &= ok
            print(linha, flush=True)
    sys.exit(0 if tudo else 1)


if __name__ == '__main__':
    main()
