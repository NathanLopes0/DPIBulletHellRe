"""
Os sons do remix da INF 216 (musicas/fase_final.py): a bateria tirada de um disco, os baixos eletronicos, o coro
picotado e os defeitos de proposito - o som que engasga, corre atras do que perdeu, trava, abafa e se gasta junto com
o jogo. Os instrumentos sao como os de instrumentos.py; os defeitos agem na mistura ja pronta de um trecho.
"""

import numpy as np

from .instrumentos import (TAXA, _camadas, _chip, _ruido, coro, cordas, degraus, envelope, estereo, fase, filtrar,
                           hertz, ler,
                           passa, serra_abafada, solo_fm, tabela, tempo, timpano, vogal)
from .mesa import peso_k

# ---- O filtro que anda ----

CORTES = np.geomspace(110.0, 7040.0, 13)   # meia oitava de um ao outro


def _pelo_filtro(corte, ressoa):
    """Os harmonicos de uma serra depois de um filtro que canta no corte dele ('ressoa')."""
    def forma(ordem, hz):
        r = hz / corte
        return 1.0 / ordem / np.sqrt((1.0 - r * r) ** 2 + (r / ressoa) ** 2) / np.sqrt(1.0 + (hz / 7500.0) ** 4)
    return forma


def serra_que_abre(altura, voltas, corte, ressoa=1.2):
    """A serra por um filtro que anda: 'corte' diz os Hz dele em cada amostra. Cada instante fica entre dois prontos."""
    onde = np.clip(np.log2(np.maximum(corte, 1.0) / CORTES[0]) * 2.0, 0.0, len(CORTES) - 1.001)
    i = onde.astype(np.int32)
    resto = (onde - i).astype(np.float32)
    saida = np.zeros(len(voltas), dtype=np.float32)
    for k in range(int(i.min()), int(i.max()) + 2):
        peso = np.where(i == k, 1.0 - resto, np.where(i + 1 == k, resto, 0.0)).astype(np.float32)
        if peso.any():
            saida += peso * ler(tabela(f'abre {k} {ressoa}', _pelo_filtro(CORTES[k], ressoa), hertz(altura)), voltas)
    return saida


# ---- Os baixos ----

def acido(corte=700.0, ressoa=5.0):
    """O baixo acido: a serra num filtro que canta, abre no ataque e fecha logo; a nota forte abre mais."""
    def tocar(altura, dur, forca, de):
        solta = int(dur * TAXA)
        n = solta + int(0.02 * TAXA)
        t = tempo(n)
        abre = corte * (0.45 + (2.6 if forca > 0.9 else 1.3) * np.exp(-t / 0.075))
        s = serra_que_abre(altura, fase(n, altura, 0.0, de, desliza=0.07), abre, ressoa)
        v = envelope(n, solta, 0.002, 0.16, 0.72, 0.02) * (0.6 + 0.4 * forca)
        s = np.tanh(1.7 * s * v)
        return estereo(s, s)
    return tocar


def rosnado(altura, dur, forca, de):
    """O baixo que rosna: tres serras quase afinadas, que se encontram e se desencontram, com o seno embaixo."""
    solta = int(dur * TAXA)
    n = solta + int(0.05 * TAXA)
    volta = tabela('rosnado', serra_abafada(780.0, 1.1), hertz(altura))
    vozes = [ler(volta, fase(n, altura, c, de, desliza=0.06, comeco=0.21 * k)) for k,
             c in enumerate((-13.0, 12.0, 1.0))]
    fundo = np.sin(2 * np.pi * fase(n, altura, 0.0, de, desliza=0.06))
    v = envelope(n, solta, 0.006, 0.4, 0.86, 0.05) * (0.6 + 0.4 * forca)
    fundo = 0.62 * np.tanh(1.2 * fundo)
    lados = [0.62 * np.tanh(1.5 * (0.55 * vozes[k] + 0.30 * vozes[1 - k] + 0.35 * vozes[2])) + fundo for k in range(2)]
    return estereo(lados[0] * v, lados[1] * v)


