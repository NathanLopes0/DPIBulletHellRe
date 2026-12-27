"""
A mesa de som das musicas do jogo: as faixas, o eco, a sala e o acabamento.
"""

from concurrent.futures import ThreadPoolExecutor

import numpy as np

from .instrumentos import TAXA, estereo, filtrar, passa, tamanho_bom
from .partitura import PASSOS


def peso_k(hz):
    """O ouvido (ITU-R BS.1770): quanto cada frequencia conta no volume que se percebe."""
    z = np.exp(-2j * np.pi * hz / TAXA)

    def biquad(b, a):
        return np.abs((b[0] + b[1] * z + b[2] * z ** 2) / (a[0] + a[1] * z + a[2] * z ** 2))

    # Os coeficientes da norma, refeitos para esta taxa.
    def prateleira(f0, g, q):
        k, vh = np.tan(np.pi * f0 / TAXA), 10 ** (g / 20)
        vb, a0 = vh ** 0.4996667741545416, 1 + k / q + k * k
        return ((vh + vb * k / q + k * k) / a0, 2 * (k * k - vh) / a0, (vh - vb * k / q + k * k) / a0), \
               (1.0, 2 * (k * k - 1) / a0, (1 - k / q + k * k) / a0)

    def corta_grave(f0, q):
        k = np.tan(np.pi * f0 / TAXA)
        a0 = 1 + k / q + k * k
        return (1.0, -2.0, 1.0), (1.0, 2 * (k * k - 1) / a0, (1 - k / q + k * k) / a0)

    return biquad(*prateleira(1681.974450955533, 3.999843853973347, 0.7071752369554196)) * \
        biquad(*corta_grave(38.13547087602444, 0.5003270373238773))


def volume(x):
    """O volume percebido, em LUFS, so do que toca: o silencio entre as entradas nao conta."""
    k = filtrar(x, peso_k)
    bloco, passo = int(0.4 * TAXA), int(0.1 * TAXA)
    soma = np.concatenate([[0.0], np.cumsum((k.astype(np.float64) ** 2).sum(axis=1))])
    comecos = np.arange(0, max(1, len(k) - bloco), passo)
    energia = (soma[np.minimum(comecos + bloco, len(k))] - soma[comecos]) / bloco
    energia = energia[energia > 10 ** ((-70 + 0.691) / 10)]
    if not len(energia):
        return -np.inf
    energia = energia[energia > energia.mean() * 0.1]
    return -0.691 + 10 * np.log10(energia.mean())


