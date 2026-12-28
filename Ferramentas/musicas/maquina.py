"""
Os sons da Fase Final (musicas/motor_do_jogo.py): a maquina que fica quando o jogo cai. O baixo que fala, o coro de
robos, o solo sincronizado, o orgao de pulsos e a bateria de uma fabrica; e os defeitos dela, que agem na mistura ja
pronta de um trecho, como os de remix.py: o som fatiado, rebobinado, caindo junto com a tela e indo de um lado para o
outro com ela.
"""

import numpy as np

from .instrumentos import (TAXA, _chip, _ruido, chiado, degraus, envelope, estereo, fase, filtrar, hertz, ler, passa,
                           prato, pulso, serra_abafada, tabela, tempo)
from .remix import _costurar, _forca, colar, presa

# ---- A voz ----

VOGAIS = {'a': ((700.0, 130.0, 1.0), (1150.0, 170.0, 0.65), (2600.0, 280.0, 0.22)),
          'e': ((470.0, 100.0, 1.0), (1700.0, 200.0, 0.55), (2500.0, 280.0, 0.28)),
          'i': ((300.0, 80.0, 1.0), (2050.0, 220.0, 0.50), (2800.0, 280.0, 0.28)),
          'o': ((450.0, 100.0, 1.0), (820.0, 130.0, 0.65), (2500.0, 280.0, 0.10)),
          'u': ((320.0, 80.0, 1.0), (680.0, 120.0, 0.45), (2300.0, 240.0, 0.06))}


def _garganta(formantes, queda):
    """Uma vogal cantada por uma maquina: os formantes inteiros em qualquer nota, ate nas mais graves."""
    def forma(ordem, hz):
        boca = 0.04 + sum(forca * np.exp(-0.5 * ((hz - f) / largura) ** 2) for f, largura, forca in formantes)
        return boca / ordem ** queda / (1.0 + (hz / 4200.0) ** 2)
    return forma


def _boca(altura, voltas, silabas, cada, leva, queda):
    """A serra pela boca de um robo: uma vogal a cada 'cada' segundos, e a ultima ate o fim. 'leva': de uma a outra."""
    t = tempo(len(voltas))
    qual = np.minimum((t / cada).astype(int), len(silabas) - 1)
    chegou = np.clip((t - qual * cada) / leva, 0.0, 1.0)
    antes = silabas[0] + silabas[:-1]
    s = np.zeros(len(voltas))
    for v in sorted(set(silabas)):
        peso = np.array([c == v for c in silabas])[qual] * chegou
        peso = peso + np.array([c == v for c in antes])[qual] * (1.0 - chegou)
        if peso.any():
            s += peso * ler(tabela(f'fala {v}{queda}', _garganta(VOGAIS[v], queda), hertz(altura)), voltas)
    return s


def fala(silabas, cada=0.10, ronco=2.4):
    """O baixo que fala: duas serras na boca de um robo, na distorcao, com o seno embaixo."""
    def tocar(altura, dur, forca, de):
        solta = int(dur * TAXA)
        n = solta + int(0.03 * TAXA)
        lados = [np.tanh(ronco * _boca(altura, fase(n, altura, c, de, desliza=0.06, comeco=0.27 * k), silabas, cada,
                                       0.05,
                                       0.15)) for k, c in enumerate((-8.0, 8.0))]
        fundo = np.tanh(1.2 * np.sin(2 * np.pi * fase(n, altura, 0.0, de, desliza=0.06)))
        v = envelope(n, solta, 0.003, 0.35, 0.90, 0.03) * (0.6 + 0.4 * forca)
        return estereo((0.60 * lados[0] + 0.22 * lados[1] + 0.55 * fundo) * v,
                       (0.60 * lados[1] + 0.22 * lados[0] + 0.55 * fundo) * v)
    return tocar