def uau(por_segundo, de=140.0, ate=2300.0, ressoa=1.9):
    """O baixo que abre e fecha a boca 'por_segundo' vezes: comeca aberto em cada nota."""
    def tocar(altura, dur, forca, desde):
        solta = int(dur * TAXA)
        n = solta + int(0.03 * TAXA)
        t = tempo(n)
        corte = de * (ate / de) ** (0.5 + 0.5 * np.cos(2 * np.pi * por_segundo * t))
        fundo = np.sin(2 * np.pi * fase(n, altura, 0.0, desde))
        v = envelope(n, solta, 0.003, 0.3, 0.88, 0.03) * (0.6 + 0.4 * forca)
        lados = [np.tanh(1.8 * serra_que_abre(altura, fase(n, altura, c, desde, comeco=0.3 * k), corte, ressoa))
                 for k, c in enumerate((-7.0, 7.0))]
        misto = [0.66 * lados[k] + 0.18 * lados[1 - k] + 0.5 * fundo for k in range(2)]
        return estereo(misto[0] * v, misto[1] * v)
    return tocar


def grave(altura, dur, forca, de):
    """So o fundo: um seno que comeca com a pancada do bumbo e escorrega de uma nota para a outra."""
    solta = int(dur * TAXA)
    n = solta + int(0.06 * TAXA)
    t = tempo(n)
    p = 2 * np.pi * (fase(n, altura, 0.0, de, desliza=0.14) + np.cumsum(90.0 * np.exp(-t / 0.012)) / TAXA)
    s = np.tanh(1.5 * (np.sin(p) + 0.16 * np.sin(2 * p)))
    v = envelope(n, solta, 0.003, 0.5, 0.80, 0.06) * (0.6 + 0.4 * forca)
    return estereo(s * v, s * v)


# ---- As vozes ----

def serras(corte=5200.0, ataque=0.006, some=0.12, fica=0.82):
    """A parede de serras: seis desafinadas, metade em cada lado."""
    forma, nome = serra_abafada(corte, 1.0), f'serras {corte}'

    def tocar(altura, dur, forca, _de):
        solta = int(dur * TAXA)
        n = solta + int(some * TAXA)
        e, d = _camadas(nome, forma, altura, n, (-16.0, 15.0, -8.0, 9.0, -2.0, 3.0), 0.0)
        v = envelope(n, solta, ataque, 0.35, fica, some) * (0.5 + 0.5 * forca)
        return estereo(e * v, d * v)
    return tocar


def pinca(corte=3600.0, dura=0.10, ressoa=1.6):
    """A serra beliscada: o filtro abre na hora e fecha em 'dura' segundos."""
    def tocar(altura, dur, forca, _de):
        solta = int(dur * TAXA)
        n = solta + int(0.08 * TAXA)
        t = tempo(n)
        abre = 260.0 + corte * np.exp(-t / dura) * (0.5 + 0.5 * forca)
        lados = [serra_que_abre(altura, fase(n, altura, c, comeco=0.27 * k), abre, ressoa) for k,
                 c in enumerate((-9.0, 9.0))]
        v = envelope(n, solta, 0.002, 0.20, 0.45, 0.07) * (0.5 + 0.5 * forca)
        return estereo((lados[0] + 0.3 * lados[1]) * v, (lados[1] + 0.3 * lados[0]) * v)
    return tocar


