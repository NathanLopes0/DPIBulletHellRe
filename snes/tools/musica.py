"""As musicas do jogo do PC, reduzidas para as quatro vozes livres do SPC700.

Quem escreve as musicas e Ferramentas/musicas/: aqui a mesa de som de la e trocada por uma que so anota o que
cada faixa toca, e das faixas saem quatro linhas de uma nota por vez (bateria, solo, baixo e arpejo). Se a
partitura do PC mudar, a do SNES muda junto.

O formato, que o driver (tools/spc.py) le: a musica e uma lista de linhas de 8 bytes, uma por compasso, com o
endereco do compasso de cada voz; uma linha que comeca por $00nn com nn > 0 muda o andamento (T0DIV = nn) e
com nn = 0 volta ao comeco. Um compasso sao 16 semicolcheias e so aparece uma vez na memoria, por mais que se
repita: $80+d e a duracao das proximas notas, 0 a pausa, NOTA_SEGURA segura a nota do compasso anterior, e o
resto e a nota (ou, na voz da bateria, a peca).
"""
import importlib
import os
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'Ferramentas'))

PASSOS = 16
TICKS = 8                # do relogio, por semicolcheia
NOTA_1 = 27              # a nota 1 do driver e a altura 28 do MIDI, o mi mais grave do baixo
NOTAS = 72
NOTA_SEGURA = 0x7F

# (id no C, partitura, o solo e macio?)
MUSICAS = [
    ('MUS_SELECAO', 'selecao', True),
    ('MUS_BATALHA', 'batalha', False),
    ('MUS_DIFICIL', 'prova_dificil', False),
    ('MUS_SECRETA', 'secreta', False),
    ('MUS_TCC', 'tcc', False),
    ('MUS_ULTIMA', 'prova_final', False),                                # a oitava prova do semestre
    ('MUS_FASEFINAL', 'fase_final:_barra+_fisica+_poderes', False),      # a prova final, em tres trechos
]

# De qual faixa sai cada voz: a primeira da lista que toca alguma coisa no compasso.
SOLO = ('solo', 'solo8', 'piano', 'sino', 'longe', 'metais', 'banca1', 'resposta')
BAIXO = ('baixo', 'baixo8', 'banca1', 'guitarra')
ARPEJO = ('arpejo', 'dedilhado', 'arpejo2', 'relogio', 'orgao', 'coro', 'almofada', 'fundo', 'cordas')

# As pecas da bateria: (letras da partitura, amostra, altura (byte alto), volume). Na mesma semicolcheia toca
# so uma, a que vem antes aqui.
PECAS = [
    ('C', 'aberto', 0x05, 0x16), ('S', 'caixa', 0x08, 0x1C), ('Kk', 'bumbo', 0x08, 0x1E),
    ('1', 'bumbo', 0x10, 0x1A), ('2', 'bumbo', 0x0E, 0x1C), ('3', 'bumbo', 0x0B, 0x20),
    ('A', 'chimbal', 0x05, 0x14), ('O', 'aberto', 0x08, 0x0C), ('HR', 'chimbal', 0x08, 0x0C),
    ('s', 'caixa', 0x08, 0x0A),      # a caixa fraca
]


class _Mudo:
    """No lugar dos instrumentos do PC: ninguem precisa do som deles aqui."""
    def __getattr__(self, _):
        return self

    def __call__(self, *_, **__):
        return self

    def __mul__(self, _):
        return self