class Musica:
    """
    A mesa de som: as faixas de uma musica, cada uma com o instrumento, o volume, o lado e o eco dela.
    'compassos': [(quantos, bpm)], na ordem - o andamento pode mudar, e o 'bpm' pode ser um par (de, ate)
    para acelerar no caminho, ou a lista dos segundos de cada semicolcheia, para seguir um relogio que nao e o
    da musica. 'suingue': quanto atrasa cada segunda semicolcheia, em partes dela.
    """

    def __init__(self, compassos, sobra=4.0, suingue=0.0):
        passos = []
        for quantos, bpm in compassos:
            if isinstance(bpm, list):
                passos.append(np.array(bpm))
                continue
            de, ate = bpm if isinstance(bpm, tuple) else (bpm, bpm)
            passos.append(15.0 / np.linspace(de, ate, round(quantos * PASSOS), endpoint=de == ate))
        passos = np.concatenate(passos)
        self.relogio = np.concatenate([[0.0], np.cumsum(passos)])
        self.relogio[1:-1:2] += suingue * passos[1::2]
        self.duracao = self.relogio[-1]
        self.fim = int(round(self.duracao * TAXA))   # onde a musica volta ao comeco
        self.total = self.fim + int(sobra * TAXA)
        self.faixas = {}
        self.bumbos = []
        self.partes = []   # na musica que acompanha a luta, os compassos em que comecam as fases e o ultimo acorde
        self._prontas = {}
        # Onde o andamento muda, para o eco: os trechos seguidos no mesmo andamento sao um so.
        self._andamentos = []
        passo = 0
        for quantos, bpm in compassos:
            if isinstance(bpm, list):
                bpm = 15.0 * len(bpm) / sum(bpm)
            if not self._andamentos or self._andamentos[-1][1] != bpm:
                self._andamentos.append((passo, bpm))
            passo += round(quantos * PASSOS)

    def segundos(self, passo):
        """Em que segundo cai um passo, tambem os quebrados e os de depois do fim."""
        ultimo = len(self.relogio) - 1
        if passo >= ultimo:
            return self.relogio[-1] + (passo - ultimo) * (self.relogio[-1] - self.relogio[-2])
        i = int(passo)
        return self.relogio[i] + (passo - i) * (self.relogio[i + 1] - self.relogio[i])

    def faixa(self, nome, instrumento, lufs, lado=0.0, eco=0.0, sala=0.0, cede=0.0, corte=(0.0, 0.0), folego=0.045):
        """
        Uma faixa nova. 'lufs': o volume dela enquanto toca; 'lado': de -1 (esquerda) a 1; 'eco' e 'sala':
        quanto vai para cada um; 'cede': quanto ela abaixa a cada bumbo (0 a 1), e 'folego', em quantos segundos
        ela volta; 'corte': os Hz do passa-faixa dela.
        """
        self.faixas[nome] = dict(instrumento=instrumento, lufs=lufs, lado=lado, eco=eco, sala=sala, cede=cede,
                                 corte=corte, folego=folego, som=np.zeros((self.total, 2), dtype=np.float32), ganhos=[])
        return nome

    def _somar(self, faixa, onde, som):
        fim = min(self.total, onde + len(som))
        if fim > onde >= 0:
            faixa['som'][onde:fim] += som[:fim - onde]

    def tocar(self, nome, compasso, linha, tom=0, forca=1.0, solta=0.92, instrumento=None):
        """Toca a 'linha' (notas()) a partir de um compasso. 'solta': que parte da duracao a tecla fica apertada."""
        faixa = self.faixas[nome]
        toque = instrumento or faixa['instrumento']
        antes = None
        for passo, dur, altura, f, liga in linha:
            comeco = compasso * PASSOS + passo
            a, b = self.segundos(comeco), self.segundos(comeco + dur)
            segura = round((b - a) * (0.995 if liga else solta), 4)
            de = antes if liga else None
            chave = (toque, altura + tom, segura, round(f * forca, 3), None if de is None else de + tom)
            if chave not in self._prontas:
                self._prontas[chave] = toque(altura + tom, segura, min(1.0, f * forca), chave[-1])
            self._somar(faixa, int(round(a * TAXA)), self._prontas[chave])
            antes = altura

    def bater(self, nome, compasso, desenho, amostras, vezes=1, forca=1.0):
        """
        A bateria: 'desenho' e {amostra: 'x...x...'}, com uma letra por semicolcheia - 'x' cheio, 'X'
        acentuado, 'o' fraco e '.' nada. Mais de dezesseis letras sao mais compassos.
        """
        faixa = self.faixas[nome]
        for v in range(vezes):
            for qual, casas in desenho.items():
                casas = casas.replace(' ', '')
                if len(casas) % PASSOS:
                    raise ValueError(f'{nome}, {qual}: {len(casas)} casas')
                for i, casa in enumerate(casas):
                    if casa == '.':
                        continue
                    passo = (compasso + v * (len(casas) // PASSOS)) * PASSOS + i
                    onde = int(round(self.segundos(passo) * TAXA))
                    peso = {'X': 1.0, 'x': 0.82, 'o': 0.42}[casa] * forca
                    som, ganho, lado = amostras[qual]
                    som = som * peso * ganho
                    self._somar(faixa, onde, estereo(som * min(1.0, 1.0 - lado), som * min(1.0, 1.0 + lado)))
                    if qual in 'Kk':
                        self.bumbos.append((onde, peso))

    def soltar(self, nome, passo, som, ganho=1.0, ate=False):
        """Um som avulso num passo da musica. 'ate': o som acaba ali, em vez de comecar."""
        onde = int(round(self.segundos(passo) * TAXA)) - (len(som) if ate else 0)
        if onde < 0:
            som, onde = som[-onde:], 0
        self._somar(self.faixas[nome], onde, estereo(som * ganho, som * ganho))

    def crescer(self, nome, de, ate, do_db, ao_db):
        """O volume da faixa anda de um valor a outro entre dois compassos, e depois volta ao dela."""
        a, b = (int(self.segundos(c * PASSOS) * TAXA) for c in (de, ate))
        self.faixas[nome]['ganhos'].append((a, b, do_db, ao_db))

    def _abaixar(self, quanto, folego):
        """O ganho que cede a cada bumbo e volta em um decimo de segundo, ou no 'folego' dela."""
        g = np.ones(self.total, dtype=np.float32)
        t = np.arange(int(0.20 * TAXA * max(1.0, folego / 0.045))) / TAXA
        vale = np.minimum(1.0, t / 0.004) * np.exp(-np.maximum(0, t - 0.03) / folego)
        for onde, peso in self.bumbos:
            fim = min(self.total, onde + len(t))
            if fim > onde:
                g[onde:fim] = np.minimum(g[onde:fim], 1.0 - quanto * min(1.0, peso) * vale[:fim - onde])
        return g[:, None]

    def _acertar(self, faixa):
        """A faixa no volume e no lado dela; None se ela nao toca nada."""
        som = filtrar(faixa['som'], passa(*faixa['corte'])) if any(faixa['corte']) else faixa['som']
        medido = volume(som)
        if not np.isfinite(medido):
            return None
        som = som * np.float32(10 ** ((faixa['lufs'] - medido) / 20))
        for a, b, de, ate in faixa['ganhos']:
            som[a:b] *= (10 ** (np.linspace(de, ate, b - a) / 20)).astype(np.float32)[:, None]
        som *= np.array([min(1.0, 1.0 - faixa['lado']), min(1.0, 1.0 + faixa['lado'])], dtype=np.float32)
        if faixa['cede']:
            som *= self._abaixar(faixa['cede'], faixa['folego'])
        return som

    def mixar(self, eco=(3, 0.38, 3200.0), sala=1.1, relato=None):
        """
        Junta as faixas. 'eco': o atraso em semicolcheias, quanto volta e o corte, como o do console; 'sala': a
        cauda da reverberacao, em segundos.
        """
        seco = np.zeros((self.total, 2), dtype=np.float32)
        ao_eco, a_sala = np.zeros_like(seco), np.zeros_like(seco)
        with ThreadPoolExecutor(4) as mesas:
            for (nome, f), som in zip(self.faixas.items(), mesas.map(self._acertar, self.faixas.values())):
                if som is None:
                    continue
                if relato is not None:
                    relato[nome] = som
                seco += som
                ao_eco += f['eco'] * som
                a_sala += f['sala'] * som
        fins = [passo for passo, _ in self._andamentos[1:]] + [None]
        for (de, bpm), ate in zip(self._andamentos, fins):
            self._ecoar(seco, ao_eco, eco, bpm, de, ate)
        if a_sala.any():
            seco += reverberar(a_sala, sala)
        return seco

    def _ecoar(self, seco, ao_eco, eco, bpm, de, ate):
        """O eco do que toca entre dois passos, no andamento de la ('ate' nulo: o fim, com a cauda)."""
        atraso, volta, corte = eco
        d = int(round(15.0 / np.mean(bpm) * atraso * TAXA))
        a = int(round(self.segundos(de) * TAXA))
        b = self.total if ate is None else int(round(self.segundos(ate) * TAXA))
        trecho = np.zeros((min(self.total, b + 7 * d) - a, 2), dtype=np.float32)
        trecho[:b - a] = ao_eco[a:b]
        aqui = seco[a:a + len(trecho)]
        repete = filtrar(trecho, passa(180.0, corte, 1))
        for vez in range(1, 7):
            repete = repete[:, ::-1]   # de um lado para o outro
            aqui[d * vez:] += repete[:len(trecho) - d * vez] * volta ** (vez - 1)
            repete = filtrar(repete, passa(0.0, corte * 1.3, 1))


def reverberar(x, cauda):
    """Uma sala: o som contra um ruido que morre em 'cauda' segundos, diferente de cada lado."""
    n = int(cauda * TAXA)
    t = np.arange(n) / TAXA
    gerador = np.random.default_rng(12)
    saida = np.zeros_like(x)
    tamanho = tamanho_bom(len(x) + n)
    meio = [np.fft.rfft(x[:, lado], tamanho) for lado in range(2)]
    hz = np.fft.rfftfreq(tamanho, 1.0 / TAXA)
    for lado in range(2):
        resposta = gerador.standard_normal(n) * np.exp(-t * 6.9 / cauda) * np.minimum(1.0, t / 0.012)
        resposta /= np.sqrt((resposta ** 2).sum())
        espectro = np.fft.rfft(resposta.astype(np.float32), tamanho) * passa(220.0, 5200.0, 1)(hz).astype(np.float32)
        entrada = 0.7 * meio[lado] + 0.3 * meio[1 - lado]
        saida[:, lado] = np.fft.irfft(entrada * espectro, tamanho)[:len(x)]
    return saida


def segurar(x, teto=0.89):
    """O limitador: abaixa antes do pico e volta devagar, sem distorcer."""
    bloco = 64
    n = len(x) // bloco * bloco
    picos = np.abs(x[:n]).max(axis=1).reshape(-1, bloco).max(axis=1)
    if len(x) > n:
        picos = np.append(picos, np.abs(x[n:]).max())
    ganho = np.minimum(1.0, teto / np.maximum(picos, 1e-9))
    # Olha 6 ms para os dois lados, e a media por cima arredonda os cantos.
    janela = 9
    borda = np.pad(ganho, janela, mode='edge')
    menor = np.lib.stride_tricks.sliding_window_view(borda, 2 * janela + 1).min(axis=1)
    solta = np.empty_like(menor)
    atual, volta = 1.0, 1.0 - np.exp(-bloco / (0.09 * TAXA))
    for i, g in enumerate(menor):
        atual = g if g < atual else atual + (g - atual) * volta
        solta[i] = atual
    alisa = np.hanning(janela + 2)[1:-1]
    alisa /= alisa.sum()
    liso = np.convolve(np.pad(solta, janela // 2, mode='edge'), alisa, mode='valid')
    centros = (np.arange(len(liso)) + 0.5) * bloco
    curva = np.interp(np.arange(len(x)), centros, liso)
    return np.clip(x * curva[:, None], -teto, teto).astype(np.float32)


def acabar(x, fim, lufs, cores=(), lados=1.0):
    """
    O acabamento: a cauda depois do fim volta para o comeco (a musica repete sem emenda), a equalizacao, um
    pouco de saturacao e o volume final, com o limitador. 'cores': [(Hz, oitavas, dB)], onde a equalizacao sobe
    ou desce; 'lados': quanto o estereo abre.
    """
    volta = x[:fim].copy()
    sobra = x[fim:]
    volta[:len(sobra)] += sobra
    # Em circulo: o limitador e os filtros veem o fim antes do comeco, e o comeco depois do fim.
    margem = TAXA
    roda = np.concatenate([volta[-margem:], volta, volta[:margem]])

    def curva(hz):
        g = passa(30.0, 17500.0, 2)(hz)
        for centro, oitavas, db in cores:
            g = g * 10 ** (db / 20 * np.exp(-0.5 * (np.log2(np.maximum(hz, 1.0) / centro) / oitavas) ** 2))
        return g

    roda = filtrar(roda, curva)
    # O grave no meio: abaixo de 130 Hz, os dois lados sao iguais.
    meio = (roda[:, 0] + roda[:, 1]) / 2
    diferenca = filtrar((roda[:, 0] - roda[:, 1]) / 2, passa(130.0, 0.0, 2)) * lados
    roda = np.stack([meio + diferenca, meio - diferenca], axis=1)
    # O volume pedido e o de depois do limitador, que tira um pouco: tres tentativas acertam.
    ganho = 1.0
    for _ in range(3):
        pronta = segurar(np.tanh(roda * np.float32(ganho * 0.8)) / 0.8)
        ganho *= 10 ** ((lufs - volume(pronta[margem:-margem])) / 20)
    return segurar(np.tanh(roda * np.float32(ganho * 0.8)) / 0.8)[margem:-margem]
