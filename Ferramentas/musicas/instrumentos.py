"""
Os instrumentos das musicas do jogo (Ferramentas/gerar_musicas.py): os timbres de um console de 16 bits.

FM de dois operadores (o baixo, o solo, o piano eletrico e o sino), onda de pulso com o volume em degraus
(os arpejos), as "amostras" de cordas, de coro e de orgao, e a bateria. Nada aqui vem de gravacao: tudo sai
de conta, e por isso nada tem outro dono.
"""

import numpy as np

TAXA = 44100
TABELA = 2048
TETO = 16000.0   # nenhum harmonico acima disto


def hertz(altura):
    return 440.0 * 2.0 ** ((np.asarray(altura, dtype=np.float64) - 69.0) / 12.0)


# ---- As pecas dos instrumentos ----

_tabelas = {}


def tabela(nome, forma, f0):
    """Uma volta da onda, so com os harmonicos que cabem: 'forma' da o peso de cada um, pela ordem e em Hz."""
    chave = (nome, int(round(12 * np.log2(f0 / 440.0))))
    if chave not in _tabelas:
        quantos = max(1, int(TETO / f0))
        ordem = np.arange(1, quantos + 1)
        pesos = forma(ordem, ordem * f0)
        espectro = np.zeros(TABELA // 2 + 1, dtype=complex)
        ultimo = min(quantos, TABELA // 2 - 1)
        espectro[1:ultimo + 1] = -1j * pesos[:ultimo]
        volta = np.fft.irfft(espectro, TABELA)
        volta /= np.abs(volta).max()
        _tabelas[chave] = np.append(volta, volta[0]).astype(np.float32)
    return _tabelas[chave]


def ler(volta, fase):
    onde = (fase % 1.0) * TABELA
    i = onde.astype(np.int32)
    resto = (onde - i).astype(np.float32)
    return volta[i] * (1.0 - resto) + volta[i + 1] * resto


def pulso(largura, corte=6500.0):
    """O pulso de um chip, com a saida abafada de um console de verdade: cru, ele fere o ouvido."""
    return lambda ordem, hz: 2.0 * np.sin(np.pi * ordem * largura) / ordem / np.sqrt(1.0 + (hz / corte) ** 3)


def serra_abafada(corte, queda=2.0):
    return lambda ordem, hz: (1.0 / ordem) / (1.0 + (hz / corte) ** (2 * queda)) ** 0.5


def vogal(formantes):
    """A serra passada pela boca: o peso sobe perto de cada formante (Hz, largura, forca)."""
    def forma(ordem, hz):
        boca = 0.03 + sum(forca * np.exp(-0.5 * ((hz - f) / largura) ** 2) for f, largura, forca in formantes)
        return boca / ordem ** 0.6 / (1.0 + (hz / 3600.0) ** 2)
    return forma


def registros(pesos):
    """O orgao: um peso para cada harmonico."""
    return lambda ordem, _hz: np.array([pesos.get(int(n), 0.0) for n in ordem])


def tempo(n):
    return np.arange(n, dtype=np.float64) / TAXA


def fase(n, altura, cents=0.0, de=None, desliza=0.05, vibrato=0.0, demora=0.16, ritmo=5.7, comeco=0.0):
    """
    As voltas da onda, da altura 'altura': 'cents' a desafina, 'de' faz a nota partir de outra, e o
    'vibrato', em cents, entra depois de 'demora'.
    """
    t = tempo(n)
    curva = np.full(n, float(altura) + cents / 100.0)
    if de is not None:
        curva += (de - altura) * np.exp(-t / (desliza / 3.0))
    if vibrato:
        entrada = np.clip((t - demora) / 0.18, 0.0, 1.0)
        curva += vibrato / 100.0 * entrada * np.sin(2 * np.pi * ritmo * (t - demora))
    return np.cumsum(hertz(curva)) / TAXA + comeco


def envelope(n, solta, ataque=0.004, decai=0.12, fica=0.75, some=0.05):
    """O volume da nota: 'solta' e a amostra em que o dedo sai da tecla."""
    t = tempo(n)
    v = np.minimum(1.0, t / ataque) * (fica + (1.0 - fica) * np.exp(-np.maximum(0.0, t - ataque) / decai))
    if solta < n:
        v[solta:] *= np.exp(-(t[solta:] - t[solta]) / (some / 3.0))
    # Os ultimos 3 ms descem ate o zero: uma nota cortada estala.
    fim = min(n, int(0.003 * TAXA))
    v[n - fim:] *= np.linspace(1.0, 0.0, fim)
    return v


def degraus(v, niveis=15, por_segundo=120):
    """O volume do chip de som: poucos niveis, que so mudam a cada quadro."""
    quadro = TAXA // por_segundo
    segura = v[(np.arange(len(v)) // quadro) * quadro]
    return np.round(segura * niveis) / niveis


def estereo(esquerda, direita):
    return np.stack([esquerda, direita], axis=1).astype(np.float32)


def tamanho_bom(n):
    """O primeiro tamanho de 'n' para cima que a transformada de Fourier resolve depressa."""
    melhor = 1 << int(np.ceil(np.log2(n)))
    for impar in (3, 5, 9, 15, 25, 27, 45):
        cabe = impar << max(0, int(np.ceil(np.log2(n / impar))))
        melhor = min(melhor, cabe)
    return melhor


def filtrar(x, resposta):
    """Filtra pela resposta em frequencia (uma funcao dos Hz), sem atrasar nada."""
    x = np.asarray(x, dtype=np.float32)
    n = len(x)
    tamanho = tamanho_bom(n + 4096)
    ganho = resposta(np.fft.rfftfreq(tamanho, 1.0 / TAXA)).astype(np.float32)
    canais = x[:, None] if x.ndim == 1 else x
    saida = np.empty_like(canais)
    for c in range(canais.shape[1]):
        saida[:, c] = np.fft.irfft(np.fft.rfft(canais[:, c], tamanho) * ganho, tamanho)[:n]
    return saida[:, 0] if x.ndim == 1 else saida


def passa(baixo=0.0, alto=0.0, ordem=2):
    """A resposta de um passa-faixa: corta abaixo de 'baixo' e acima de 'alto' (0: nao corta)."""
    def resposta(hz):
        g = np.ones_like(hz)
        if baixo:
            r = (np.maximum(hz, 1e-3) / baixo) ** (2 * ordem)
            g = g * np.sqrt(r / (1.0 + r))
        if alto:
            g = g / np.sqrt(1.0 + (hz / alto) ** (2 * ordem))
        return g
    return resposta


# ---- Os instrumentos ----
# Cada um recebe a altura, quanto a tecla fica apertada (s), a forca (0 a 1) e de que nota ela desliza
# (ou None), e devolve o som em estereo, ja com o que sobra depois de soltar.

def solo_fm(altura, dur, forca, de):
    """O solo: um metal de FM, dois quase afinados e abertos nos lados, com vibrato nas notas longas."""
    solta = int(dur * TAXA)
    n = solta + int(0.07 * TAXA)
    t = tempo(n)
    # Quanto mais aguda a nota, menos brilho: o metal agudo cansa, e os harmonicos dele nao cabem.
    aguda = np.clip(1.0 - (altura - 74) * 0.028, 0.42, 1.0)
    brilho = (1.25 + 1.7 * np.exp(-t / 0.09) + 0.35 * np.clip((t - 0.2) / 0.3, 0, 1)) * aguda * (0.65 + 0.35 * forca)
    lados = []
    for cents, comeco in ((-4.5, 0.0), (4.5, 0.31)):
        p = 2 * np.pi * fase(n, altura, cents, de, vibrato=16.0, comeco=comeco)
        modula = np.sin(p + 0.55 * np.sin(p))
        lados.append(np.sin(p + brilho * modula))
    # Duas serras finas por fora abrem o som para os lados, e um pulso uma oitava abaixo da o corpo.
    for i, cents in enumerate((-9.0, 9.0)):
        volta = tabela('serra5k', serra_abafada(5200.0, 1.0), hertz(altura))
        lados[i] = lados[i] + 0.42 * ler(volta, fase(n, altura, cents, de, vibrato=16.0, comeco=0.4 * i))
    corpo = ler(tabela('pulso50', pulso(0.5), hertz(altura - 12)),
                fase(n, altura - 12, 0, None if de is None else de - 12))
    v = envelope(n, solta, 0.005, 0.16, 0.74, 0.06) * (0.55 + 0.45 * forca)
    return estereo((lados[0] + 0.45 * lados[1] + 0.20 * corpo) * v, (lados[1] + 0.45 * lados[0] + 0.20 * corpo) * v)


def solo_pulso(altura, dur, forca, de):
    """O segundo solo: a onda de pulso de um console de 8 bits, com o vibrato dela."""
    solta = int(dur * TAXA)
    n = solta + int(0.05 * TAXA)
    f0 = hertz(altura)
    a = ler(tabela('pulso25', pulso(0.25), f0), fase(n, altura, -3.0, de, vibrato=20.0, demora=0.14, ritmo=6.2))
    b = ler(tabela('pulso50', pulso(0.5), f0), fase(n, altura, 4.0, de, vibrato=20.0, demora=0.14, ritmo=6.2))
    v = degraus(envelope(n, solta, 0.003, 0.14, 0.68, 0.045)) * (0.55 + 0.45 * forca)
    return estereo((a + 0.45 * b) * v, (b + 0.45 * a) * v)


def solo_macio(altura, dur, forca, de):
    """O solo da musica calma: quase uma flauta, um seno com um pouco de pulso e de sopro."""
    solta = int(dur * TAXA)
    n = solta + int(0.22 * TAXA)
    p = fase(n, altura, 0.0, de, desliza=0.07, vibrato=13.0, demora=0.26, ritmo=5.0)
    t = tempo(n)
    s = np.sin(2 * np.pi * p + (0.55 + 0.5 * np.exp(-t / 0.07)) * np.sin(2 * np.pi * p))
    s = s + 0.22 * ler(tabela('triangulo', lambda o, _h: (o % 2) / o ** 1.6, hertz(altura)), p * 1.0)
    v = envelope(n, solta, 0.022, 0.30, 0.78, 0.24) * (0.5 + 0.5 * forca)
    return estereo(s * v, s * v)


def arpejo(largura):
    """O arpejo: um pulso curto e seco, com o volume em degraus."""
    nome = f'pulso{largura}'

    def tocar(altura, dur, forca, _de):
        solta = int(dur * TAXA)
        n = solta + int(0.05 * TAXA)
        t = tempo(n)
        s = ler(tabela(nome, pulso(largura), hertz(altura)), fase(n, altura))
        v = degraus(np.exp(-t / 0.11) * envelope(n, solta, 0.002, 0.1, 1.0, 0.03)) * (0.4 + 0.6 * forca)
        return estereo(s * v, s * v)
    return tocar


def baixo_fm(altura, dur, forca, de):
    """O baixo: a pancada de FM que abre e fecha depressa, com um seno embaixo segurando o peso."""
    solta = int(dur * TAXA)
    n = solta + int(0.035 * TAXA)
    t = tempo(n)
    p = 2 * np.pi * fase(n, altura, 0.0, de, desliza=0.04)
    abre = (0.9 + 2.6 * np.exp(-t / 0.055) + 0.7 * np.exp(-t / 0.35)) * (0.6 + 0.4 * forca)
    estalo = 0.9 * np.exp(-t / 0.018)
    s = np.sin(p + abre * np.sin(p + 0.7 * np.sin(p)) + estalo * np.sin(3 * p))
    s = 0.80 * s + 0.62 * np.sin(p)
    v = envelope(n, solta, 0.003, 0.22, 0.70, 0.03) * (0.6 + 0.4 * forca)
    s = np.tanh(1.3 * s * v)
    return estereo(s, s)


def baixo_triangulo(altura, dur, forca, _de):
    """O baixo de 8 bits: o triangulo de trinta e dois degraus, sem volume nenhum para mudar."""
    solta = int(dur * TAXA)
    n = solta + int(0.012 * TAXA)
    s = np.round((4.0 * np.abs((fase(n, altura) + 0.25) % 1.0 - 0.5) - 1.0) * 7.5) / 7.5
    s = s * envelope(n, solta, 0.002, 0.1, 1.0, 0.012) * (0.6 + 0.4 * forca)
    return estereo(s, s)


def baixo_macio(altura, dur, forca, de):
    """O baixo da musica calma: redondo, quase so a fundamental."""
    solta = int(dur * TAXA)
    n = solta + int(0.10 * TAXA)
    t = tempo(n)
    p = 2 * np.pi * fase(n, altura, 0.0, de, desliza=0.06)
    s = np.sin(p + (0.35 + 0.9 * np.exp(-t / 0.09)) * np.sin(p)) + 0.18 * np.sin(2 * p)
    v = envelope(n, solta, 0.007, 0.45, 0.62, 0.10) * (0.6 + 0.4 * forca)
    return estereo(s * v, s * v)


def guitarra(abafada, cordas_juntas=((0, 1.0), (7, 0.8), (12, 0.55))):
    """
    A guitarra distorcida: as cordas, em semitons e peso, juntas na mesma distorcao - a nota, a quinta e a
    oitava, o acorde do rock. 'abafada': com a palma da mao na corda.
    """

    def tocar(altura, dur, forca, _de):
        solta = int(dur * TAXA)
        n = solta + int((0.03 if abafada else 0.09) * TAXA)
        t = tempo(n)
        lados = []
        for lado, desafina in ((0, 5.0), (1, -6.0)):
            soma = np.zeros(n)
            for passo, peso in cordas_juntas:
                h = altura + passo
                soma += peso * ler(tabela('serra4k', serra_abafada(4200.0), hertz(h)),
                                   fase(n, h, desafina * (1 if passo else -1), comeco=0.17 * lado + passo * 0.05))
            v = envelope(n, solta, 0.003, 0.5, 0.82, 0.06)
            if abafada:
                v = v * (0.12 + 0.88 * np.exp(-t / 0.055))
            lados.append(np.tanh(2.6 * soma * (0.35 + 0.65 * v)) * v)
        s = estereo(lados[0], lados[1]) * (0.6 + 0.4 * forca)
        # A caixa do amplificador: sem ela, a distorcao chia.
        return filtrar(s, lambda hz: passa(95.0, 3600.0 if not abafada else 2600.0, 2)(hz)
                       * (1.0 + 0.7 * np.exp(-0.5 * ((hz - 1500.0) / 600.0) ** 2)))
    return tocar


def _camadas(nome, forma, altura, n, cents, vibrato, demora=0.3, ritmo=5.2):
    """As vozes desafinadas de um naipe, metade em cada lado."""
    volta = tabela(nome, forma, hertz(altura))
    lados = [np.zeros(n), np.zeros(n)]
    for i, c in enumerate(cents):
        voz = ler(volta, fase(n, altura, c, vibrato=vibrato, demora=demora, ritmo=ritmo * (1.0 + 0.04 * i),
                              comeco=i * 0.137))
        lado = i % 2
        lados[lado] += voz
        lados[1 - lado] += 0.35 * voz
    return lados


def cordas(corte=2600.0, ataque=0.14, some=0.40):
    """O naipe de cordas de um console de 16 bits: serras desafinadas, abafadas e lentas."""
    forma, nome = serra_abafada(corte), f'cordas{corte}'

    def tocar(altura, dur, forca, _de):
        solta = int(dur * TAXA)
        n = solta + int(some * TAXA)
        e, d = _camadas(nome, forma, altura, n, (-9.0, 8.0, -3.0, 4.0), 7.0)
        v = envelope(n, solta, ataque, 0.6, 0.88, some) * (0.5 + 0.5 * forca)
        return estereo(e * v, d * v)
    return tocar


def coro(altura, dur, forca, _de):
    """O coro: um "aah" de vozes, com a boca de um cantor."""
    solta = int(dur * TAXA)
    n = solta + int(0.45 * TAXA)
    forma = vogal(((250.0, 110.0, 0.30), (680.0, 130.0, 1.0), (1120.0, 170.0, 0.62), (2700.0, 320.0, 0.20)))
    e, d = _camadas('coro', forma, altura, n, (-11.0, 10.0, -4.0, 5.0, 0.0, 1.5), 15.0, 0.12, 4.9)
    v = envelope(n, solta, 0.11, 0.8, 0.90, 0.45) * (0.5 + 0.5 * forca)
    return estereo(e * v, d * v)


def orgao(altura, dur, forca, _de):
    """O orgao de tubos: os registros somados, com o sopro do ataque."""
    solta = int(dur * TAXA)
    n = solta + int(0.06 * TAXA)
    forma = registros({1: 1.0, 2: 0.85, 3: 0.42, 4: 0.60, 6: 0.28, 8: 0.34, 12: 0.10, 16: 0.10})
    e, d = _camadas('orgao', forma, altura, n, (-3.0, 3.0), 0.0)
    v = envelope(n, solta, 0.006, 0.1, 0.92, 0.07) * (0.6 + 0.4 * forca)
    return estereo(e * v, d * v)


def piano_fm(altura, dur, forca, _de):
    """O piano eletrico de FM: o corpo, e o martelo que brilha so no comeco."""
    solta = int(dur * TAXA)
    n = solta + int(0.30 * TAXA)
    t = tempo(n)
    queda = 1.5 * 2.0 ** (-(altura - 60) / 24.0)
    lados = []
    for cents in (-3.0, 3.0):
        p = 2 * np.pi * fase(n, altura, cents)
        s = np.sin(p + (0.35 + 1.0 * forca * np.exp(-t / 0.35)) * np.sin(p))
        s += 0.28 * forca * np.exp(-t / 0.10) * np.sin(p + 0.8 * np.sin(14 * p) * (hertz(altura) * 15 < TETO))
        lados.append(s)
    v = np.exp(-t / queda) * envelope(n, solta, 0.002, 0.2, 1.0, 0.28) * (0.45 + 0.55 * forca)
    # O tremolo de um lado para o outro.
    balanco = 0.14 * np.sin(2 * np.pi * 4.6 * t)
    return estereo(lados[0] * v * (1 + balanco), lados[1] * v * (1 - balanco))


def sino(altura, dur, forca, _de):
    """O sino de vidro: os parciais que nao se afinam, e uma cauda longa, solta ou nao a tecla."""
    n = int(max(dur + 0.4, 1.5) * TAXA)
    t = tempo(n)
    p = 2 * np.pi * fase(n, altura)
    s = np.sin(p + 1.5 * forca * np.exp(-t / 0.22) * np.sin(3.5 * p)) + 0.30 * np.exp(-t / 0.4) * np.sin(2 * p)
    v = np.exp(-t / 0.55) * envelope(n, n, 0.002, 0.2, 1.0, 0.1) * (0.45 + 0.55 * forca)
    return estereo(s * v, s * v)


def sino_grande(altura, _dur, forca, _de):
    """O sino de bronze de uma torre: o zumbido uma oitava abaixo, a terca menor que todo sino tem, e a cauda."""
    n = int(3.6 * TAXA)
    t = tempo(n)
    s = np.zeros(n)
    for parcial, peso, queda in ((0.5, 0.55, 2.0), (1.0, 0.60, 1.2), (1.19, 0.50, 0.9), (1.5, 0.22, 0.6),
                                 (2.0, 0.85, 0.8), (2.52, 0.22, 0.40), (3.01, 0.30, 0.35), (4.15, 0.22, 0.22),
                                 (5.40, 0.12, 0.12)):
        # Cada parcial sao dois quase iguais, que batem um contra o outro: nenhum sino e bem redondo.
        for desvio in (-0.0011, 0.0011):
            s += 0.5 * peso * np.exp(-t / queda) * np.sin(2 * np.pi * hertz(altura) * parcial * (1.0 + desvio) * t)
    v = np.minimum(1.0, t / 0.002) * np.minimum(1.0, (n - np.arange(n)) / 12000.0) * (0.45 + 0.55 * forca)
    return estereo(s * v, s * v)


def corda_solta(altura, dur, forca, _de):
    """A corda dedilhada: abre brilhante e fecha redonda."""
    solta = int(dur * TAXA)
    n = solta + int(0.35 * TAXA)
    t = tempo(n)
    p = 2 * np.pi * fase(n, altura)
    s = np.sin(p + 2.1 * forca * np.exp(-t / 0.05) * np.sin(p) + 0.5 * np.exp(-t / 0.02) * np.sin(4 * p))
    s += 0.25 * np.exp(-t / 0.12) * np.sin(2 * p)
    v = np.exp(-t / 0.33) * envelope(n, solta, 0.002, 0.2, 1.0, 0.3) * (0.45 + 0.55 * forca)
    return estereo(s * v, s * v)


def cravo(altura, dur, forca, _de):
    """O cravo: a corda beliscada, que nasce brilhante e se apaga, com a oitava de cima junto."""
    solta = int(dur * TAXA)
    n = solta + int(0.10 * TAXA)
    t = tempo(n)
    lados = []
    for cents, comeco in ((-2.5, 0.0), (2.5, 0.21)):
        s = np.zeros(n)
        for oitava, peso in ((0, 1.0), (12, 0.45)):
            h = altura + oitava
            voltas = fase(n, h, cents, comeco=comeco)
            s += peso * np.exp(-t / 0.10) * ler(tabela('cravo claro', pulso(0.10, 8000.0), hertz(h)), voltas)
            s += 0.6 * peso * np.exp(-t / 0.50) * ler(tabela('cravo escuro', pulso(0.30, 2600.0), hertz(h)), voltas)
        lados.append(s)
    v = envelope(n, solta, 0.001, 0.2, 1.0, 0.09) * (0.65 + 0.35 * forca)
    return estereo(lados[0] * v, lados[1] * v)


# ---- A bateria ----
# As amostras saem uma vez, sempre as mesmas (a semente e fixa), e a partitura as repete.

def _ruido(n, semente, baixo=0.0, alto=0.0, ordem=2):
    s = np.random.default_rng(semente).standard_normal(n + 2048)
    s = filtrar(s, passa(baixo, alto, ordem))[1024:1024 + n]
    return s / np.abs(s).max()


def _chip(s, bits=8):
    """A amostra de um chip: poucos bits, que dao o grao."""
    niveis = 2 ** (bits - 1)
    return np.round(np.clip(s, -1, 1) * niveis) / niveis


def bumbo(peso=1.0):
    """'peso': quanto dura o grave; perto de zero, e o do pedal duplo, que cabe numa semicolcheia."""
    n = int((0.09 + 0.23 * peso) * TAXA)
    t = tempo(n)
    p = 2 * np.pi * np.cumsum(46.0 + 150.0 * np.exp(-t / 0.022) + 320.0 * np.exp(-t / 0.004)) / TAXA
    s = np.sin(p) * np.exp(-t / (0.028 + 0.10 * peso)) * np.minimum(1.0, (n - np.arange(n)) / 400.0)
    estalo = int(0.006 * TAXA)
    s[:estalo] += 0.5 * _ruido(estalo, 1, 1500.0, 9000.0)
    return _chip(np.tanh(2.0 * s), 10)


def caixa(dura=1.0):
    n = int(0.26 * dura * TAXA)
    t = tempo(n)
    pele = np.sin(2 * np.pi * np.cumsum(185.0 + 110.0 * np.exp(-t / 0.012)) / TAXA) * np.exp(-t / 0.055)
    pele += 0.5 * np.sin(2 * np.pi * np.cumsum(330.0 + 90.0 * np.exp(-t / 0.01)) / TAXA) * np.exp(-t / 0.035)
    esteira = _ruido(n, 2, 900.0, 9500.0, 1) * (0.75 * np.exp(-t / (0.055 * dura)) + 0.25 * np.exp(-t / (0.13 * dura)))
    s = np.tanh(1.7 * (0.75 * pele + 1.0 * esteira)) * np.minimum(1.0, (n - np.arange(n)) / 600.0)
    return _chip(s, 8)


def aro():
    """O toque no aro, para a musica calma."""
    n = int(0.09 * TAXA)
    t = tempo(n)
    s = np.sin(2 * np.pi * 820.0 * t) * np.exp(-t / 0.012) + 0.6 * np.sin(2 * np.pi * 1730.0 * t) * np.exp(-t / 0.007)
    return s + 0.5 * _ruido(n, 3, 1800.0, 8000.0) * np.exp(-t / 0.010)


def relogio(hz):
    """O ponteiro de um relogio de parede: um estalo seco, e a madeira da caixa."""
    n = int(0.08 * TAXA)
    t = tempo(n)
    s = np.sin(2 * np.pi * hz * t) * np.exp(-t / 0.007) + 0.4 * np.sin(2 * np.pi * 2.7 * hz * t) * np.exp(-t / 0.003)
    s += 0.5 * np.sin(2 * np.pi * 0.31 * hz * t) * np.exp(-t / 0.014)
    return s + 0.4 * _ruido(n, 14, 1500.0, 7000.0) * np.exp(-t / 0.002)


def _metal(n, semente):
    """O prato: seis pulsos sem afinacao entre si, com o ruido por cima."""
    t = tempo(n)
    s = sum(np.sign(np.sin(2 * np.pi * f * t)) for f in (2050.0, 3042.0, 3693.0, 5227.0, 5401.0, 8007.0)) / 6.0
    return s + 1.2 * np.random.default_rng(semente).standard_normal(n)


def chimbal(aberto=False):
    n = int((0.30 if aberto else 0.07) * TAXA)
    t = tempo(n)
    s = filtrar(_metal(n + 64, 4), passa(7200.0, 15000.0, 3))[:n]
    s = s / np.abs(s).max() * (np.exp(-t / 0.095) if aberto else np.exp(-t / 0.017))
    return s * np.minimum(1.0, (n - np.arange(n)) / 300.0)


def prato(dur=1.9):
    n = int(dur * TAXA)
    t = tempo(n)
    s = filtrar(_metal(n + 64, 5), passa(3200.0, 14000.0, 2))[:n]
    s = s / np.abs(s).max() * (0.7 * np.exp(-t / 0.42) + 0.3 * np.exp(-t / 0.09))
    return s * np.minimum(1.0, (n - np.arange(n)) / 3000.0)


def conducao():
    """O prato de conducao: a batida clara e a cauda curta."""
    n = int(0.45 * TAXA)
    t = tempo(n)
    s = filtrar(_metal(n + 64, 6), passa(5000.0, 13000.0, 2))[:n]
    s = 0.5 * s / np.abs(s).max() * np.exp(-t / 0.11) + 0.35 * np.sin(2 * np.pi * 5230.0 * t) * np.exp(-t / 0.05)
    return s * np.minimum(1.0, (n - np.arange(n)) / 600.0)


def tom(hz):
    n = int(0.30 * TAXA)
    t = tempo(n)
    p = 2 * np.pi * np.cumsum(hz * (1.0 + 0.9 * np.exp(-t / 0.028))) / TAXA
    s = np.sin(p) * np.exp(-t / 0.10) + 0.25 * _ruido(n, 7, 400.0, 5000.0) * np.exp(-t / 0.02)
    return _chip(np.tanh(1.6 * s) * np.minimum(1.0, (n - np.arange(n)) / 600.0), 9)


def timpano(hz):
    n = int(1.3 * TAXA)
    t = tempo(n)
    s = np.sin(2 * np.pi * np.cumsum(hz * (1.0 + 0.10 * np.exp(-t / 0.05))) / TAXA) * np.exp(-t / 0.34)
    s += 0.45 * np.sin(2 * np.pi * 1.5 * hz * t) * np.exp(-t / 0.20)
    s += 0.25 * np.sin(2 * np.pi * 1.98 * hz * t) * np.exp(-t / 0.14)
    s += 0.35 * _ruido(n, 8, 200.0, 2500.0) * np.exp(-t / 0.018)
    return np.tanh(1.2 * s) * np.minimum(1.0, (n - np.arange(n)) / 2000.0)


def impacto():
    """A pancada que abre uma parte: o grave que cai, e o estouro."""
    n = int(2.4 * TAXA)
    t = tempo(n)
    s = np.sin(2 * np.pi * np.cumsum(33.0 + 60.0 * np.exp(-t / 0.10)) / TAXA) * np.exp(-t / 0.65)
    s += 0.40 * _ruido(n, 9, 60.0, 1400.0) * np.exp(-t / 0.22)
    return np.tanh(1.5 * s) * np.minimum(1.0, (n - np.arange(n)) / 4000.0)


def chiado(dur, passo, queda):
    """O ruido de um chip de 8 bits: cada valor sorteado dura 'passo' amostras. E a caixa e o chimbal dele."""
    n = int(dur * TAXA)
    s = np.repeat(np.random.default_rng(13).choice((-1.0, 1.0), n // passo + 1), passo)[:n]
    s = degraus(np.exp(-tempo(n) / queda)) * s * np.minimum(1.0, (n - np.arange(n)) / 200.0)
    return filtrar(s, passa(300.0, 11000.0, 1))


def bumbo_chip():
    """O bumbo que se faz com o triangulo: a altura que despenca."""
    n = int(0.11 * TAXA)
    t = tempo(n)
    p = np.cumsum(62.0 + 330.0 * np.exp(-t / 0.016)) / TAXA
    return (4.0 * np.abs((p + 0.25) % 1.0 - 0.5) - 1.0) * np.minimum(1.0, (n - np.arange(n)) / 1500.0)


def desligar(dur=0.7):
    """A maquina que trava: um pulso que gagueja e despenca."""
    n = int(dur * TAXA)
    t = tempo(n) / dur
    p = np.cumsum(880.0 * 2.0 ** (-5.0 * t ** 1.6)) / TAXA
    s = np.sign(np.sin(2 * np.pi * p)) * (np.floor(t * 18.0) % 2 * 0.75 + 0.25)
    return filtrar(s * (1.0 - t), passa(80.0, 5000.0, 1))


def subida(dur, de=500.0, ate=9000.0):
    """O chiado que cresce ate a parte seguinte."""
    n = int(dur * TAXA)
    t = tempo(n) / dur
    s = np.zeros(n)
    ruido = np.random.default_rng(11).standard_normal(n)
    # Um filtro que anda: as bandas prontas, e cada instante entre duas delas.
    centros = np.geomspace(de, ate, 9)
    onde = t ** 1.2 * (len(centros) - 1)
    for i, c in enumerate(centros):
        peso = np.clip(1.0 - np.abs(onde - i), 0.0, 1.0)
        banda = filtrar(ruido, passa(c * 0.7, c * 1.5, 2))
        s += banda / np.abs(banda).max() * peso
    return s * t ** 1.8


def ao_contrario(dur):
    """O prato ao contrario: cresce e corta."""
    s = prato(max(dur, 1.0))[:int(dur * TAXA)][::-1]
    return s * np.linspace(0.0, 1.0, len(s)) ** 1.5