def coro_picotado(boca='a'):
    """O coro cortado em pedacos, como quem corta uma gravacao: entra na hora e acaba na hora."""
    bocas = {'a': ((250.0, 110.0, 0.30), (720.0, 130.0, 1.0), (1180.0, 170.0, 0.70), (2700.0, 320.0, 0.24)),
             'e': ((250.0, 110.0, 0.30), (480.0, 110.0, 1.0), (1850.0, 220.0, 0.55), (2600.0, 300.0, 0.30)),
             'o': ((250.0, 110.0, 0.40), (450.0, 100.0, 1.0), (850.0, 130.0, 0.60), (2500.0, 300.0, 0.10))}
    forma, nome = vogal(bocas[boca]), f'coro {boca}'

    def tocar(altura, dur, forca, _de):
        solta = int(dur * TAXA)
        n = solta + int(0.045 * TAXA)
        e, d = _camadas(nome, forma, altura, n, (-10.0, 9.0, -4.0, 5.0), 0.0)
        v = envelope(n, solta, 0.007, 0.25, 0.80, 0.045) * (0.5 + 0.5 * forca)
        return estereo(e * v, d * v)
    return tocar


def orquestra(intervalos):
    """A pancada de orquestra das placas de som antigas: o acorde inteiro numa amostra so, com poucos bits."""
    def tocar(altura, _dur, forca, _de):
        n = int(0.75 * TAXA)
        t = tempo(n)
        s = np.zeros((n, 2), dtype=np.float32)
        for i in intervalos:
            for naipe, peso in ((cordas(4200.0, 0.004, 0.2), 0.55), (solo_fm, 0.30), (coro, 0.35)):
                nota = naipe(altura + i, 0.45, 1.0, None)[:n]
                s[:len(nota)] += peso * nota
        pele = timpano(float(hertz(altura - 12)))[:n]
        s[:len(pele)] += (1.6 * pele * len(intervalos) / 5.0)[:, None].astype(np.float32)
        v = np.minimum(1.0, t / 0.003) * np.exp(-t / 0.24) * np.minimum(1.0, (n - np.arange(n)) / 1500.0)
        s *= v[:, None].astype(np.float32)
        s = filtrar(s, passa(60.0, 5200.0, 1))
        return (_chip(np.tanh(1.3 * s / np.abs(s).max()), 8) * (0.5 + 0.5 * forca)).astype(np.float32)
    return tocar


def piano_de_fita(altura, dur, forca, _de):
    """O piano eletrico numa fita velha: o motor dela nao anda por igual, e a altura balanca."""
    solta = int(dur * TAXA)
    n = solta + int(0.35 * TAXA)
    t = tempo(n)
    balanca = 0.09 * np.sin(2 * np.pi * 0.9 * t + altura) + 0.03 * np.sin(2 * np.pi * 6.1 * t)
    lados = []
    for cents in (-4.0, 4.0):
        p = 2 * np.pi * np.cumsum(hertz(altura + cents / 100.0 + balanca)) / TAXA
        s = np.sin(p + (0.30 + 0.9 * forca * np.exp(-t / 0.30)) * np.sin(p)) + 0.12 * np.exp(-t / 0.08) * np.sin(4 * p)
        lados.append(np.tanh(1.2 * s))
    morre = np.exp(-t / (1.3 * 2.0 ** (-(altura - 60) / 24.0)))
    v = morre * envelope(n, solta, 0.004, 0.2, 1.0, 0.33) * (0.45 + 0.55 * forca)
    return estereo(lados[0] * v, lados[1] * v)


def escorrega(altura, dur, forca, de):
    """O solo que chega atrasado em cada nota: a camera suave, que nunca para na hora."""
    solta = int(dur * TAXA)
    n = solta + int(0.12 * TAXA)
    p = fase(n, altura, 0.0, de, desliza=0.26, vibrato=22.0, demora=0.20, ritmo=5.4)
    s = serra_que_abre(altura, p, np.full(n, 2100.0), 1.1) + 0.55 * np.sin(2 * np.pi * p)
    v = envelope(n, solta, 0.012, 0.3, 0.85, 0.12) * (0.55 + 0.45 * forca)
    return estereo(s * v, s * v)


# ---- A bateria ----