def robo(silabas, cada=0.10):
    """O coro de robos: cada voz do acorde na mesma vogal, sem vibrato nenhum, com o volume em degraus."""
    def tocar(altura, dur, forca, _de):
        solta = int(dur * TAXA)
        n = solta + int(0.05 * TAXA)
        lados = [_boca(altura, fase(n, altura, c, comeco=0.31 * k), silabas, cada, 0.014, 0.4)
                 for k, c in enumerate((-7.0, 6.0))]
        v = degraus(envelope(n, solta, 0.005, 0.30, 0.84, 0.05), 24) * (0.5 + 0.5 * forca)
        return estereo((lados[0] + 0.35 * lados[1]) * v, (lados[1] + 0.35 * lados[0]) * v)
    return tocar


# ---- O baixo e os solos ----

def mordida(por_segundo, funda=5.5):
    """O baixo que morde: um FM que abre e fecha 'por_segundo' vezes, aberto no comeco de cada nota."""
    def tocar(altura, dur, forca, de):
        solta = int(dur * TAXA)
        n = solta + int(0.03 * TAXA)
        morde = (0.5 + 0.5 * np.cos(2 * np.pi * por_segundo * tempo(n))) ** 1.6
        # Quanto mais grave a nota, mais ele abre: o brilho fica sempre no mesmo lugar do ouvido.
        indice = 0.6 + funda * morde * (0.6 + 0.4 * forca) * (110.0 / float(hertz(altura))) ** 0.6
        lados = []
        for c, comeco in ((-6.0, 0.0), (6.0, 0.23)):
            p = 2 * np.pi * fase(n, altura, c, de, desliza=0.06, comeco=comeco)
            s = np.sin(p + indice * np.sin(3 * p + 0.9 * np.sin(p)))
            lados.append(np.tanh(2.4 * s * (0.40 + 0.60 * morde)))
        fundo = np.sin(2 * np.pi * fase(n, altura, 0.0, de, desliza=0.06))
        v = envelope(n, solta, 0.003, 0.35, 0.90, 0.03) * (0.6 + 0.4 * forca)
        return estereo((0.62 * lados[0] + 0.20 * lados[1] + 0.55 * fundo) * v,
                       (0.62 * lados[1] + 0.20 * lados[0] + 0.55 * fundo) * v)
    return tocar


FINURA = 4   # quantas vezes mais fino se calcula o que nao cabe na taxa: sem isso, ele apita