class Partitura:
    """A mesa de Ferramentas/musicas/mesa.py, so com o que interessa a partitura."""

    def __init__(self, compassos, sobra=0.0, suingue=0.0):
        self.bpm = []
        for quantos, bpm in compassos:
            de, ate = bpm if isinstance(bpm, tuple) else (bpm, bpm)
            self.bpm += [de + (ate - de) * i / quantos for i in range(quantos)]
        self.faixas = {}
        self.partes = []

    def faixa(self, nome, *_, **__):
        self.faixas[nome] = []

    def tocar(self, nome, compasso, linha, tom=0, **_):
        self.faixas[nome] += [(compasso * PASSOS + n[0], n[1], n[2] + tom) for n in linha]

    def bater(self, nome, compasso, desenho, amostras, vezes=1, forca=1.0):
        for v in range(vezes):
            for qual, casas in desenho.items():
                casas = casas.replace(' ', '')
                for i, casa in enumerate(casas):
                    if casa != '.':
                        passo = (compasso + v * (len(casas) // PASSOS)) * PASSOS + i
                        self.faixas[nome].append((passo, 's' if qual == 'S' and casa == 'o' else qual))

    def soltar(self, *_, **__):
        pass

    crescer = soltar

    def emenda(self, outra):
        """Poe outra partitura depois desta."""
        passo = len(self.bpm) * PASSOS
        self.bpm += outra.bpm
        for f, notas in outra.faixas.items():
            self.faixas.setdefault(f, []).extend((passo + n[0],) + tuple(n[1:]) for n in notas)


def compor(nome):
    """'nome', ou 'nome:trecho+trecho' para uns pedacos das musicas feitas de varios."""
    nome, _, trechos = nome.partition(':')
    modulo = importlib.import_module('musicas.' + nome)
    for a in ('som', 'remix', 'maquina'):
        if hasattr(modulo, a):
            setattr(modulo, a, _Mudo())
    modulo.Musica = Partitura
    if trechos:
        m = Partitura([])
        for t in trechos.split('+'):
            m.emenda(getattr(modulo, t)()[0])
        return m
    return modulo.compor()


def uma_voz(m, ordem, quebra=False):
    """[nota ou None ou 'segura'] por semicolcheia. 'quebra': um acorde parado vira arpejo de colcheias."""
    total = len(m.bpm) * PASSOS
    voz = [None] * total
    onde = {f: {} for f in ordem if f in m.faixas}
    for f, passos in onde.items():
        for passo, dur, altura in (n for n in m.faixas[f] if len(n) == 3):     # em algumas, ela e percussao
            passos.setdefault(int(passo), []).append((max(1, int(dur)), altura))
    for c in range(len(m.bpm)):
        a = c * PASSOS
        escolhida = next((f for f in onde if any(p in onde[f] for p in range(a, a + PASSOS))), None)
        if escolhida is None:
            continue
        for p in range(a, a + PASSOS):
            tocadas = onde[escolhida].get(p)
            if not tocadas:
                continue
            dur = max(d for d, _ in tocadas)
            for i in range(p, min(total, p + dur)):
                voz[i] = 'segura'
            alturas = sorted(h for _, h in tocadas)
            if quebra and len(alturas) > 1 and dur >= 4:
                for i, q in enumerate(range(p, min(total, p + dur), 2)):
                    voz[q] = alturas[i % len(alturas)]
            else:
                voz[p] = alturas[-1]
    return [v if v in (None, 'segura') else no_alcance(v) for v in voz]


def no_alcance(altura):
    """A nota do driver, uma oitava para dentro quando passa do que ele toca."""
    nota = altura - NOTA_1
    while nota > NOTAS:
        nota -= 12
    while nota < 1:
        nota += 12
    return nota


def bateria(m):
    voz = [None] * (len(m.bpm) * PASSOS)
    for f in ('bateria', 'bateria8'):
        for passo, qual in m.faixas.get(f, []):
            peca = next((i for i, p in enumerate(PECAS) if qual in p[0]), None)
            if peca is not None and (voz[passo] is None or peca < voz[passo]):
                voz[passo] = peca
    # a peca toca ate o fim sozinha: o silencio depois dela e segurar
    return ['segura' if v is None else v + 1 for v in voz]


def compasso(voz):
    """Os bytes de 16 semicolcheias."""
    eventos = []
    for v in voz:
        if v == 'segura' and eventos:
            eventos[-1][1] += 1
        elif v is None and eventos and eventos[-1][0] == 0:
            eventos[-1][1] += 1
        else:
            eventos.append([NOTA_SEGURA if v == 'segura' else 0 if v is None else v, 1])
    saida, dura = [], 0
    for nota, dur in eventos:
        if dur != dura:
            saida.append(0x80 + dur)
            dura = dur
        saida.append(nota)
    return bytes(saida)


def monta(org):
    """(bytes para o endereco 'org', o endereco da lista de cada musica)."""
    listas, guardados = [], {}
    for _, nome, _ in MUSICAS:
        m = compor(nome)
        vozes = [bateria(m), uma_voz(m, SOLO), uma_voz(m, BAIXO), uma_voz(m, ARPEJO, True)]
        lista, antes = [], 0
        for c, bpm in enumerate(m.bpm):
            div = round(8000 * 15 / bpm / TICKS)
            assert 0 < div < 256, (nome, bpm)
            if div != antes:
                lista.append(div)
                antes = div
            linha = [compasso(v[c * PASSOS:(c + 1) * PASSOS]) for v in vozes]
            for b in linha:
                guardados.setdefault(b, 0)
            lista.append(linha)
        listas.append(lista)
    dados, enderecos = bytearray(), []
    # as listas vem antes: o tamanho delas ja se sabe
    addr = org + sum(2 + sum(8 if isinstance(x, list) else 2 for x in lista) for lista in listas)
    for b in guardados:
        guardados[b] = addr
        addr += len(b)
    for lista in listas:
        enderecos.append(org + len(dados))
        for x in lista:
            for e in ([guardados[b] for b in x] if isinstance(x, list) else [x]):
                dados += bytes([e & 255, e >> 8])
        dados += b'\0\0'
    for b in guardados:
        dados += b
    assert org + len(dados) == addr
    return bytes(dados), enderecos


if __name__ == '__main__':
    d, e = monta(0x7000)
    print(len(d), [hex(x) for x in e])