def velho(s, bits=8, corte=8200.0):
    """A amostra tirada de um disco: menos taxa, menos bits, e tudo espremido."""
    s = filtrar(s, passa(45.0, corte, 1))
    s = np.repeat(s[::2], 2)[:len(s)]
    return _chip(np.tanh(1.8 * s) * 0.95, bits)


def palmas():
    """As palmas: tres estalos juntos e a sala."""
    n = int(0.24 * TAXA)
    t = tempo(n)
    v = sum(np.where(t >= d, np.exp(-np.maximum(0.0, t - d) / 0.0045), 0.0) for d in (0.0, 0.010, 0.019))
    v = v + np.where(t >= 0.027, 0.8 * np.exp(-np.maximum(0.0, t - 0.027) / 0.060), 0.0)
    return _chip(np.tanh(1.5 * _ruido(n, 21, 850.0, 5200.0) * v) * np.minimum(1.0, (n - np.arange(n)) / 600.0), 9)


def tecla(hz=1500.0):
    """Uma tecla: o estalo de ida, e o de volta."""
    n = int(0.07 * TAXA)
    t = tempo(n)
    s = np.zeros(n)
    for quando, peso in ((0.0, 1.0), (0.036, 0.45)):
        u = np.maximum(0.0, t - quando)
        estalo = np.sin(2 * np.pi * hz * u) * np.exp(-u / 0.004) + 0.8 * _ruido(n, 22, 1800.0,
                                                                                7000.0) * np.exp(-u / 0.002)
        s += peso * (t >= quando) * estalo
    return s


def vinil(dur):
    """O chiado do disco: um sopro, e os estalos do po."""
    n = int(dur * TAXA)
    sorte = np.random.default_rng(23)
    s = 0.035 * _ruido(n, 24, 300.0, 6000.0, 1)
    quantos = int(dur * 17)
    for onde, peso in zip(sorte.integers(0, n - 400, quantos), sorte.random(quantos) ** 3):
        t = np.arange(300) / TAXA
        hz = 1400.0 + 2600.0 * peso
        s[onde:onde + 300] += (0.05 + 0.6 * peso) * np.exp(-t / 0.0006) * np.sin(2 * np.pi * hz * t)
    return s


def bipe(altura, dur, forca, _de):
    """O som de uma tecla na tela: um pulso curto, que sobe no fim."""
    solta = int(dur * TAXA)
    n = solta + int(0.03 * TAXA)
    volta = tabela('bipe', lambda o, h: (o % 2) / o / np.sqrt(1.0 + (h / 5200.0) ** 3), hertz(altura))
    s = ler(volta, fase(n, altura)) + 0.5 * ler(volta, 2.0 * fase(n, altura, 4.0))
    v = degraus(envelope(n, solta, 0.002, 0.10, 0.55, 0.03)) * (0.5 + 0.5 * forca)
    return estereo(s * v, s * v)


# ---- Os defeitos, na mistura pronta ----
# 'x' e o som em estereo, e os lugares sao em segundos. Cada um muda o 'x' no lugar.

COSTURA = int(0.003 * TAXA)