def _reduzir(s):
    """De volta para a taxa de sempre, sem o que nao cabe nela."""
    n = len(s) // FINURA
    return np.fft.irfft(np.fft.rfft(s)[:n // 2 + 1], n) / FINURA


def sincrono(altura, dur, forca, de):
    """O solo da maquina: um oscilador que recomeca no passo de outro, rasga e assenta, e um pulso que da a nota."""
    solta = int(dur * TAXA)
    n = solta + int(0.05 * TAXA)
    t = tempo(n)
    rasga = 1.0 + (0.62 + 1.5 * np.exp(-t / 0.06) + 0.16 * np.sin(2 * np.pi * 1.3 * t)) * (0.6 + 0.4 * forca)
    finos, inteiros = np.arange(n * FINURA) / FINURA, np.arange(n)
    rasga = np.interp(finos, inteiros, rasga)
    lados = []
    for cents, comeco in ((-4.0, 0.0), (4.0, 0.37)):
        voltas = fase(n, altura, cents, de, desliza=0.045, vibrato=15.0, demora=0.17, ritmo=6.0, comeco=comeco)
        preso = np.interp(finos, inteiros, voltas) % 1.0 * rasga
        s = 0.55 * _reduzir(2.0 * (preso % 1.0) - 1.0)
        s += 0.50 * ler(tabela('pulso50', pulso(0.5), hertz(altura)), voltas)
        lados.append(s + 0.22 * ler(tabela('pulso50', pulso(0.5), hertz(altura - 12)), voltas / 2.0))
    s = filtrar(estereo(lados[0] + 0.45 * lados[1], lados[1] + 0.45 * lados[0]), passa(90.0, 6800.0, 1))
    v = envelope(n, solta, 0.003, 0.18, 0.78, 0.045) * (0.55 + 0.45 * forca)
    return s * v[:, None].astype(np.float32)


def enxame(altura, dur, forca, _de):
    """O enxame: pulsos que abrem e fecham sem parar, uma oitava de um ao outro, e que despencam na nota."""
    solta = int(dur * TAXA)
    n = solta + int(0.09 * TAXA)
    t = tempo(n)
    cai = 3.0 * np.exp(-t / 0.035) + 0.10 * np.sin(2 * np.pi * 5.6 * t) * np.clip((t - 0.12) / 0.2, 0.0, 1.0)
    lados = [np.zeros(n), np.zeros(n)]
    for i, (h, cents, peso) in enumerate(((0, -13.0, 1.0), (0, 12.0, 1.0), (-12, -4.0, 0.9), (-12, 5.0, 0.9))):
        serra = tabela('enxame', serra_abafada(4200.0, 1.0), hertz(altura + h))
        voltas = np.cumsum(hertz(altura + h + cents / 100.0 + cai)) / TAXA + 0.21 * i
        abre = 0.5 + 0.36 * np.sin(2 * np.pi * (1.1 + 0.13 * i) * t + i)
        voz = peso * (ler(serra, voltas) - ler(serra, voltas + abre))
        lados[i % 2] += voz
        lados[1 - i % 2] += 0.3 * voz
    v = envelope(n, solta, 0.004, 0.4, 0.86, 0.09) * (0.55 + 0.45 * forca)
    return estereo(np.tanh(0.7 * lados[0]) * v, np.tanh(0.7 * lados[1]) * v)


def tubos(altura, dur, forca, _de):
    """O orgao da maquina: um pulso para cada tubo - a nota, a oitava de baixo, as de cima e a quinta."""
    solta = int(dur * TAXA)
    n = solta + int(0.05 * TAXA)
    lados = [np.zeros(n), np.zeros(n)]
    for i, (h, peso, largura) in enumerate(((0, 1.0, 0.5), (12, 0.62, 0.5), (19, 0.22, 0.25), (24, 0.30, 0.5),
                                            (-12, 0.55, 0.5))):
        volta = tabela(f'tubo{largura}', pulso(largura, 4600.0), hertz(altura + h))
        for lado, cents in enumerate((-3.0, 3.0)):
            voz = peso * ler(volta, fase(n, altura + h, cents, comeco=0.19 * i + 0.07 * lado))
            lados[lado] += voz
            lados[1 - lado] += 0.3 * voz
    v = envelope(n, solta, 0.005, 0.08, 0.90, 0.05) * (0.6 + 0.4 * forca)
    return estereo(lados[0] * v, lados[1] * v)


def dado(altura, dur, forca, _de):
    """Um dado que passa no fio: um pulso fino, seco, que acaba antes da hora."""
    n = int(min(dur, 0.075) * TAXA)
    t = tempo(n)
    s = ler(tabela('dado', pulso(0.125, 4800.0), hertz(altura)), fase(n, altura))
    v = degraus(np.exp(-t / 0.035)) * np.minimum(1.0, (n - np.arange(n)) / 150.0) * (0.4 + 0.6 * forca)
    return estereo(s * v, s * v)


# ---- A bateria da fabrica ----

def martelo():
    """O bumbo: o martelo de uma prensa, na distorcao, com o chao embaixo."""
    n = int(0.34 * TAXA)
    t = tempo(n)
    p = 2 * np.pi * np.cumsum(47.0 + 175.0 * np.exp(-t / 0.020) + 420.0 * np.exp(-t / 0.0035)) / TAXA
    s = np.tanh(3.4 * np.sin(p) * np.exp(-t / 0.13)) * np.exp(-t / 0.20)
    estalo = int(0.010 * TAXA)
    s[:estalo] += 0.55 * _ruido(estalo, 31, 1200.0, 7500.0) * np.linspace(1.0, 0.0, estalo)
    return _chip(s * np.minimum(1.0, (n - np.arange(n)) / 700.0), 9)


def prensa(cauda=0.15):
    """A caixa: a chapa que bate, o ruido, e uma sala que fecha a porta de repente, 'cauda' segundos depois."""
    n = int((cauda + 0.05) * TAXA)
    t = tempo(n)
    pele = np.sin(2 * np.pi * np.cumsum(178.0 + 150.0 * np.exp(-t / 0.010)) / TAXA) * np.exp(-t / 0.060)
    bate = 2.2 * np.exp(-t / 0.05) * np.sin(2 * np.pi * 1130.0 * t)
    chapa = np.sin(2 * np.pi * 412.0 * t + bate) * np.exp(-t / 0.040)
    ruido = _ruido(n, 32, 700.0, 8500.0, 1) * (np.exp(-t / 0.045) + 0.34)
    porta = np.clip((cauda - t) / 0.012, 0.0, 1.0)
    return _chip(np.tanh(1.8 * (0.8 * pele + 0.45 * chapa + 0.9 * ruido)) * porta, 8)


def chapa(hz, dura=0.10):
    """Uma chapa de metal: o FM que nao se afina."""
    n = int(4.0 * dura * TAXA)
    t = tempo(n)
    s = np.sin(2 * np.pi * hz * t + 2.6 * np.exp(-t / (0.6 * dura)) * np.sin(2 * np.pi * 2.76 * hz * t))
    s += 0.35 * np.sin(2 * np.pi * 1.51 * hz * t) * np.exp(-t / (0.5 * dura))
    return s * np.exp(-t / dura) * np.minimum(1.0, t / 0.001) * np.minimum(1.0, (n - np.arange(n)) / 400.0)


def raio(alto=2400.0, baixo=70.0, dura=0.16):
    """O tiro de um videogame: a altura despenca de 'alto' a 'baixo'. Serve de tom na bateria."""
    n = int(dura * TAXA)
    u = tempo(n) / dura
    p = 2 * np.pi * np.cumsum(baixo * (alto / baixo) ** np.exp(-u * 5.0)) / TAXA
    return _chip(np.tanh(2.0 * np.sin(p)) * (1.0 - u) ** 1.2, 8)


def bit(aberto=False):
    """O chimbal: o ruido de um chip."""
    return filtrar(chiado(0.20 if aberto else 0.045, 2, 0.060 if aberto else 0.011), passa(4200.0, 12500.0, 2))


# ---- Os sons avulsos ----

def zumbido(hz, dur):
    """O fio que zumbe: so os harmonicos impares, que nunca ficam parados."""
    n = int(dur * TAXA)
    t = tempo(n)
    s = sum(np.sin(2 * np.pi * hz * k * t) / k ** 1.1 * (1.0 + 0.25 * np.sin(2 * np.pi * (0.5 + 0.13 * k) * t))
            for k in (1, 2, 3, 5, 7, 9, 11))
    return s / 3.0 * np.minimum(1.0, t / 0.25) * np.minimum(1.0, (n - np.arange(n)) / (0.10 * TAXA))


def ligar(dur, de=55.0, oitavas=4.0):
    """A maquina que acorda: uma serra que sobe 'oitavas' e abre."""
    n = int(dur * TAXA)
    u = tempo(n) / dur
    hz = de * 2.0 ** (oitavas * u ** 1.7)
    s = np.zeros(n)
    for k in range(1, 9):
        s += np.sin(2 * np.pi * np.cumsum(hz * k * (1.0 + 0.002 * k)) / TAXA) / k * np.clip(6000.0 / (hz * k) - 0.4,
                                                                                            0.0, 1.0)
    return np.tanh(1.4 * s) * u ** 1.3


def alarme(de, ate, cada, vezes):
    """A sirene: vai da altura 'de' a 'ate' (notas) e volta, 'vezes' vezes, 'cada' segundos cada uma."""
    n = int(cada * vezes * TAXA)
    t = tempo(n)
    anda = 0.5 - 0.5 * np.cos(2 * np.pi * t / cada)
    p = np.cumsum(hertz(de + (ate - de) * anda)) / TAXA
    s = np.sin(2 * np.pi * p + 1.1 * np.sin(2 * np.pi * p)) + 0.35 * np.sin(6 * np.pi * p)
    return s * np.minimum(1.0, t / 0.02) * np.minimum(1.0, (n - np.arange(n)) / 1500.0)


def arrasta(dur, dentes=16, de=500.0, ate=1700.0):
    """O mouse que arrasta: 'dentes' estalos, cada um mais agudo e mais perto do seguinte."""
    n = int(dur * TAXA)
    s = np.zeros(n)
    m = int(0.030 * TAXA)
    t = tempo(m)
    for k in range(dentes):
        onde = int((k / dentes) ** 0.8 * (n - m))
        hz = de * (ate / de) ** (k / dentes)
        s[onde:onde + m] += (0.5 + 0.5 * k / dentes) * np.sin(2 * np.pi * hz * t) * np.exp(-t / 0.006)
    return s


def tranca(hz=1200.0):
    """O clique que copia: dois estalos secos, e o de baixo depois."""
    n = int(0.12 * TAXA)
    t = tempo(n)
    s = np.zeros(n)
    for quando, tom, peso in ((0.0, hz, 1.0), (0.045, 0.62 * hz, 0.9)):
        u = np.maximum(0.0, t - quando)
        s += peso * (t >= quando) * (np.sign(np.sin(2 * np.pi * tom * u)) * np.exp(-u / 0.007)
                                     + 0.7 * _ruido(n, 33, 1500.0, 9000.0) * np.exp(-u / 0.003))
    return filtrar(s, passa(120.0, 7000.0, 1))


def racha(dur, estalos, semente=34):
    """O que racha: 'estalos' estalos de vidro e de metal, cada vez mais juntos."""
    n = int(dur * TAXA)
    sorte = np.random.default_rng(semente)
    s = np.zeros(n)
    for k in range(estalos):
        onde = int((1.0 - (1.0 - k / estalos) ** 1.8) * (n - 3000))
        pedaco = chapa(float(sorte.uniform(500.0, 2300.0)), 0.018)[:2600]
        pedaco = pedaco + 0.8 * _ruido(len(pedaco), 35 + k, 1500.0, 9000.0) * np.exp(-tempo(len(pedaco)) / 0.004)
        s[onde:onde + len(pedaco)] += (0.35 + 0.65 * k / estalos) * pedaco[:n - onde]
    return s


def tombar(dur, de, ate):
    """A torre que tomba: a altura (de uma nota a outra) quase nao anda no comeco, e despenca no fim, com o vento."""
    n = int(dur * TAXA)
    u = tempo(n) / dur
    deitou = (np.cosh(3.6 * u) - 1.0) / (np.cosh(3.6) - 1.0)
    voltas = np.cumsum(hertz(ate + (de - ate) * np.cos(0.5 * np.pi * deitou))) / TAXA
    # Ela range: cada vez mais dentes por segundo, enquanto ganha velocidade.
    dentes = 0.62 + 0.38 * np.sin(2 * np.pi * np.cumsum(7.0 + 40.0 * u ** 3) / TAXA)
    s = (np.sin(2 * np.pi * voltas + 0.9 * np.sin(4 * np.pi * voltas)) + 0.4 * np.sin(3 * np.pi * voltas)) * dentes
    s = s * (0.30 + 0.70 * u) + 0.9 * _ruido(n, 37, 180.0, 1600.0) * u ** 3
    return np.tanh(1.3 * s) * np.minimum(1.0, u * 25.0) * np.minimum(1.0, (n - np.arange(n)) / 250.0)


def pedra():
    """O bloco que bate no chao: o grave que afunda, a poeira, e ele que ainda se assenta uma vez."""
    n = int(1.0 * TAXA)
    t = tempo(n)
    s = np.zeros(n)
    for quando, peso in ((0.0, 1.0), (0.085, 0.38)):
        u = np.maximum(0.0, t - quando)
        bate = 1.3 * np.sin(2 * np.pi * (36.0 * u + 4.2 * (1.0 - np.exp(-u / 0.045)))) * np.exp(-u / 0.24)
        bate += 0.75 * _ruido(n, 38, 90.0, 1100.0) * np.exp(-u / 0.075)
        s += peso * (t >= quando) * bate
    return np.tanh(1.8 * s) * np.minimum(1.0, (n - np.arange(n)) / 3000.0)


def rolar(dur):
    """O cubo que vira de uma face para a outra: o ronco que cresce ate a pancada seguinte."""
    n = int(dur * TAXA)
    u = tempo(n) / dur
    s = _ruido(n, 39, 45.0, 420.0) * (0.7 + 0.3 * np.sin(2 * np.pi * np.cumsum(9.0 + 22.0 * u) / TAXA))
    return s * u ** 2.2 * np.minimum(1.0, (n - np.arange(n)) / 300.0)


def estouro():
    """O motor que estoura: o grave que despenca, o ruido que se abre, e o prato."""
    n = int(3.0 * TAXA)
    t = tempo(n)
    s = 1.2 * np.sin(2 * np.pi * np.cumsum(30.0 + 120.0 * np.exp(-t / 0.16)) / TAXA) * np.exp(-t / 0.80)
    s += 0.70 * _ruido(n, 36, 50.0, 2600.0) * np.exp(-t / 0.45)
    p = prato(2.4)
    s[:len(p)] += 0.45 * p
    return np.tanh(1.7 * s) * np.minimum(1.0, (n - np.arange(n)) / 5000.0)


# ---- Os defeitos, na mistura pronta ----
# 'x' e o som em estereo de um trecho, 'm' a Musica dele, e os lugares sao em segundos ou em passos dela.

def _lugar(m, passo):
    return int(round(m.segundos(passo) * TAXA))


def fatiar(x, m, passo, ordem, avesso=''):
    """
    Corta a mistura em semicolcheias, desde 'passo', e as cola noutra ordem: 'ordem' diz, em hexadecimal, qual delas soa
    em cada casa ('.' cala, e '-' deixa como esta), e 'avesso' marca com '<' as que tocam de tras para a frente.
    """
    casas = [_lugar(m, passo + k) for k in range(len(ordem) + 1)]
    antes = x[casas[0]:casas[-1]].copy()
    avesso = avesso.ljust(len(ordem), '.')
    for k, letra in enumerate(ordem):
        if letra == '-' or (letra != '.' and int(letra, 16) == k and avesso[k] != '<'):
            continue
        novo = np.zeros((casas[k + 1] - casas[k], 2), dtype=np.float32)
        if letra != '.':
            q = int(letra, 16)
            pedaco = antes[casas[q] - casas[0]:casas[q + 1] - casas[0]][:len(novo)]
            novo[:len(pedaco)] = _costurar(pedaco[::-1] if avesso[k] == '<' else pedaco)
        colar(x, casas[k], novo)


def gaguejar(x, m, passo, ate, cada):
    """O pedaco que comeca em 'passo' e dura 'cada' passos (pode ser quebrado), de novo e de novo, ate o passo 'ate'."""
    a, b, n = _lugar(m, passo), _lugar(m, ate), _lugar(m, passo + cada) - _lugar(m, passo)
    pedaco = _costurar(x[a:a + n])
    cheio = np.concatenate([pedaco] * int(np.ceil((b - a) / n)))[:b - a]
    colar(x, a, cheio * np.float32(min(1.0, _forca(x[max(0, a - TAXA):a]) / _forca(cheio)) if a > TAXA // 4 else 1.0))


def _lido(x, a, lugares, teto):
    """O que ha em 'x' nos 'lugares' (amostras, contadas de 'a'), sem os agudos que virariam apito."""
    de, ate = max(0, a + int(lugares.min()) - 64), min(len(x), a + int(lugares.max()) + 65)
    fonte = filtrar(x[de:ate], passa(0.0, teto, 2))
    onde = lugares + a - de
    return np.stack([np.interp(onde, np.arange(len(fonte)), fonte[:, lado]) for lado in range(2)],
                    axis=1).astype(np.float32)


def presa_que_sobe(x, onde, dura, pedacos, semitons):
    """O pedaco preso (remix.presa), que sobe 'semitons' enquanto ninguem o solta."""
    anda = np.cumsum(2.0 ** (semitons / 12.0 * np.linspace(0.0, 1.0, int(round(dura * TAXA))) ** 1.5))
    return _lido(presa(x, onde, anda[-1] / TAXA + 0.01, pedacos), 0, anda, 12000.0)


def so_a_faixa(m, nome, segundo, amostras, forca):
    """Um pedaco de uma faixa da mesa sozinha, com a 'forca' pedida: o que segue tocando quando o resto trava."""
    a = int(round(segundo * TAXA))
    pedaco = m.faixas[nome]['som'][a:a + amostras]
    return pedaco * np.float32(forca / _forca(pedaco))


def rebobinar(x, onde, dura, ate=4.0):
    """A fita volta: o que acabou de tocar, de tras para a frente, cada vez mais depressa, ate 'ate' vezes."""
    a, n = int(round(onde * TAXA)), int(round(dura * TAXA))
    anda = np.cumsum(np.geomspace(1.0, ate, n))
    return _lido(x, a, -np.minimum(anda, a - 1.0), 15000.0 / ate) * np.linspace(1.0, 0.8, n, dtype=np.float32)[:, None]


def derrubar(x, de, ate, semitons):
    """O som cai com a tela: entre os dois segundos ele desce 'semitons', como um disco que alguem segura."""
    a, n = int(round(de * TAXA)), int(round((ate - de) * TAXA))
    colar(x, a, _lido(x, a, np.cumsum(2.0 ** (-semitons / 12.0 * np.linspace(0.0, 1.0, n) ** 1.5)), 16000.0))


def levantar(x, de, ate, semitons):
    """O contrario: ele comeca 'semitons' abaixo e volta para a altura dele, na hora certa."""
    a, n = int(round(de * TAXA)), int(round((ate - de) * TAXA))
    anda = np.cumsum(2.0 ** (-semitons / 12.0 * np.linspace(1.0, 0.0, n) ** 1.5))
    colar(x, a, _lido(x, a, anda + n - anda[-1], 16000.0))


def apagar(x, de, ate):
    """A maquina que se desliga: o som perde a rotacao ate parar, e nada toca depois."""
    a, n = int(round(de * TAXA)), int(round((ate - de) * TAXA))
    u = np.linspace(0.0, 1.0, n)
    para = _lido(x, a, np.cumsum(1.0 - u ** 1.6), 16000.0) * (1.0 - u ** 3)[:, None].astype(np.float32)
    colar(x, a, np.concatenate([para, np.zeros((len(x) - a - n, 2), dtype=np.float32)]))


def pender(x, curva):
    """O som escorrega para o lado de baixo da tela: 'curva' e [(segundo, lado)], de -1 (esquerda) a 1."""
    a, b = int(round(curva[0][0] * TAXA)), min(len(x), int(round(curva[-1][0] * TAXA)))
    lado = np.interp(np.arange(a, b) / TAXA, [s for s, _ in curva], [v for _, v in curva])
    angulo = (lado + 1.0) * np.pi / 4.0
    leva = np.stack([np.cos(angulo), np.sin(angulo)], axis=1) * np.sqrt(2.0)
    # O que sai de um lado passa para o outro: nada some, so muda de lugar.
    e, d = x[a:b, 0].copy(), x[a:b, 1].copy()
    vai = np.abs(lado)
    x[a:b, 0] = e * np.minimum(1.0, leva[:, 0]) + np.where(lado < 0.0, vai * 0.6 * d, 0.0)
    x[a:b, 1] = d * np.minimum(1.0, leva[:, 1]) + np.where(lado > 0.0, vai * 0.6 * e, 0.0)


def na_caixinha(x, de, ate, entra=0.5, sai=0.4):
    """O jogo inteiro dentro de uma caixa pequena, nas maos de alguem: so o meio do som, entre os dois segundos."""
    a, b = int(round(de * TAXA)), min(len(x), int(round(ate * TAXA)))
    margem = min(a, 4096)
    pequeno = filtrar(x[a - margem:b + 4096], lambda hz: passa(420.0, 3400.0, 2)(hz)
                      * (1.0 + 0.8 * np.exp(-0.5 * ((hz - 1500.0) / 500.0) ** 2)))[margem:margem + b - a]
    t = np.arange(b - a) / TAXA
    quanto = np.minimum(np.clip(t / entra, 0.0, 1.0), np.clip((t[-1] - t) / sai, 0.0, 1.0)).astype(np.float32)[:, None]
    x[a:b] = x[a:b] * (1.0 - quanto) + 0.62 * np.tanh(1.5 * pequeno) * quanto