def _costurar(pedaco):
    """As pontas de um pedaco descem ate o zero: sem isso, cada volta estala."""
    c = min(COSTURA, len(pedaco) // 4)
    rampa = np.linspace(0.0, 1.0, c, dtype=np.float32)[:, None]
    pedaco = pedaco.copy()
    pedaco[:c] *= rampa
    pedaco[len(pedaco) - c:] *= rampa[::-1]
    return pedaco


def colar(x, a, novo):
    """Poe 'novo' no lugar do que havia desde a amostra 'a', com as duas pontas passando de um para o outro."""
    b = min(len(x), a + len(novo))
    novo = novo[:b - a]
    c = min(COSTURA, (b - a) // 4)
    peso = np.ones((b - a, 1), dtype=np.float32)
    peso[:c, 0] = np.linspace(0.0, 1.0, c)
    peso[b - a - c:, 0] = np.linspace(1.0, 0.0, c)
    x[a:b] = x[a:b] * (1.0 - peso) + novo * peso


def _forca(x):
    """Quanto um pedaco do som se ouve."""
    return float(np.sqrt((filtrar(x, peso_k) ** 2).mean())) + 1e-9


def presa(x, onde, dura, pedacos):
    """
    O mesmo pedaco do som, de novo e de novo, por 'dura' segundos. 'pedacos': quantos segundos tem cada volta, na
    ordem; a ultima medida serve ate o fim. Uma batida repetida soa bem mais alto que uma so: ele nunca passa do
    volume do segundo que veio antes.
    """
    a, n = int(round(onde * TAXA)), int(round(dura * TAXA))
    saida, feito, medidas = [], 0, list(pedacos)
    while feito < n:
        cada = min(n - feito, int(round((medidas.pop(0) if len(medidas) > 1 else medidas[0]) * TAXA)))
        saida.append(_costurar(x[a:a + cada]))
        feito += len(saida[-1])
    preso = np.concatenate(saida)
    return preso * np.float32(min(1.0, _forca(x[max(0, a - TAXA):a]) / _forca(preso)))


def engasgar(x, onde, parado, salto, pedacos):
    """O jogo engasga: o som fica preso 'parado' segundos, e em 'salto' corre tudo o que ficou devendo."""
    a, b = int(round(onde * TAXA)), int(round((onde + parado + salto) * TAXA))
    preso = presa(x, onde, parado, pedacos)
    n = b - a - len(preso)
    # O que ficou para tras, corrido: a altura sobe com ele, e o que passaria do ouvido sai antes.
    vezes = (b - a) / n
    inteiro = filtrar(x[a:b], passa(120.0, 13000.0 / vezes, 2))
    lugares = np.linspace(0, b - a - 1, n)
    corrido = np.stack([np.interp(lugares, np.arange(b - a), inteiro[:, lado]) for lado in range(2)], axis=1)
    colar(x, a, np.concatenate([preso, _costurar(corrido.astype(np.float32))]))


def abafar(x, de, ate, curva, ordem=2):
    """O som atras de uma porta, entre dois instantes: 'curva' e [(segundo, Hz)], o corte do filtro no caminho."""
    a, b = int(round(de * TAXA)), min(len(x), int(round(ate * TAXA)))
    margem = min(a, 4096)
    trecho = x[a - margem:b + 4096]
    t = np.arange(b - a) / TAXA + de
    corte = np.exp(np.interp(t, [s for s, _ in curva], np.log([hz for _, hz in curva])))
    onde = np.log2(corte / 160.0) * 2.0
    saida = np.zeros((b - a, 2), dtype=np.float32)
    for k in range(int(np.floor(onde.min())), int(np.floor(onde.max())) + 2):
        peso = np.clip(1.0 - np.abs(onde - k), 0.0, 1.0).astype(np.float32)
        if peso.any():
            saida += peso[:, None] * filtrar(trecho, passa(0.0, 160.0 * 2.0 ** (k / 2.0), ordem))[margem:margem + b - a]
    colar(x, a, saida)


def gastar(x, de, ate, curva, bits=6):
    """O arquivo corrompido, entre dois instantes: menos taxa e menos bits. 'curva' e [(segundo, quanto)], de 0 a 1."""
    a, b = int(round(de * TAXA)), min(len(x), int(round(ate * TAXA)))
    trecho = x[a:b]
    teto = max(1e-6, float(np.abs(trecho).max()))
    pobre = np.repeat(trecho[::5], 5, axis=0)[:b - a] / teto
    pobre = np.round(pobre * 2 ** (bits - 1)) / 2 ** (bits - 1) * teto
    pobre = filtrar(pobre, passa(0.0, 7000.0, 1))
    quanto = np.interp(np.arange(b - a) / TAXA + de, [s for s, _ in curva], [q for _, q in curva])
    quanto = quanto.astype(np.float32)[:, None]
    x[a:b] = trecho * (1.0 - quanto) + pobre * quanto
